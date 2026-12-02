#pragma once

#include "runtime/ui_haptics.hpp"
#include "runtime/vr_math.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>

namespace cojvr::games::call_of_juarez {

using cojvr::runtime::Pose;
using cojvr::runtime::Quaternion;
using cojvr::runtime::RotateVector;
using cojvr::runtime::Vec3;

enum class RevolverFlourishDirection : int { down = -1, none = 0, up = 1 };

struct RevolverFlourishPose {
    bool active{};
    double turns{}; // Signed progress. Positive initially raises the barrel.
};

struct RevolverFlourishInput {
    std::uint64_t frame{};
    double now_seconds{};
    RevolverFlourishDirection request{};
    bool eligible{};
    std::uint64_t owner{};
    std::uint64_t context{};
};

struct RevolverFlourishSample {
    RevolverFlourishPose visual{};
    std::optional<cojvr::runtime::UiHapticPulse> pulse{};
};

// Each hand produces at most one completion from a fresh render frame. The
// adapter gives both eyes the same pose and cancels on native ownership changes.
class RevolverFlourishClock {
public:
    explicit RevolverFlourishClock(cojvr::runtime::UiHapticHand hand) noexcept : hand_(hand) {}

    RevolverFlourishSample update(RevolverFlourishInput in) noexcept {
        if (!in.frame || !std::isfinite(in.now_seconds) || !in.eligible || !in.owner || !in.context ||
            (frame_ && (in.frame < frame_ || in.now_seconds < time_ || in.now_seconds-time_ > .25))) {
            reset();
            return {};
        }
        if (in.owner != owner_ || in.context != context_) {
            reset();
            owner_ = in.owner;
            context_ = in.context;
        }
        if (in.frame == frame_) return {visual(), {}};
        frame_ = in.frame;
        time_ = in.now_seconds;

        if (direction_ == RevolverFlourishDirection::none) {
            direction_ = in.request;
            started_ = time_;
        } else if (time_-started_ >= duration_) {
            direction_ = RevolverFlourishDirection::none;
            return {{}, cojvr::runtime::UiHapticPulse{hand_, .010F, 100.F, .12F}};
        }
        return {visual(), {}};
    }

    void reset() noexcept { *this = RevolverFlourishClock{hand_}; }

private:
    static constexpr double duration_ = .48;
    RevolverFlourishPose visual() const noexcept {
        if (direction_ == RevolverFlourishDirection::none) return {};
        const double t = (time_-started_) / duration_;
        return {true, static_cast<int>(direction_) * t*t*(3-2*t)};
    }

    cojvr::runtime::UiHapticHand hand_;
    RevolverFlourishDirection direction_{};
    std::uint64_t frame_{}, owner_{}, context_{};
    double time_{}, started_{};
};

struct RevolverFlourishVisualMap {
    Vec3 pivot{};
    Quaternion rotation{};
    bool identity{};

    Vec3 position(Vec3 point) const noexcept {
        if (identity) return point;
        const auto p = RotateVector(rotation, {point.x-pivot.x, point.y-pivot.y, point.z-pivot.z});
        return {p.x+pivot.x, p.y+pivot.y, p.z+pivot.z};
    }
    Vec3 direction(Vec3 value) const noexcept {
        return identity ? value : RotateVector(rotation, value);
    }
};

inline std::optional<RevolverFlourishVisualMap> BuildRevolverFlourishVisualMap(
    RevolverFlourishPose sample, Vec3 pivot, Vec3 up, Vec3 forward) noexcept {
    if (!sample.active || !std::isfinite(sample.turns) || std::abs(sample.turns) > 1 ||
        !std::isfinite(pivot.x) || !std::isfinite(pivot.y) || !std::isfinite(pivot.z)) {
        return std::nullopt;
    }
    // (forward × up) × forward points toward up for either hand.
    const Vec3 axis{forward.y*up.z-forward.z*up.y,
                    forward.z*up.x-forward.x*up.z,
                    forward.x*up.y-forward.y*up.x};
    const double length = std::hypot(double(axis.x), double(axis.y), double(axis.z));
    if (!std::isfinite(length) || length < 1e-6) return std::nullopt;
    if (sample.turns == 0 || std::abs(sample.turns) == 1) return RevolverFlourishVisualMap{pivot, {}, true};
    const double half_angle = std::numbers::pi * sample.turns;
    const double scale = std::sin(half_angle)/length;
    return RevolverFlourishVisualMap{pivot, {float(axis.x*scale), float(axis.y*scale), float(axis.z*scale),
                            float(std::cos(half_angle))}, false};
}

class RevolverFlourishGesture {
public:
    [[nodiscard]] RevolverFlourishDirection Update(std::optional<bool> contact, const Pose& aim,
        std::uint64_t sequence, double now, bool spinning) noexcept {
        using Direction = RevolverFlourishDirection;
        const auto q = aim.orientation;
        const float q_length = q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w;
        if (!contact || !sequence || !std::isfinite(now) || !aim.orientation_valid ||
            !std::isfinite(q_length) || q_length < 1e-8F) {
            Reset();
            return Direction::none;
        }
        if (!*contact) {
            Reset();
            released_ = true;
            return Direction::none;
        }
        if (!released_) return Direction::none;

        const auto previous = last_;
        if (previous && (sequence < pose_sequence_ || now < previous->time || now-previous->time > .12)) {
            Reset();
            return Direction::none;
        }
        if (previous && (sequence == pose_sequence_ || now == previous->time)) return Direction::none;
        const auto forward = RotateVector(q,{0.F,0.F,-1.F});
        const auto current = PitchSample{now, std::asin(std::clamp(forward.y,-1.F,1.F))};
        pose_sequence_ = sequence;
        last_ = current;
        if (spinning || !previous) {
            ClearMotion();
            return Direction::none;
        }

        const double delta = current.radians - previous->radians;
        const double speed = std::abs(delta) / (now-previous->time);
        if (!ready_) {
            if (speed > .90) quiet_since_.reset();
            else if (!quiet_since_) quiet_since_ = previous->time;
            ready_ = quiet_since_ && now-*quiet_since_ >= .04;
            return Direction::none;
        }

        // Admit a short, coherent pitch stroke. An arm translation, yaw or
        // roll about the aim ray by itself does not change aim elevation.
        if (speed < 1.35) {
            motion_.reset();
            return Direction::none;
        }
        if (!motion_ || delta*motion_->radians < 0 || now-motion_->time > .16) {
            motion_ = PitchSample{previous->time, 0.0};
        }
        motion_->radians += delta;
        if (std::abs(motion_->radians) < .19) return Direction::none;
        const auto direction = motion_->radians > 0 ? Direction::up : Direction::down;
        ClearMotion();
        return direction;
    }

    void Reset() noexcept { *this = {}; }

private:
    struct PitchSample {
        double time;
        double radians;
    };

    void ClearMotion() noexcept {
        ready_ = false;
        quiet_since_.reset();
        motion_.reset();
    }

    std::optional<PitchSample> last_, motion_;
    std::optional<double> quiet_since_;
    std::uint64_t pose_sequence_{};
    bool released_ = false;
    bool ready_ = false;
};

} // namespace cojvr::games::call_of_juarez
