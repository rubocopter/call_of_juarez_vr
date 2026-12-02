#pragma once
#include "runtime/scope_view.hpp"

#include "runtime/vr_types.hpp"
#include "runtime/hud_text.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace cojvr::backends::d3d9 {

enum class CpuPixelFormat : std::uint8_t {
    bgrx8_unorm,
};

enum class FramePresentationMode : std::uint8_t {
    native_stereo,
    flat_theater,
};

enum class StereoFrameTransport : std::uint8_t {
    cpu_bgrx,
    classic_d3d9_locked_systemmem,
    d3d9ex_shared_texture,
};

struct CpuEyeFrame {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t stride = 0;
    CpuPixelFormat format = CpuPixelFormat::bgrx8_unorm;
    std::vector<std::uint8_t> pixels;
    const std::uint8_t* borrowed_pixels = nullptr;
};

struct SharedTextureEyeFrame {
    std::uintptr_t shared_handle = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t d3d_format = 0;
};

struct StereoReticlePoint {
    bool valid = false;
    float u = 0.0F;
    float v = 0.0F;
};

// Normalized top-left-origin coordinates already projected by the game
// adapter for the exact eye cameras that produced this captured frame.
struct StereoWeaponReticle {
    bool active = false;
    bool no_shoot = false;
    std::array<StereoReticlePoint, 2> eyes{};
};

struct StereoReticleOverlay {
    std::uint64_t frame_sequence = 0;
    bool scope_view = false;
    std::array<runtime::ScopeLens,2> scope_lenses{};
    std::array<StereoWeaponReticle, 2> weapons{};
    [[nodiscard]] bool active() const noexcept {
        return weapons[0].active || weapons[1].active;
    }
};

struct ProducerFrameReleaseState {
    std::atomic_bool consumer_done{false};
};

// A producer ring slot remains inaccessible until the consumer releases this
// lease. Abandonment leaves its producer state quarantined instead. The lease
// contains no graphics API object, so it can cross the
// game/presenter thread boundary safely. The producer performs any required
// D3D9 unlock on its owner thread after observing consumer_done.
class ProducerFrameLease final {
public:
    ProducerFrameLease() = default;
    explicit ProducerFrameLease(
        std::shared_ptr<ProducerFrameReleaseState> state) noexcept
        : state_(std::move(state)) {}
    ~ProducerFrameLease() { Release(); }

    ProducerFrameLease(const ProducerFrameLease&) = delete;
    ProducerFrameLease& operator=(const ProducerFrameLease&) = delete;
    ProducerFrameLease(ProducerFrameLease&& other) noexcept
        : state_(std::move(other.state_)) {}
    ProducerFrameLease& operator=(ProducerFrameLease&& other) noexcept {
        if (this != &other) {
            Release();
            state_ = std::move(other.state_);
        }
        return *this;
    }

    [[nodiscard]] bool valid() const noexcept { return state_ != nullptr; }
    void Release() noexcept {
        if (state_) {
            state_->consumer_done.store(true, std::memory_order_release);
            state_.reset();
        }
    }
    // Used only when queued GPU work has no proven retirement. Destruction of
    // a consumer/session is not itself completion evidence. The producer keeps
    // its slot inaccessible; resource teardown remains its owner's concern.
    void Abandon() noexcept { state_.reset(); }

private:
    std::shared_ptr<ProducerFrameReleaseState> state_{};
};

struct StereoCpuFrame {
    StereoCpuFrame() = default;
    StereoCpuFrame(const StereoCpuFrame&) = delete;
    StereoCpuFrame& operator=(const StereoCpuFrame&) = delete;
    StereoCpuFrame(StereoCpuFrame&&) noexcept = default;
    StereoCpuFrame& operator=(StereoCpuFrame&&) noexcept = default;

    std::uintptr_t device_id = 0;
    std::uint64_t generation = 0;
    std::uint64_t capture_sequence = 0;
    std::uint32_t producer_slot = std::numeric_limits<std::uint32_t>::max();
    // Optional owner-assigned ordering sequence. This lets two producer paths
    // (startup flat capture and native stereo) share the same latest-frame
    // mailbox without conflating their independent capture counters.
    std::uint64_t transport_sequence = 0;
    std::uint64_t render_pose_sequence = 0;
    // Optional device Present link for bounded output diagnostics.
    std::uint64_t diagnostic_present_sequence = 0;
    runtime::Pose render_hmd_pose{};
    StereoReticleOverlay gameplay_reticle{};
    runtime::StereoHudTextOverlay hud_text{};
    std::chrono::steady_clock::time_point capture_time{};
    FramePresentationMode presentation_mode = FramePresentationMode::native_stereo;
    // Optional flat-only presentation footprint. Zero preserves native layout;
    // source pixels and input coordinates always retain their actual extent.
    std::uint32_t flat_reference_width = 0, flat_reference_height = 0;
    std::uint32_t flat_reference_owner = 0;
    StereoFrameTransport transport = StereoFrameTransport::cpu_bgrx;
    std::array<CpuEyeFrame, 2> eyes{};
    std::array<SharedTextureEyeFrame, 2> shared_eyes{};
    ProducerFrameLease producer_lease{};
};

} // namespace cojvr::backends::d3d9
