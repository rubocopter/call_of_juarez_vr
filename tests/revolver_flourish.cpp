#include "games/call_of_juarez/revolver_flourish.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace {
using namespace cojvr::games::call_of_juarez;
using cojvr::runtime::Pose;
using cojvr::runtime::UiHapticHand;
using Direction = RevolverFlourishDirection;
int failures = 0;

void check(bool value, const char* name) {
    if (!value) {
        ++failures;
        std::cerr << name << '\n';
    }
}

bool near(double a, double b, double tolerance = 1e-8) {
    return std::abs(a-b) < tolerance;
}

Pose aim(float pitch, float yaw = 0.F) {
    const float s = std::sin(pitch*.5F), c = std::cos(pitch*.5F);
    const float y = std::sin(yaw*.5F), w = std::cos(yaw*.5F);
    return {.orientation={w*s,y*c,-y*s,w*c}, .orientation_valid=true};
}

void test_gesture() {
    RevolverFlourishGesture gesture;
    const auto sample = [&](double t, bool touching, float pitch, bool spinning = false) {
        const auto sequence = static_cast<std::uint64_t>(std::llround(t*1000)) + 1;
        return gesture.Update(touching, aim(pitch, 1.F), sequence, t, spinning);
    };
    check(sample(0, true, 0) == Direction::none &&
          sample(.02, true, .3F) == Direction::none, "held touch on entry cannot arm");
    check(sample(.03, false, 0) == Direction::none &&
          sample(.04, true, 0) == Direction::none, "fresh contact only arms the gesture");
    for (int i = 1; i <= 30; ++i) {
        check(sample(.04+i*.02, true, 0) == Direction::none, "resting thumb never spins");
    }
    for (int i = 1; i <= 9; ++i) {
        check(sample(.64+i*.02, true, i*.02F) == Direction::none, "slow lift never spins");
    }
    check(sample(.84, true, .18F) == Direction::none &&
          sample(.87, true, .18F) == Direction::none &&
          sample(.89, true, .18F) == Direction::none, "short quiet interval before flick");
    check(sample(.92, true, .28F) == Direction::none, "partial flick has no action");
    check(gesture.Update(true, aim(.28F, 1.F), 921, .93, false) == Direction::none,
          "repeated pose neither advances nor resets an in-progress flick");
    check(sample(.95, true, .40F) == Direction::up, "fast upward flick chooses up");
    check(sample(.98, true, .19F, true) == Direction::none, "return stroke ignored during turn");
    check(sample(1.02, true, 0, true) == Direction::none, "playing cannot retrigger");
    check(sample(1.05, true, -.25F) == Direction::none, "immediate return cannot retrigger");
    check(sample(1.08, true, -.25F) == Direction::none &&
          sample(1.11, true, -.25F) == Direction::none, "same contact can settle again");
    check(sample(1.14, true, -.36F) == Direction::none &&
          sample(1.17, true, -.48F) == Direction::down,
          "opposite flick with same thumb contact chooses down");
    check(sample(1.19, false, -.48F, true) == Direction::none, "lifting thumb does not start anything");

    check(sample(1.20, true, 0) == Direction::none &&
          sample(1.25, true, .27F) == Direction::none, "contact during an existing movement is ignored");
    check(sample(1.28, true, .27F) == Direction::none &&
          sample(1.31, true, .27F) == Direction::none, "settle before separating axes");
    check(gesture.Update(true, aim(.27F, 2.F), 1341, 1.34, false) == Direction::none &&
          gesture.Update(true, aim(.27F, 2.5F), 1371, 1.37, false) == Direction::none,
          "large horizontal sweep cannot start a pitch gesture");
    check(gesture.Update(true, {}, 1401, 1.40, false) == Direction::none &&
          sample(1.41, true, 0) == Direction::none &&
          sample(1.47, true, .30F) == Direction::none, "tracking loss requires a fresh release");
    check(sample(1.50, false, 0) == Direction::none &&
          sample(1.52, true, 0) == Direction::none &&
          sample(1.57, true, 0) == Direction::none &&
          sample(1.60, true, .1F) == Direction::none &&
          sample(1.81, true, .4F) == Direction::none,
          "tracking sample gap cannot complete a partly drawn gesture");
}

void test_turn() {
    RevolverFlourishClock right{UiHapticHand::right};
    RevolverFlourishClock left{UiHapticHand::left};
    check(right.update({1, 0, Direction::up, true, 1, 1}).visual.active, "fresh up gesture starts at rest");
    check(left.update({1, 0, Direction::down, true, 9, 1}).visual.active, "left hand starts independently");
    double previous = 0;
    for (int i = 1; i <= 23; ++i) {
        const auto r = right.update({std::uint64_t(i+1), i*.02, Direction::none, true, 1, 1});
        const auto l = left.update({std::uint64_t(i+1), i*.02, Direction::none, true, 9, 1});
        check(r.visual.active && l.visual.active && !r.pulse && !l.pulse &&
              r.visual.turns > previous && near(r.visual.turns, -l.visual.turns),
              "both directions complete smoothly after a single gesture");
        previous = r.visual.turns;
    }
    check(previous > .99, "turn eases into ordinary pose");
    auto done = right.update({25, .48, Direction::none, true, 1, 1});
    check(!done.visual.active && done.pulse && done.pulse->hand == UiHapticHand::right &&
          cojvr::runtime::UiHapticPulseValid(*done.pulse), "right turn completes at 480 ms");
    done = left.update({25, .48, Direction::none, true, 9, 1});
    check(!done.visual.active && done.pulse && done.pulse->hand == UiHapticHand::left,
          "left completes once with its own pulse");
    check(!right.update({25, .48, Direction::none, true, 1, 1}).pulse &&
          !right.update({26, .50, Direction::none, true, 1, 1}).visual.active,
          "duplicate frame cannot pulse and idle does not loop");
    check(right.update({27, .52, Direction::down, true, 1, 1}).visual.active, "new gesture starts a reverse turn");
    check(!right.update({28, .54, Direction::none, false, 1, 1}).visual.active,
          "native action interrupts immediately");
    check(right.update({29, .56, Direction::up, true, 1, 1}).visual.active, "fresh gesture after interruption");
    check(!right.update({30, .58, Direction::none, true, 2, 1}).visual.active,
          "changed weapon discards visual and pulse");
    check(right.update({31, .60, Direction::up, true, 2, 1}).visual.active, "new weapon can start");
    check(!right.update({32, .62, Direction::none, true, 2, 2}).visual.active, "context change cancels");
    check(right.update({33, .64, Direction::up, true, 2, 2}).visual.active, "new context can start");
    check(!right.update({34, .94, Direction::none, true, 2, 2}).visual.active, "sample gap produces no catch-up");
    check(!right.update({35, std::numeric_limits<double>::quiet_NaN(), Direction::up, true, 2, 2}).visual.active,
          "invalid clock cancels");
}

void test_map() {
    const Vec3 pivot{1,2,3}, up{0,1,0}, forward{0,0,1};
    const auto lifted = BuildRevolverFlourishVisualMap({true, .25}, pivot, up, forward);
    const auto lowered = BuildRevolverFlourishVisualMap({true, -.25}, pivot, up, forward);
    check(lifted && near(lifted->position(pivot).x, 1) && near(lifted->direction(forward).y, 1, 1e-6),
          "positive quarter turn swings the barrel up about the finger");
    check(lowered && near(lowered->direction(forward).y, -1, 1e-6),
          "negative quarter turn swings barrel down about the same finger");
    const auto mirrored = BuildRevolverFlourishVisualMap({true, .25}, pivot, up, {0,0,-1});
    check(mirrored && near(mirrored->direction({0,0,-1}).y, 1, 1e-6),
          "reverse facing still produces an upward barrel swing");
    check(!BuildRevolverFlourishVisualMap({true, .25}, pivot, up, up), "parallel native axes are rejected");
}
}

int main() {
    test_gesture();
    test_turn();
    test_map();
    std::cout << "revolver flourish failures: " << failures << '\n';
    return failures != 0;
}
