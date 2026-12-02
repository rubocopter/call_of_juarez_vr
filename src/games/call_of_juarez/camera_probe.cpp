#include "games/call_of_juarez/camera_probe.hpp"
#include "games/call_of_juarez/dynamite_motion.hpp"
#include "games/call_of_juarez/body_adapter.hpp"
#include "games/call_of_juarez/physical_walk_pose.hpp"
#include "games/call_of_juarez/java_player_bridge.hpp"
#include "games/call_of_juarez/native_fx_probe.hpp"
#include "games/call_of_juarez/ppfx_resource_observation.hpp"
#include "runtime/body_tracking.hpp"
#include "runtime/gameplay_utility.hpp"
#include "games/call_of_juarez/gameplay_ui_adapter.hpp"
#include "games/call_of_juarez/motion_reload_adapter.hpp"
#include "games/call_of_juarez/manual_reload_session.hpp"
#include "games/call_of_juarez/reload_cartridge_appearance.hpp"
#include "games/call_of_juarez/revolver_flourish.hpp"
#include "games/call_of_juarez/schofield_chamber_guide.hpp"
#include "games/call_of_juarez/manual_reload_settings.hpp"
#include "games/call_of_juarez/reload_pinch_pose.hpp"
#include "games/call_of_juarez/reload_insertion_pose.hpp"
#include "games/call_of_juarez/bow_draw_session.hpp"
#include "games/call_of_juarez/bow_string_guide.hpp"
#include "games/call_of_juarez/manual_reload_target.hpp"
#include "games/call_of_juarez/virtual_holster.hpp"
#include "games/call_of_juarez/holster_guides.hpp"
#include "games/call_of_juarez/ammunition_pickup_guide.hpp"
#include "games/call_of_juarez/reload_context_hints.hpp"
#include "games/call_of_juarez/movie_input.hpp"
#include "games/call_of_juarez/long_gun_grip.hpp"
#include "games/call_of_juarez/long_gun_guide.hpp"
#include "games/call_of_juarez/long_gun_fire.hpp"
#include "games/call_of_juarez/scoped_rifle_fire.hpp"
#include "games/call_of_juarez/scoped_rifle_view.hpp"
#include "games/call_of_juarez/mounted_input.hpp"
#include "games/call_of_juarez/winchester_reload_probe.hpp"
#include "games/call_of_juarez/winchester_loading_probe.hpp"
#include "games/call_of_juarez/winchester_reload_approach.hpp"
#include "games/call_of_juarez/remington_loading_probe.hpp"
#include "games/call_of_juarez/reload_mouth_preview.hpp"
#include "runtime/reload_visual.hpp"
#include "runtime/interaction_gaze.hpp"
#include "runtime/punch_contact.hpp"
#include "games/call_of_juarez/fist_contact_sweep.hpp"

#include "backends/d3d9/hook_registry.hpp"
#include "runtime/build_identity.hpp"
#include "runtime/game_id.hpp"
#include "runtime/host_identity.hpp"
#include "runtime/vr_math.hpp"
#include "runtime/native_render_fault.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace cojvr::games::call_of_juarez {
namespace {

constexpr std::uintptr_t kBaseCameraVtableRva = 0x0030AE1C;
constexpr std::uintptr_t kRenderCameraUpdateRva = 0x001C5BA0;
constexpr std::uintptr_t kSetFovRva = 0x001C58E0;
constexpr std::uintptr_t kInvertMatrixRva = 0x001F3F80;
constexpr std::uintptr_t kProjectionBuilderRva = 0x0022BC50;
constexpr std::uintptr_t kRenderViewCoreRva = 0x00030E00;
constexpr std::uintptr_t kRenderViewEntryRva = 0x002E1C88;
constexpr std::uintptr_t kRenderViewRva = 0x00030FB0;
constexpr std::uintptr_t kLevelSpritesEntryRva = 0x002E1C98;
constexpr std::uintptr_t kLevelSpritesRva = 0x0002E680;
constexpr std::uintptr_t kSpriteFlushEntryRva = 0x003123B8;
constexpr std::uintptr_t kSpriteFlushRva = 0x00247990;
constexpr std::uintptr_t kRendererGlobalRva = 0x00590074;
constexpr std::uintptr_t kGameGlobalRva = 0x00542F58;
constexpr std::ptrdiff_t kRendererCameraPrimaryOffset = 0x1AC;
constexpr std::ptrdiff_t kRendererCameraSecondaryOffset = 0x1B0;
constexpr std::ptrdiff_t kRenderOwnerActiveViewOffset = 0x3B8;
constexpr std::ptrdiff_t kViewCameraOffset = 0x38;
constexpr std::ptrdiff_t kViewRenderedThisFrameOffset = 0xD7;
constexpr std::ptrdiff_t kCameraViewOwnerOffset = 0x4A0;
constexpr std::ptrdiff_t kCameraSourceViewMatrixOffset = 0x04;
constexpr std::ptrdiff_t kCameraSourceRightOffset = 0x44;
constexpr std::ptrdiff_t kCameraSourceUpOffset = 0x54;
constexpr std::ptrdiff_t kCameraSourceForwardOffset = 0x64;
constexpr std::ptrdiff_t kCameraSourcePositionOffset = 0x74;
constexpr std::ptrdiff_t kCameraDerivedViewSourceOffset = 0x84;
constexpr std::ptrdiff_t kCameraDerivedRightOffset = 0xC4;
constexpr std::ptrdiff_t kCameraDerivedUpOffset = 0xD4;
constexpr std::ptrdiff_t kCameraDerivedForwardOffset = 0xE4;
constexpr std::ptrdiff_t kCameraDerivedPositionOffset = 0xF4;
constexpr std::ptrdiff_t kCameraViewMatrixOffset = 0x104;
constexpr std::ptrdiff_t kCameraWorldCullingMatrixOffset = 0x144;
constexpr std::ptrdiff_t kCameraProjectionMatrixOffset = 0x184;
constexpr std::ptrdiff_t kCameraInverseProjectionMatrixOffset = 0x1C4;
constexpr std::ptrdiff_t kCameraViewProjectionMatrixOffset = 0x204;
constexpr std::ptrdiff_t kCameraFrustumLeftOffset = 0x244;
constexpr std::ptrdiff_t kCameraFrustumRightOffset = 0x248;
constexpr std::ptrdiff_t kCameraFrustumBottomOffset = 0x24C;
constexpr std::ptrdiff_t kCameraFrustumTopOffset = 0x250;
constexpr std::ptrdiff_t kCameraNearOffset = 0x254;
constexpr std::ptrdiff_t kCameraFarOffset = 0x258;
constexpr std::ptrdiff_t kCameraProjectionModeOffset = 0x260;
constexpr std::ptrdiff_t kCameraVisibilityDataOffset = 0x264;
constexpr std::size_t kCameraVisibilityDataBytes = 0x33C - kCameraVisibilityDataOffset;
constexpr std::size_t kCameraMatrixBytes = sizeof(float) * 16;
constexpr std::size_t kRenderCameraUpdateSlot = 9;
constexpr std::size_t kSetFovSlot = 10;
constexpr float kDegreesToRadians = 0.01745329251994329577F;
constexpr float kRadiansToDegrees = 57.295779513082320876F;
constexpr ULONGLONG kControlPollMilliseconds = 250;

using RenderCameraUpdateFn = void (__thiscall *)(void* camera);
using InvertMatrixFn = void (__thiscall *)(void* destination, const void* source);
using ProjectionBuilderFn = void (__thiscall *)(void* camera);
using RenderViewFn = void (__thiscall *)(void* owner, void* view);
using SetFovFn = void (__thiscall *)(
    void* camera,
    float fov_radians,
    std::uint32_t projection_arg_1,
    std::uint32_t projection_arg_2,
    std::uint32_t projection_flags);

struct CommandSnapshot {
    CameraProbeCommand command{};
    std::uint64_t generation = 0;
};

cojvr::backends::d3d9::HookRegistry g_camera_hooks;
cojvr::backends::d3d9::HookRegistry g_render_view_hooks;
std::byte* g_engine_base = nullptr;
std::atomic_uint32_t g_ppfx_engine_base{0};
void** g_camera_vtable = nullptr;
void** g_render_view_entry = nullptr;
RenderCameraUpdateFn g_original_render_camera_update = nullptr;
InvertMatrixFn g_invert_matrix = nullptr;
ProjectionBuilderFn g_projection_builder = nullptr;
RenderViewFn g_original_render_view = nullptr;
SetFovFn g_original_set_fov = nullptr;
CameraProbeEventCallback g_event_callback = nullptr;
cojvr::runtime::PoseSource* g_pose_source = nullptr;
cojvr::runtime::BodyTracker g_body_tracker;
JavaPlayerBridge g_java_player_bridge;
CoJDynamiteTrace g_dynamite_trace{};
CoJDynamiteMotion g_dynamite_motion{};
struct RevolverFlourishHand {
    RevolverFlourishClock clock;
    RevolverFlourishGesture gesture{};
    std::uint32_t owner = 0;
    std::uint64_t player = 0, context = 0, input_generation = 0;
    std::uint64_t feedback_owner = 0;
    double feedback_until = 0.0;
    bool playing = false;

    void Reset() noexcept {
        clock.reset();
        gesture.Reset();
        owner = 0;
        player = context = input_generation = 0;
        feedback_owner = 0;
        feedback_until = 0.0;
        playing = false;
    }
};
RevolverFlourishHand g_revolver_flourish[2]{
    {RevolverFlourishClock{runtime::UiHapticHand::right}},
    {RevolverFlourishClock{runtime::UiHapticHand::left}},
};
std::uint64_t g_revolver_flourish_feedback_epoch = 0;
cojvr::runtime::GameplayControlMapper g_gameplay_controls;
CoJContextualShoulderState g_contextual_shoulder;
CoJMountedInputComfort g_mounted_input;
CoJGameplayOwnerState g_gameplay_owner;
CoJGameplayCommandQueue g_gameplay_commands;
CoJMotionReloadAdapter g_motion_reload;
CoJManualReloadSession g_manual_reload;
std::atomic_bool g_manual_reload_archive_verified{false};
CoJReloadContextHints g_reload_context_hints;
CoJMovieSkipDispatchGate g_movie_skip_dispatch;
CoJDuelTutorial g_duel_tutorial;
std::uint64_t g_indexed_reload_next_ms=0;
unsigned g_indexed_reload_attempts=0,g_indexed_reload_events=0;
cojvr::runtime::MotionPunchContact g_physical_punch;
CoJReloadInsertionPose g_reload_insertion_pose;
int g_reload_insertion_pose_last_hand=-1;
bool g_reload_insertion_pose_last_applied=false;
bool g_manual_reload_presentation=false, g_manual_reload_geometry_event=false;
bool g_manual_reload_geometry_logging_enabled=false;
int g_reload_pinch_last_hand=-1;
bool g_reload_pinch_last_applied=false;
std::array<runtime::Pose,2> g_reload_cartridge_anchors{};
std::array<CoJReloadFingerObservation,2> g_reload_finger_observations{};
std::array<float,2> g_reload_skin_pad_gaps_cm{};
std::array<CoJReloadSkinMeshProximity,2> g_reload_skin_mesh_proximities{};
std::uint64_t g_reload_finger_observation_sequence=0;
bool g_reload_cartridge_last_visible=false;
unsigned g_reload_depth_observation_budget=0;
struct ReloadReadyGeometryReference {
    std::uint64_t player=0,context=0,weapon=0;
    int hand=-1;
    unsigned attempts=0;
    bool emitted=false;
};
ReloadReadyGeometryReference g_reload_ready_geometry_reference;
CoJReloadTraceEvents g_reload_trace_events;
struct LongGunProbeState {
    std::uint64_t generation=0,context=0,last_attempt_us=0,last_sample_us=0,burst_until_us=0;
    std::uint32_t weapon=0;
    unsigned samples=0,idle_samples=0;
    bool fire_down=false,known_rifle=false;
};
LongGunProbeState g_long_gun_probe;
CoJWinchesterReloadProbe g_winchester_reload_probe;
std::array<CoJWinchesterLoadingSample,2> g_winchester_loading_pending{};
unsigned g_winchester_loading_samples=0;
unsigned g_winchester_loading_attempts=0;
bool g_winchester_loading_periodic=false;
CoJReloadMouthTraceBudget g_reload_mouth_trace_budget{};
std::array<std::array<CoJRemingtonLoadingSample,2>,2> g_remington_loading_pending{};
unsigned g_remington_loading_samples=0,g_remington_loading_attempts=0;
bool g_remington_loading_periodic=false;
CoJLongGunGripState g_long_gun_grip;
CoJLongGunGripSampleClock g_long_gun_sample_clock;
CoJLongGunGripOutput g_long_gun_claim{};
CoJLongGunFreeTrigger g_long_gun_free_trigger;
CoJStationaryFire g_stationary_fire;
CoJScopedRifleFire g_scoped_rifle_fire;
CoJStationaryAimControl g_stationary_aim;
CoJMountedTraceBudget g_mounted_trace_budget;
CoJMountedChangeTraceBudget g_mounted_change_budget;
struct LongGunAdmissionTraceState {
    unsigned samples=0;
    std::uint64_t last_us=0,release_sequence=0,release_input=0,release_epoch=0,release_context=0;
    bool held=false,release_eligible=false,release_spatial=false;
};
LongGunAdmissionTraceState g_long_gun_admission_trace;
bool g_long_gun_quarantined=false;
std::uint64_t g_long_gun_failed_sequence=0;
std::uint64_t g_long_gun_expected_sequence=0;
bool LongGunFrameFailed(std::uint64_t frame) noexcept {
    return frame&&g_long_gun_failed_sequence==frame;
}
bool LongGunFrameExpected(std::uint64_t frame) noexcept {
    return frame&&g_long_gun_expected_sequence==frame;
}
void CancelLongGunGrip() noexcept {
    g_long_gun_grip.Cancel();
    (void)g_java_player_bridge.ClearLongGunGripOwner();
}
void FailLongGunFrame(std::uint64_t frame) noexcept {
    g_long_gun_expected_sequence=g_long_gun_failed_sequence=frame;
    CancelLongGunGrip();
    (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
    (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
}
CoJInteractionActionGate g_interaction_action_gate;
CoJMotionReloadRejectReason g_motion_reload_last_reject = CoJMotionReloadRejectReason::none;
std::uint64_t g_motion_reload_last_diagnostic_ms = 0;
bool g_gameplay_owner_release_pending=false;
std::atomic_uint64_t g_diagnostic_left_eye_renders{0};
std::atomic_uint64_t g_diagnostic_right_eye_renders{0};
std::atomic_uint64_t g_diagnostic_stereo_pairs{0};
std::atomic_uint64_t g_diagnostic_game_updates{0};
std::mutex g_diagnostic_actor_mutex;
JavaPlayerPosition g_diagnostic_actor_position{};
bool g_diagnostic_actor_valid = false;
struct MovementTraceObserverState {
    JavaPlayerBridge bridge;
    bool phase_active = false;
    bool exhausted = false;
    std::string phase;
    std::uint64_t phase_start_us = 0;
    std::uint64_t update_count = 0;
    std::uint64_t being_generation = 0;
    std::uint64_t last_failure_log_us = 0;
    CoJMovementObservation previous{};
    bool previous_valid = false;
    CoJMovementJumpPhase jump_phase = CoJMovementJumpPhase::grounded_stable;
    bool jump_confirmed = false;
    std::uint64_t jump_start_us = 0;
    std::uint64_t jump_apex_us = 0;
    float jump_initial_y = 0.0F;
    float jump_max_y = 0.0F;
    float jump_max_vertical_speed = 0.0F;
    std::string last_completed_step = "idle";
};
MovementTraceObserverState g_movement_trace_observer;
CoJLoadingUiInputGate g_loading_ui_input_gate;
CoJPhysicalCrouchState g_physical_crouch_state;
CoJPhysicalViewHeightState g_physical_view_height_state;
std::uint64_t g_physical_view_height_generation = 0;
bool g_loading_ui_resume_pending = false;
cojvr::runtime::Vec3 g_body_applied_world_offset{};
cojvr::runtime::Vec3 g_body_applied_tracking_offset{};
std::uint64_t g_body_player_generation = 0;
bool g_body_player_space_applied = false;
float g_body_owned_yaw_degrees = 0.0F;
std::uint64_t g_body_yaw_generation = 0;
bool g_body_yaw_owned = false;
std::uint32_t g_camera_pose_trace_frames_remaining = 0;
CoJWheelSelectionGate g_wheel_selection_gate;
CoJVirtualHolsterState g_virtual_holsters;

void ResetBodyYawOwnership() noexcept {
    g_body_owned_yaw_degrees = 0.0F;
    g_body_yaw_generation = 0;
    g_body_yaw_owned = false;
}
float BodyYawCompensationForCurrentPlayer() noexcept {
    // A frozen mounted reference belongs to one native player generation.
    // Camera, aim, hands and pelvis must all reject another player's scalar.
    return g_body_yaw_owned && g_java_player_bridge.player_available() &&
        g_body_yaw_generation != 0 &&
        g_body_yaw_generation == g_java_player_bridge.being_generation()
        ? g_body_owned_yaw_degrees : 0.0F;
}
struct ArmElementCache {
    std::uint64_t being_generation = 0;
    int left_upper_arm = -1;
    int left_forearm = -1;
    int left_foretwist = -1;
    int left_hand = -1;
    int right_upper_arm = -1;
    int right_forearm = -1;
    int right_foretwist = -1;
    int right_hand = -1;
    bool valid = false;
};
ArmElementCache g_arm_element_cache{};
CoJArmSpanCalibration g_arm_span_calibration;
std::uint64_t g_arm_span_generation = 0;
struct HandOrientationCalibrationState {
    std::uint64_t being_generation = 0;
    std::uint64_t recenter_sequence = 0;
    HandOrientationReference reference{};
    HandOrientationTarget last_target{};
};
HandOrientationCalibrationState g_left_hand_orientation{};
HandOrientationCalibrationState g_right_hand_orientation{};
struct AppliedArmElementRotation {
    std::uint64_t being_generation = 0;
    std::array<int,4> elements{{-1,-1,-1,-1}};
    ArmBoneRotationPlan rotations{};
    BoneRotationDelta forearm_twist{};
    BoneRotationDelta hand_rotation{};
    HandOrientationTarget hand_target{};
    ArmGeometrySample natural_geometry{};
    cojvr::runtime::Vec3 actor_position_at_capture{};
    ArmGeometrySample post_write_geometry{};
    bool post_write_geometry_valid = false;
    bool active = false;
};
AppliedArmElementRotation g_left_arm_rotation{};
AppliedArmElementRotation g_right_arm_rotation{};
struct ArmGeometryContinuityState {
    std::uint64_t being_generation = 0;
    std::uint64_t recenter_sequence = 0;
    ArmGeometrySample geometry{};
    cojvr::runtime::Vec3 actor_position{};
    std::uint64_t rebase_count = 0;
    bool valid = false;
};
ArmGeometryContinuityState g_left_arm_geometry_continuity{};
ArmGeometryContinuityState g_right_arm_geometry_continuity{};
bool g_arm_rotation_faulted = false;
struct AppliedRoomScaleBodyOffset {
    bool model_observed = false;
    bool verified_ray = false;
    std::uint64_t being_generation = 0;
    int pelvis_element = -1;
    JavaPlayerPosition natural_position{};
    JavaPlayerPosition actor_at_capture{};
    JavaPlayerPosition natural_up{};
    JavaPlayerPosition natural_forward{};
    cojvr::runtime::Vec3 applied_world_offset{};
    bool active = false;
    bool faulted = false;
};
AppliedRoomScaleBodyOffset g_room_scale_body_offset{};
cojvr::runtime::GameplayInputState g_last_gameplay_telemetry{};
bool g_gameplay_telemetry_initialized = false;
struct LocalHeadElementVisibility {
    const char* name = nullptr;
    int element = -1;
    bool lookup_attempted = false;
    bool hidden_by_vr = false;
};
struct LocalHeadVisibilityState {
    std::uint64_t being_generation = 0;
    bool enabled = false;
    std::array<LocalHeadElementVisibility, 6> elements{{
        {"RayHead"},
        {"RayHair"},
        {"RayCap"},
        {"BillyHead"},
        {"BillyHair"},
        {"BillyTress"},
    }};
};
LocalHeadVisibilityState g_local_head_visibility{};
CameraStereoRuntimeCallbacks g_stereo_callbacks{};
CoJBowDrawSession g_bow_draw_session;
std::uint64_t g_bow_verification_failed_sequence=0;
void ResetPhysicalBowDraw(const char* reason) noexcept;
CoJReloadFeedbackOwnerEpoch g_reload_feedback_owner;
std::uint64_t PublishReloadFeedbackOwner(std::uint64_t player, std::uint64_t context,
    const CoJReloadTraceSnapshot& native) noexcept {
    const auto token = g_reload_feedback_owner.Update(player, context, native);
    if (!g_stereo_callbacks.publish_reload_feedback_owner) return 0;
    g_stereo_callbacks.publish_reload_feedback_owner(g_stereo_callbacks.context, token);
    return token;
}
cojvr::runtime::RelativePoseTracker g_pose_tracker;
std::filesystem::path g_control_path{};
std::mutex g_command_mutex;
CameraProbeCommand g_command{};
std::uint64_t g_command_generation = 0;
ULONGLONG g_next_control_poll = 0;
FILETIME g_last_control_write{};
std::uint64_t g_last_control_size = 0;
bool g_control_identity_valid = false;
bool g_control_missing_reported = false;
std::atomic_uint64_t g_orientation_logged_generation{0};
std::atomic_uint64_t g_fov_logged_generation{0};
std::atomic_uint64_t g_passthrough_logged_generation{0};
std::atomic_uint64_t g_recenter_command_generation{0};
std::atomic_uint64_t g_last_hmd_logged_sequence{0};
std::atomic_uint64_t g_hmd_logged_count{0};
std::atomic_bool g_meaningful_roll_logged{false};
std::atomic_uint64_t g_stereo_frame_sequence{0};
std::atomic_uint64_t g_stereo_logged_count{0};
std::atomic_bool g_initialized{false};
std::atomic_bool g_installed{false};

bool ShouldObserveBodyFrame(std::uint64_t frame_sequence) noexcept;

struct RenderUpdateOverride {
    void* camera = nullptr;
    bool orientation_applied = false;
};

thread_local RenderUpdateOverride g_render_update_override{};

bool GameplayInputChanged(
    const cojvr::runtime::GameplayInputState& left,
    const cojvr::runtime::GameplayInputState& right) noexcept {
    constexpr float kAxisChange = 0.005F;
    return left.active != right.active ||
        std::fabs(left.move.x - right.move.x) > kAxisChange ||
        std::fabs(left.move.y - right.move.y) > kAxisChange ||
        std::fabs(left.turn.x - right.turn.x) > kAxisChange ||
        std::fabs(left.turn.y - right.turn.y) > kAxisChange ||
        left.equipment_select != right.equipment_select ||
        left.weapon_radial != right.weapon_radial ||
        std::any_of(cojvr::runtime::kGameplayDigitalMembers.begin(),
            cojvr::runtime::kGameplayDigitalMembers.end(), [&](const auto member) {
                return left.*member != right.*member;
            });
}

struct StereoCameraObservation {
    std::optional<CameraProbeVector> natural_position;
    std::optional<CameraProbeVector> tracked_head_position;
    std::optional<CameraProbeVector> source_readback;
    std::optional<CameraProbeVector> derived_readback;
    std::optional<CameraProbeBasis> natural_basis;
};

struct StereoEyeOverride {
    bool active = false;
    bool view_hook_active = false;
    void* camera = nullptr;
    cojvr::runtime::Pose relative_head_pose{};
    float actor_yaw_compensation_degrees = 0.0F;
    const cojvr::runtime::EyeView* eye = nullptr;
    std::uint64_t frame_sequence = 0;
    std::uint64_t pose_sequence = 0;
    bool camera_applied = false;
    bool projection_applied = false;
    bool renderer_camera_match = false;
    CameraProbeVector applied_position{};
    CameraProbeBasis applied_basis{};
    CameraProbeFrustum applied_frustum{};
    StereoCameraObservation observation{};
};

thread_local StereoEyeOverride g_stereo_eye_override{};
// Renderer-only natural fallback must not disable/rebase the VR pose tracker.
thread_local bool g_camera_only_natural_replay=false;
struct ScopedNaturalCameraReplay {
    bool previous=g_camera_only_natural_replay;
    ScopedNaturalCameraReplay() noexcept { g_camera_only_natural_replay=true; }
    ~ScopedNaturalCameraReplay() { g_camera_only_natural_replay=previous; }
};

void EmitEvent(const char* event, const char* result, const std::string& detail) noexcept {
    try {
        if (g_event_callback) g_event_callback(event, result, detail.c_str());
    } catch (...) {
    }
}

void ResetPhysicalBowDraw(const char* reason) noexcept {
    if(g_bow_draw_session.active()){
        try {EmitEvent("physical_bow_reset","cancelled",
            "frame_sequence="+std::to_string(g_stereo_frame_sequence.load(std::memory_order_acquire))+
            ";owner_token="+std::to_string(g_bow_draw_session.owner_token())+";reason="+reason);}
        catch(...) {}
    }
    g_bow_draw_session.Reset();
    (void)g_java_player_bridge.TryPublishBowDrawHold(false);
    if(g_stereo_callbacks.publish_bow_feedback_owner)
        g_stereo_callbacks.publish_bow_feedback_owner(g_stereo_callbacks.context,0);
}

// Capture readiness owns feedback publication. Native restoration and current
// gameplay/verification own the lifetime of the physical interaction.
bool CompletePhysicalBowFrame(bool pair_ready,bool gameplay_ok,bool native_restored,
    bool resources_restored,bool verified) noexcept {
    if(!gameplay_ok||!native_restored||!resources_restored||!verified){
        ResetPhysicalBowDraw(!gameplay_ok?"gameplay_input_lost":!native_restored?
            "native_restore":!resources_restored?"eye_resource_restore":"verification");
        return false;
    }
    return pair_ready;
}

void EmitReloadTrace(bool enabled, const CoJReloadTraceSample& sample) noexcept {
    const auto event=g_reload_trace_events.Update(enabled,sample);
    if (!event.emit) return;
    try {
        const auto& n=sample.native;
        std::ostringstream detail;
        detail << "frame_sequence=" << sample.sequence << ";player_generation=" << sample.player
               << ";native_context=" << sample.context << ";observation_valid=" << n.valid
               << ";context_allowed=" << sample.allowed << ";reason=" << sample.reason
               << ";weapon_id=" << n.weapon_id << ";armed_hand=" << n.armed_hand
               << ";gesture_before=" << static_cast<int>(event.before.gesture)
               << ";gesture_after=" << static_cast<int>(sample.gesture)
               << ";cartridge_before=" << event.before.cartridge << ";cartridge_after=" << sample.cartridge
               << ";legacy_grip_zone_before=" << event.before.in_zone << ";legacy_grip_zone_after=" << sample.in_zone
               << ";insertion_target=" << (sample.winchester_receiver?"winchester_receiver":
                   CoJUsesSawedOffReloadMouth(sample.native)?"sawed_off_breech":"legacy_grip_zone")
               << ";receiver_contact_before=" << event.before.receiver_contact
               << ";receiver_contact_after=" << sample.receiver_contact
               << ";reload_intent=" << sample.request << ";same_owner_delta=" << event.comparable;
        for (int h=0;h<2;++h) {
            detail << ";h" << h << "_states_before=";
            for (int state:event.before.native.states[h]) detail << state << ',';
            detail << ";h" << h << "_states_after=";
            for (int state:n.states[h]) detail << state << ',';
            detail << ";h" << h << "_animation_id=" << n.animation_id[h]
                   << ";h" << h << "_time=" << n.current_time[h] << ";h" << h << "_start=" << n.start_time[h]
                   << ";h" << h << "_play=" << n.play_time[h] << ";h" << h << "_duration=" << n.duration[h]
                   << ";h" << h << "_advance=" << n.min_advance[h] << ',' << n.max_advance[h];
        }
        detail << ";ammo_readback_before=" << event.before.native.ammo_readback
               << ";ammo_readback_after=" << n.ammo_readback
               << ";native_body_cycle_after=" << n.native_body_cycle
               << ";reserve_kind_before=" << CoJReloadReserveName(event.before.native.reserve_kind)
               << ";reserve_kind_after=" << CoJReloadReserveName(n.reserve_kind)
               << ";reserve_count_before=" << event.before.native.reserve_readback
               << ";reserve_count_after=" << n.reserve_readback
               << ";pistol_reserve_before=" << (event.before.native.reserve_kind==CoJReloadReserveKind::pistol?std::to_string(event.before.native.reserve_readback):"n/a")
               << ";pistol_reserve_after=" << (n.reserve_kind==CoJReloadReserveKind::pistol?std::to_string(n.reserve_readback):"n/a")
               << ";wait_probe_observed=" << n.probe_valid
               << ";wait_probe_status_before=" << event.before.native.probe_status
               << ";wait_probe_status_after=" << n.probe_status
               << ";wait_probe_until=" << n.probe_until
               << ";drum_phase=" << n.drum_phase
               << ";weapon_policy=" << (!sample.allowed || !n.valid ? "unavailable" :
                   sample.vr_presentation_requested ? "vr_scoped_requested" : n.reloading ? "native_reload" : "vr_if_restorable")
               << ";right_hand_policy=" << (!sample.allowed || !n.valid ? "unavailable" :
                   sample.vr_presentation_requested ? "vr_scoped_requested" : n.reloading ? "native_reload" : "vr_if_restorable")
               << ";left_hand_policy=" << (!sample.allowed || !n.valid ? "unavailable" :
                   sample.vr_presentation_requested ? "vr_scoped_requested" : n.reloading ? "native_reload" : "vr_if_restorable")
               << ";actual_draw_owner=unobserved;sampling=pre_dispatch_render_owner"
               << ";manual_session_enabled=" << sample.manual_session << ";ammo_write=false;transfer_confirmed=false";
        EmitEvent("reload_trace","observed",detail.str());
    } catch (...) {} // Diagnostics cannot prevent restoration or native dispatch.
}

void ResetLocalHeadVisibilityForGeneration(const std::uint64_t generation) noexcept {
    g_local_head_visibility.being_generation = generation;
    g_local_head_visibility.enabled = false;
    for (auto& entry : g_local_head_visibility.elements) {
        entry.element = -1;
        entry.lookup_attempted = false;
        entry.hidden_by_vr = false;
    }
}

bool UpdateLocalHeadVisibility(
    const bool hide,
    const std::uint64_t frame_sequence,
    const bool force_telemetry = false) noexcept {
    std::string error;
    if (!g_java_player_bridge.Refresh(&error)) {
        if ((hide && ShouldObserveBodyFrame(frame_sequence)) || force_telemetry) {
            EmitEvent(
                "local_head_visibility", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";detail=" + error);
        }
        return false;
    }
    const std::uint64_t generation = g_java_player_bridge.being_generation();
    if (g_local_head_visibility.being_generation != generation) {
        ResetLocalHeadVisibilityForGeneration(generation);
    }

    bool ok = true;
    int resolved = 0;
    int changed = 0;
    if (hide) {
        for (auto& entry : g_local_head_visibility.elements) {
            if (!entry.lookup_attempted) {
                entry.lookup_attempted = true;
                std::string lookup_error;
                if (!g_java_player_bridge.TryGetMeshElementByName(
                        entry.name, entry.element, &lookup_error)) {
                    entry.element = -1;
                }
            }
            if (entry.element < 0) continue;
            ++resolved;
            if (entry.hidden_by_vr) continue;
            bool already_hidden = false;
            std::string visibility_error;
            if (!g_java_player_bridge.TryGetMeshElementHidden(
                    entry.element, already_hidden, &visibility_error)) {
                ok = false;
                if (error.empty()) error = visibility_error;
                continue;
            }
            if (already_hidden) continue;
            if (!g_java_player_bridge.TrySetMeshElementHidden(
                    entry.element, true, &visibility_error)) {
                ok = false;
                if (error.empty()) error = visibility_error;
                continue;
            }
            entry.hidden_by_vr = true;
            ++changed;
        }
        if (resolved == 0) {
            ok = false;
            if (error.empty()) error = "no known local head/hair elements were found";
        }
        const bool transition = !g_local_head_visibility.enabled;
        g_local_head_visibility.enabled = ok && resolved > 0;
        if (transition || force_telemetry || ShouldObserveBodyFrame(frame_sequence)) {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";being_generation=" << generation
                   << ";resolved_elements=" << resolved
                   << ";newly_hidden=" << changed
                   << ";scope=local_head_hair_only"
                   << ";reversible=true";
            if (!error.empty()) detail << ";detail=" << error;
            EmitEvent("local_head_visibility", ok ? "hidden" : "partial", detail.str());
        }
        return ok;
    }

    const bool any_hidden_by_vr = std::any_of(
        g_local_head_visibility.elements.begin(),
        g_local_head_visibility.elements.end(),
        [](const LocalHeadElementVisibility& entry) noexcept {
            return entry.hidden_by_vr;
        });
    if (!g_local_head_visibility.enabled && !any_hidden_by_vr) return true;
    for (auto& entry : g_local_head_visibility.elements) {
        if (!entry.hidden_by_vr || entry.element < 0) continue;
        std::string visibility_error;
        if (!g_java_player_bridge.TrySetMeshElementHidden(
                entry.element, false, &visibility_error)) {
            ok = false;
            if (error.empty()) error = visibility_error;
            continue;
        }
        entry.hidden_by_vr = false;
        ++changed;
    }
    if (ok) g_local_head_visibility.enabled = false;
    std::ostringstream detail;
    detail << "frame_sequence=" << frame_sequence
           << ";being_generation=" << generation
           << ";restored_elements=" << changed
           << ";scope=local_head_hair_only";
    if (!error.empty()) detail << ";detail=" << error;
    EmitEvent("local_head_visibility", ok ? "restored" : "restore_failed", detail.str());
    return ok;
}

void SetError(std::string* error, std::string_view value) noexcept {
    if (!error) return;
    try {
        *error = value;
    } catch (...) {
    }
}

std::optional<std::size_t> ValueOffset(std::string_view text, std::string_view key) noexcept {
    try {
        const std::string needle = "\"" + std::string(key) + "\"";
        const std::size_t key_offset = text.find(needle);
        if (key_offset == std::string_view::npos) return std::nullopt;
        const std::size_t colon = text.find(':', key_offset + needle.size());
        if (colon == std::string_view::npos) return std::nullopt;
        std::size_t value = colon + 1;
        while (value < text.size() &&
               (text[value] == ' ' || text[value] == '\t' || text[value] == '\r' ||
                text[value] == '\n')) {
            ++value;
        }
        return value;
    } catch (...) {
        return std::nullopt;
    }
}

bool ReadBool(
    std::string_view text,
    std::string_view key,
    bool& value,
    bool& present) noexcept {
    present = false;
    const auto offset = ValueOffset(text, key);
    if (!offset) return true;
    present = true;
    const std::string_view tail = text.substr(*offset);
    if (tail.starts_with("true")) {
        value = true;
        return true;
    }
    if (tail.starts_with("false")) {
        value = false;
        return true;
    }
    return false;
}

bool ReadFloat(
    std::string_view text,
    std::string_view key,
    float& value,
    bool& present) noexcept {
    present = false;
    const auto offset = ValueOffset(text, key);
    if (!offset) return true;
    present = true;
    const char* begin = text.data() + *offset;
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(begin, end, value, std::chars_format::general);
    return parsed.ec == std::errc{} && parsed.ptr != begin && std::isfinite(value);
}

bool ReadString(
    const std::string_view text,
    const std::string_view key,
    std::string& value,
    bool& present) noexcept {
    present = false;
    const auto offset = ValueOffset(text, key);
    if (!offset) return true;
    present = true;
    if (*offset >= text.size() || text[*offset] != '"') return false;
    const std::size_t end = text.find('"', *offset + 1);
    if (end == std::string_view::npos || end - *offset - 1 > 48) return false;
    const auto candidate = text.substr(*offset + 1, end - *offset - 1);
    if (candidate.empty() || !std::all_of(candidate.begin(), candidate.end(), [](const char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_';
        })) {
        return false;
    }
    try {
        value.assign(candidate);
        return true;
    } catch (...) {
        return false;
    }
}

bool ReadPhysicalWalkProfilePath(std::string_view text,std::string& value) noexcept {
    const auto offset=ValueOffset(text,"physicalWalkProfilePath");
    if(!offset)return true;
    if(*offset>=text.size()||text[*offset]!='"')return false;
    const auto end=text.find('"',*offset+1);
    if(end==std::string_view::npos||end-*offset-1>1024)return false;
    const auto path=text.substr(*offset+1,end-*offset-1);
    // The local diagnostic script supplies an absolute UTF-8 path with forward slashes.
    if(std::any_of(path.begin(),path.end(),[](unsigned char c){return c<32||c=='\\';}))return false;
    try{
        if(!path.empty()&&!std::filesystem::path(std::u8string(path.begin(),path.end())).is_absolute())return false;
        value.assign(path);
        return true;
    }catch(...){return false;}
}

bool VerifyManualReloadArchive(const runtime::HostIdentity& host) noexcept {
    try {
        const auto directory=host.executable_path.parent_path();
        std::ifstream stage(directory/L".cojvr-d3d9-stage.json",std::ios::binary|std::ios::ate);
        const auto size=stage.tellg();
        if(size<=0||size>65536)return false;
        std::string record(static_cast<std::size_t>(size),'\0');
        stage.seekg(0);
        if(!stage.read(record.data(),static_cast<std::streamsize>(record.size())))return false;
        const auto expected=CoJManualReloadStageArchiveHash(record,host.sha256);
        if(expected.empty())return false;
        const auto actual=runtime::Sha256File(directory/L"code.pak");
        return actual&&*actual==expected;
    }catch(...){return false;}
}

float Length(const CameraProbeVector value) noexcept {
    return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
}

CameraProbeVector Normalize(const CameraProbeVector value, const CameraProbeVector fallback) noexcept {
    const float length = Length(value);
    if (!std::isfinite(length) || length <= 1.0e-5F) return fallback;
    const float inverse = 1.0F / length;
    return {value.x * inverse, value.y * inverse, value.z * inverse};
}

float Dot(const CameraProbeVector lhs, const CameraProbeVector rhs) noexcept {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}

CameraProbeVector Cross(const CameraProbeVector lhs, const CameraProbeVector rhs) noexcept {
    return {
        lhs.y * rhs.z - lhs.z * rhs.y,
        lhs.z * rhs.x - lhs.x * rhs.z,
        lhs.x * rhs.y - lhs.y * rhs.x,
    };
}

CameraProbeVector RotateAroundAxis(
    const CameraProbeVector value,
    CameraProbeVector axis,
    const float radians) noexcept {
    axis = Normalize(axis, {0.0F, 1.0F, 0.0F});
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    const float projection = Dot(axis, value) * (1.0F - cosine);
    const CameraProbeVector cross = Cross(axis, value);
    return {
        value.x * cosine + cross.x * sine + axis.x * projection,
        value.y * cosine + cross.y * sine + axis.y * projection,
        value.z * cosine + cross.z * sine + axis.z * projection,
    };
}

CameraProbeBasis LevelCameraBasisForVr(
    const CameraProbeVector forward,
    const CameraProbeVector up) noexcept {
    const CameraProbeVector natural_forward = Normalize(forward, {0.0F, 0.0F, 1.0F});
    const CameraProbeVector natural_up = Normalize(up, {0.0F, 1.0F, 0.0F});
    const CameraProbeVector natural_right =
        Normalize(Cross(natural_up, natural_forward), {1.0F, 0.0F, 0.0F});
    const CameraProbeVector world_up{0.0F, 1.0F, 0.0F};
    CameraProbeVector leveled_forward = Normalize(
        {natural_forward.x, 0.0F, natural_forward.z},
        Normalize(Cross(natural_right, world_up), {0.0F, 0.0F, 1.0F}));
    CameraProbeVector leveled_right =
        Normalize(Cross(world_up, leveled_forward), natural_right);
    leveled_forward = Normalize(Cross(leveled_right, world_up), leveled_forward);
    leveled_right = Normalize(Cross(world_up, leveled_forward), leveled_right);
    return {leveled_forward, world_up, leveled_right};
}

bool IsReadable(const void* address, const std::size_t size) noexcept {
    if (!address || size == 0) return false;
    MEMORY_BASIC_INFORMATION memory{};
    if (VirtualQuery(address, &memory, sizeof(memory)) != sizeof(memory) ||
        memory.State != MEM_COMMIT || (memory.Protect & PAGE_GUARD) != 0 ||
        (memory.Protect & PAGE_NOACCESS) != 0) {
        return false;
    }
    const auto start = reinterpret_cast<std::uintptr_t>(address);
    const auto region_start = reinterpret_cast<std::uintptr_t>(memory.BaseAddress);
    const auto region_end = region_start + memory.RegionSize;
    return start >= region_start && start <= region_end && size <= region_end - start;
}

bool IsWritable(const void* address, const std::size_t size) noexcept {
    if (!IsReadable(address, size)) return false;
    MEMORY_BASIC_INFORMATION memory{};
    if (VirtualQuery(address, &memory, sizeof(memory)) != sizeof(memory)) return false;
    const DWORD protection = memory.Protect & 0xffU;
    return protection == PAGE_READWRITE || protection == PAGE_WRITECOPY ||
        protection == PAGE_EXECUTE_READWRITE || protection == PAGE_EXECUTE_WRITECOPY;
}

bool DispatchNativeUiMouse(
    const std::uint32_t object_id, const float x, const float y,
    std::string* error) noexcept {
    // These seams belong only to the SHA-gated inspected x86 ChromeEngine3.
    // GetThisID -> handle+4 -> binding+4 is the same lookup as JNI GetMousePos.
    constexpr std::uintptr_t kSpriteMouseMoveRva = 0x000C8F00;
    constexpr std::uintptr_t kDynamicCastRva = 0x0029CF4E;
    constexpr std::uintptr_t kGameObjectTypeRva = 0x0037E72C;
    constexpr std::uintptr_t kSpriteTypeRva = 0x0037E75C;
    constexpr std::uintptr_t kEngineImageSize = 0x0060C000;
    if (!g_engine_base || !g_installed.load(std::memory_order_acquire) ||
        !object_id || !std::isfinite(x) || !std::isfinite(y) || x < 0 || y < 0) {
        SetError(error, "verified native UI mouse profile is unavailable");
        return false;
    }
    const auto pointer_at = [](const void* owner, const std::size_t offset) -> void* {
        return *reinterpret_cast<void* const*>(static_cast<const std::byte*>(owner) + offset);
    };
    const auto in_image = [](const void* pointer) {
        const auto address = reinterpret_cast<std::uintptr_t>(pointer);
        const auto base = reinterpret_cast<std::uintptr_t>(g_engine_base);
        return address >= base && address - base < kEngineImageSize;
    };
    auto* handle = reinterpret_cast<void*>(static_cast<std::uintptr_t>(object_id));
    if (!IsReadable(handle, 8)) {
        SetError(error, "active UI native handle is unreadable");
        return false;
    }
    void* binding = pointer_at(handle, 4);
    if (!IsReadable(binding, 8)) {
        SetError(error, "active UI native binding is unavailable");
        return false;
    }
    void* object = pointer_at(binding, 4);
    if (!IsReadable(object, sizeof(void*)) || !in_image(pointer_at(object, 0))) {
        SetError(error, "active UI native object identity is invalid");
        return false;
    }
    using CastSprite = void*(__cdecl*)(void*, long, void*, void*, int);
    const auto cast = reinterpret_cast<CastSprite>(g_engine_base + kDynamicCastRva);
    auto* sprite = static_cast<std::byte*>(cast(object, 0,
        g_engine_base + kGameObjectTypeRva, g_engine_base + kSpriteTypeRva, 0));
    if (!IsReadable(sprite, 0x184) || !in_image(pointer_at(sprite, 0)) ||
        *reinterpret_cast<const std::uint8_t*>(sprite + 0xCC) == 0) {
        SetError(error, "active UI native sprite mouse processing is unavailable");
        return false;
    }
    // Sprite input can belong to an override context instead of its module.
    // Writing only GameObject.SetCursorPos misses that context and all events.
    auto* context = static_cast<std::byte*>(pointer_at(sprite, 0x180));
    if (!context) {
        auto* module = static_cast<std::byte*>(pointer_at(sprite, 0x24));
        if (!IsReadable(module, 0xF4 + 0x50)) {
            SetError(error, "active UI mouse module is unavailable");
            return false;
        }
        context = module + 0xF4;
    }
    if (!IsReadable(context, 0x50) || !IsWritable(context + 0x38, sizeof(float) * 2)) {
        SetError(error, "active UI mouse context is unavailable");
        return false;
    }
    std::array<float, 2> previous{};
    std::memcpy(previous.data(), context + 0x38, sizeof(previous));
    if (!std::isfinite(previous[0]) || !std::isfinite(previous[1])) {
        SetError(error, "active UI mouse context has nonfinite coordinates");
        return false;
    }
    const std::array<float, 2> target{x, y};
    const int buttons = *reinterpret_cast<const int*>(context + 0x40);
    std::memcpy(context + 0x38, target.data(), sizeof(target));
    using SpriteMouseMove = void(__thiscall*)(void*, const float*, const float*, int);
    // The shipped recursive dispatcher performs native bounds/capture checks,
    // then emits enter/move/leave to the real controls and their child sprites.
    const auto move = reinterpret_cast<SpriteMouseMove>(g_engine_base + kSpriteMouseMoveRva);
    move(sprite, previous.data(), target.data(), buttons);
    return true;
}

bool DispatchNativeUiMouseButton(
    const std::uint32_t object_id,
    std::string* error) noexcept {
    constexpr std::uintptr_t kMouseButtonRva = 0x000CC420;
    constexpr std::uintptr_t kDynamicCastRva = 0x0029CF4E;
    constexpr std::uintptr_t kGameObjectTypeRva = 0x0037E72C;
    constexpr std::uintptr_t kSpriteTypeRva = 0x0037E75C;
    constexpr std::uintptr_t kEngineImageSize = 0x0060C000;
    if (!g_engine_base || !g_installed.load(std::memory_order_acquire) || !object_id) {
        SetError(error, "verified native UI mouse-button profile is unavailable");
        return false;
    }
    const auto pointer_at = [](const void* owner, const std::size_t offset) -> void* {
        return *reinterpret_cast<void* const*>(static_cast<const std::byte*>(owner) + offset);
    };
    const auto in_image = [](const void* pointer) {
        const auto address = reinterpret_cast<std::uintptr_t>(pointer);
        const auto base = reinterpret_cast<std::uintptr_t>(g_engine_base);
        return address >= base && address - base < kEngineImageSize;
    };
    auto* handle = reinterpret_cast<void*>(static_cast<std::uintptr_t>(object_id));
    if (!IsReadable(handle, 8)) {
        SetError(error, "active UI native handle is unreadable");
        return false;
    }
    void* binding = pointer_at(handle, 4);
    if (!IsReadable(binding, 8)) {
        SetError(error, "active UI native binding is unavailable");
        return false;
    }
    void* object = pointer_at(binding, 4);
    if (!IsReadable(object, sizeof(void*)) || !in_image(pointer_at(object, 0))) {
        SetError(error, "active UI native object identity is invalid");
        return false;
    }
    using CastSprite = void*(__cdecl*)(void*, long, void*, void*, int);
    const auto cast = reinterpret_cast<CastSprite>(g_engine_base + kDynamicCastRva);
    auto* sprite = static_cast<std::byte*>(cast(object, 0,
        g_engine_base + kGameObjectTypeRva, g_engine_base + kSpriteTypeRva, 0));
    if (!IsReadable(sprite, 0x184) || !in_image(pointer_at(sprite, 0)) ||
        *reinterpret_cast<const std::uint8_t*>(sprite + 0xCC) == 0) {
        SetError(error, "active UI native sprite mouse processing is unavailable");
        return false;
    }
    auto* context = static_cast<std::byte*>(pointer_at(sprite, 0x180));
    if (!context) {
        auto* module = static_cast<std::byte*>(pointer_at(sprite, 0x24));
        if (!IsReadable(module, 0xF4 + 0x50)) {
            SetError(error, "active UI mouse module is unavailable");
            return false;
        }
        context = module + 0xF4;
    }
    if (!IsReadable(context, 0x50) || !IsWritable(context + 0x40, sizeof(int))) {
        SetError(error, "active UI mouse context is unavailable");
        return false;
    }
    using MouseButton = void(__thiscall*)(void*, int, bool);
    const auto dispatch = reinterpret_cast<MouseButton>(g_engine_base + kMouseButtonRva);
    dispatch(context, 0, true);
    dispatch(context, 0, false);
    return true;
}

struct CameraRenderStateSnapshot {
    std::array<std::byte, kCameraMatrixBytes> source_view{};
    std::array<std::byte, kCameraMatrixBytes> source_world{};
    std::array<std::array<std::byte, kCameraMatrixBytes>, 7> matrices{};
    std::array<float, 6> frustum{};
    std::byte projection_mode{};
    std::array<std::byte, kCameraVisibilityDataBytes> visibility{};
};

constexpr std::array<std::ptrdiff_t, 7> kCameraDerivedMatrixOffsets{
    kCameraDerivedViewSourceOffset,
    kCameraDerivedRightOffset,
    kCameraViewMatrixOffset,
    kCameraWorldCullingMatrixOffset,
    kCameraProjectionMatrixOffset,
    kCameraInverseProjectionMatrixOffset,
    kCameraViewProjectionMatrixOffset,
};

// The native projection builder rewrites the mode byte and the derived
// corners, planes and bounds. The padding between them is not camera state.
constexpr std::size_t kCameraVisibilityProbeBytes =
    kCameraVisibilityDataOffset - kCameraProjectionModeOffset + kCameraVisibilityDataBytes;

bool CaptureCameraRenderState(
    void* camera,
    CameraRenderStateSnapshot& snapshot) noexcept {
    if (!camera) return false;
    auto* bytes = static_cast<std::byte*>(camera);
    auto* source_view = bytes + kCameraSourceViewMatrixOffset;
    auto* source_world = bytes + kCameraSourceRightOffset;
    if (!IsReadable(source_view, kCameraMatrixBytes) ||
        !IsWritable(source_view, kCameraMatrixBytes) ||
        !IsReadable(source_world, kCameraMatrixBytes) ||
        !IsWritable(source_world, kCameraMatrixBytes)) {
        return false;
    }
    std::memcpy(snapshot.source_view.data(), source_view, kCameraMatrixBytes);
    std::memcpy(snapshot.source_world.data(), source_world, kCameraMatrixBytes);
    for (std::size_t index = 0; index < kCameraDerivedMatrixOffsets.size(); ++index) {
        auto* matrix = bytes + kCameraDerivedMatrixOffsets[index];
        if (!IsReadable(matrix, kCameraMatrixBytes) ||
            !IsWritable(matrix, kCameraMatrixBytes)) {
            return false;
        }
        std::memcpy(snapshot.matrices[index].data(), matrix, kCameraMatrixBytes);
    }
    auto* frustum = reinterpret_cast<float*>(bytes + kCameraFrustumLeftOffset);
    if (!IsReadable(frustum, sizeof(float) * snapshot.frustum.size()) ||
        !IsWritable(frustum, sizeof(float) * snapshot.frustum.size()) ||
        !IsReadable(bytes + kCameraProjectionModeOffset, kCameraVisibilityProbeBytes) ||
        !IsWritable(bytes + kCameraProjectionModeOffset, kCameraVisibilityProbeBytes)) {
        return false;
    }
    std::copy_n(frustum, snapshot.frustum.size(), snapshot.frustum.begin());
    snapshot.projection_mode = bytes[kCameraProjectionModeOffset];
    std::memcpy(snapshot.visibility.data(), bytes + kCameraVisibilityDataOffset, snapshot.visibility.size());
    return true;
}

bool RestoreCameraRenderState(
    void* camera,
    const CameraRenderStateSnapshot& snapshot) noexcept {
    if (!camera) return false;
    auto* bytes = static_cast<std::byte*>(camera);
    auto* source_view = bytes + kCameraSourceViewMatrixOffset;
    auto* source_world = bytes + kCameraSourceRightOffset;
    auto* frustum = reinterpret_cast<float*>(bytes + kCameraFrustumLeftOffset);
    if (!IsWritable(source_view, kCameraMatrixBytes) ||
        !IsWritable(source_world, kCameraMatrixBytes) ||
        !IsWritable(frustum, sizeof(float) * snapshot.frustum.size()) ||
        !IsWritable(bytes + kCameraProjectionModeOffset, kCameraVisibilityProbeBytes)) {
        return false;
    }
    for (const auto offset : kCameraDerivedMatrixOffsets) {
        if (!IsWritable(bytes + offset, kCameraMatrixBytes)) return false;
    }
    std::memcpy(source_view, snapshot.source_view.data(), kCameraMatrixBytes);
    std::memcpy(source_world, snapshot.source_world.data(), kCameraMatrixBytes);
    for (std::size_t index = 0; index < kCameraDerivedMatrixOffsets.size(); ++index) {
        std::memcpy(
            bytes + kCameraDerivedMatrixOffsets[index],
            snapshot.matrices[index].data(),
            kCameraMatrixBytes);
    }
    std::copy(snapshot.frustum.begin(), snapshot.frustum.end(), frustum);
    bytes[kCameraProjectionModeOffset] = snapshot.projection_mode;
    std::memcpy(bytes + kCameraVisibilityDataOffset, snapshot.visibility.data(), snapshot.visibility.size());
    return true;
}

bool RendererReferencesCamera(void* camera) noexcept {
    if (!camera || !g_engine_base) {
        return false;
    }
    auto** renderer_global = reinterpret_cast<void**>(g_engine_base + kRendererGlobalRva);
    if (!IsReadable(renderer_global, sizeof(void*))) return false;
    auto* renderer = static_cast<std::byte*>(*renderer_global);
    if (!renderer || !IsReadable(renderer + kRendererCameraPrimaryOffset, sizeof(void*)) ||
        !IsReadable(renderer + kRendererCameraSecondaryOffset, sizeof(void*))) {
        return false;
    }
    const auto primary = *reinterpret_cast<void**>(renderer + kRendererCameraPrimaryOffset);
    const auto secondary = *reinterpret_cast<void**>(renderer + kRendererCameraSecondaryOffset);
    return primary == camera || secondary == camera;
}

bool SameControlIdentity(const WIN32_FILE_ATTRIBUTE_DATA& attributes) noexcept {
    return g_control_identity_valid &&
        CompareFileTime(&attributes.ftLastWriteTime, &g_last_control_write) == 0 &&
        (static_cast<std::uint64_t>(attributes.nFileSizeLow) |
         (static_cast<std::uint64_t>(attributes.nFileSizeHigh) << 32)) ==
        g_last_control_size;
}

void SaveControlIdentity(const WIN32_FILE_ATTRIBUTE_DATA& attributes) noexcept {
    g_last_control_write = attributes.ftLastWriteTime;
    g_last_control_size = static_cast<std::uint64_t>(attributes.nFileSizeLow) |
        (static_cast<std::uint64_t>(attributes.nFileSizeHigh) << 32);
    g_control_identity_valid = true;
}

void DisableCommandLocked(const char* event, const char* result, std::string detail) noexcept {
    g_command = {};
    ++g_command_generation;
    detail += ";generation=" + std::to_string(g_command_generation);
    EmitEvent(event, result, detail);
}

void RefreshCommandLocked() noexcept {
    const ULONGLONG now = GetTickCount64();
    if (now < g_next_control_poll) return;
    g_next_control_poll = now + kControlPollMilliseconds;

    WIN32_FILE_ATTRIBUTE_DATA attributes{};
    if (!GetFileAttributesExW(g_control_path.c_str(), GetFileExInfoStandard, &attributes)) {
        if (!g_control_missing_reported || g_command.enabled) {
            g_control_missing_reported = true;
            g_control_identity_valid = false;
            DisableCommandLocked(
                "camera_probe_control_missing", "passthrough",
                "control_path=" + g_control_path.string());
        }
        return;
    }
    g_control_missing_reported = false;
    if (SameControlIdentity(attributes)) return;
    SaveControlIdentity(attributes);

    try {
        std::ifstream input(g_control_path, std::ios::binary);
        if (!input) {
            DisableCommandLocked(
                "camera_probe_control_rejected", "read_failed",
                "control_path=" + g_control_path.string());
            return;
        }
        const std::string contents{
            std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        CameraProbeCommand parsed{};
        std::string error;
        if (!ParseCameraProbeCommand(contents, parsed, &error)) {
            DisableCommandLocked(
                "camera_probe_control_rejected", "invalid", "reason=" + error);
            return;
        }
        g_command = parsed;
        ++g_command_generation;
        std::ostringstream detail;
        detail << "generation=" << g_command_generation
               << ";enabled=" << (parsed.enabled ? "true" : "false")
               << ";fov=";
        if (parsed.override_fov) detail << parsed.fov_degrees;
        else detail << "natural";
        detail << ";yaw=" << parsed.yaw_degrees
               << ";pitch=" << parsed.pitch_degrees
               << ";tracking_enabled=" << (parsed.tracking_enabled ? "true" : "false")
               << ";body_ik_enabled=" << (parsed.body_ik_enabled ? "true" : "false")
               << ";independent_hands_enabled=" << (parsed.independent_hands_enabled ? "true" : "false")
               << ";recenter=" << (parsed.recenter ? "true" : "false")
               << ";movement_trace_enabled="
               << (parsed.movement_trace_enabled ? "true" : "false")
               << ";movement_trace_phase=" << parsed.movement_trace_phase
               << ";vr_gameplay_input_enabled="
               << (parsed.vr_gameplay_input_enabled ? "true" : "false")
               << ";capture_readback_enabled="
               << (parsed.capture_readback_enabled ? "true" : "false")
               << ";second_eye_render_enabled="
               << (parsed.second_eye_render_enabled ? "true" : "false");
        EmitEvent("camera_probe_control_loaded", "accepted", detail.str());
    } catch (...) {
        DisableCommandLocked(
            "camera_probe_control_rejected", "exception", "control_parse_exception");
    }
}

CommandSnapshot CurrentCommand() noexcept {
    try {
        std::lock_guard lock(g_command_mutex);
        RefreshCommandLocked();
        return {g_command, g_command_generation};
    } catch (...) {
        return {};
    }
}

std::uint64_t MonotonicMicroseconds() noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
}

void ClearDiagnosticActor() noexcept {
    std::lock_guard actor_lock(g_diagnostic_actor_mutex);
    g_diagnostic_actor_position = {};
    g_diagnostic_actor_valid = false;
}

void PublishDiagnosticActor(const JavaPlayerPosition position) noexcept {
    std::lock_guard actor_lock(g_diagnostic_actor_mutex);
    g_diagnostic_actor_position = position;
    g_diagnostic_actor_valid = true;
}

void EmitMovementTraceFailure(
    const MovementTraceObserverState& state,
    const char* operation,
    const std::string& failure,
    const char* exception) noexcept {
    try {
        const CoJJniDiagnosticState jni = state.bridge.jni_diagnostic_state();
        std::ostringstream detail;
        detail << "phase=" << (state.phase.empty() ? "off" : state.phase)
               << ";operation=" << (operation ? operation : "unknown")
               << ";exception=" << (exception && *exception ? exception : "none")
               << ";failure=" << (failure.empty() ? "unspecified" : failure)
               << ";jvm_cached=" << (jni.vm_cached ? "true" : "false")
               << ";jni_environment_observed="
               << (jni.environment_observed ? "true" : "false")
               << ";thread_attached_by_bridge="
               << (jni.thread_attached_by_bridge ? "true" : "false")
               << ";being_generation=" << jni.being_generation
               << ";last_completed_step=" << state.last_completed_step;
        EmitEvent("movement_trace_observer", "failed", detail.str());
    } catch (...) {
    }
}

void EndMovementJump(
    MovementTraceObserverState& state,
    const CoJMovementObservation& current,
    const std::uint64_t now_us) noexcept {
    if (!state.jump_confirmed) return;
    try {
        std::ostringstream detail;
        detail << std::fixed << std::setprecision(6)
               << "phase=" << state.phase
               << ";timestamp_us=" << now_us
               << ";start_y=" << state.jump_initial_y
               << ";max_y=" << state.jump_max_y
               << ";final_y=" << current.position.y
               << ";apex_height_cm=" << (state.jump_max_y - state.jump_initial_y)
               << ";duration_s=" << ((now_us - state.jump_start_us) / 1000000.0)
               << ";time_to_apex_s="
               << ((state.jump_apex_us - state.jump_start_us) / 1000000.0)
               << ";max_vertical_velocity=" << state.jump_max_vertical_speed
               << ";requested_jump_height=" << current.jump_height
               << ";stair_height=" << current.stair_height
               << ";confirmation=is_jumping_true_through_flight_and_native_release";
        EmitEvent("movement_jump_summary", "complete", detail.str());
    } catch (...) {
    }
    state.jump_phase = CoJMovementJumpPhase::grounded_stable;
    state.jump_confirmed = false;
}

void EndMovementTracePhase(
    MovementTraceObserverState& state,
    const std::uint64_t now_us,
    const char* reason,
    const bool release_jni) noexcept {
    if (!state.phase_active) return;
    if (state.jump_confirmed) {
        try {
            EmitEvent(
                "movement_jump_summary",
                "incomplete",
                "phase=" + state.phase + ";timestamp_us=" + std::to_string(now_us) +
                    ";reason=trace_phase_ended_before_native_jump_release");
        } catch (...) {
        }
    }
    try {
        std::ostringstream detail;
        detail << "phase=" << state.phase
               << ";timestamp_us=" << now_us
               << ";duration_s=" << std::fixed << std::setprecision(6)
               << ((now_us - state.phase_start_us) / 1000000.0)
               << ";game_updates=" << state.update_count
               << ";reason=" << reason
               << ";observer_boundary=render_camera_update";
        EmitEvent("movement_trace_phase", "end", detail.str());
    } catch (...) {
    }
    state.phase_active = false;
    state.previous_valid = false;
    state.jump_phase = CoJMovementJumpPhase::grounded_stable;
    state.jump_confirmed = false;
    state.being_generation = 0;
    state.last_completed_step = "phase_ended";
    ClearDiagnosticActor();
    if (release_jni) state.bridge.Reset();
}

void StartMovementTracePhase(
    MovementTraceObserverState& state,
    const CommandSnapshot& command,
    const std::uint64_t now_us) noexcept {
    state.bridge.SetDetailedExceptionDiagnostics(true);
    state.phase = command.command.movement_trace_phase;
    state.phase_start_us = now_us;
    state.update_count = 0;
    state.being_generation = 0;
    state.last_failure_log_us = 0;
    state.previous = {};
    state.previous_valid = false;
    state.jump_phase = CoJMovementJumpPhase::grounded_stable;
    state.jump_confirmed = false;
    state.last_completed_step = "phase_started";
    state.phase_active = true;
    g_diagnostic_game_updates.store(0, std::memory_order_release);
    ClearDiagnosticActor();
    try {
        std::ostringstream detail;
        detail << "phase=" << state.phase
               << ";timestamp_us=" << now_us
               << ";vr_gameplay_input_enabled="
               << (command.command.vr_gameplay_input_enabled ? "true" : "false")
               << ";capture_readback_enabled="
               << (command.command.capture_readback_enabled ? "true" : "false")
               << ";second_eye_render_enabled="
               << (command.command.second_eye_render_enabled ? "true" : "false")
               << ";observer_boundary=render_camera_update"
               << ";native_game_time_dedup=true"
               << ";max_duration_s=180";
        EmitEvent("movement_trace_phase", "start", detail.str());
    } catch (...) {
    }
}

void ObserveMovementTraceAtCameraBoundary(
    const CommandSnapshot& command,
    const bool camera_ready) noexcept {
    auto& state = g_movement_trace_observer;
    const std::uint64_t now_us = MonotonicMicroseconds();
    try {
        const bool phase_changed = state.phase_active &&
            command.command.movement_trace_phase != state.phase;
        if (phase_changed || (state.phase_active && !command.command.movement_trace_enabled)) {
            EndMovementTracePhase(
                state, now_us, phase_changed ? "phase_changed" : "disabled", true);
            state.exhausted = false;
        }
        if (!command.command.movement_trace_enabled) {
            state.exhausted = false;
            ClearDiagnosticActor();
            return;
        }
        if (!camera_ready) {
            ClearDiagnosticActor();
            state.last_completed_step = "camera_not_ready";
            return;
        }
        if (!state.phase_active && !state.exhausted) {
            StartMovementTracePhase(state, command, now_us);
        }
        if (!state.phase_active) return;
        if (now_us - state.phase_start_us >= 180000000ULL) {
            EndMovementTracePhase(state, now_us, "duration_limit", true);
            state.exhausted = true;
            return;
        }

        state.last_completed_step = "camera_ready";
        std::string error;
        // Re-resolve on every candidate sample. A Java GlobalRef can outlive
        // the native player peer across menu/loading/gameplay transitions.
        if (!state.bridge.Refresh(&error)) {
            ClearDiagnosticActor();
            if (state.last_failure_log_us == 0 || now_us - state.last_failure_log_us >= 1000000ULL) {
                EmitMovementTraceFailure(state, "player_refresh", error, "none");
                state.last_failure_log_us = now_us;
            }
            return;
        }
        state.last_completed_step = "player_refreshed";

        const std::uint64_t generation = state.bridge.being_generation();
        if (generation != state.being_generation) {
            state.being_generation = generation;
            state.previous_valid = false;
            state.jump_phase = CoJMovementJumpPhase::grounded_stable;
            state.jump_confirmed = false;
            try {
                EmitEvent(
                    "movement_trace_generation", "changed",
                    "phase=" + state.phase + ";being_generation=" +
                        std::to_string(generation));
            } catch (...) {
            }
        }

        float observed_game_time = 0.0F;
        float observed_game_delta = 0.0F;
        if (!state.bridge.TryGetMovementClock(
                observed_game_time, observed_game_delta, &error)) {
            ClearDiagnosticActor();
            EmitMovementTraceFailure(state, "movement_clock", error, "none");
            state.bridge.Reset();
            state.being_generation = 0;
            state.previous_valid = false;
            return;
        }
        (void)observed_game_delta;
        state.last_completed_step = "movement_clock";
        if (state.previous_valid &&
            std::fabs(observed_game_time - state.previous.game_time) <= 1.0e-7F) {
            PublishDiagnosticActor(state.previous.position);
            state.last_completed_step = "duplicate_game_time_skipped";
            return;
        }

        CoJMovementObservation current{};
        if (!state.bridge.TryObserveMovement(current, &error)) {
            ClearDiagnosticActor();
            EmitMovementTraceFailure(state, "movement_observation", error, "none");
            state.bridge.Reset();
            state.being_generation = 0;
            state.previous_valid = false;
            return;
        }
        state.last_completed_step = "movement_observed";

        ++state.update_count;
        g_diagnostic_game_updates.store(state.update_count, std::memory_order_release);
        PublishDiagnosticActor(current.position);
        const float dx = state.previous_valid ? current.position.x - state.previous.position.x : 0.0F;
        const float dy = state.previous_valid ? current.position.y - state.previous.position.y : 0.0F;
        const float dz = state.previous_valid ? current.position.z - state.previous.position.z : 0.0F;
        const float dt = current.game_time_delta > 1.0e-7F ? current.game_time_delta : 0.0F;
        const float horizontal_speed = dt > 0.0F ? std::sqrt(dx * dx + dz * dz) / dt : 0.0F;
        const float calculated_vertical_speed = dt > 0.0F ? dy / dt : 0.0F;
        const bool grounded = CoJOdeWalkStateGrounded(current.ode_walk_state);
        const CoJMovementJumpTransition jump_transition = state.previous_valid
            ? AdvanceCoJMovementJumpPhase(
                  state.jump_phase,
                  grounded,
                  current.jumping,
                  current.current_vertical_speed)
            : CoJMovementJumpTransition{state.jump_phase};
        state.jump_phase = jump_transition.phase;
        if (jump_transition.begin_candidate) {
            state.jump_start_us = now_us;
            state.jump_apex_us = now_us;
            state.jump_initial_y = state.previous.position.y;
            state.jump_max_y = current.position.y;
            state.jump_max_vertical_speed = current.current_vertical_speed;
        }
        if (jump_transition.confirm_jump) {
            state.jump_confirmed = true;
            try {
                std::ostringstream detail;
                detail << std::fixed << std::setprecision(6)
                       << "phase=" << state.phase
                       << ";timestamp_us=" << state.jump_start_us
                       << ";confirmation_timestamp_us=" << now_us
                       << ";game_update=" << state.update_count
                       << ";confirmation=is_jumping_true"
                       << ";requested_jump_height=" << current.jump_height
                       << ";stair_height=" << current.stair_height
                       << ";initial_y=" << state.jump_initial_y;
                EmitEvent("movement_jump_edge", "observed", detail.str());
            } catch (...) {
            }
        }
        if (jump_transition.reject_candidate) {
            state.jump_confirmed = false;
            try {
                std::ostringstream detail;
                detail << "phase=" << state.phase
                       << ";timestamp_us=" << now_us
                       << ";game_update=" << state.update_count
                       << ";reason=ground_contact_without_native_is_jumping";
                EmitEvent("movement_jump_candidate", "rejected", detail.str());
            } catch (...) {
            }
        }
        if (state.jump_phase != CoJMovementJumpPhase::grounded_stable ||
            state.jump_confirmed) {
            if (current.position.y > state.jump_max_y) {
                state.jump_max_y = current.position.y;
                state.jump_apex_us = now_us;
            }
            state.jump_max_vertical_speed = std::max(
                state.jump_max_vertical_speed, current.current_vertical_speed);
        }

        try {
            std::ostringstream detail;
            detail << std::fixed << std::setprecision(6)
                   << "phase=" << state.phase
                   << ";timestamp_us=" << now_us
                   << ";game_update=" << state.update_count
                   << ";game_time=" << current.game_time
                   << ";game_delta=" << current.game_time_delta
                   << ";being_generation=" << state.being_generation
                   << ";actor=(" << current.position.x << ',' << current.position.y << ','
                   << current.position.z << ')'
                   << ";delta=(" << dx << ',' << dy << ',' << dz << ')'
                   << ";horizontal_speed=" << horizontal_speed
                   << ";calculated_vertical_speed=" << calculated_vertical_speed
                   << ";native_vertical_speed=" << current.current_vertical_speed
                   << ";forward_speed=" << current.forward_speed
                   << ";side_speed=" << current.side_speed
                   << ";wanted_local_speed=(" << current.wanted_local_speed.x << ','
                   << current.wanted_local_speed.y << ',' << current.wanted_local_speed.z << ')'
                   << ";movement_state=" << CoJMovementSpeedStateName(current.speed_state)
                   << ";run=" << (current.run ? "true" : "false")
                   << ";can_run=" << (current.can_run ? "true" : "false")
                   << ";speed_state=" << current.speed_state
                   << ";ode_walk_state=" << current.ode_walk_state
                   << ";grounded=" << (grounded ? "true" : "false")
                   << ";can_jump=" << (current.can_jump ? "true" : "false")
                   << ";jumping=" << (current.jumping ? "true" : "false")
                   << ";jump_candidate="
                   << (state.jump_phase != CoJMovementJumpPhase::grounded_stable
                           ? "true" : "false")
                   << ";jump_active=" << (state.jump_confirmed ? "true" : "false")
                   << ";observer_boundary=render_camera_update";
            EmitEvent("movement_trace_sample", "ok", detail.str());
            if (state.jump_confirmed) EmitEvent("movement_jump_sample", "ok", detail.str());
        } catch (...) {
        }

        if (jump_transition.complete_jump && state.jump_confirmed) {
            EndMovementJump(state, current, now_us);
        }
        state.previous = current;
        state.previous_valid = true;
        state.last_completed_step = "sample_emitted";
    } catch (const std::exception& exception) {
        ClearDiagnosticActor();
        EmitMovementTraceFailure(state, "observer", "c++ exception", exception.what());
    } catch (...) {
        ClearDiagnosticActor();
        EmitMovementTraceFailure(state, "observer", "unknown c++ exception", "unknown");
    }
}

void ShutdownMovementTraceObserverNoJni() noexcept {
    // Process teardown may already be dismantling the legacy JVM. Do not call
    // Reset(), emit derived jump telemetry or allocate new diagnostic state.
    // The process owns any remaining GlobalRefs until exit.
    auto& state = g_movement_trace_observer;
    state.phase_active = false;
    state.previous_valid = false;
    state.jump_phase = CoJMovementJumpPhase::grounded_stable;
    state.jump_confirmed = false;
    state.being_generation = 0;
    g_diagnostic_game_updates.store(0, std::memory_order_release);
    ClearDiagnosticActor();
}

bool FirstForGeneration(std::atomic_uint64_t& marker, const std::uint64_t generation) noexcept {
    if (generation == 0) return false;
    std::uint64_t observed = marker.load(std::memory_order_acquire);
    while (observed != generation) {
        if (marker.compare_exchange_weak(
                observed, generation, std::memory_order_acq_rel, std::memory_order_acquire)) {
            return true;
        }
    }
    return false;
}

std::string VectorText(const CameraProbeVector value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4)
        << '(' << value.x << ',' << value.y << ',' << value.z << ')';
    return out.str();
}

std::optional<CameraProbeVector> ObserveCameraPosition(const CameraProbeVector* position) noexcept {
    if (!IsReadable(position, sizeof(*position))) return std::nullopt;
    const CameraProbeVector value = *position;
    if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) {
        return std::nullopt;
    }
    return value;
}

void AppendStereoCameraObservation(
    std::ostringstream& detail,
    const char* eye,
    const StereoCameraObservation& observation,
    const CameraProbeBasis& applied_basis) {
    const auto append_position = [&](const char* field, const std::optional<CameraProbeVector>& value) {
        detail << ';' << eye << '_' << field << '=' << (value ? VectorText(*value) : "unavailable");
    };
    append_position("natural_position", observation.natural_position);
    append_position("tracked_head_position", observation.tracked_head_position);
    append_position("source_readback", observation.source_readback);
    append_position("derived_readback", observation.derived_readback);
    if (observation.natural_basis) {
        detail << ';' << eye << "_natural_right=" << VectorText(observation.natural_basis->right)
               << ';' << eye << "_natural_up=" << VectorText(observation.natural_basis->up)
               << ';' << eye << "_natural_forward=" << VectorText(observation.natural_basis->forward)
               << ';' << eye << "_applied_right=" << VectorText(applied_basis.right)
               << ';' << eye << "_applied_up=" << VectorText(applied_basis.up)
               << ';' << eye << "_applied_forward=" << VectorText(applied_basis.forward);
    }
}

std::string RuntimeVectorText(const cojvr::runtime::Vec3 value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(6)
        << '(' << value.x << ',' << value.y << ',' << value.z << ')';
    return out.str();
}

float VectorDistanceSquared(
    const CameraProbeVector lhs,
    const CameraProbeVector rhs) noexcept {
    const float dx = lhs.x - rhs.x;
    const float dy = lhs.y - rhs.y;
    const float dz = lhs.z - rhs.z;
    return dx * dx + dy * dy + dz * dz;
}

float RuntimeVectorDistanceSquared(
    const cojvr::runtime::Vec3 lhs,
    const cojvr::runtime::Vec3 rhs) noexcept {
    const float dx = lhs.x - rhs.x;
    const float dy = lhs.y - rhs.y;
    const float dz = lhs.z - rhs.z;
    return dx * dx + dy * dy + dz * dz;
}

bool SourceMatrixHasNativeHomogeneousLayout(const void* source_world_matrix) noexcept {
    if (!source_world_matrix) return false;
    const auto* matrix = static_cast<const float*>(source_world_matrix);
    constexpr float kTolerance = 0.0001F;
    for (std::size_t index = 0; index < 16; ++index) {
        if (!std::isfinite(matrix[index])) return false;
    }
    return std::fabs(matrix[3]) <= kTolerance &&
        std::fabs(matrix[7]) <= kTolerance &&
        std::fabs(matrix[11]) <= kTolerance &&
        std::fabs(matrix[15] - 1.0F) <= kTolerance;
}

bool ShouldLogHmdSequence(const std::uint64_t sequence) noexcept {
    if (sequence == 0) return false;
    const std::uint64_t previous = g_last_hmd_logged_sequence.exchange(
        sequence, std::memory_order_acq_rel);
    if (previous == sequence) return false;
    const std::uint64_t count = g_hmd_logged_count.fetch_add(1, std::memory_order_acq_rel) + 1;
    return count <= 8 || (count % 90) == 0;
}

struct RelativeAngles {
    float yaw_degrees = 0.0F;
    float pitch_degrees = 0.0F;
    float roll_degrees = 0.0F;
};

RelativeAngles HeadAngles(const cojvr::runtime::Quaternion orientation) noexcept {
    const auto tracked_forward = cojvr::runtime::RotateVector(
        orientation, {0.0F, 0.0F, -1.0F});
    const auto tracked_up = cojvr::runtime::RotateVector(
        orientation, {0.0F, 1.0F, 0.0F});
    const float local_x = tracked_forward.x;
    const float local_y = tracked_forward.y;
    const float local_z = -tracked_forward.z;
    const auto cross = [](const cojvr::runtime::Vec3 left,
                          const cojvr::runtime::Vec3 right) noexcept {
        return cojvr::runtime::Vec3{
            left.y * right.z - left.z * right.y,
            left.z * right.x - left.x * right.z,
            left.x * right.y - left.y * right.x,
        };
    };
    const auto dot = [](const cojvr::runtime::Vec3 left,
                        const cojvr::runtime::Vec3 right) noexcept {
        return left.x * right.x + left.y * right.y + left.z * right.z;
    };
    const auto normalize = [&](const cojvr::runtime::Vec3 value,
                               const cojvr::runtime::Vec3 fallback) noexcept {
        const float length = std::sqrt(dot(value, value));
        if (!std::isfinite(length) || length <= 1.0e-5F) return fallback;
        return cojvr::runtime::Vec3{
            value.x / length, value.y / length, value.z / length};
    };
    const cojvr::runtime::Vec3 world_up{0.0F, 1.0F, 0.0F};
    const cojvr::runtime::Vec3 tracked_right = cojvr::runtime::RotateVector(
        orientation, {1.0F, 0.0F, 0.0F});
    const cojvr::runtime::Vec3 no_roll_right = normalize(
        cross(tracked_forward, world_up), tracked_right);
    const cojvr::runtime::Vec3 no_roll_up = normalize(
        cross(no_roll_right, tracked_forward), tracked_up);
    return {
        std::atan2(local_x, local_z) * kRadiansToDegrees,
        std::atan2(local_y, std::sqrt(local_x * local_x + local_z * local_z)) *
            kRadiansToDegrees,
        std::atan2(
            dot(cross(no_roll_up, tracked_up), tracked_forward),
            dot(no_roll_up, tracked_up)) * kRadiansToDegrees,
    };
}

void __fastcall HookRenderCameraUpdate(void* camera, void*) {
    const auto original = g_original_render_camera_update;
    if (!original) return;
    if(g_camera_only_natural_replay) {
        original(camera);
        return;
    }
    const CommandSnapshot snapshot = CurrentCommand();
    if (!camera) {
        original(camera);
        return;
    }

    auto* bytes = static_cast<std::byte*>(camera);
    auto* source_right = reinterpret_cast<CameraProbeVector*>(bytes + kCameraSourceRightOffset);
    auto* source_up = reinterpret_cast<CameraProbeVector*>(bytes + kCameraSourceUpOffset);
    auto* source_forward = reinterpret_cast<CameraProbeVector*>(bytes + kCameraSourceForwardOffset);
    auto* source_position = reinterpret_cast<CameraProbeVector*>(bytes + kCameraSourcePositionOffset);
    auto* source_view_matrix = bytes + kCameraSourceViewMatrixOffset;
    auto* source_world_matrix = bytes + kCameraSourceRightOffset;
    auto* derived_right = reinterpret_cast<CameraProbeVector*>(bytes + kCameraDerivedRightOffset);
    auto* derived_up = reinterpret_cast<CameraProbeVector*>(bytes + kCameraDerivedUpOffset);
    auto* derived_forward = reinterpret_cast<CameraProbeVector*>(bytes + kCameraDerivedForwardOffset);
    auto* view_matrix = bytes + kCameraViewMatrixOffset;
    auto* projection_matrix = bytes + kCameraProjectionMatrixOffset;
    auto* view_projection_matrix = bytes + kCameraViewProjectionMatrixOffset;
    auto* frustum_left = reinterpret_cast<float*>(bytes + kCameraFrustumLeftOffset);
    auto* frustum_right = reinterpret_cast<float*>(bytes + kCameraFrustumRightOffset);
    auto* frustum_bottom = reinterpret_cast<float*>(bytes + kCameraFrustumBottomOffset);
    auto* frustum_top = reinterpret_cast<float*>(bytes + kCameraFrustumTopOffset);
    auto* near_plane = reinterpret_cast<float*>(bytes + kCameraNearOffset);
    auto* far_plane = reinterpret_cast<float*>(bytes + kCameraFarOffset);
    const bool stereo_active = g_stereo_eye_override.active &&
        g_stereo_eye_override.camera == camera && g_stereo_eye_override.eye != nullptr;
    const bool readable_source_basis =
        IsReadable(source_right, sizeof(CameraProbeVector)) &&
        IsReadable(source_up, sizeof(CameraProbeVector)) &&
        IsReadable(source_forward, sizeof(CameraProbeVector)) &&
        IsReadable(source_position, sizeof(CameraProbeVector));
    const bool writable_basis = IsWritable(source_right, sizeof(CameraProbeVector)) &&
        IsWritable(source_up, sizeof(CameraProbeVector)) &&
        IsWritable(source_forward, sizeof(CameraProbeVector)) &&
        (stereo_active
            ? IsWritable(source_position, sizeof(CameraProbeVector))
            : IsReadable(source_position, sizeof(CameraProbeVector))) &&
        IsReadable(source_world_matrix, kCameraMatrixBytes) &&
        IsWritable(source_view_matrix, kCameraMatrixBytes) &&
        g_invert_matrix != nullptr;
    const bool readable_render_basis = IsReadable(derived_right, sizeof(CameraProbeVector)) &&
        IsReadable(derived_up, sizeof(CameraProbeVector)) &&
        IsReadable(derived_forward, sizeof(CameraProbeVector));
    const bool readable_view_matrices = IsReadable(view_matrix, kCameraMatrixBytes) &&
        IsReadable(projection_matrix, kCameraMatrixBytes) &&
        IsReadable(view_projection_matrix, kCameraMatrixBytes);
    const bool readable_frustum = IsReadable(frustum_left, sizeof(float)) &&
        IsReadable(frustum_right, sizeof(float)) &&
        IsReadable(frustum_bottom, sizeof(float)) &&
        IsReadable(frustum_top, sizeof(float)) &&
        IsReadable(near_plane, sizeof(float)) && IsReadable(far_plane, sizeof(float));
    const bool writable_frustum = readable_frustum && IsWritable(frustum_left, sizeof(float)) &&
        IsWritable(frustum_right, sizeof(float)) &&
        IsWritable(frustum_bottom, sizeof(float)) &&
        IsWritable(frustum_top, sizeof(float)) &&
        IsWritable(near_plane, sizeof(float)) && IsWritable(far_plane, sizeof(float));

    cojvr::runtime::Pose relative_pose{};
    std::uint64_t pose_sequence = 0;
    bool tracking_active = false;
    bool recentered = false;
    if (stereo_active) {
        relative_pose = g_stereo_eye_override.relative_head_pose;
        pose_sequence = g_stereo_eye_override.pose_sequence;
        tracking_active = relative_pose.orientation_valid;
    } else if (snapshot.command.tracking_enabled && g_pose_source) {
        g_pose_tracker.SetEnabled(true);
        if (snapshot.command.recenter &&
            FirstForGeneration(g_recenter_command_generation, snapshot.generation)) {
            g_pose_tracker.RequestRecenter();
        }
        cojvr::runtime::PoseSample sample{};
        if (g_pose_source->TryGetLatestPose(sample)) {
            const std::uint64_t prior_recenter = g_pose_tracker.last_recenter_sequence();
            if (g_pose_tracker.Update(sample) && g_pose_tracker.CurrentPose(relative_pose)) {
                g_body_tracker.SetHeadPose(relative_pose);
                g_body_tracker.UpdatePlayerSpace(relative_pose);
                tracking_active = true;
                pose_sequence = sample.sequence;
                recentered = g_pose_tracker.last_recenter_sequence() != 0 &&
                    g_pose_tracker.last_recenter_sequence() != prior_recenter;
            }
        }
    } else {
        g_pose_tracker.SetEnabled(false);
    }

    const bool diagnostic_active = !stereo_active &&
        !snapshot.command.tracking_enabled && snapshot.command.enabled;
    const bool orientation_active = tracking_active || diagnostic_active;
    if (!orientation_active || !writable_basis || !readable_frustum ||
        (stereo_active && !writable_frustum)) {
        original(camera);
        bool movement_camera_ready = false;
        if (!stereo_active && RendererReferencesCamera(camera) && readable_source_basis &&
            IsReadable(source_world_matrix, kCameraMatrixBytes) &&
            IsReadable(source_view_matrix, kCameraMatrixBytes)) {
            const CameraProbeBasis observed_basis{
                *source_forward, *source_up, *source_right};
            movement_camera_ready = IsMovementTraceCameraReady(
                observed_basis,
                true,
                SourceMatrixHasNativeHomogeneousLayout(source_world_matrix),
                SourceMatrixHasNativeHomogeneousLayout(source_view_matrix));
        }
        ObserveMovementTraceAtCameraBoundary(snapshot, movement_camera_ready);
        if (snapshot.command.movement_trace_enabled && movement_camera_ready) {
            try {
                JavaPlayerPosition actor_position{};
                bool actor_valid = false;
                {
                    std::lock_guard actor_lock(g_diagnostic_actor_mutex);
                    actor_position = g_diagnostic_actor_position;
                    actor_valid = g_diagnostic_actor_valid;
                }
                const CameraProbeVector natural_position = *source_position;
                std::ostringstream detail;
                detail << std::fixed << std::setprecision(6)
                       << "phase=" << snapshot.command.movement_trace_phase
                       << ";timestamp_us=" << MonotonicMicroseconds()
                       << ";actor_valid=" << (actor_valid ? "true" : "false")
                       << ";actor=(" << actor_position.x << ',' << actor_position.y << ','
                       << actor_position.z << ')'
                       << ";natural_camera=(" << natural_position.x << ','
                       << natural_position.y << ',' << natural_position.z << ')'
                       << ";final_camera=(" << natural_position.x << ','
                       << natural_position.y << ',' << natural_position.z << ')'
                       << ";camera_ready=true"
                       << ";stereo=false";
                EmitEvent("movement_camera_sample", "ok", detail.str());
            } catch (...) {
            }
        }
        if (FirstForGeneration(g_passthrough_logged_generation, snapshot.generation)) {
            const char* result = "disabled";
            if (!writable_basis) result = "basis_unavailable";
            else if (!readable_frustum) result = "frustum_unreadable";
            else if (stereo_active && !writable_frustum) result = "frustum_unavailable";
            else if (snapshot.command.tracking_enabled) result = "tracking_unavailable";
            EmitEvent(
                "camera_probe_passthrough", result,
                "generation=" + std::to_string(snapshot.generation) +
                    ";camera=" + std::to_string(reinterpret_cast<std::uintptr_t>(camera)));
        }
        return;
    }

    const CameraProbeVector natural_right = *source_right;
    const CameraProbeVector natural_up = *source_up;
    const CameraProbeVector natural_forward = *source_forward;
    const CameraProbeVector natural_position = *source_position;
    const CameraProbeBasis natural_basis{natural_forward, natural_up, natural_right};
    const bool natural_basis_right_handed =
        std::isfinite(CameraProbeBasisDeterminant(natural_basis)) &&
        CameraProbeBasisDeterminant(natural_basis) > 0.0F;
    const bool source_world_homogeneous_layout =
        SourceMatrixHasNativeHomogeneousLayout(source_world_matrix);
    const bool source_view_homogeneous_layout =
        SourceMatrixHasNativeHomogeneousLayout(source_view_matrix);
    if (!natural_basis_right_handed || !source_world_homogeneous_layout ||
        !source_view_homogeneous_layout) {
        original(camera);
        if (FirstForGeneration(g_passthrough_logged_generation, snapshot.generation)) {
            std::ostringstream detail;
            detail << "generation=" << snapshot.generation
                   << ";camera=" << reinterpret_cast<std::uintptr_t>(camera)
                   << ";determinant=" << CameraProbeBasisDeterminant(natural_basis)
                   << ";source_world_homogeneous_layout="
                   << (source_world_homogeneous_layout ? "true" : "false")
                   << ";source_view_homogeneous_layout="
                   << (source_view_homogeneous_layout ? "true" : "false");
            EmitEvent("camera_probe_passthrough", "source_matrix_invalid", detail.str());
        }
        return;
    }
    const CameraProbeVector natural_render_right =
        readable_render_basis ? *derived_right : CameraProbeVector{};
    const CameraProbeVector natural_render_up =
        readable_render_basis ? *derived_up : CameraProbeVector{};
    const CameraProbeVector natural_render_forward =
        readable_render_basis ? *derived_forward : CameraProbeVector{};
    std::array<std::byte, kCameraMatrixBytes> natural_source_view_matrix{};
    std::array<std::byte, kCameraMatrixBytes> natural_view_matrix{};
    std::array<std::byte, kCameraMatrixBytes> natural_projection_matrix{};
    std::array<std::byte, kCameraMatrixBytes> natural_view_projection_matrix{};
    std::memcpy(
        natural_source_view_matrix.data(), source_view_matrix, natural_source_view_matrix.size());
    if (readable_view_matrices) {
        std::memcpy(natural_view_matrix.data(), view_matrix, natural_view_matrix.size());
        std::memcpy(
            natural_projection_matrix.data(), projection_matrix, natural_projection_matrix.size());
        std::memcpy(
            natural_view_projection_matrix.data(), view_projection_matrix,
            natural_view_projection_matrix.size());
    }
    const float actor_yaw_compensation_degrees = stereo_active
        ? g_stereo_eye_override.actor_yaw_compensation_degrees
        : 0.0F;
    const CameraProbeBasis applied = tracking_active
        ? ApplyCameraPoseOrientation(
            natural_forward,
            natural_up,
            relative_pose.orientation,
            actor_yaw_compensation_degrees)
        : ApplyCameraProbeOrientation(
            natural_forward, natural_up,
            snapshot.command.yaw_degrees, snapshot.command.pitch_degrees);
    if (!IsCameraProbeBasisRigidRightHanded(applied)) {
        original(camera);
        if (FirstForGeneration(g_passthrough_logged_generation, snapshot.generation)) {
            std::ostringstream detail;
            detail << "generation=" << snapshot.generation
                   << ";camera=" << reinterpret_cast<std::uintptr_t>(camera)
                   << ";determinant=" << CameraProbeBasisDeterminant(applied);
            EmitEvent("camera_probe_passthrough", "applied_basis_invalid", detail.str());
        }
        return;
    }
    const CameraProbeVector applied_right = Normalize(applied.right, natural_right);
    const CameraProbeBasis leveled_recenter_basis = tracking_active
        ? BuildTrackingReferenceBasis(
            natural_forward, natural_up, actor_yaw_compensation_degrees)
        : natural_basis;
    const CameraProbeVector tracked_head_position = stereo_active
        ? ApplyCameraTrackingOffset(natural_position, leveled_recenter_basis, relative_pose.position)
        : natural_position;
    const CameraProbeVector applied_position = stereo_active
        ? ApplyCameraEyeOffset(
            tracked_head_position, applied,
            g_stereo_eye_override.eye->eye_to_head.position)
        : natural_position;
    if (stereo_active &&
        (!relative_pose.position_valid ||
         !g_stereo_eye_override.eye->eye_to_head.position_valid ||
         !std::isfinite(tracked_head_position.x) ||
         !std::isfinite(tracked_head_position.y) ||
         !std::isfinite(tracked_head_position.z) ||
         !std::isfinite(applied_position.x) || !std::isfinite(applied_position.y) ||
         !std::isfinite(applied_position.z))) {
        original(camera);
        return;
    }

    // Native camera setters write the world/camera transform at +0x44 and then
    // call 0x001F3F80 to maintain its inverse at +0x04. 0x0022BB10 copies the
    // two synchronized transforms into the culling/world path (+0xC4/+0x144)
    // and the actual view path (+0x84/+0x104) before building view-projection
    // at +0x204. Keep both source matrices synchronized for the transient HMD
    // offset, then restore both after the render update returns.
    *source_right = applied_right;
    *source_up = applied.up;
    *source_forward = applied.forward;
    if (stereo_active) *source_position = applied_position;
    g_invert_matrix(source_view_matrix, source_world_matrix);
    const bool injected_view_homogeneous_layout =
        SourceMatrixHasNativeHomogeneousLayout(source_view_matrix);
    if (!injected_view_homogeneous_layout) {
        *source_right = natural_right;
        *source_up = natural_up;
        *source_forward = natural_forward;
        if (stereo_active) *source_position = natural_position;
        std::memcpy(
            source_view_matrix, natural_source_view_matrix.data(), natural_source_view_matrix.size());
        original(camera);
        if (FirstForGeneration(g_passthrough_logged_generation, snapshot.generation)) {
            std::ostringstream detail;
            detail << "generation=" << snapshot.generation
                   << ";camera=" << reinterpret_cast<std::uintptr_t>(camera)
                   << ";applied_determinant=" << CameraProbeBasisDeterminant(applied);
            EmitEvent("camera_probe_passthrough", "inverse_matrix_invalid", detail.str());
        }
        return;
    }

    g_render_update_override = {camera, false};
    g_render_update_override.orientation_applied = true;
    original(camera);
    const bool orientation_applied = g_render_update_override.orientation_applied;
    const CameraProbeVector rendered_right =
        readable_render_basis ? *derived_right : CameraProbeVector{};
    const CameraProbeVector rendered_up =
        readable_render_basis ? *derived_up : CameraProbeVector{};
    const CameraProbeVector rendered_forward =
        readable_render_basis ? *derived_forward : CameraProbeVector{};
    const bool render_basis_changed = readable_render_basis &&
        (VectorDistanceSquared(natural_render_right, rendered_right) > 0.000001F ||
         VectorDistanceSquared(natural_render_up, rendered_up) > 0.000001F ||
         VectorDistanceSquared(natural_render_forward, rendered_forward) > 0.000001F);
    const bool view_matrix_changed = readable_view_matrices &&
        std::memcmp(natural_view_matrix.data(), view_matrix, natural_view_matrix.size()) != 0;
    const bool projection_matrix_changed = readable_view_matrices &&
        std::memcmp(
            natural_projection_matrix.data(), projection_matrix,
            natural_projection_matrix.size()) != 0;
    const bool view_projection_changed = readable_view_matrices &&
        std::memcmp(
            natural_view_projection_matrix.data(), view_projection_matrix,
            natural_view_projection_matrix.size()) != 0;
    const bool renderer_camera_match = RendererReferencesCamera(camera);
    ObserveMovementTraceAtCameraBoundary(
        snapshot,
        IsMovementTraceCameraReady(
            natural_basis,
            renderer_camera_match,
            source_world_homogeneous_layout,
            source_view_homogeneous_layout));
    g_render_update_override = {};
    if (!stereo_active) {
        *source_right = natural_right;
        *source_up = natural_up;
        *source_forward = natural_forward;
        std::memcpy(
            source_view_matrix, natural_source_view_matrix.data(), natural_source_view_matrix.size());
    } else {
        // Keep the complete eye state alive until the render-view pass has finished.
        // ChromeEngine performs scene/visibility work after this camera update, so
        // restoring source/frustum fields here would let later culling observe the
        // natural mouse camera while the renderer still uses the HMD-derived matrices.
        g_stereo_eye_override.camera_applied = orientation_applied;
        g_stereo_eye_override.renderer_camera_match = renderer_camera_match;
        g_stereo_eye_override.applied_position = applied_position;
        g_stereo_eye_override.applied_basis = {
            applied.forward, applied.up, applied_right};
        auto& observation = g_stereo_eye_override.observation;
        observation.natural_position = natural_position;
        observation.tracked_head_position = tracked_head_position;
        observation.natural_basis = natural_basis;
        observation.source_readback = ObserveCameraPosition(source_position);
        observation.derived_readback = ObserveCameraPosition(
            reinterpret_cast<const CameraProbeVector*>(bytes + kCameraDerivedPositionOffset));
    }

    if (!orientation_applied) return;

    if (tracking_active) {
        if (recentered) {
            EmitEvent(
                "camera_hmd_recentered", "ok",
                "generation=" + std::to_string(snapshot.generation) +
                    ";pose_sequence=" + std::to_string(pose_sequence));
        }
        const RelativeAngles angles = HeadAngles(relative_pose.orientation);
        const bool first_meaningful_roll = std::fabs(angles.roll_degrees) >= 3.0F &&
            !g_meaningful_roll_logged.exchange(true, std::memory_order_acq_rel);
        if (ShouldLogHmdSequence(pose_sequence) || first_meaningful_roll) {
            try {
                std::ostringstream detail;
                detail << "generation=" << snapshot.generation
                       << ";source=hmd"
                       << ";pose_sequence=" << pose_sequence
                       << ";camera=0x" << std::hex << reinterpret_cast<std::uintptr_t>(camera)
                       << std::dec
                       << ";yaw_degrees=" << angles.yaw_degrees
                       << ";pitch_degrees=" << angles.pitch_degrees
                       << ";roll_degrees=" << angles.roll_degrees
                       << ";actor_yaw_compensation_degrees="
                       << actor_yaw_compensation_degrees
                       << ";roll_mode=native_camera_basis"
                       << ";position=" << VectorText(natural_position)
                       << ";relative_head_position=" << RuntimeVectorText(relative_pose.position)
                       << ";head_position_valid="
                       << (relative_pose.position_valid ? "true" : "false")
                       << ";tracked_head_position=" << VectorText(tracked_head_position)
                       << (stereo_active ? ";applied_position=" : ";applied_position=natural")
                       << (stereo_active ? VectorText(applied_position) : std::string{})
                       << (stereo_active ? ";game_units_per_meter=100" : "")
                       << ";natural_right=" << VectorText(natural_right)
                       << ";applied_right=" << VectorText(applied_right)
                       << ";natural_forward=" << VectorText(natural_forward)
                       << ";leveled_forward=" << VectorText(leveled_recenter_basis.forward)
                       << ";natural_up=" << VectorText(natural_up)
                       << ";leveled_up=" << VectorText(leveled_recenter_basis.up)
                       << ";applied_forward=" << VectorText(applied.forward)
                       << ";natural_determinant=" << CameraProbeBasisDeterminant(natural_basis)
                       << ";applied_determinant=" << CameraProbeBasisDeterminant(applied)
                       << ";native_homogeneous_layout=true"
                       << ";source_world_homogeneous_layout=true"
                       << ";source_view_homogeneous_layout=true"
                       << ";injected_view_homogeneous_layout=true"
                       << ";render_basis_observed=" << (readable_render_basis ? "true" : "false")
                       << ";render_basis_changed=" << (render_basis_changed ? "true" : "false")
                       << ";view_matrix_observed=" << (readable_view_matrices ? "true" : "false")
                       << ";view_matrix_changed=" << (view_matrix_changed ? "true" : "false")
                       << ";projection_matrix_changed="
                       << (projection_matrix_changed ? "true" : "false")
                       << ";view_projection_changed="
                       << (view_projection_changed ? "true" : "false")
                       << ";rendered_forward=" << VectorText(rendered_forward)
                       << (stereo_active ? ";restore_deferred=true" : ";restored=true")
                       << ";stereo=" << (stereo_active ? "true" : "false")
                       << ";renderer_camera_match="
                       << (renderer_camera_match ? "true" : "false");
                EmitEvent("camera_hmd_orientation_applied", "ok", detail.str());
            } catch (...) {
            }
        }
        return;
    }

    if (FirstForGeneration(g_orientation_logged_generation, snapshot.generation)) {
        try {
            std::ostringstream detail;
            detail << "generation=" << snapshot.generation
                   << ";source=diagnostic"
                   << ";camera=0x" << std::hex << reinterpret_cast<std::uintptr_t>(camera)
                   << std::dec
                   << ";yaw=" << snapshot.command.yaw_degrees
                   << ";pitch=" << snapshot.command.pitch_degrees
                   << ";position=" << VectorText(natural_position)
                   << ";natural_forward=" << VectorText(natural_forward)
                   << ";applied_forward=" << VectorText(applied.forward)
                   << ";natural_up=" << VectorText(natural_up)
                   << ";applied_up=" << VectorText(applied.up)
                   << ";natural_determinant=" << CameraProbeBasisDeterminant(natural_basis)
                   << ";applied_determinant=" << CameraProbeBasisDeterminant(applied)
                   << ";native_homogeneous_layout=true"
                   << ";source_world_homogeneous_layout=true"
                   << ";source_view_homogeneous_layout=true"
                   << ";injected_view_homogeneous_layout=true"
                   << ";render_basis_observed=" << (readable_render_basis ? "true" : "false")
                   << ";render_basis_changed=" << (render_basis_changed ? "true" : "false")
                   << ";view_matrix_observed=" << (readable_view_matrices ? "true" : "false")
                   << ";view_matrix_changed=" << (view_matrix_changed ? "true" : "false")
                   << ";view_projection_changed="
                   << (view_projection_changed ? "true" : "false")
                   << ";rendered_forward=" << VectorText(rendered_forward)
                   << ";rendered_up=" << VectorText(rendered_up)
                   << ";restored=true"
                   << ";renderer_camera_match="
                   << (RendererReferencesCamera(camera) ? "true" : "false");
            EmitEvent("camera_probe_orientation_applied", "ok", detail.str());
        } catch (...) {
        }
    }
}

bool StereoCallbacksReady() noexcept {
    return g_stereo_callbacks.context != nullptr &&
        g_stereo_callbacks.begin_frame != nullptr &&
        g_stereo_callbacks.capture_eye != nullptr &&
        g_stereo_callbacks.submit_frame != nullptr;
}

void* CameraForView(void* view) noexcept {
    if (!view || !g_camera_vtable) return nullptr;
    auto* view_bytes = static_cast<std::byte*>(view);
    if (!IsReadable(view_bytes + kViewCameraOffset, sizeof(void*))) return nullptr;
    void* camera = *reinterpret_cast<void**>(view_bytes + kViewCameraOffset);
    if (!camera || !IsReadable(camera, sizeof(void*))) return nullptr;
    auto** camera_vtable = *reinterpret_cast<void***>(camera);
    if (camera_vtable != g_camera_vtable) return nullptr;
    auto* camera_bytes = static_cast<std::byte*>(camera);
    if (!IsReadable(camera_bytes + kCameraViewOwnerOffset, sizeof(void*))) return nullptr;
    if (*reinterpret_cast<void**>(camera_bytes + kCameraViewOwnerOffset) != view) return nullptr;
    return camera;
}

bool RenderOwnerStillUsesView(void* owner, void* view) noexcept {
    if (!owner || !view) return false;
    auto* owner_bytes = static_cast<std::byte*>(owner);
    if (!IsReadable(owner_bytes + kRenderOwnerActiveViewOffset, sizeof(void*))) return false;
    return *reinterpret_cast<void**>(owner_bytes + kRenderOwnerActiveViewOffset) == view;
}

// CGame's scheduler binds its current level before rendering. A synchronous
// injected UI action can clear that ambient context; restore it at the dispatch
// boundary, before any continuation of the suspended native render.
class RenderInputLevelContext {
    void** singleton_=nullptr;
    std::byte* game_=nullptr;
    void* level_=nullptr;
    bool admitted_=false;
    bool LevelStillActive() const noexcept {
        if(!singleton_ || !IsReadable(singleton_,sizeof(void*)) || *singleton_!=game_ ||
            !game_ || !IsReadable(game_+0x65C,2*sizeof(void*)))return false;
        const auto begin=*reinterpret_cast<std::uintptr_t*>(game_+0x65C);
        const auto end=*reinterpret_cast<std::uintptr_t*>(game_+0x660);
        if(!begin || end<begin || (end-begin)%sizeof(void*) ||
            (end-begin)/sizeof(void*)>256 || !IsReadable(reinterpret_cast<void*>(begin),end-begin))return false;
        for(auto cursor=begin;cursor<end;cursor+=sizeof(void*))
            if(*reinterpret_cast<void**>(cursor)==level_)return true;
        return false;
    }
public:
    explicit RenderInputLevelContext(void* owner) noexcept {
        if(!g_engine_base || !owner)return;
        singleton_=reinterpret_cast<void**>(g_engine_base+kGameGlobalRva);
        if(!IsReadable(singleton_,sizeof(void*)))return;
        game_=static_cast<std::byte*>(*singleton_);level_=owner;
        admitted_=LevelStillActive() && IsReadable(game_+0x668,sizeof(void*)) &&
            *reinterpret_cast<void**>(game_+0x668)==level_;
    }
    bool admitted() const noexcept { return admitted_; }
    bool Restore() noexcept {
        // Single-use authority: a failed observation never rearms this dispatch.
        if(!admitted_)return false;
        admitted_=false;
        if(!LevelStillActive() || !IsReadable(game_+0x668,sizeof(void*)))return false;
        auto** slot=reinterpret_cast<void**>(game_+0x668);
        if(*slot==level_)return true;
        if(*slot || !IsWritable(slot,sizeof(void*)) ||
            InterlockedCompareExchangePointer(slot,level_,nullptr)!=nullptr)return false;
        const bool restored=*slot==level_;
        try {
            EmitEvent("render_input_level_context",restored?"restored":"rejected",
                "previous_current_level=null;captured_owner_still_active=true;native_action_replayed=false");
        } catch(...) { /* Optional telemetry cannot interrupt context restoration. */ }
        return restored;
    }
};
template<typename Dispatch>
bool DispatchWithRenderLevelContext(void* owner,Dispatch&& dispatch,bool& context_restored) noexcept {
    context_restored=false;
    RenderInputLevelContext context(owner);
    if(!context.admitted())return false;
    const bool delivered=dispatch();
    context_restored=context.Restore();
    return delivered&&context_restored;
}

bool ReplayFullRenderViewForStereoEye(
    const RenderViewFn original,
    void* owner,
    void* view,
    bool& rendered_flag_restored) noexcept {
    rendered_flag_restored = false;
    if (!original || !owner || !view) return false;

    auto* rendered_this_frame = reinterpret_cast<std::uint8_t*>(
        static_cast<std::byte*>(view) + kViewRenderedThisFrameOffset);
    if (!IsReadable(rendered_this_frame, sizeof(*rendered_this_frame)) ||
        !IsWritable(rendered_this_frame, sizeof(*rendered_this_frame))) {
        return false;
    }

    // ChromeEngine3::RenderView (0x30FB0) guards each view with view+0xD7,
    // sets it before entering core 0x30E00 and performs additional work after
    // the core returns. The first eye therefore leaves the guard set. Replay
    // the complete wrapper for the second eye by clearing only this exact-build
    // guard for the duration of the call, then restore its natural post-left
    // value so the engine still observes the view as rendered for this frame.
    const std::uint8_t natural_post_left_flag = *rendered_this_frame;
    *rendered_this_frame = 0;
    original(owner, view);
    const bool wrapper_consumed_guard = *rendered_this_frame != 0;
    *rendered_this_frame = natural_post_left_flag;
    rendered_flag_restored = *rendered_this_frame == natural_post_left_flag;
    return wrapper_consumed_guard && rendered_flag_restored;
}

bool ShouldLogStereoFrame(const std::uint64_t frame_sequence) noexcept {
    if (frame_sequence == 0) return false;
    const std::uint64_t count = g_stereo_logged_count.fetch_add(1, std::memory_order_acq_rel) + 1;
    return count <= 8 || (count % 90) == 0;
}

bool ShouldObserveBodyFrame(const std::uint64_t frame_sequence) noexcept {
    return frame_sequence != 0 && (frame_sequence <= 8 || (frame_sequence % 90) == 0);
}

void ObserveBodyArmTiming(
    const std::uint64_t frame_sequence, const char* phase,
    const std::uint64_t duration_us, const bool body_ik_enabled) noexcept {
    if (!body_ik_enabled || !ShouldObserveBodyFrame(frame_sequence)) return;
    try {
        std::ostringstream detail;
        detail << "frame_sequence=" << frame_sequence
               << ";phase=" << phase
               << ";duration_us=" << duration_us
               << ";body_ik_enabled=true;body_observation_frame=true";
        EmitEvent("body_arm_timing", "sampled", detail.str());
    } catch (...) {}
}

struct BodyActorObservation {
    JavaPlayerPosition position{};
    bool valid = false;
};

BodyActorObservation ReadBodyActorObservation() noexcept {
    BodyActorObservation observation{};
    observation.valid = g_java_player_bridge.TryGetPosition(observation.position, nullptr);
    return observation;
}

BodyActorObservation ObserveBodyActorBoundary(
    const BodyActorObservation& before,
    const std::uint64_t frame_sequence, const char* stage) noexcept {
    const auto after = ReadBodyActorObservation();
    try {
        const bool valid = before.valid && after.valid;
        const bool changed = valid &&
            (before.position.x != after.position.x || before.position.y != after.position.y ||
             before.position.z != after.position.z);
        std::ostringstream detail;
        detail << std::fixed << std::setprecision(6)
               << "frame_sequence=" << frame_sequence
               << ";stage=" << stage
               << ";before_valid=" << (before.valid ? "true" : "false")
               << ";after_valid=" << (after.valid ? "true" : "false")
               << ";before=(" << before.position.x << ',' << before.position.y << ',' << before.position.z << ')'
               << ";after=(" << after.position.x << ',' << after.position.y << ',' << after.position.z << ')'
               << ";actor_write=false;observer=GetPositionVectorVolatile";
        EmitEvent("body_actor_boundary", !valid ? "unavailable" : (changed ? "changed" : "unchanged"), detail.str());
    } catch (...) {}
    return after;
}

cojvr::runtime::Vec3 RuntimeVector(JavaPlayerPosition value) noexcept;

constexpr std::array kLowerBodyRenderElementNames{
    "Bip01 Pelvis", "Bip01 L Thigh", "Bip01 L Calf", "Bip01 L Foot", "Bip01 L Toe0",
    "Bip01 R Thigh", "Bip01 R Calf", "Bip01 R Foot", "Bip01 R Toe0",
};
unsigned g_lower_body_render_probe_budget = 16;

struct LowerBodyRenderProbe {
    std::uint64_t being_generation = 0;
    std::array<int, kLowerBodyRenderElementNames.size()> elements{};
};

LowerBodyRenderProbe ResolveLowerBodyRenderBinding(std::uint64_t eligible_generation) noexcept {
    if (!eligible_generation || eligible_generation != g_java_player_bridge.being_generation()) return {};
    if (!g_java_player_bridge.MatchesActiveCampaignBeing(eligible_generation)) return {};
    LowerBodyRenderProbe probe{};
    for (std::size_t i = 0; i < probe.elements.size(); ++i) {
        auto end = probe.elements.begin() + i;
        if (!g_java_player_bridge.TryGetMeshElementByName(kLowerBodyRenderElementNames[i], *end) ||
            std::find(probe.elements.begin(), end, *end) != end ||
            eligible_generation != g_java_player_bridge.being_generation())
            return {};
    }
    if (!g_java_player_bridge.MatchesActiveCampaignBeing(eligible_generation)) return {};
    probe.being_generation = eligible_generation;
    return probe;
}

LowerBodyRenderProbe BeginLowerBodyRenderProbe(
    bool enabled, const CameraStereoFrameSample& sample, std::uint64_t frame,
    std::uint64_t eligible_generation) noexcept {
    // Four consecutive observations every four ordinary sampling intervals.
    // Keep the process-wide attempt budget and leave other diagnostics sparse.
    const auto burst_offset = frame % 360;
    if (!enabled || !g_lower_body_render_probe_budget || burst_offset < 90 || burst_offset > 93 ||
        !sample.hmd_pose.sequence || !sample.render_device_identity || !sample.render_device_generation)
        return {};
    if(!eligible_generation||eligible_generation!=g_java_player_bridge.being_generation())return {};
    --g_lower_body_render_probe_budget;
    return ResolveLowerBodyRenderBinding(eligible_generation);
}

std::optional<std::array<ElementWorldBasisTarget, kLowerBodyRenderElementNames.size()>>
ReadLowerBodyRenderFrames(const LowerBodyRenderProbe& probe) noexcept {
    if (!g_java_player_bridge.MatchesActiveCampaignBeing(probe.being_generation))
        return std::nullopt;
    std::array<ElementWorldBasisTarget, kLowerBodyRenderElementNames.size()> frames{};
    for (std::size_t i = 0; i < frames.size(); ++i) {
        JavaPlayerPosition position{}, up{}, forward{};
        if (!g_java_player_bridge.TryGetElementWorldBasis(probe.elements[i], position, up, forward) ||
            !std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z) ||
            probe.being_generation != g_java_player_bridge.being_generation())
            return std::nullopt;
        frames[i] = {RuntimeVector(position), RuntimeVector(up), RuntimeVector(forward), true};
    }
    if (!g_java_player_bridge.MatchesActiveCampaignBeing(probe.being_generation))
        return std::nullopt;
    return frames;
}

void ObserveLowerBodyRenderProbe(const LowerBodyRenderProbe& probe,
    const CameraStereoFrameSample& sample, std::uint64_t frame, const char* stage,
    bool body_restore_faulted = false) noexcept {
    if (!probe.being_generation) return;
    const auto frames = ReadLowerBodyRenderFrames(probe);
    try {
        std::ostringstream detail;
        detail << std::setprecision(std::numeric_limits<float>::max_digits10)
               << "frame_sequence=" << frame << ";pose_sequence=" << sample.hmd_pose.sequence
               << ";device_at_frame_start=" << sample.render_device_identity
               << ";device_generation_at_frame_start=" << sample.render_device_generation
               << ";being_generation=" << probe.being_generation << ";stage=" << stage
               << ";read_only=true;body_restore_faulted=" << body_restore_faulted;
        if (frames) {
            const auto vector = [&](runtime::Vec3 value) {
                detail << ',' << value.x << ',' << value.y << ',' << value.z;
            };
            detail << ";pelvis_and_legs=";
            for (std::size_t i = 0; i < frames->size(); ++i) {
                if (i) detail << '|';
                const auto& element = (*frames)[i];
                detail << probe.elements[i];
                vector(element.position);
                vector(element.up);
                vector(element.forward);
            }
        }
        EmitEvent("body_lower_render_probe", frames ? "observed" : "unavailable", detail.str());
    } catch (...) {} // The observation cannot interfere with stereo restoration.
}

void ObservePlayerSkeleton(
    const std::uint64_t frame_sequence,
    const JavaPlayerPosition position) noexcept {
    if (!ShouldObserveBodyFrame(frame_sequence)) return;
    // Element discovery was an integration probe, not body ownership proof.
    // Keep it available for explicit movement traces without recurring JNI work.
    if (!CurrentCommand().command.movement_trace_enabled) return;

    try {
        std::string error;
        const SkeletonBinding binding = ExactGameSkeletonBinding();
        const std::array<std::pair<const char*, int>, 16> required_bones{{
            {"pelvis", binding.pelvis},
            {"spine", binding.spine},
            {"chest", binding.chest},
            {"head", binding.head},
            {"left_upper_arm", binding.left_upper_arm},
            {"left_forearm", binding.left_forearm},
            {"left_hand", binding.left_hand},
            {"right_upper_arm", binding.right_upper_arm},
            {"right_forearm", binding.right_forearm},
            {"right_hand", binding.right_hand},
            {"left_thigh", binding.left_thigh},
            {"left_shin", binding.left_shin},
            {"left_foot", binding.left_foot},
            {"right_thigh", binding.right_thigh},
            {"right_shin", binding.right_shin},
            {"right_foot", binding.right_foot},
        }};

        std::ostringstream elements;
        bool complete = true;
        for (std::size_t index = 0; index < required_bones.size(); ++index) {
            int element = -1;
            const auto [name, bone] = required_bones[index];
            if (!g_java_player_bridge.TryGetMeshElement(
                    static_cast<std::int8_t>(bone), element, &error)) {
                complete = false;
                elements << (index == 0 ? "" : ",") << name << ":missing";
                continue;
            }
            elements << (index == 0 ? "" : ",") << name << ':' << element;
        }

        std::ostringstream detail;
        detail << "frame_sequence=" << frame_sequence
               << ";player_position=(" << position.x << ',' << position.y << ',' << position.z << ')'
               << ";player_source="
               << (g_java_player_bridge.campaign_module_fallback_used()
                       ? "lawman_module_single_main_player"
                       : (g_java_player_bridge.single_player_fallback_used()
                              ? "single_session_player"
                              : "session_local_player"))
               << ";required_bones=" << elements.str()
               << ";binding_source=code.pak/EBones.class"
               << ";access=read_only";
        EmitEvent("body_player_discovery", complete ? "ok" : "partial", detail.str());
    } catch (...) {
        EmitEvent(
            "body_player_discovery", "exception",
            "frame_sequence=" + std::to_string(frame_sequence));
    }
}

cojvr::runtime::Vec3 RuntimeVector(const JavaPlayerPosition value) noexcept {
    return {value.x, value.y, value.z};
}

JavaPlayerPosition JavaVector(const cojvr::runtime::Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}

using LowerBodyLegFrames = std::array<ElementWorldBasisTarget, kLowerBodyRenderElementNames.size()-1>;

struct AppliedLowerBodyPose {
    LowerBodyRenderProbe binding{};
    LowerBodyLegFrames natural{};
    JavaPlayerPosition actor_at_capture{};
    bool active=false;
    bool faulted=false;
};
AppliedLowerBodyPose g_lower_body_pose{};

bool ValidLowerBodyFrame(const ElementWorldBasisTarget& frame) noexcept {
    const auto finite=[](const runtime::Vec3& v) noexcept {
        return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
    };
    const auto dot=[](const runtime::Vec3& a,const runtime::Vec3& b) noexcept {
        return a.x*b.x+a.y*b.y+a.z*b.z;
    };
    return frame.valid&&finite(frame.position)&&finite(frame.up)&&finite(frame.forward)&&
        std::fabs(dot(frame.up,frame.up)-1.F)<.002F&&
        std::fabs(dot(frame.forward,frame.forward)-1.F)<.002F&&
        std::fabs(dot(frame.up,frame.forward))<.002F;
}

bool ReadRetainedLowerBodyFrame(const LowerBodyRenderProbe& binding,std::size_t leg,
    ElementWorldBasisTarget& frame) noexcept {
    if(binding.being_generation!=g_java_player_bridge.being_generation())return false;
    JavaPlayerPosition p{},u{},f{};
    if(!g_java_player_bridge.TryGetElementWorldBasis(binding.elements[leg+1],p,u,f)||
        binding.being_generation!=g_java_player_bridge.being_generation())return false;
    frame={RuntimeVector(p),RuntimeVector(u),RuntimeVector(f),true};
    return ValidLowerBodyFrame(frame);
}

bool WriteRetainedLowerBodyFrames(const LowerBodyRenderProbe& binding,const LowerBodyLegFrames& frames) noexcept {
    // The native setter invalidates descendants. Always write each thigh,
    // calf, foot and toe in that order; verify after the entire chain.
    bool ok=true;
    for(std::size_t i=0;i<frames.size();++i){
        if(binding.being_generation!=g_java_player_bridge.being_generation())return false;
        const auto& f=frames[i];
        if(!g_java_player_bridge.TrySetElementWorldBasis(binding.elements[i+1],
            JavaVector(f.up),JavaVector(f.forward),JavaVector(f.position)))ok=false;
    }
    const auto close=[](const runtime::Vec3& a,const runtime::Vec3& b,float tolerance) noexcept {
        return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<=tolerance;
    };
    for(std::size_t i=0;i<frames.size();++i){
        ElementWorldBasisTarget actual{};
        if(!ReadRetainedLowerBodyFrame(binding,i,actual)||
            !close(actual.position,frames[i].position,.1F)||
            !close(actual.up,frames[i].up,.02F)||
            !close(actual.forward,frames[i].forward,.02F))ok=false;
    }
    return ok;
}

bool RestoreLowerBodyRenderPose(runtime::Vec3 removed_pelvis_offset={}) noexcept {
    auto& tx=g_lower_body_pose;
    if(!tx.active)return true;
    JavaPlayerPosition actor{};
    if(tx.binding.being_generation!=g_java_player_bridge.being_generation()||
        !g_java_player_bridge.TryGetPosition(actor)||
        !std::isfinite(actor.x)||!std::isfinite(actor.y)||!std::isfinite(actor.z)){
        tx.faulted=true;return false;
    }
    auto rebased=tx.natural;
    for(auto& f:rebased){
        f.position.x+=actor.x-tx.actor_at_capture.x-removed_pelvis_offset.x;
        f.position.y+=actor.y-tx.actor_at_capture.y-removed_pelvis_offset.y;
        f.position.z+=actor.z-tx.actor_at_capture.z-removed_pelvis_offset.z;
        if(!ValidLowerBodyFrame(f)){tx.faulted=true;return false;}
    }
    if(!WriteRetainedLowerBodyFrames(tx.binding,rebased)||
        !g_java_player_bridge.ReleaseBodyRestoreOwner(tx.binding.being_generation)){
        tx.faulted=true;return false;
    }
    tx.active=false;
    return true;
}

// Render-scoped writer; live use is restricted to the explicit local experiment.
bool ApplyLowerBodyRenderPose(const LowerBodyRenderProbe& binding,
    const LowerBodyLegFrames& targets) noexcept {
    auto& tx=g_lower_body_pose;
    if(tx.active||!g_room_scale_body_offset.active||g_room_scale_body_offset.faulted||
        !binding.being_generation||binding.being_generation!=g_room_scale_body_offset.being_generation||
        binding.elements[0]!=g_room_scale_body_offset.pelvis_element||
        (tx.faulted&&tx.binding.being_generation==binding.being_generation))return false;
    for(std::size_t i=0;i<binding.elements.size();++i){
        const auto end=binding.elements.begin()+i;
        if(binding.elements[i]<0||std::find(binding.elements.begin(),end,binding.elements[i])!=end)return false;
    }
    for(const auto& f:targets)if(!ValidLowerBodyFrame(f))return false;
    const auto frames=ReadLowerBodyRenderFrames(binding);
    if(!frames||!ValidLowerBodyFrame((*frames)[0]))return false;
    AppliedLowerBodyPose next{};next.binding=binding;
    for(std::size_t i=0;i<next.natural.size();++i){
        next.natural[i]=(*frames)[i+1];
        if(!ValidLowerBodyFrame(next.natural[i]))return false;
    }
    if(!g_java_player_bridge.TryGetPosition(next.actor_at_capture)||
        !std::isfinite(next.actor_at_capture.x)||!std::isfinite(next.actor_at_capture.y)||
        !std::isfinite(next.actor_at_capture.z)||
        !g_java_player_bridge.MatchesActiveCampaignBeing(binding.being_generation)||
        !g_java_player_bridge.RetainBodyRestoreOwner(binding.being_generation))return false;
    next.active=true;tx=next;
    if(WriteRetainedLowerBodyFrames(binding,targets)&&
        g_java_player_bridge.MatchesActiveCampaignBeing(binding.being_generation))return true;
    (void)RestoreLowerBodyRenderPose();
    return false;
}

enum class PhysicalWalkDirection { none, forward, backward, left, right };

struct PhysicalWalkPhaseSample {
    PhysicalWalkDirection direction=PhysicalWalkDirection::none;
    float right_cm=0, forward_cm=0, speed_mps=0;
    double distance_cm=0, phase=0;
    bool fresh=false, discontinuity=false, direction_changed=false;
};

struct PhysicalWalkPhaseTracker {
    runtime::Vec3 previous_position{};
    std::uint64_t frame=0, pose=0, time_us=0, generation=0, context=0, recenter=0;
    PhysicalWalkDirection direction=PhysicalWalkDirection::none;
    double distance_cm=0;

    PhysicalWalkPhaseSample Update(const runtime::Pose& head,const CameraProbeBasis& tracking,
        const CameraProbeBasis& body,std::uint64_t next_frame,std::uint64_t next_pose,
        std::uint64_t now,std::uint64_t actor,std::uint64_t native_context,
        std::uint64_t recenter_sequence,bool eligible) noexcept {
        PhysicalWalkPhaseSample out{};
        const auto p=head.position;
        if(!eligible||!head.position_valid||!head.orientation_valid||!actor||!native_context||
            !next_frame||!next_pose||!now||!recenter_sequence||
            !std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||
            !IsCameraProbeBasisRigidRightHanded(tracking)||!IsCameraProbeBasisRigidRightHanded(body)){
            *this={};return out;
        }
        const bool same_owner=frame&&next_frame==frame+1&&generation==actor&&
            context==native_context&&recenter==recenter_sequence&&next_pose>=pose&&now>time_us;
        if(same_owner&&next_pose==pose&&now-time_us<=150000){
            frame=next_frame;out.direction=direction;out.distance_cm=distance_cm;
            const double cycle=(direction==PhysicalWalkDirection::left||direction==PhysicalWalkDirection::right)?451.025:234.475;
            out.phase=std::fmod(distance_cm,cycle)/cycle;
            return out;
        }
        const auto anchor=[&]() noexcept {
            previous_position=p;frame=next_frame;pose=next_pose;time_us=now;
            generation=actor;context=native_context;recenter=recenter_sequence;
        };
        if(!same_owner||next_pose==pose||now-time_us>150000){
            out.discontinuity=frame!=0;direction=PhysicalWalkDirection::none;distance_cm=0;
            anchor();return out;
        }
        const runtime::Vec3 delta{p.x-previous_position.x,p.y-previous_position.y,p.z-previous_position.z};
        const double seconds=static_cast<double>(now-time_us)/1000000.0;
        anchor();
        bool mapped=false;
        const auto world=BuildCoJVisualBodyOffset(delta,{tracking.right.x,tracking.right.y,tracking.right.z},
            {tracking.forward.x,tracking.forward.y,tracking.forward.z},kGameUnitsPerMeter,mapped);
        if(!mapped){*this={};return out;}
        const CameraProbeVector world_delta{world.x,world.y,world.z};
        out.right_cm=Dot(world_delta,body.right);
        // Tracking -Z and native negative camera forward are physical forward.
        out.forward_cm=-Dot(world_delta,body.forward);
        const double step=std::hypot(static_cast<double>(out.right_cm),static_cast<double>(out.forward_cm));
        out.speed_mps=static_cast<float>(step/(kGameUnitsPerMeter*seconds));
        out.fresh=true;
        // Provisional diagnostic speed bounds only. Head translation alone
        // cannot establish foot contact or distinguish all leans from steps.
        if(!std::isfinite(out.speed_mps)||out.speed_mps>3.F||out.speed_mps<.12F){
            out.discontinuity=!std::isfinite(out.speed_mps)||out.speed_mps>3.F;
            direction=PhysicalWalkDirection::none;distance_cm=0;return out;
        }
        const auto next=std::fabs(out.forward_cm)>=std::fabs(out.right_cm)
            ? (out.forward_cm>=0?PhysicalWalkDirection::forward:PhysicalWalkDirection::backward)
            : (out.right_cm>=0?PhysicalWalkDirection::right:PhysicalWalkDirection::left);
        out.direction_changed=direction!=PhysicalWalkDirection::none&&next!=direction;
        if(next!=direction)distance_cm=0;
        direction=next;distance_cm+=step;
        const double cycle=(next==PhysicalWalkDirection::left||next==PhysicalWalkDirection::right)?451.025:234.475;
        out.direction=direction;out.distance_cm=distance_cm;out.phase=std::fmod(distance_cm,cycle)/cycle;
        return out;
    }
};

PhysicalWalkPhaseTracker g_physical_walk_phase{};
unsigned g_physical_walk_observation_budget=600;
unsigned g_physical_walk_pose_budget=3600;

// Physical motion admits the authored gait. Use a separate playback clock
// so the steps reach the alternating poses at the local stick-walk cadence.
struct PhysicalWalkPoseClock {
    PhysicalWalkDirection direction = PhysicalWalkDirection::none;
    std::uint64_t last_sample = 0, last_motion = 0;
    double phase = 0.0;

    PhysicalWalkPhaseSample Update(PhysicalWalkPhaseSample sample, std::uint64_t now,
        bool eligible) noexcept {
        const auto previous_direction = direction;
        const bool available = eligible && !sample.discontinuity && now;
        if (!available ||
            (last_sample && (now <= last_sample || now-last_sample > 150000))) {
            *this = {};
        }
        if (available && sample.fresh) {
            if (sample.direction != PhysicalWalkDirection::none) {
                direction = sample.direction;
                last_motion = now;
            } else if (last_motion && now-last_motion > 120000) {
                direction = PhysicalWalkDirection::none;
                phase = 0.0;
            }
            if (direction != PhysicalWalkDirection::none && last_sample) {
                // The headset run supplied a native Walk target of 439 cm/s.
                // The authored forward and lateral clips use different lengths.
                constexpr double reference_speed_cm_s = 439.353;
                const double cycle = direction==PhysicalWalkDirection::left ||
                    direction==PhysicalWalkDirection::right ? 451.025 : 234.475;
                phase = std::fmod(phase+static_cast<double>(now-last_sample)*
                    reference_speed_cm_s/(1000000.0*cycle),1.0);
            }
            last_sample = now;
        }
        sample.direction = direction;
        sample.direction_changed = previous_direction!=PhysicalWalkDirection::none &&
            direction!=PhysicalWalkDirection::none && previous_direction!=direction;
        sample.phase = phase;
        return sample;
    }
};
PhysicalWalkPoseClock g_physical_walk_pose_clock{};

struct PhysicalWalkPlayback {
    PhysicalWalkLocals displayed{},transition_origin{};
    PhysicalWalkDirection direction=PhysicalWalkDirection::none;
    std::uint64_t previous_time=0,transition_start=0;
    float weight=0.F;
    bool Update(const PhysicalWalkTable& table,std::size_t model,const PhysicalWalkPhaseSample& phase,
        std::uint64_t now,bool eligible) noexcept {
        if(!eligible||phase.discontinuity||!now||(previous_time&&now<=previous_time)){
            *this={};return false;
        }
        const float dt=previous_time?std::min(.05F,static_cast<float>(now-previous_time)*.000001F):0.F;
        previous_time=now;
        constexpr float fade_seconds=.16F;
        if(phase.direction==PhysicalWalkDirection::none){
            direction=PhysicalWalkDirection::none;transition_start=0;
            weight=std::max(0.F,weight-dt/fade_seconds);
            return weight>0.F;
        }
        PhysicalWalkLocals target{};
        const auto track=static_cast<std::size_t>(phase.direction)-1;
        if(!table.Sample(model,track,phase.phase,target)){*this={};return false;}
        if(direction!=phase.direction){
            transition_origin=displayed;
            transition_start=weight>0.F?now:0;
            direction=phase.direction;
        }
        if(transition_start){
            const float t=std::min(1.F,static_cast<float>(now-transition_start)*.000001F/fade_seconds);
            displayed=BlendPhysicalWalkLocals(transition_origin,target,t*t*(3.F-2.F*t));
            if(t>=1.F)transition_start=0;
        }else displayed=target;
        weight=std::min(1.F,weight+dt/fade_seconds);
        return weight>0.F;
    }
};

PhysicalWalkTable g_physical_walk_table{};
PhysicalWalkPlayback g_physical_walk_playback{};
std::string g_physical_walk_profile_loaded_path{};
bool g_physical_walk_profile_ready=false;
bool g_physical_walk_writer_faulted=false;
LowerBodyRenderProbe g_physical_walk_binding{};
std::optional<std::size_t> g_physical_walk_model{};

bool PreparePhysicalWalkProfile(const std::string& path,std::uint64_t generation) noexcept {
    try{
        if(path.empty())return false;
        if(path!=g_physical_walk_profile_loaded_path){
            g_physical_walk_profile_loaded_path=path;
            g_physical_walk_profile_ready=g_physical_walk_table.Load(std::filesystem::path(std::u8string(path.begin(),path.end())));
            g_physical_walk_playback={};
            EmitEvent("body_physical_walk_profile",g_physical_walk_profile_ready?"loaded":"rejected",
                "local_only=true;source=pinned_original_data0;model_count=2;track_count=4;sample_count=64");
        }
        if(!g_physical_walk_profile_ready||g_physical_walk_writer_faulted)return false;
        if(g_physical_walk_binding.being_generation!=generation){
            g_physical_walk_playback={};g_physical_walk_model.reset();
            g_physical_walk_binding=ResolveLowerBodyRenderBinding(generation);
            if(!g_physical_walk_binding.being_generation)return false;
            int ray=-1,billy=-1;
            const bool ray_found=g_java_player_bridge.TryGetMeshElementByName("RayBody",ray)&&ray>=0;
            const bool billy_found=g_java_player_bridge.TryGetMeshElementByName("BillyBody",billy)&&billy>=0;
            if(ray_found!=billy_found&&g_java_player_bridge.MatchesActiveCampaignBeing(generation))
                g_physical_walk_model=ray_found?0U:1U;
        }
        return g_physical_walk_model.has_value()&&g_physical_walk_binding.being_generation==generation&&
            g_physical_walk_binding.elements[0]==g_room_scale_body_offset.pelvis_element&&
            g_java_player_bridge.MatchesActiveCampaignBeing(generation);
    }catch(...){return false;}
}

void ApplyPhysicalWalkExperiment(const std::string& path,const PhysicalWalkPhaseSample& phase,
    std::uint64_t now,std::uint64_t generation,std::uint64_t frame,bool eligible) noexcept {
    if(!eligible||!PreparePhysicalWalkProfile(path,generation)){
        g_physical_walk_playback={};return;
    }
    if(!g_physical_walk_playback.Update(g_physical_walk_table,*g_physical_walk_model,phase,now,true))return;
    const auto natural=ReadLowerBodyRenderFrames(g_physical_walk_binding);
    PhysicalWalkWorlds targets{};
    if(!natural||!BuildPhysicalWalkWorlds(*natural,g_physical_walk_playback.displayed,
        g_physical_walk_playback.weight,targets))return;
    LowerBodyLegFrames legs{};
    std::copy(targets.begin()+1,targets.end(),legs.begin());
    const bool applied=ApplyLowerBodyRenderPose(g_physical_walk_binding,legs);
    if(!applied)g_physical_walk_writer_faulted=true;
    if(applied&&!g_physical_walk_pose_budget)return;
    if(g_physical_walk_pose_budget)--g_physical_walk_pose_budget;
    try{
        EmitEvent("body_physical_walk_pose",applied?"applied":"rejected",
            "frame_sequence="+std::to_string(frame)+";being_generation="+std::to_string(generation)+
            ";phase="+std::to_string(phase.phase)+";weight="+std::to_string(g_physical_walk_playback.weight)+
            ";local_only=true;mesh_consumption=unverified;foot_contact=unverified");
    }catch(...){}
}

const char* PhysicalWalkTrackName(PhysicalWalkDirection direction) noexcept {
    switch(direction){
    case PhysicalWalkDirection::forward:return "Unarmed_WalkForward";
    case PhysicalWalkDirection::backward:return "Unarmed_WalkBackward";
    case PhysicalWalkDirection::left:return "Unarmed_WalkLeft";
    case PhysicalWalkDirection::right:return "Unarmed_WalkRight";
    default:return "none";
    }
}

bool ReadNaturalCameraFrame(
    const CameraRenderStateSnapshot& natural_render_state,
    CameraProbeBasis& basis,
    CameraProbeVector& position) noexcept {
    static_assert(kCameraSourceUpOffset - kCameraSourceRightOffset == sizeof(float) * 4);
    static_assert(kCameraSourceForwardOffset - kCameraSourceRightOffset == sizeof(float) * 8);
    static_assert(kCameraSourcePositionOffset - kCameraSourceRightOffset == sizeof(float) * 12);
    std::memcpy(&basis.right, natural_render_state.source_world.data(), sizeof(basis.right));
    std::memcpy(
        &basis.up,
        natural_render_state.source_world.data() +
            (kCameraSourceUpOffset - kCameraSourceRightOffset),
        sizeof(basis.up));
    std::memcpy(
        &basis.forward,
        natural_render_state.source_world.data() +
            (kCameraSourceForwardOffset - kCameraSourceRightOffset),
        sizeof(basis.forward));
    std::memcpy(
        &position,
        natural_render_state.source_world.data() +
            (kCameraSourcePositionOffset - kCameraSourceRightOffset),
        sizeof(position));
    return IsCameraProbeBasisRigidRightHanded(basis) &&
        std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z);
}

void ObservePostLoadLiveness(
    const CameraRenderStateSnapshot& natural_render_state,
    const std::uint64_t frame_sequence) noexcept {
    static bool initialized = false;
    static DWORD last_input_tick = 0;
    static CameraProbeVector last_camera_position{};
    static bool last_camera_position_valid = false;

    LASTINPUTINFO last_input{sizeof(last_input)};
    const bool last_input_valid = GetLastInputInfo(&last_input) != FALSE;
    const bool input_changed = last_input_valid &&
        (!initialized || last_input.dwTime != last_input_tick);
    const bool periodic = frame_sequence <= 8 || (frame_sequence % 90) == 0;
    if (!input_changed && !periodic) return;

    CameraProbeBasis basis{};
    CameraProbeVector camera_position{};
    const bool camera_valid =
        ReadNaturalCameraFrame(natural_render_state, basis, camera_position);
    const bool camera_changed = camera_valid && last_camera_position_valid &&
        VectorDistanceSquared(camera_position, last_camera_position) > 0.000001F;

    const DWORD process_id = GetCurrentProcessId();
    const DWORD thread_id = GetCurrentThreadId();
    const HWND foreground = GetForegroundWindow();
    const HWND active = GetActiveWindow();
    const HWND focus = GetFocus();
    const auto window_process = [](const HWND window) noexcept {
        DWORD pid = 0;
        if (window) (void)GetWindowThreadProcessId(window, &pid);
        return pid;
    };

    GUITHREADINFO gui{sizeof(gui)};
    const bool gui_valid = GetGUIThreadInfo(thread_id, &gui) != FALSE;
    BYTE keyboard[256]{};
    const bool keyboard_valid = GetKeyboardState(keyboard) != FALSE;
    unsigned int keyboard_down_count = 0;
    if (keyboard_valid) {
        for (unsigned int key = 0; key < 256; ++key) {
            if ((keyboard[key] & 0x80U) != 0U) ++keyboard_down_count;
        }
    }
    POINT cursor{};
    const bool cursor_valid = GetCursorPos(&cursor) != FALSE;
    const DWORD now = GetTickCount();
    const DWORD input_age_ms = last_input_valid ? now - last_input.dwTime : 0;
    bool game_timer_frozen = false;
    std::string game_timer_error;
    const bool game_timer_valid =
        g_java_player_bridge.TryGetActiveGameTimerFrozen(game_timer_frozen, &game_timer_error);

    try {
        std::ostringstream detail;
        detail << "frame_sequence=" << frame_sequence
               << ";reason=" << (input_changed ? "input_activity" : "sample")
               << ";render_thread_id=" << thread_id
               << ";foreground_pid=" << window_process(foreground)
               << ";foreground_is_game="
               << (window_process(foreground) == process_id ? "true" : "false")
               << ";active_pid=" << window_process(active)
               << ";active_is_game="
               << (window_process(active) == process_id ? "true" : "false")
               << ";focus_pid=" << window_process(focus)
               << ";focus_is_game="
               << (window_process(focus) == process_id ? "true" : "false")
               << ";gui_valid=" << (gui_valid ? "true" : "false")
               << ";gui_flags=" << (gui_valid ? gui.flags : 0)
               << ";input_pending=" << (GetInputState() ? "true" : "false")
               << ";last_input_valid=" << (last_input_valid ? "true" : "false")
               << ";last_input_tick=" << (last_input_valid ? last_input.dwTime : 0)
               << ";last_input_age_ms=" << input_age_ms
               << ";keyboard_state_valid=" << (keyboard_valid ? "true" : "false")
               << ";keyboard_down_count=" << keyboard_down_count
               << ";mouse_left_down="
               << (keyboard_valid && (keyboard[VK_LBUTTON] & 0x80U) != 0U ? "true" : "false")
               << ";mouse_right_down="
               << (keyboard_valid && (keyboard[VK_RBUTTON] & 0x80U) != 0U ? "true" : "false")
               << ";cursor_valid=" << (cursor_valid ? "true" : "false")
               << ";cursor=(" << (cursor_valid ? cursor.x : 0) << ','
               << (cursor_valid ? cursor.y : 0) << ')'
               << ";natural_camera_valid=" << (camera_valid ? "true" : "false")
               << ";natural_camera_changed=" << (camera_changed ? "true" : "false")
               << ";game_timer_valid=" << (game_timer_valid ? "true" : "false")
               << ";game_timer_frozen="
               << (game_timer_valid && game_timer_frozen ? "true" : "false");
        if (!game_timer_valid && !game_timer_error.empty()) {
            detail << ";game_timer_error=" << game_timer_error;
        }
        if (camera_valid) {
            detail << ";natural_camera_position=(" << camera_position.x << ','
                   << camera_position.y << ',' << camera_position.z << ')';
        }
        EmitEvent("post_load_liveness", "observed", detail.str());
    } catch (...) {
    }

    initialized = true;
    if (last_input_valid) last_input_tick = last_input.dwTime;
    if (camera_valid) {
        last_camera_position = camera_position;
        last_camera_position_valid = true;
    }
}

bool ResolveArmElements(const std::uint64_t generation, std::string* error) noexcept {
    if (g_arm_element_cache.being_generation == generation && g_arm_element_cache.valid) {
        return true;
    }
    g_arm_element_cache = {};
    g_arm_element_cache.being_generation = generation;
    const SkeletonBinding binding = ExactGameSkeletonBinding();
    const bool complete =
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.left_upper_arm),
            g_arm_element_cache.left_upper_arm, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.left_forearm),
            g_arm_element_cache.left_forearm, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.left_foretwist),
            g_arm_element_cache.left_foretwist, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.left_hand),
            g_arm_element_cache.left_hand, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.right_upper_arm),
            g_arm_element_cache.right_upper_arm, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.right_forearm),
            g_arm_element_cache.right_forearm, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.right_foretwist),
            g_arm_element_cache.right_foretwist, error) &&
        g_java_player_bridge.TryGetMeshElement(
            static_cast<std::int8_t>(binding.right_hand),
            g_arm_element_cache.right_hand, error);
    g_arm_element_cache.valid = complete;
    return complete;
}

bool RestoreRoomScaleBodyOffset(
    const std::uint64_t frame_sequence,
    const char* reason) noexcept {
    if (!g_room_scale_body_offset.active) return RestoreLowerBodyRenderPose();
    std::string error;
    const bool owner_matches = g_room_scale_body_offset.being_generation != 0 &&
        g_room_scale_body_offset.being_generation == g_java_player_bridge.being_generation();
    JavaPlayerPosition actor{};
    const bool actor_read = owner_matches && g_java_player_bridge.TryGetPosition(actor,&error);
    const auto& tx=g_room_scale_body_offset;
    const JavaPlayerPosition target{tx.natural_position.x+actor.x-tx.actor_at_capture.x,
        tx.natural_position.y+actor.y-tx.actor_at_capture.y,
        tx.natural_position.z+actor.z-tx.actor_at_capture.z};
    bool restored = actor_read && g_java_player_bridge.TrySetElementWorldBasis(
        g_room_scale_body_offset.pelvis_element,
        g_room_scale_body_offset.natural_up,
        g_room_scale_body_offset.natural_forward,
        target,
        &error);
    JavaPlayerPosition position{},up{},forward{};
    const auto close=[](JavaPlayerPosition a,JavaPlayerPosition b,float tolerance) noexcept {
        return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z)&&
            std::fabs(a.x-b.x)<=tolerance&&std::fabs(a.y-b.y)<=tolerance&&std::fabs(a.z-b.z)<=tolerance;
    };
    restored = restored && g_java_player_bridge.TryGetElementWorldBasis(
        g_room_scale_body_offset.pelvis_element,position,up,forward,&error) &&
        close(position,target,.1F) &&
        close(up,g_room_scale_body_offset.natural_up,.02F) &&
        close(forward,g_room_scale_body_offset.natural_forward,.02F);
    // The pelvis setter invalidates descendants. Restore the retained leg
    // preimage after restoring its parent, removing the visual offset once.
    if (restored && !RestoreLowerBodyRenderPose(tx.applied_world_offset)) {
        g_physical_walk_writer_faulted = true;
        restored = false;
    }
    restored = restored && g_java_player_bridge.ReleaseBodyRestoreOwner(
        g_room_scale_body_offset.being_generation);
    if (!restored) g_room_scale_body_offset.faulted = true;
    else g_java_player_bridge.OnVisualBodyOffsetRestored(g_room_scale_body_offset.applied_world_offset);
    if (!restored || ShouldObserveBodyFrame(frame_sequence)) {
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";being_generation=" << g_room_scale_body_offset.being_generation
                   << ";pelvis_element=" << g_room_scale_body_offset.pelvis_element
                   << ";world_offset="
                   << RuntimeVectorText(g_room_scale_body_offset.applied_world_offset)
                   << ";reason=" << (reason ? reason : "unknown");
            if (!error.empty()) detail << ";detail=" << error;
            EmitEvent(
                "body_visual_roomscale_restore",
                restored ? "ok" : "failed",
                detail.str());
        } catch (...) {
        }
    }
    g_room_scale_body_offset.active =
        ShouldRetainCoJBodyRestoreTransaction(restored);
    return restored;
}

bool ApplyRoomScaleBodyOffset(
    const CameraRenderStateSnapshot& natural_render_state,
    const cojvr::runtime::Pose& relative_head_pose,
    const std::uint64_t frame_sequence,
    std::string* error) noexcept {
    if (!relative_head_pose.position_valid) {
        if (error) *error = "relative HMD position is invalid for visual body room scale";
        return false;
    }
    if (g_room_scale_body_offset.active &&
        !RestoreRoomScaleBodyOffset(frame_sequence, "stale_transaction")) {
        if (error) *error = "previous visual body room-scale transaction did not restore";
        return false;
    }

    CameraProbeBasis natural_basis{};
    CameraProbeVector natural_camera_position{};
    if (!ReadNaturalCameraFrame(
            natural_render_state, natural_basis, natural_camera_position)) {
        if (error) *error = "natural camera frame unavailable for visual body room scale";
        return false;
    }
    const CameraProbeBasis tracking_basis = BuildTrackingReferenceBasis(
        natural_basis.forward, natural_basis.up, BodyYawCompensationForCurrentPlayer());
    if (!IsCameraProbeBasisRigidRightHanded(tracking_basis)) {
        if (error) *error = "tracking basis invalid for visual body room scale";
        return false;
    }
    // The render-only pelvis compensation owns horizontal room-scale motion.
    // Physical crouch remains a camera/body-state concern; translating the
    // pelvis vertically with HMD height pulled the torso into the headset in
    // the 20260921 physical run.
    bool offset_valid = false;
    cojvr::runtime::Vec3 world_offset = BuildCoJVisualBodyOffset(
        relative_head_pose.position,
        {tracking_basis.right.x, tracking_basis.right.y, tracking_basis.right.z},
        {tracking_basis.forward.x, tracking_basis.forward.y, tracking_basis.forward.z},
        kGameUnitsPerMeter, offset_valid);
    if (!offset_valid) {
        if (error) *error = "visual body tracking offset is invalid";
        return false;
    }

    const std::uint64_t generation = g_java_player_bridge.being_generation();
    if (g_room_scale_body_offset.being_generation != generation ||
        g_room_scale_body_offset.pelvis_element < 0) {
        g_room_scale_body_offset = {};
        g_room_scale_body_offset.being_generation = generation;
        const SkeletonBinding binding = ExactGameSkeletonBinding();
        if (!g_java_player_bridge.TryGetMeshElement(
                static_cast<std::int8_t>(binding.pelvis),
                g_room_scale_body_offset.pelvis_element,
                error)) {
            return false;
        }
    }
    if (g_room_scale_body_offset.faulted) {
        if (error) *error = "visual body room-scale writes disabled after restore failure";
        return false;
    }

    // Positive current-being mesh identity; ambiguous/unknown models receive no
    // fit adjustment. Cache only within the existing being generation.
    if (!g_room_scale_body_offset.model_observed) {
        int ray=-1,billy=-1;
        const bool ray_found=g_java_player_bridge.TryGetMeshElementByName("RayBody",ray,nullptr);
        const bool billy_found=g_java_player_bridge.TryGetMeshElementByName("BillyBody",billy,nullptr);
        g_room_scale_body_offset.verified_ray=ray_found && ray>=0 && !billy_found;
        g_room_scale_body_offset.model_observed=true;
    }
    bool setback_valid=false;
    const auto setback=BuildCoJVisualBodySetback(g_room_scale_body_offset.verified_ray,
        CurrentCommand().command.independent_hands_enabled,
        {natural_basis.forward.x,natural_basis.forward.y,natural_basis.forward.z},
        kGameUnitsPerMeter,setback_valid);
    if (setback_valid) {
        world_offset.x+=setback.x;
        world_offset.z+=setback.z;
    }

    JavaPlayerPosition actor_at_capture{};
    if(!g_java_player_bridge.TryGetPosition(actor_at_capture,error))return false;
    JavaPlayerPosition position{};
    JavaPlayerPosition up{};
    JavaPlayerPosition forward{};
    if (!g_java_player_bridge.TryGetElementWorldBasis(
            g_room_scale_body_offset.pelvis_element,
            position, up, forward, error)) {
        return false;
    }
    const JavaPlayerPosition shifted{
        position.x + world_offset.x,
        position.y + world_offset.y,
        position.z + world_offset.z,
    };
    if (!g_java_player_bridge.RetainBodyRestoreOwner(generation)) return false;
    // Own the actor and preimage before the first write: JNI failure can follow
    // a partial native mutation. Only verified restoration releases this lease.
    g_room_scale_body_offset.natural_position = position;
    g_room_scale_body_offset.actor_at_capture = actor_at_capture;
    g_room_scale_body_offset.natural_up = up;
    g_room_scale_body_offset.natural_forward = forward;
    g_room_scale_body_offset.applied_world_offset = world_offset;
    g_room_scale_body_offset.active = true;
    if (!g_java_player_bridge.TrySetElementWorldBasis(
            g_room_scale_body_offset.pelvis_element,
            up, forward, shifted, error)) {
        (void)RestoreRoomScaleBodyOffset(frame_sequence,"apply_failure");
        return false;
    }
    if (ShouldObserveBodyFrame(frame_sequence)) {
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";being_generation=" << generation
                   << ";pelvis_element=" << g_room_scale_body_offset.pelvis_element
                   << ";tracking_offset=" << RuntimeVectorText(relative_head_pose.position)
                   << ";world_offset=" << RuntimeVectorText(world_offset)
                   << ";visual_setback=" << RuntimeVectorText(setback)
                   << ";verified_ray=" << (g_room_scale_body_offset.verified_ray ? "true" : "false")
                   << ";actor_write=false"
                   << ";scope=stereo_render_only"
                   << ";restore=after_both_eyes";
            EmitEvent("body_visual_roomscale", "applied", detail.str());
        } catch (...) {
        }
    }
    return true;
}

bool ReadArmGeometry(
    const bool left,
    ArmGeometrySample& geometry,
    std::string* error) noexcept {
    geometry = {};
    const SkeletonBinding binding = ExactGameSkeletonBinding();
    const int upper = left ? binding.left_upper_arm : binding.right_upper_arm;
    const int forearm = left ? binding.left_forearm : binding.right_forearm;
    const int hand = left ? binding.left_hand : binding.right_hand;
    JavaPlayerPosition shoulder{};
    JavaPlayerPosition elbow{};
    JavaPlayerPosition wrist{};
    JavaPlayerPosition upper_element_position{};
    JavaPlayerPosition upper_element_up{};
    JavaPlayerPosition upper_element_forward{};
    JavaPlayerPosition forearm_element_position{};
    JavaPlayerPosition forearm_element_up{};
    JavaPlayerPosition forearm_element_forward{};
    JavaPlayerPosition foretwist_element_position{};
    JavaPlayerPosition foretwist_element_up{};
    JavaPlayerPosition foretwist_element_forward{};
    JavaPlayerPosition hand_element_position{};
    JavaPlayerPosition hand_element_up{};
    JavaPlayerPosition hand_element_forward{};
    const int upper_element = left
        ? g_arm_element_cache.left_upper_arm
        : g_arm_element_cache.right_upper_arm;
    const int forearm_element = left
        ? g_arm_element_cache.left_forearm
        : g_arm_element_cache.right_forearm;
    const int foretwist_element = left
        ? g_arm_element_cache.left_foretwist
        : g_arm_element_cache.right_foretwist;
    const int hand_element = left
        ? g_arm_element_cache.left_hand
        : g_arm_element_cache.right_hand;
    if (!g_java_player_bridge.TryGetBoneJointPosition(
            static_cast<std::int8_t>(upper), shoulder, error) ||
        !g_java_player_bridge.TryGetBoneJointPosition(
            static_cast<std::int8_t>(forearm), elbow, error) ||
        !g_java_player_bridge.TryGetBoneJointPosition(
            static_cast<std::int8_t>(hand), wrist, error) ||
        !g_java_player_bridge.TryGetElementWorldBasis(
            upper_element,
            upper_element_position,
            upper_element_up,
            upper_element_forward,
            error) ||
        !g_java_player_bridge.TryGetElementWorldBasis(
            forearm_element,
            forearm_element_position,
            forearm_element_up,
            forearm_element_forward,
            error) ||
        !g_java_player_bridge.TryGetElementWorldBasis(
            foretwist_element,
            foretwist_element_position,
            foretwist_element_up,
            foretwist_element_forward,
            error) ||
        !g_java_player_bridge.TryGetElementWorldBasis(
            hand_element,
            hand_element_position,
            hand_element_up,
            hand_element_forward,
            error)) {
        return false;
    }
    geometry.shoulder = RuntimeVector(shoulder);
    geometry.elbow = RuntimeVector(elbow);
    geometry.wrist = RuntimeVector(wrist);
    geometry.upper_element_position = RuntimeVector(upper_element_position);
    geometry.upper_element_up = RuntimeVector(upper_element_up);
    geometry.upper_element_forward = RuntimeVector(upper_element_forward);
    geometry.forearm_element_position = RuntimeVector(forearm_element_position);
    geometry.forearm_element_up = RuntimeVector(forearm_element_up);
    geometry.forearm_element_forward = RuntimeVector(forearm_element_forward);
    geometry.foretwist_element_position = RuntimeVector(foretwist_element_position);
    geometry.foretwist_element_up = RuntimeVector(foretwist_element_up);
    geometry.foretwist_element_forward = RuntimeVector(foretwist_element_forward);
    geometry.hand_element_position = RuntimeVector(hand_element_position);
    geometry.hand_element_up = RuntimeVector(hand_element_up);
    geometry.hand_element_forward = RuntimeVector(hand_element_forward);
    return true;
}

bool ArmGeometryChanged(
    const ArmGeometrySample& lhs,
    const ArmGeometrySample& rhs) noexcept {
    constexpr float kDifferenceSquared = 0.000001F;
    return
        RuntimeVectorDistanceSquared(lhs.elbow, rhs.elbow) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(lhs.wrist, rhs.wrist) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.upper_element_position, rhs.upper_element_position) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.upper_element_up, rhs.upper_element_up) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.upper_element_forward, rhs.upper_element_forward) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.forearm_element_position, rhs.forearm_element_position) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.forearm_element_up, rhs.forearm_element_up) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.forearm_element_forward, rhs.forearm_element_forward) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.foretwist_element_position, rhs.foretwist_element_position) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.foretwist_element_up, rhs.foretwist_element_up) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.foretwist_element_forward, rhs.foretwist_element_forward) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.hand_element_position, rhs.hand_element_position) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.hand_element_up, rhs.hand_element_up) > kDifferenceSquared ||
        RuntimeVectorDistanceSquared(
            lhs.hand_element_forward, rhs.hand_element_forward) > kDifferenceSquared;
}

void ObserveIndependentHandRenderState(const std::uint64_t frame_sequence, const char* phase,
    bool& left_origin_valid, bool& right_origin_valid,
    bool& left_muzzle_verified, bool& right_muzzle_verified, bool& right_whip_verified) noexcept {
    const bool observe=ShouldObserveBodyFrame(frame_sequence);
    const bool supported=LongGunFrameExpected(frame_sequence)||g_long_gun_grip.attached();
    if(supported)g_long_gun_expected_sequence=frame_sequence;
    for (int hand=0;hand<2;++hand) {
        std::string error;
        if (observe || supported || g_bow_draw_session.owner_token()!=0 || (hand==0 && right_whip_verified)) {
            bool active=false;
            const bool matched=g_java_player_bridge.VerifyTrackedHand(hand,active,&error);
            if(supported&&(!matched||!active)){
                FailLongGunFrame(frame_sequence);
                left_muzzle_verified=left_origin_valid=right_muzzle_verified=right_origin_valid=false;
            }
            if(active&&!matched){g_bow_verification_failed_sequence=frame_sequence;ResetPhysicalBowDraw("hand_verification");}
            if (hand==0 && right_whip_verified) {
                bool whip_active=false;
                if (!matched || !active || !g_java_player_bridge.VerifyTrackedWhip(whip_active,&error) || !whip_active) {
                    (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
                    right_whip_verified=right_origin_valid=false;
                }
            }
            if (active && (observe || !matched)) {
                EmitEvent("body_hand_render_probe",matched ? "matched" : "failed",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";side="+(hand==1 ? std::string("left") : std::string("right"))+
                    ";phase="+phase+";rigid_elements=20;arms_hidden="+(matched ? "true" : "false")+
                    ";detail="+error);
            }
        }
        bool weapon_active=false;
        const bool weapon_matched=g_java_player_bridge.VerifyTrackedWeapon(hand,weapon_active,&error);
        if(supported&&(hand==0?(!weapon_matched||!weapon_active):(!weapon_matched||weapon_active))){
            FailLongGunFrame(frame_sequence);
            left_muzzle_verified=left_origin_valid=right_muzzle_verified=right_origin_valid=false;
        }
        if (weapon_active && !weapon_matched) {
            if(hand==1){g_bow_verification_failed_sequence=frame_sequence;ResetPhysicalBowDraw("weapon_verification");}
            (void)g_java_player_bridge.TryPublishWeaponRay(hand,{}, {},false);
            (hand==1 ? left_origin_valid : right_origin_valid)=false;
            (hand==1 ? left_muzzle_verified : right_muzzle_verified)=false;
        }
        if (weapon_active && (observe || !weapon_matched)) {
            EmitEvent("controller_weapon_render_probe",weapon_matched ? "matched" : "failed",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";side="+(hand==1 ? std::string("left") : std::string("right"))+
                ";phase="+phase+";parent_pose=final_hand_socket;detail="+error);
        }
    }
}

void ObserveAppliedArmRenderState(
    const bool left,
    const AppliedArmElementRotation& applied,
    const std::uint64_t frame_sequence,
    const char* phase) noexcept {
    if (!applied.active || !ShouldObserveBodyFrame(frame_sequence)) return;

    ArmGeometrySample rendered{};
    std::string error;
    if (!ReadArmGeometry(left, rendered, &error)) {
        EmitEvent(
            "body_arm_render_probe", "unavailable",
            "frame_sequence=" + std::to_string(frame_sequence) +
                ";side=" + (left ? std::string("left") : std::string("right")) +
                ";phase=" + phase + ";detail=" + error);
        return;
    }

    const bool changed_from_natural =
        ArmGeometryChanged(applied.natural_geometry, rendered);
    const bool matches_post_write = applied.post_write_geometry_valid &&
        !ArmGeometryChanged(applied.post_write_geometry, rendered);
    std::ostringstream detail;
    detail << "frame_sequence=" << frame_sequence
           << ";side=" << (left ? "left" : "right")
           << ";phase=" << phase
           << ";changed_from_natural=" << (changed_from_natural ? "true" : "false")
           << ";post_write_geometry_valid="
           << (applied.post_write_geometry_valid ? "true" : "false")
           << ";matches_post_write=" << (matches_post_write ? "true" : "false")
           << ";elbow=" << RuntimeVectorText(rendered.elbow)
           << ";wrist=" << RuntimeVectorText(rendered.wrist)
           << ";upper_element_up=" << RuntimeVectorText(rendered.upper_element_up)
           << ";upper_element_forward=" << RuntimeVectorText(rendered.upper_element_forward)
           << ";forearm_element_up=" << RuntimeVectorText(rendered.forearm_element_up)
           << ";forearm_element_forward="
           << RuntimeVectorText(rendered.forearm_element_forward)
           << ";foretwist_element_up=" << RuntimeVectorText(rendered.foretwist_element_up)
           << ";foretwist_element_forward="
           << RuntimeVectorText(rendered.foretwist_element_forward)
           << ";hand_element_up=" << RuntimeVectorText(rendered.hand_element_up)
           << ";hand_element_forward="
           << RuntimeVectorText(rendered.hand_element_forward)
           << ";writer=FromUpForwardPosElementWorld";
    EmitEvent(
        "body_arm_render_probe",
        changed_from_natural ? "changed" : "natural",
        detail.str());
}

bool ReadLegGeometry(
    const bool left,
    LegGeometrySample& geometry,
    std::string* error) noexcept {
    geometry = {};
    const SkeletonBinding binding = ExactGameSkeletonBinding();
    const int thigh = left ? binding.left_thigh : binding.right_thigh;
    const int shin = left ? binding.left_shin : binding.right_shin;
    const int foot = left ? binding.left_foot : binding.right_foot;
    JavaPlayerPosition hip{};
    JavaPlayerPosition knee{};
    JavaPlayerPosition ankle{};
    JavaPlayerPosition thigh_up{};
    JavaPlayerPosition thigh_forward{};
    JavaPlayerPosition shin_up{};
    JavaPlayerPosition shin_forward{};
    JavaPlayerPosition foot_up{};
    JavaPlayerPosition foot_forward{};
    if (!g_java_player_bridge.TryGetBoneJointPosition(
            static_cast<std::int8_t>(thigh), hip, error) ||
        !g_java_player_bridge.TryGetBoneJointPosition(
            static_cast<std::int8_t>(shin), knee, error) ||
        !g_java_player_bridge.TryGetBoneJointPosition(
            static_cast<std::int8_t>(foot), ankle, error) ||
        !g_java_player_bridge.TryGetBoneDirection(
            static_cast<std::int8_t>(thigh), thigh_up, error) ||
        !g_java_player_bridge.TryGetBonePerpendicular(
            static_cast<std::int8_t>(thigh), thigh_forward, error) ||
        !g_java_player_bridge.TryGetBoneDirection(
            static_cast<std::int8_t>(shin), shin_up, error) ||
        !g_java_player_bridge.TryGetBonePerpendicular(
            static_cast<std::int8_t>(shin), shin_forward, error) ||
        !g_java_player_bridge.TryGetBoneDirection(
            static_cast<std::int8_t>(foot), foot_up, error) ||
        !g_java_player_bridge.TryGetBonePerpendicular(
            static_cast<std::int8_t>(foot), foot_forward, error)) {
        return false;
    }
    geometry.hip = RuntimeVector(hip);
    geometry.knee = RuntimeVector(knee);
    geometry.ankle = RuntimeVector(ankle);
    geometry.thigh_up = RuntimeVector(thigh_up);
    geometry.thigh_forward = RuntimeVector(thigh_forward);
    geometry.shin_up = RuntimeVector(shin_up);
    geometry.shin_forward = RuntimeVector(shin_forward);
    geometry.foot_up = RuntimeVector(foot_up);
    geometry.foot_forward = RuntimeVector(foot_forward);
    return true;
}

bool RestoreNaturalArmElementFrames(
    bool left,
    const ArmGeometrySample& natural,
    std::string* error,
    const std::array<int,4>* retained_elements = nullptr) noexcept;

bool ApplyArmPlan(
    const bool left,
    const ArmIkPlan& plan,
    const ArmBoneRotationPlan& rotations,
    const HandOrientationTarget& hand_target,
    const ArmGeometrySample& natural_geometry,
    ArmBoneRotationPlan& applied_rotations,
    BoneRotationDelta& applied_forearm_twist,
    BoneRotationDelta& applied_hand_rotation,
    BoneRotationDelta& diagnostic_hand_residual,
    float& requested_forearm_twist_degrees,
    bool& forearm_twist_limited,
    float& skinning_axis_error,
    bool& rollback_attempted,
    bool& rollback_ok,
    std::string* error) noexcept {
    rollback_attempted = false;
    rollback_ok = true;
    applied_rotations = {};
    applied_forearm_twist = {};
    applied_hand_rotation = {};
    diagnostic_hand_residual = {};
    requested_forearm_twist_degrees = 0.0F;
    forearm_twist_limited = false;
    skinning_axis_error = std::numeric_limits<float>::infinity();
    if (!plan.valid || !rotations.valid || !hand_target.valid) {
        if (error) *error = "arm element/orientation frame plan is invalid";
        return false;
    }

    const int upper = left
        ? g_arm_element_cache.left_upper_arm
        : g_arm_element_cache.right_upper_arm;
    const int forearm = left
        ? g_arm_element_cache.left_forearm
        : g_arm_element_cache.right_forearm;
    const int foretwist = left
        ? g_arm_element_cache.left_foretwist
        : g_arm_element_cache.right_foretwist;
    const int hand = left
        ? g_arm_element_cache.left_hand
        : g_arm_element_cache.right_hand;
    const ArmElementFramePlan frame_plan = BuildArmElementFramePlan(
        natural_geometry, plan, rotations, hand_target);
    if (!frame_plan.valid) {
        if (error) *error = "absolute arm element frame plan is invalid";
        return false;
    }
    applied_rotations = rotations;
    applied_forearm_twist = frame_plan.forearm_twist;
    applied_hand_rotation = frame_plan.hand_residual;
    diagnostic_hand_residual = frame_plan.diagnostic_hand_residual;
    requested_forearm_twist_degrees = frame_plan.requested_forearm_twist_degrees;
    forearm_twist_limited = frame_plan.forearm_twist_limited;

    bool any_write = false;
    const auto write_frame = [&](const int element,
                                 const ElementWorldBasisTarget& target,
                                 const char* label) noexcept {
        std::string write_error;
        if (g_java_player_bridge.TrySetElementWorldBasis(
                element,
                JavaVector(target.up),
                JavaVector(target.forward),
                JavaVector(target.position),
                &write_error)) {
            any_write = true;
            return true;
        }
        if (error) {
            *error = std::string(label) + " absolute world-frame write failed";
            if (!write_error.empty()) *error += ": " + write_error;
        }
        return false;
    };
    const auto rollback_frames = [&]() noexcept {
        if (!any_write) return;
        rollback_attempted = true;
        std::string restore_error;
        rollback_ok = RestoreNaturalArmElementFrames(left, natural_geometry, &restore_error);
        if (!rollback_ok && error) {
            if (!error->empty()) *error += "; ";
            *error += "absolute arm frame rollback failed";
            if (!restore_error.empty()) *error += ": " + restore_error;
        }
    };

    if (!write_frame(upper, frame_plan.upper_arm, "upper-arm")) return false;
    if (!write_frame(forearm, frame_plan.forearm, "forearm")) {
        rollback_frames();
        return false;
    }
    if (!write_frame(foretwist, frame_plan.foretwist, "foretwist")) {
        rollback_frames();
        return false;
    }
    if (!write_frame(hand, frame_plan.hand, "hand")) {
        rollback_frames();
        return false;
    }

    std::string write_error;
    ArmGeometrySample verified{};
    const bool skinning_read = ReadArmGeometry(left, verified, &write_error);
    if (skinning_read) {
        const float errors[] = {
            RuntimeVectorDistanceSquared(
                verified.foretwist_element_up, frame_plan.foretwist.up),
            RuntimeVectorDistanceSquared(
                verified.foretwist_element_forward, frame_plan.foretwist.forward),
            RuntimeVectorDistanceSquared(verified.hand_element_up, frame_plan.hand.up),
            RuntimeVectorDistanceSquared(
                verified.hand_element_forward, frame_plan.hand.forward),
        };
        skinning_axis_error = 0.0F;
        for (const float squared_error : errors) {
            if (!std::isfinite(squared_error)) {
                skinning_axis_error = std::numeric_limits<float>::infinity();
                break;
            }
            skinning_axis_error = std::max(skinning_axis_error, std::sqrt(squared_error));
        }
    }
    if (!skinning_read || !(skinning_axis_error <= 0.02F)) {
        if (error) {
            *error = "absolute arm element frames did not survive the native write";
            if (!write_error.empty()) *error += ": " + write_error;
        }
        rollback_frames();
        return false;
    }
    return true;
}

bool RestoreNaturalArmElementFrames(
    const bool left,
    const ArmGeometrySample& natural,
    std::string* error,
    const std::array<int,4>* retained_elements) noexcept {
    const int upper = retained_elements ? (*retained_elements)[0] : left
        ? g_arm_element_cache.left_upper_arm
        : g_arm_element_cache.right_upper_arm;
    const int forearm = retained_elements ? (*retained_elements)[1] : left
        ? g_arm_element_cache.left_forearm
        : g_arm_element_cache.right_forearm;
    const int foretwist = retained_elements ? (*retained_elements)[2] : left
        ? g_arm_element_cache.left_foretwist
        : g_arm_element_cache.right_foretwist;
    const int hand = retained_elements ? (*retained_elements)[3] : left
        ? g_arm_element_cache.left_hand
        : g_arm_element_cache.right_hand;
    std::string upper_error;
    if (!g_java_player_bridge.TrySetElementWorldBasis(
            upper,
            JavaVector(natural.upper_element_up),
            JavaVector(natural.upper_element_forward),
            JavaVector(natural.upper_element_position),
            &upper_error)) {
        if (error) *error = "exact upper-arm frame restore failed: " + upper_error;
        return false;
    }
    std::string forearm_error;
    if (!g_java_player_bridge.TrySetElementWorldBasis(
            forearm,
            JavaVector(natural.forearm_element_up),
            JavaVector(natural.forearm_element_forward),
            JavaVector(natural.forearm_element_position),
            &forearm_error)) {
        if (error) *error = "exact forearm frame restore failed: " + forearm_error;
        return false;
    }
    std::string foretwist_error;
    if (!g_java_player_bridge.TrySetElementWorldBasis(
            foretwist,
            JavaVector(natural.foretwist_element_up),
            JavaVector(natural.foretwist_element_forward),
            JavaVector(natural.foretwist_element_position),
            &foretwist_error)) {
        if (error) *error = "exact foretwist frame restore failed: " + foretwist_error;
        return false;
    }
    std::string hand_error;
    if (!g_java_player_bridge.TrySetElementWorldBasis(
            hand,
            JavaVector(natural.hand_element_up),
            JavaVector(natural.hand_element_forward),
            JavaVector(natural.hand_element_position),
            &hand_error)) {
        if (error) *error = "exact hand frame restore failed: " + hand_error;
        return false;
    }
    return true;
}

bool RestoreAppliedArmRotation(
    const bool left,
    AppliedArmElementRotation& applied,
    const std::uint64_t frame_sequence,
    const char* transaction) noexcept {
    if (!applied.active) return true;
    JavaPlayerPosition current_actor_position{};
    std::string actor_position_error;
    const bool owner_matches = applied.being_generation != 0 &&
        applied.being_generation == g_java_player_bridge.being_generation();
    const bool actor_position_read = owner_matches && g_java_player_bridge.TryGetPosition(
        current_actor_position, &actor_position_error);
    const ArmGeometrySample restore_geometry = actor_position_read
        ? RebaseArmGeometryForActorTranslation(
              applied.natural_geometry,
              applied.actor_position_at_capture,
              RuntimeVector(current_actor_position))
        : applied.natural_geometry;
    std::string exact_restore_error;
    const bool exact_restore_ok = actor_position_read && RestoreNaturalArmElementFrames(
        left, restore_geometry, &exact_restore_error, &applied.elements);
    ArmGeometrySample restored_geometry{};
    std::string geometry_error;
    const bool geometry_read = exact_restore_ok &&
        ReadArmGeometry(left, restored_geometry, &geometry_error);
    ArmGeometryRestoreCheck restore_check{};
    if (geometry_read) {
        restore_check = CheckArmGeometryRestored(
            restore_geometry, restored_geometry);
    }
    const bool geometry_restored = geometry_read && restore_check.matches;
    const bool restored = actor_position_read && geometry_restored &&
        g_java_player_bridge.ReleaseBodyRestoreOwner(applied.being_generation);
    applied.active = !restored;
    if (!restored) g_arm_rotation_faulted = true;

    const bool emit_restore_telemetry =
        !restored || ShouldObserveBodyFrame(frame_sequence);
    try {
        if (!emit_restore_telemetry) return restored;
        std::ostringstream detail;
        detail << "frame_sequence=" << frame_sequence
               << ";side=" << (left ? "left" : "right")
               << ";hand_restored=" << (exact_restore_ok ? "true" : "false")
               << ";forearm_twist_restored=" << (exact_restore_ok ? "true" : "false")
               << ";forearm_restored=" << (exact_restore_ok ? "true" : "false")
               << ";upper_restored=" << (exact_restore_ok ? "true" : "false")
               << ";geometry_read=" << (geometry_read ? "true" : "false")
               << ";geometry_restored=" << (geometry_restored ? "true" : "false")
               << ";writer=FromUpForwardPosElementWorld"
               << ";twist_owner=foretwist_element"
               << ";transaction=" << transaction
               << ";inverse_geometry_restored=false"
               << ";exact_restore_attempted=true"
               << ";exact_restore_ok=" << (exact_restore_ok ? "true" : "false")
               << ";actor_rebase_read=" << (actor_position_read ? "true" : "false")
               << ";actor_capture=" << RuntimeVectorText(applied.actor_position_at_capture)
               << ";actor_current="
               << RuntimeVectorText(RuntimeVector(current_actor_position))
               << ";restore_joint_error=" << restore_check.max_joint_position_error
               << ";restore_element_position_error="
               << restore_check.max_element_position_error
               << ";restore_axis_error=" << restore_check.max_axis_error;
        if (!actor_position_error.empty()) {
            detail << ";actor_rebase_detail=" << actor_position_error;
        }
        if (!geometry_error.empty()) detail << ";geometry_detail=" << geometry_error;
        if (!exact_restore_error.empty()) {
            detail << ";exact_restore_detail=" << exact_restore_error;
        }
        EmitEvent("body_arm_restore", restored ? "ok" : "failed", detail.str());
    } catch (...) {
    }
    return restored;
}

void RestoreAppliedArmRotations(
    const std::uint64_t frame_sequence,
    const char* transaction = "post_stereo_capture") noexcept {
    const bool left_ok =
        RestoreAppliedArmRotation(true, g_left_arm_rotation, frame_sequence, transaction);
    const bool right_ok =
        RestoreAppliedArmRotation(false, g_right_arm_rotation, frame_sequence, transaction);
    if (!left_ok || !right_ok) g_arm_rotation_faulted = true;
}

bool RecoverArmTrackingAfterRecenter(
    const std::uint64_t frame_sequence,
    const std::uint64_t recenter_sequence) noexcept {
    const bool previous_fault = g_arm_rotation_faulted;
    const bool transaction_active =
        g_left_arm_rotation.active || g_right_arm_rotation.active;

    // Keep the controller-to-hand target across an HMD recenter. The tracking
    // basis changes at recenter, so UpdatePlayerArmTracking rebases the stored
    // controller reference against the last visible hand target on the next
    // frame. Recalibrating from the animated natural hand here caused the
    // visible wrist orientation to jump depending on the pose used to recenter.

    bool natural_geometry_verified = !previous_fault;
    std::string verification_error;
    if (previous_fault && !transaction_active) {
        const std::uint64_t generation = g_java_player_bridge.being_generation();
        std::string element_error;
        ArmGeometrySample left_geometry{};
        ArmGeometrySample right_geometry{};
        const bool elements_ready = ResolveArmElements(generation, &element_error);
        const bool left_read = elements_ready &&
            ReadArmGeometry(true, left_geometry, &verification_error);
        if (left_read) verification_error.clear();
        const bool right_read = left_read &&
            ReadArmGeometry(false, right_geometry, &verification_error);
        if (right_read) {
            // Solving each freshly-read chain to its own current wrist is a
            // non-mutating health check for finite/non-degenerate natural
            // skeleton geometry before a latched writer is allowed to resume.
            const ArmIkPlan left_natural =
                BuildArmIkPlan(left_geometry, left_geometry.wrist);
            const ArmIkPlan right_natural =
                BuildArmIkPlan(right_geometry, right_geometry.wrist);
            natural_geometry_verified = left_natural.valid && right_natural.valid;
            if (!natural_geometry_verified) {
                verification_error = "fresh natural arm geometry is degenerate";
            }
        } else if (!elements_ready) {
            verification_error = element_error;
        }
    }

    const bool recovered = CanRecoverArmWriterAfterRecenter(
        previous_fault, transaction_active, natural_geometry_verified);
    if (recovered) {
        g_arm_rotation_faulted = false;
        g_left_arm_rotation = {};
        g_right_arm_rotation = {};
        g_left_arm_geometry_continuity = {};
        g_right_arm_geometry_continuity = {};
    }

    try {
        std::ostringstream detail;
        detail << "frame_sequence=" << frame_sequence
               << ";recenter_sequence=" << recenter_sequence
               << ";previous_fault=" << (previous_fault ? "true" : "false")
               << ";transaction_active=" << (transaction_active ? "true" : "false")
               << ";natural_verified="
               << (natural_geometry_verified ? "true" : "false")
               << ";calibration_preserved=true";
        if (!verification_error.empty()) detail << ";detail=" << verification_error;
        EmitEvent(
            "body_arm_recovery",
            recovered ? "ok" : "failed",
            detail.str());
    } catch (...) {
    }
    return recovered;
}

void UpdatePlayerArmTracking(
    const CameraRenderStateSnapshot& natural_render_state,
    const cojvr::runtime::Vec3 actor_position,
    const float physical_view_correction,
    const bool body_ik_enabled,
    const bool allow_write,
    const std::uint64_t frame_sequence) noexcept {
    const bool observe = ShouldObserveBodyFrame(frame_sequence) &&
        (body_ik_enabled || CurrentCommand().command.movement_trace_enabled);
    if (!observe && !body_ik_enabled) return;

    const auto& tracked_body = g_body_tracker.pose();
    CameraProbeBasis basis{};
    CameraProbeVector camera_position{};
    if (!ReadNaturalCameraFrame(natural_render_state, basis, camera_position)) {
        if (observe) {
            EmitEvent(
                "body_arm_tracking", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";stage=camera_basis");
        }
        return;
    }
    (void)camera_position;
    const CameraProbeBasis tracking_basis = BuildTrackingReferenceBasis(
        basis.forward, basis.up, BodyYawCompensationForCurrentPlayer());
    if (!IsCameraProbeBasisRigidRightHanded(tracking_basis)) {
        if (observe) {
            EmitEvent(
                "body_arm_tracking", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";stage=tracking_reference_basis");
        }
        return;
    }

    bool native_weapon_reloading = false;
    std::string native_reload_error;
    const bool native_reload_observed = g_java_player_bridge.TryGetWeaponReloading(
        native_weapon_reloading, &native_reload_error);
    const bool native_animation_owns_arms = ShouldYieldCoJArmIkForNativeReload(
        native_reload_observed, native_weapon_reloading);
    const std::uint64_t generation = g_java_player_bridge.being_generation();
    std::string element_error;
    const bool elements_ready = ResolveArmElements(generation, &element_error);
    const SkeletonBinding binding = ExactGameSkeletonBinding();
    JavaPlayerPosition head_joint{};
    std::string head_error;
    const bool head_ready = g_java_player_bridge.TryGetBoneJointPosition(
        static_cast<std::int8_t>(binding.head), head_joint, &head_error);
    if (head_ready) head_joint.y += physical_view_correction;
    if (g_arm_span_generation != generation) {
        g_arm_span_calibration.Reset();
        g_arm_span_generation = generation;
    }
    ArmGeometrySample left_measure{}, right_measure{};
    const bool span_geometry_valid = elements_ready &&
        ReadArmGeometry(true, left_measure, nullptr) && ReadArmGeometry(false, right_measure, nullptr);
    const float native_shoulder_span = span_geometry_valid
        ? std::sqrt(RuntimeVectorDistanceSquared(left_measure.shoulder, right_measure.shoulder)) : 0;
    const float native_arm_sum = span_geometry_valid
        ? std::sqrt(RuntimeVectorDistanceSquared(left_measure.shoulder, left_measure.elbow)) +
          std::sqrt(RuntimeVectorDistanceSquared(left_measure.elbow, left_measure.wrist)) +
          std::sqrt(RuntimeVectorDistanceSquared(right_measure.shoulder, right_measure.elbow)) +
          std::sqrt(RuntimeVectorDistanceSquared(right_measure.elbow, right_measure.wrist)) : 0;
    const bool previously_calibrated = g_arm_span_calibration.calibrated();
    const float measured_reach_scale = g_arm_span_calibration.Update(
        tracked_body.head.position, tracked_body.left_hand.position, tracked_body.right_hand.position,
        native_shoulder_span, native_arm_sum,
        body_ik_enabled && span_geometry_valid && tracked_body.head.position_valid &&
        tracked_body.left_hand.position_valid && tracked_body.right_hand.position_valid &&
        !native_animation_owns_arms);
    if (!previously_calibrated && g_arm_span_calibration.calibrated()) {
        EmitEvent("body_arm_span_calibration", "measured",
            "being_generation=" + std::to_string(generation) +
            ";native_shoulder_span_cm=" + std::to_string(native_shoulder_span) +
            ";native_arm_sum_cm=" + std::to_string(native_arm_sum) +
            ";reach_scale=" + std::to_string(measured_reach_scale) +
            ";source=stable_bilateral_t_pose;actor_write=false");
    } else if (!g_arm_span_calibration.calibrated() && observe) {
        EmitEvent("body_arm_span_calibration", "pending",
            "frame_sequence=" + std::to_string(frame_sequence) +
            ";reason=" + g_arm_span_calibration.observation() +
            ";stable_samples=" + std::to_string(g_arm_span_calibration.stable_samples()) +
            ";tracked_head=" + RuntimeVectorText(tracked_body.head.position) +
            ";tracked_left=" + RuntimeVectorText(tracked_body.left_hand.position) +
            ";tracked_right=" + RuntimeVectorText(tracked_body.right_hand.position) +
            ";native_shoulder_span_cm=" + std::to_string(native_shoulder_span) +
            ";native_arm_sum_cm=" + std::to_string(native_arm_sum) +
            ";actor_write=false");
    }
    const auto update_arm = [&](const bool left, const cojvr::runtime::Pose& controller) noexcept {
        const char* side = left ? "left" : "right";
        if (!controller.position_valid) {
            if (observe) {
                EmitEvent(
                    "body_arm_tracking", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + side + ";stage=controller_pose");
            }
            return;
        }
        if (!elements_ready) {
            if (observe) {
                EmitEvent(
                    "body_arm_tracking", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + side + ";stage=elements;detail=" + element_error);
            }
            return;
        }
        if (!head_ready || !tracked_body.head.position_valid) {
            if (observe) {
                EmitEvent(
                    "body_arm_tracking", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + side + ";stage=head_anchor;detail=" +
                        (head_ready ? std::string("tracked HMD position is unavailable") : head_error));
            }
            return;
        }
        try {
            std::string error;
            ArmGeometrySample geometry{};
            if (!ReadArmGeometry(left, geometry, &error)) {
                if (observe) {
                    EmitEvent(
                        "body_arm_tracking", "unavailable",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=skeleton;detail=" + error);
                }
                return;
            }
            // Continuity compares native coordinates, excluding this frame's
            // temporary pelvis overlay. Otherwise room-scale changes masquerade
            // as native animation and conceal a frozen arm branch.
            const cojvr::runtime::Vec3 body_offset = g_room_scale_body_offset.active
                ? g_room_scale_body_offset.applied_world_offset
                : cojvr::runtime::Vec3{};
            const ArmGeometrySample raw_geometry = RebaseArmGeometryForActorTranslation(
                geometry, body_offset, {});
            const std::uint64_t recenter_sequence =
                g_pose_tracker.last_recenter_sequence();
            auto& geometry_continuity = left
                ? g_left_arm_geometry_continuity
                : g_right_arm_geometry_continuity;
            if (geometry_continuity.being_generation != generation ||
                geometry_continuity.recenter_sequence != recenter_sequence) {
                geometry_continuity = {};
            }
            const bool continuity_previous_valid =
                geometry_continuity.valid && !g_arm_rotation_faulted;
            const ArmGeometryContinuityUpdate continuity_update =
                StabilizeArmGeometryAcrossActorMotion(
                    raw_geometry,
                    actor_position,
                    geometry_continuity.geometry,
                    geometry_continuity.actor_position,
                    continuity_previous_valid);
            geometry_continuity.being_generation = generation;
            geometry_continuity.recenter_sequence = recenter_sequence;
            geometry_continuity.geometry = continuity_update.geometry;
            geometry_continuity.actor_position = actor_position;
            geometry_continuity.valid = continuity_update.valid;
            if (continuity_update.rebased_world_fixed) {
                ++geometry_continuity.rebase_count;
            }
            if (!continuity_update.valid) {
                if (observe) {
                    EmitEvent(
                        "body_arm_tracking", "unavailable",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=geometry_continuity");
                }
                return;
            }
            geometry = RebaseArmGeometryForActorTranslation(
                continuity_update.geometry, {}, body_offset);
            if (!controller.orientation_valid) {
                if (observe) {
                    EmitEvent(
                        "body_arm_tracking", "unavailable",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=controller_orientation");
                }
                return;
            }
            const cojvr::runtime::Vec3 camera_right{
                tracking_basis.right.x, tracking_basis.right.y, tracking_basis.right.z};
            const cojvr::runtime::Vec3 camera_up{
                tracking_basis.up.x, tracking_basis.up.y, tracking_basis.up.z};
            const cojvr::runtime::Vec3 camera_forward{
                tracking_basis.forward.x,
                tracking_basis.forward.y,
                tracking_basis.forward.z};
            bool target_valid = false;
            const cojvr::runtime::Vec3 target = BuildTrackedAimOrigin(
                {camera_position.x, camera_position.y, camera_position.z},
                camera_right,
                camera_up,
                camera_forward,
                tracked_body.head.position,
                controller.position,
                physical_view_correction,
                kGameUnitsPerMeter,
                target_valid);
            if (!target_valid) {
                if (observe) {
                    EmitEvent(
                        "body_arm_tracking", "invalid",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=controller_target_mapping");
                }
                return;
            }
            // Use the body's shoulder offset as the elbow-plane reference.
            // Reload/idle animation must not choose a different pole for an
            // otherwise identical tracked target.
            const cojvr::runtime::Vec3 elbow_pole{
                geometry.shoulder.x - head_joint.x,
                geometry.shoulder.y - head_joint.y,
                geometry.shoulder.z - head_joint.z};
            const ArmIkPlan plan = BuildArmIkPlan(geometry, target, elbow_pole, measured_reach_scale);
            const ArmBoneRotationPlan rotation_plan =
                BuildArmBoneRotationPlan(geometry, plan);
            auto& orientation_calibration = left
                ? g_left_hand_orientation
                : g_right_hand_orientation;
            const bool generation_changed =
                orientation_calibration.being_generation != generation;
            const bool recenter_rebase =
                orientation_calibration.reference.valid &&
                !generation_changed &&
                orientation_calibration.recenter_sequence != recenter_sequence &&
                orientation_calibration.last_target.valid;
            if (!orientation_calibration.reference.valid ||
                generation_changed ||
                orientation_calibration.recenter_sequence != recenter_sequence) {
                if (native_animation_owns_arms) {
                    if (observe) EmitEvent("body_arm_tracking", "observed",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + side + ";stage=native_reload_reference_deferred");
                    return;
                }
                if (generation_changed) orientation_calibration.last_target = {};
                orientation_calibration.reference = recenter_rebase
                    ? BuildHandOrientationReference(
                        controller.orientation, camera_right, camera_up, camera_forward,
                        orientation_calibration.last_target.up,
                        orientation_calibration.last_target.forward)
                    : BuildArmHandOrientationReference(
                        controller.orientation, camera_right, camera_up, camera_forward,
                        geometry, rotation_plan);
                orientation_calibration.being_generation = generation;
                orientation_calibration.recenter_sequence = recenter_sequence;
            }
            const HandOrientationTarget hand_target =
                BuildTrackedHandOrientationTarget(
                    orientation_calibration.reference,
                    controller.orientation,
                    camera_right,
                    camera_up,
                    camera_forward);
            if (!orientation_calibration.reference.valid || !hand_target.valid) {
                if (observe) {
                    EmitEvent(
                        "body_arm_tracking", "invalid",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=controller_orientation_mapping");
                }
                return;
            }
            if (observe) {
                std::ostringstream natural_probe;
                natural_probe << "frame_sequence=" << frame_sequence
                              << ";side=" << side
                              << ";phase=before_write"
                              << ";continuity_rebased_world_fixed="
                              << (continuity_update.rebased_world_fixed ? "true" : "false")
                              << ";continuity_rebase_count="
                              << geometry_continuity.rebase_count
                              << ";elbow=" << RuntimeVectorText(geometry.elbow)
                              << ";wrist=" << RuntimeVectorText(geometry.wrist)
                              << ";upper_element_position="
                              << RuntimeVectorText(geometry.upper_element_position)
                              << ";upper_element_up="
                              << RuntimeVectorText(geometry.upper_element_up)
                              << ";upper_element_forward="
                              << RuntimeVectorText(geometry.upper_element_forward)
                              << ";forearm_element_position="
                              << RuntimeVectorText(geometry.forearm_element_position)
                              << ";forearm_element_up="
                              << RuntimeVectorText(geometry.forearm_element_up)
                              << ";forearm_element_forward="
                              << RuntimeVectorText(geometry.forearm_element_forward)
                              << ";foretwist_element_position="
                              << RuntimeVectorText(geometry.foretwist_element_position)
                              << ";foretwist_element_up="
                              << RuntimeVectorText(geometry.foretwist_element_up)
                              << ";foretwist_element_forward="
                              << RuntimeVectorText(geometry.foretwist_element_forward)
                              << ";hand_element_position="
                              << RuntimeVectorText(geometry.hand_element_position)
                              << ";hand_element_up="
                              << RuntimeVectorText(geometry.hand_element_up)
                              << ";hand_element_forward="
                              << RuntimeVectorText(geometry.hand_element_forward)
                              << ";hand_target_up=" << RuntimeVectorText(hand_target.up)
                              << ";hand_target_forward="
                              << RuntimeVectorText(hand_target.forward)
                              << ";writer=FromUpForwardPosElementWorld";
                EmitEvent("body_arm_write_probe", "natural", natural_probe.str());
            }
            bool write_ok = false;
            bool rollback_attempted = false;
            bool rollback_ok = true;
            ArmBoneRotationPlan applied_rotations{};
            BoneRotationDelta applied_forearm_twist{};
            BoneRotationDelta applied_hand_rotation{};
            BoneRotationDelta diagnostic_hand_residual{};
            float requested_forearm_twist_degrees = 0.0F;
            bool forearm_twist_limited = false;
            float skinning_axis_error = std::numeric_limits<float>::infinity();
            float elbow_target_error = std::numeric_limits<float>::infinity();
            float wrist_target_error = std::numeric_limits<float>::infinity();
            float hand_up_error = std::numeric_limits<float>::infinity();
            float hand_forward_error = std::numeric_limits<float>::infinity();
            bool targets_reached = false;
            bool hand_orientation_reached = false;
            std::string write_error;
            const bool write_allowed =
                allow_write && !native_animation_owns_arms &&
                !g_arm_rotation_faulted && ShouldApplyCoJArmIk(plan) &&
                ShouldApplyCoJArmRotationPlan(rotation_plan) && hand_target.valid;
            if (body_ik_enabled && write_allowed && elements_ready && plan.valid) {
                auto& applied = left ? g_left_arm_rotation : g_right_arm_rotation;
                const bool retained = !applied.active &&
                    g_java_player_bridge.RetainBodyRestoreOwner(generation);
                if (retained) {
                    applied.being_generation = generation;
                    applied.elements = left ? std::array<int,4>{g_arm_element_cache.left_upper_arm,
                        g_arm_element_cache.left_forearm,g_arm_element_cache.left_foretwist,g_arm_element_cache.left_hand} :
                        std::array<int,4>{g_arm_element_cache.right_upper_arm,g_arm_element_cache.right_forearm,
                        g_arm_element_cache.right_foretwist,g_arm_element_cache.right_hand};
                    applied.natural_geometry = geometry;
                    applied.actor_position_at_capture = actor_position;
                    applied.active = true;
                }
                write_ok = retained && ApplyArmPlan(
                    left,
                    plan,
                    rotation_plan,
                    hand_target,
                    geometry,
                    applied_rotations,
                    applied_forearm_twist,
                    applied_hand_rotation,
                    diagnostic_hand_residual,
                    requested_forearm_twist_degrees,
                    forearm_twist_limited,
                    skinning_axis_error,
                    rollback_attempted,
                    rollback_ok,
                    &write_error);
                if (!write_ok && retained) {
                    rollback_attempted = true;
                    rollback_ok = RestoreAppliedArmRotation(left,applied,frame_sequence,"apply_failure");
                    if (!rollback_ok) g_arm_rotation_faulted = true;
                }
                if (write_ok) {
                    applied.rotations = applied_rotations;
                    applied.forearm_twist = applied_forearm_twist;
                    applied.hand_rotation = applied_hand_rotation;
                    applied.hand_target = hand_target;
                    applied.post_write_geometry = {};
                    std::string post_write_error;
                    applied.post_write_geometry_valid = ReadArmGeometry(
                        left,
                        applied.post_write_geometry,
                        &post_write_error);
                    const bool expects_change =
                        !applied_rotations.upper_arm.no_op ||
                        !applied_rotations.forearm.no_op ||
                        !applied_forearm_twist.no_op ||
                        !applied_hand_rotation.no_op;
                    const bool changed = applied.post_write_geometry_valid &&
                        ArmGeometryChanged(
                            applied.natural_geometry,
                            applied.post_write_geometry);
                    if (applied.post_write_geometry_valid) {
                        // Recenter preserves the displayed pose, including a
                        // rejected wrist residual, rather than its unmet target.
                        orientation_calibration.last_target = {
                            applied.post_write_geometry.hand_element_up,
                            applied.post_write_geometry.hand_element_forward, true};
                        elbow_target_error = std::sqrt(RuntimeVectorDistanceSquared(
                            applied.post_write_geometry.elbow, plan.elbow_target));
                        wrist_target_error = std::sqrt(RuntimeVectorDistanceSquared(
                            applied.post_write_geometry.wrist, plan.wrist_target));
                        constexpr float kArmTargetTolerance = 0.5F;
                        targets_reached = elbow_target_error <= kArmTargetTolerance &&
                            wrist_target_error <= kArmTargetTolerance;
                        hand_up_error = std::sqrt(RuntimeVectorDistanceSquared(
                            applied.post_write_geometry.hand_element_up,
                            hand_target.up));
                        hand_forward_error = std::sqrt(RuntimeVectorDistanceSquared(
                            applied.post_write_geometry.hand_element_forward,
                            hand_target.forward));
                        constexpr float kHandOrientationTolerance = 0.02F;
                        hand_orientation_reached =
                            hand_up_error <= kHandOrientationTolerance &&
                            hand_forward_error <= kHandOrientationTolerance;
                    }
                    if (observe) {
                        if (applied.post_write_geometry_valid) {
                            std::ostringstream probe;
                            probe << "frame_sequence=" << frame_sequence
                                  << ";side=" << side
                                  << ";phase=after_write"
                                  << ";expects_change="
                                  << (expects_change ? "true" : "false")
                                  << ";changed_from_natural="
                                  << (changed ? "true" : "false")
                                  << ";targets_reached="
                                  << (targets_reached ? "true" : "false")
                                  << ";elbow_target_error=" << elbow_target_error
                                  << ";wrist_target_error=" << wrist_target_error
                                  << ";hand_orientation_reached="
                                  << (hand_orientation_reached ? "true" : "false")
                                  << ";hand_up_error=" << hand_up_error
                                  << ";hand_forward_error=" << hand_forward_error
                                  << ";elbow="
                                  << RuntimeVectorText(applied.post_write_geometry.elbow)
                                  << ";wrist="
                                  << RuntimeVectorText(applied.post_write_geometry.wrist)
                                  << ";upper_element_up="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.upper_element_up)
                                  << ";upper_element_forward="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.upper_element_forward)
                                  << ";forearm_element_up="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.forearm_element_up)
                                  << ";forearm_element_forward="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.forearm_element_forward)
                                  << ";foretwist_element_up="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.foretwist_element_up)
                                  << ";foretwist_element_forward="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.foretwist_element_forward)
                                  << ";hand_element_up="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.hand_element_up)
                                  << ";hand_element_forward="
                                  << RuntimeVectorText(
                                         applied.post_write_geometry.hand_element_forward)
                                  << ";writer=FromUpForwardPosElementWorld";
                            EmitEvent(
                                "body_arm_write_probe",
                                changed ? "changed" : "natural",
                                probe.str());
                        } else {
                            EmitEvent(
                                "body_arm_write_probe", "unavailable",
                                "frame_sequence=" + std::to_string(frame_sequence) +
                                    ";side=" + side + ";phase=after_write;writer=FromUpForwardPosElementWorld;detail=" +
                                    post_write_error);
                        }
                    }
                    if (!applied.post_write_geometry_valid ||
                        (expects_change && !changed) || !targets_reached) {
                        if (!applied.post_write_geometry_valid) {
                            write_error =
                                "post-write arm geometry could not be read: " + post_write_error;
                        } else if (expects_change && !changed) {
                            write_error =
                                "absolute world-frame writer returned without changing arm geometry";
                        } else if (!targets_reached) {
                            write_error =
                                "absolute world-frame writer did not reach the solved elbow/wrist targets";
                        }
                        g_arm_rotation_faulted = true;
                        rollback_attempted = true;
                        rollback_ok = RestoreAppliedArmRotation(
                            left,
                            applied,
                            frame_sequence,
                            "write_validation_failure");
                        write_ok = false;
                    }
                }
            } else if (body_ik_enabled && g_arm_rotation_faulted) {
                write_error = "prior element writer/restore validation failed; arm writes are fail-closed";
            }

            const bool emit_tracking_telemetry =
                observe || rollback_attempted ||
                (body_ik_enabled && write_allowed && !write_ok) ||
                (body_ik_enabled && g_arm_rotation_faulted);
            if (emit_tracking_telemetry) {
                std::ostringstream detail;
                detail << "frame_sequence=" << frame_sequence
                       << ";being_generation=" << generation
                       << ";side=" << side
                       << ";native_reload_observed="
                       << (native_reload_observed ? "true" : "false")
                       << ";native_weapon_reloading="
                       << (native_weapon_reloading ? "true" : "false")
                       << ";native_animation_owns_arms="
                       << (native_animation_owns_arms ? "true" : "false")
                       << ";continuity_rebased_world_fixed="
                       << (continuity_update.rebased_world_fixed ? "true" : "false")
                       << ";continuity_rebase_count=" << geometry_continuity.rebase_count
                       << ";head_anchor=" << RuntimeVectorText(RuntimeVector(head_joint))
                       << ";target_anchor=natural_camera_plus_physical_height"
                       << ";tracked_head=" << RuntimeVectorText(tracked_body.head.position)
                       << ";tracked_hand=" << RuntimeVectorText(controller.position)
                       << ";controller_target=" << RuntimeVectorText(target)
                       << ";shoulder=" << RuntimeVectorText(geometry.shoulder)
                       << ";elbow=" << RuntimeVectorText(geometry.elbow)
                       << ";wrist=" << RuntimeVectorText(geometry.wrist)
                       << ";upper_element_position="
                       << RuntimeVectorText(geometry.upper_element_position)
                       << ";upper_element_up=" << RuntimeVectorText(geometry.upper_element_up)
                       << ";upper_element_forward="
                       << RuntimeVectorText(geometry.upper_element_forward)
                       << ";forearm_element_position="
                       << RuntimeVectorText(geometry.forearm_element_position)
                       << ";forearm_element_up="
                       << RuntimeVectorText(geometry.forearm_element_up)
                       << ";forearm_element_forward="
                       << RuntimeVectorText(geometry.forearm_element_forward)
                       << ";foretwist_element_position="
                       << RuntimeVectorText(geometry.foretwist_element_position)
                       << ";foretwist_element_up="
                       << RuntimeVectorText(geometry.foretwist_element_up)
                       << ";foretwist_element_forward="
                       << RuntimeVectorText(geometry.foretwist_element_forward)
                       << ";hand_element_position="
                       << RuntimeVectorText(geometry.hand_element_position)
                       << ";hand_element_up=" << RuntimeVectorText(geometry.hand_element_up)
                       << ";hand_element_forward="
                       << RuntimeVectorText(geometry.hand_element_forward)
                       << ";hand_target_up=" << RuntimeVectorText(hand_target.up)
                       << ";hand_target_forward=" << RuntimeVectorText(hand_target.forward)
                       << ";elbow_target=" << RuntimeVectorText(plan.elbow_target)
                       << ";upper_target_position="
                       << RuntimeVectorText(plan.upper_arm.position)
                       << ";upper_target_up=" << RuntimeVectorText(plan.upper_arm.up)
                       << ";upper_target_forward=" << RuntimeVectorText(plan.upper_arm.forward)
                       << ";forearm_target_position="
                       << RuntimeVectorText(plan.forearm.position)
                       << ";forearm_target_up=" << RuntimeVectorText(plan.forearm.up)
                       << ";forearm_target_forward="
                       << RuntimeVectorText(plan.forearm.forward)
                       << ";upper_rotation_axis="
                       << RuntimeVectorText(rotation_plan.upper_arm.axis)
                       << ";upper_rotation_degrees=" << rotation_plan.upper_arm.angle_degrees
                       << ";upper_rotation_no_op="
                       << (rotation_plan.upper_arm.no_op ? "true" : "false")
                       << ";forearm_rotation_axis="
                       << RuntimeVectorText(rotation_plan.forearm.axis)
                       << ";forearm_rotation_degrees=" << rotation_plan.forearm.angle_degrees
                       << ";forearm_rotation_no_op="
                       << (rotation_plan.forearm.no_op ? "true" : "false")
                       << ";upper_native_axis="
                       << RuntimeVectorText(applied_rotations.upper_arm.axis)
                       << ";forearm_native_axis="
                       << RuntimeVectorText(applied_rotations.forearm.axis)
                       << ";forearm_twist_native_axis="
                       << RuntimeVectorText(applied_forearm_twist.axis)
                       << ";forearm_twist_degrees="
                       << applied_forearm_twist.angle_degrees
                       << ";forearm_twist_requested_degrees="
                       << requested_forearm_twist_degrees
                       << ";forearm_twist_limit_degrees="
                       << CoJArmControllerTwistLimitDegrees()
                       << ";forearm_twist_limited="
                       << (forearm_twist_limited ? "true" : "false")
                       << ";forearm_twist_no_op="
                       << (applied_forearm_twist.no_op ? "true" : "false")
                       << ";twist_owner=foretwist_element"
                       << ";hand_residual_source=precomputed_skinning_basis"
                       << ";hand_residual_native_axis="
                       << RuntimeVectorText(diagnostic_hand_residual.axis)
                       << ";hand_residual_degrees="
                       << diagnostic_hand_residual.angle_degrees
                       << ";hand_rotation_mode=bounded_hand_residual"
                       << ";hand_rotation_limit_degrees="
                       << CoJHandControllerResidualLimitDegrees()
                       << ";hand_residual_rejected="
                       << ((!diagnostic_hand_residual.no_op &&
                            diagnostic_hand_residual.angle_degrees >
                                CoJHandControllerResidualLimitDegrees())
                               ? "true" : "false")
                       << ";reach_write_safe="
                       << (ShouldApplyCoJArmIk(plan) ? "true" : "false")
                       << ";skinning_contract=foretwist_sibling_swing_plus_bounded_hand_residual"
                       << ";skinning_frames_reached=" << (write_ok ? "true" : "false")
                       << ";skinning_axis_error=" << skinning_axis_error
                       << ";hand_native_axis="
                       << RuntimeVectorText(applied_hand_rotation.axis)
                       << ";hand_rotation_degrees="
                       << applied_hand_rotation.angle_degrees
                       << ";hand_rotation_no_op="
                       << (applied_hand_rotation.no_op ? "true" : "false")
                       << ";rotation_axis_space=world"
                       << ";elbow_target_error=" << elbow_target_error
                       << ";wrist_target_error=" << wrist_target_error
                       << ";targets_reached=" << (targets_reached ? "true" : "false")
                       << ";hand_up_error=" << hand_up_error
                       << ";hand_forward_error=" << hand_forward_error
                       << ";hand_orientation_reached="
                       << (hand_orientation_reached ? "true" : "false")
                       << ";controller_orientation_valid=true"
                       << ";orientation_calibration_recenter_sequence="
                       << orientation_calibration.recenter_sequence
                       << ";orientation_calibration_mode="
                       << (recenter_rebase ? "preserved_displayed_rebase" : "post_ik_swing_reference")
                       << ";rotation_plan_valid="
                       << (rotation_plan.valid ? "true" : "false")
                       << ";upper_length=" << plan.upper_length
                       << ";lower_length=" << plan.lower_length
                       << ";raw_target_distance=" << plan.raw_target_distance
                       << ";effective_target_distance=" << plan.effective_target_distance
                       << ";reach_adjustment=" << plan.reach_adjustment
                       << ";reach_adjusted=" << (plan.reach_adjusted ? "true" : "false")
                       << ";reach_policy=measured_span_chain_hard_clamp"
                       << ";reach_scale=" << measured_reach_scale
                       << ";span_calibrated=" << (g_arm_span_calibration.calibrated() ? "true" : "false")
                       << ";plan_valid=" << (plan.valid ? "true" : "false")
                       << ";target_clamped=" << (plan.target_clamped ? "true" : "false")
                       << ";write_enabled=" << (body_ik_enabled ? "true" : "false")
                       << ";write_allowed=" << (write_allowed ? "true" : "false")
                       << ";write_ok=" << (write_ok ? "true" : "false")
                       << ";rollback_attempted=" << (rollback_attempted ? "true" : "false")
                       << ";rollback_ok=" << (rollback_ok ? "true" : "false")
                       << ";tracking_forward=-z_to_negative_native_forward"
                       << ";hand_orientation=calibrated_controller_delta_bounded_hand_residual"
                       << ";tracking_basis=level_recenter_minus_actor_yaw"
                       << ";basis_source=GetElementPos/GetElementLeftVector/GetElementUpVector"
                       << ";writer=FromUpForwardPosElementWorld";
                if (!native_reload_observed && !native_reload_error.empty()) {
                    detail << ";native_reload_detail=" << native_reload_error;
                }
                if (body_ik_enabled && write_allowed && plan.valid && !write_ok) {
                    detail << ";detail=" << write_error;
                } else if (body_ik_enabled && g_arm_rotation_faulted) {
                    detail << ";detail=" << write_error;
                }
                const char* result = "observed";
                if (body_ik_enabled && write_allowed) {
                    result = write_ok
                        ? "applied"
                        : (rollback_attempted && !rollback_ok ? "rollback_failed" : "write_failed");
                } else if (body_ik_enabled && g_arm_rotation_faulted) {
                    result = "write_failed";
                }
                EmitEvent("body_arm_tracking", result, detail.str());
            }
        } catch (...) {
            EmitEvent(
                "body_arm_tracking", "exception",
                "frame_sequence=" + std::to_string(frame_sequence) + ";side=" + side);
        }
    };

    update_arm(true, tracked_body.left_hand);
    update_arm(false, tracked_body.right_hand);
    if (g_arm_rotation_faulted) {
        RestoreAppliedArmRotations(frame_sequence, "fail_closed_before_render");
    }
}

struct ControllerAimFrameObservation {
    cojvr::runtime::Vec3 left_direction{};
    cojvr::runtime::Vec3 right_direction{};
    cojvr::runtime::Vec3 left_origin{};
    cojvr::runtime::Vec3 right_origin{};
    TrackedAimPoseDiagnostics left_pose{};
    TrackedAimPoseDiagnostics right_pose{};
    bool left_direction_valid = false;
    bool right_direction_valid = false;
    bool left_origin_valid = false;
    bool right_origin_valid = false;
    bool left_muzzle_verified = false;
    bool right_muzzle_verified = false;
    bool right_whip_aim_verified = false;
};

bool ReadLongGunGripGeometry(const CameraRenderStateSnapshot& natural,const float height,
    const runtime::Pose& head,const runtime::Pose& left,const runtime::Pose& right,
    const runtime::Pose& right_tip,CoJLongGunGripGeometry& geometry) noexcept {
    geometry={};CameraProbeBasis basis{};CameraProbeVector camera{};
    const auto fail=[&](const char* reason){geometry.read_failure=reason;return false;};
    if(!head.position_valid||!head.orientation_valid||!left.position_valid||!left.orientation_valid||
        !right.position_valid||!right.orientation_valid||!right_tip.orientation_valid||
        !ReadNaturalCameraFrame(natural,basis,camera))return fail("tracking_or_camera");
    basis=BuildTrackingReferenceBasis(basis.forward,basis.up,BodyYawCompensationForCurrentPlayer());
    if(!IsCameraProbeBasisRigidRightHanded(basis))return fail("tracking_basis");
    const runtime::Vec3 x{basis.right.x,basis.right.y,basis.right.z},
        u{basis.up.x,basis.up.y,basis.up.z},f{basis.forward.x,basis.forward.y,basis.forward.z};
    geometry.world_from_tracking={x,u,f};
    bool valid=false;
    geometry.dominant_grip_cm=BuildTrackedAimOrigin({camera.x,camera.y,camera.z},x,u,f,
        head.position,right.position,height,kGameUnitsPerMeter,valid);if(!valid)return fail("right_grip");
    geometry.support_grip_cm=BuildTrackedAimOrigin({camera.x,camera.y,camera.z},x,u,f,
        head.position,left.position,height,kGameUnitsPerMeter,valid);if(!valid)return fail("left_grip");
    geometry.direction=BuildTrackedAimDirection(right_tip.orientation,x,u,f,valid);if(!valid)return fail("right_aim");
    const auto up=runtime::RotateVector(right_tip.orientation,{0,1,0});
    geometry.up={x.x*up.x+u.x*up.y+f.x*up.z,x.y*up.x+u.y*up.y+f.y*up.z,x.z*up.x+u.z*up.y+f.z*up.z};
    ElementWorldBasisTarget socket{};JavaPlayerPosition muzzle{},direction{};
    const auto generation=g_java_player_bridge.being_generation();
    if(!g_java_player_bridge.TryObserveLongGunSupport(geometry.native))return fail("native_owner_or_source");
    if(!g_java_player_bridge.TryReadHandAttachment(0,socket))return fail("dominant_socket");
    if(!g_java_player_bridge.TryGetWeaponBarrel(0,muzzle,direction))return fail("barrel");
    if(generation!=g_java_player_bridge.being_generation())return fail("player_changed");
    geometry.dominant_socket_cm=socket.position;geometry.muzzle_cm=RuntimeVector(muzzle);
    geometry.muzzle_direction=RuntimeVector(direction);geometry.read_failure="none";return true;
}

struct ReloadMouthCapture {
    CoJReloadMouthPreview preview{};
    runtime::Vec3 origin{}, right{}, up{}, forward{};
};

// Sample the pinned native body and the same-frame tracked transforms before
// input dispatch. No prior display frame or grip offset can admit the release.
bool ReadReloadMouthPreview(const CameraRenderStateSnapshot& natural,float height,
    const CoJManualReloadInput& input,const runtime::Pose& left_tip,const runtime::Pose& right_tip,
    ReloadMouthCapture& out,bool need_tip) noexcept {
    out={};
    if(!CoJReloadMouthElement(input.native)||input.native.probe_status!=2)return false;
    CameraProbeBasis basis{};
    CameraProbeVector camera{};
    if(!ReadNaturalCameraFrame(natural,basis,camera))return false;
    basis=BuildTrackingReferenceBasis(basis.forward,basis.up,BodyYawCompensationForCurrentPlayer());
    if(!IsCameraProbeBasisRigidRightHanded(basis))return false;
    const runtime::Vec3 x{basis.right.x,basis.right.y,basis.right.z},
        u{basis.up.x,basis.up.y,basis.up.z},f{basis.forward.x,basis.forward.y,basis.forward.z};
    const auto grip_world=[&](const runtime::Pose& grip,bool& valid){
        return BuildTrackedAimOrigin({camera.x,camera.y,camera.z},x,u,f,input.head.position,grip.position,
            height,kGameUnitsPerMeter,valid);
    };
    const bool right=input.native.armed_hand==0;
    const auto& tip=right?right_tip:left_tip;
    const auto& support=right?input.left:input.right;
    if(!tip.orientation_valid)return false;
    bool valid=false;
    const auto grip=grip_world(right?input.right:input.left,valid);
    if(!valid)return false;
    const auto direction=BuildTrackedAimDirection(tip.orientation,x,u,f,valid);
    if(!valid)return false;
    const auto local_up=runtime::RotateVector(tip.orientation,{0,1,0});
    const runtime::Vec3 up{x.x*local_up.x+u.x*local_up.y+f.x*local_up.z,
        x.y*local_up.x+u.y*local_up.y+f.y*local_up.z,x.z*local_up.x+u.z*local_up.y+f.z*local_up.z};
    ElementWorldBasisTarget support_socket{};
    if(need_tip){
        const auto support_world=grip_world(support,valid);
        if(!valid)return false;
        support_socket=BuildTrackedHandSocketFrame(support.orientation,x,u,f,support_world);
    }
    if(!g_java_player_bridge.TryPreviewManualReloadMouths(input.native,grip,direction,up,support_socket,out.preview)||
        input.player!=g_java_player_bridge.being_generation())return false;
    out.origin={camera.x,camera.y+height,camera.z};out.right=x;out.up=u;out.forward=f;
    return true;
}

CoJReloadMouthInput ReloadMouthInput(const ReloadMouthCapture& capture,bool winchester) noexcept {
    using namespace winchester_loading_detail;
    CoJReloadMouthInput out{};
    const auto axes=[&](Vector vector){return Project(vector,Widen(capture.right),Widen(capture.up),Widen(capture.forward));};
    const auto position=[&](runtime::Vec3 p,runtime::Vec3& dest){
        const auto o=Widen(capture.origin);
        return Store(axes({(p.x-o.x)/kGameUnitsPerMeter,(p.y-o.y)/kGameUnitsPerMeter,
            (p.z-o.z)/kGameUnitsPerMeter}),dest);
    };
    if(winchester){
        const auto approach=BuildCoJWinchesterReloadApproach(capture.preview);
        out.mouth_valid=approach.mouth_valid&&position(approach.centre_cm,out.centre);
        out.tip_valid=approach.valid;out.within_capture=approach.within_capture;
        out.outside_cm=approach.outside_distance_cm;out.alignment=approach.axis_alignment;
    }else{
        const auto approach=BuildCoJSawedOffReloadApproach(capture.preview);
        out.mouth_valid=approach.mouth_valid&&position(approach.centre_cm,out.centre);
        out.tip_valid=approach.valid;out.within_capture=approach.within_capture;
    }
    return out;
}

// Compare with the independently verified render geometry at the same frame.
bool ObserveReloadMouthPreview(const CoJReloadMouthPreview& preview,const CoJManualReloadInput& input,
    std::uint64_t frame,bool release,bool release_admitted) noexcept {
    if(!preview.count||!g_reload_mouth_trace_budget.Record(input.native,release))return false;
    try{
        std::string detail="frame_sequence="+std::to_string(frame)+";pose_sequence="+std::to_string(input.sequence)+
            ";player_generation="+std::to_string(input.player)+";native_context="+std::to_string(input.context)+
            ";input_generation="+std::to_string(input.raw.input_context_generation)+
            ";weapon_id="+std::to_string(input.native.weapon_id)+";weapon_class="+input.native.weapon_class+
            ";armed_hand="+std::to_string(input.native.armed_hand)+";selected_index="+
            std::to_string(input.native.selected_index)+";release="+std::to_string(release)+
            ";grip_release_admitted="+std::to_string(release_admitted)+
            ";release_policy="+input.InsertionTargetName()+
            ";tip_valid="+std::to_string(preview.tip_cm.valid)+";clearance_proven=false;socket_admission=false";
        for(std::size_t i=0;i<preview.count;++i)
            detail+=";point"+std::to_string(i)+"_cm="+RuntimeVectorText(preview.points_cm[i]);
        if(preview.tip_cm.valid)detail+=";tip_cm="+RuntimeVectorText(preview.tip_cm.position)+
            ";tip_axis="+RuntimeVectorText(preview.tip_cm.forward);
        EmitEvent("manual_reload_mouth_preview","predicted",detail);
        return true;
    }catch(...){}
    return false;
}

const char* FingerMapResultName(JavaPlayerBridge::FingerMapResult result) noexcept {
    switch(result){
    case JavaPlayerBridge::FingerMapResult::not_requested:return "not_requested";
    case JavaPlayerBridge::FingerMapResult::unavailable:return "tracking_unavailable";
    case JavaPlayerBridge::FingerMapResult::native_rejected:return "native_rejected";
    case JavaPlayerBridge::FingerMapResult::pose_rejected:return "pose_rejected";
    case JavaPlayerBridge::FingerMapResult::applied:return "applied";
    case JavaPlayerBridge::FingerMapResult::transaction_failed:return "transaction_failed";
    }
    return "unknown";
}

enum class FingerObservationRoute { independent, manual, bimanual };

void ObserveIndependentHandFingers(int hand,std::uint64_t sequence,std::uint64_t context,
    FingerObservationRoute route,const runtime::FingerTrackingState& fingers,
    bool attempted,bool applied) noexcept {
    // The old long-gun event only covered an attached foreend. A free support
    // hand takes the ordinary path, including the reported transient index pose.
    // Observe the scoped map attempt, before any separate manual pinch; it is
    // not evidence of delivered stereo, successful restoration or visible skin.
    struct Sample {
        std::uint64_t generation=0,context=0;
        FingerObservationRoute route=FingerObservationRoute::independent;
        JavaPlayerBridge::FingerMapResult result=JavaPlayerBridge::FingerMapResult::not_requested;
        runtime::FingerTrackingQuality quality=runtime::FingerTrackingQuality::unavailable;
        bool known=false,available=false,attempted=false,applied=false;
        unsigned count=0;
    };
    static std::array<Sample,2> samples{};
    if(hand<0||hand>1||!sequence)return;
    auto& previous=samples[hand];
    if(previous.count>=240)return;
    const auto generation=g_java_player_bridge.being_generation();
    // A short-circuited invalid target must never reuse the previous map result.
    const auto result=attempted?g_java_player_bridge.finger_map_result(hand):
        JavaPlayerBridge::FingerMapResult::not_requested;
    const bool changed=!previous.known||previous.generation!=generation||previous.context!=context||
        previous.route!=route||previous.result!=result||previous.quality!=fingers.quality||
        previous.available!=fingers.available||previous.attempted!=attempted||previous.applied!=applied;
    if(!changed&&!ShouldObserveBodyFrame(sequence))return;
    ++previous.count;
    previous.generation=generation;previous.context=context;previous.route=route;previous.result=result;
    previous.quality=fingers.quality;previous.known=true;previous.available=fingers.available;
    previous.attempted=attempted;previous.applied=applied;
    try{
        std::ostringstream detail;
        detail<<"frame_sequence="<<sequence<<";player_generation="<<generation<<";context="<<context
            <<";hand="<<hand<<";route="<<(route==FingerObservationRoute::bimanual?"bimanual":
                route==FingerObservationRoute::manual?"manual":"independent")
            <<";tracking_available="<<fingers.available<<";tracking_quality="<<static_cast<int>(fingers.quality)
            <<";map_attempted="<<attempted<<";hand_applied="<<applied<<";finger_map="<<FingerMapResultName(result)
            <<";curls=";
        for(std::size_t i=0;i<fingers.curls.size();++i){if(i)detail<<',';detail<<fingers.curls[i];}
        detail<<";curl_order=thumb_index_middle_ring_pinky;stage=before_manual_pinch"
            <<";sample="<<previous.count<<";delivery=unverified;physical_acceptance=unverified";
        EmitEvent("independent_hand_fingers","observed",detail.str());
    }catch(...){}
}

bool ApplySupportedLongGun(const CameraRenderStateSnapshot& natural,const float height,
    const runtime::Pose& head,const runtime::Pose& left,const runtime::Pose& right,
    const runtime::Pose& right_tip,const runtime::FingerTrackingState& left_fingers,
    const std::uint64_t frame_sequence,const std::uint64_t context,
    ControllerAimFrameObservation& aim) noexcept {
    CoJLongGunGripGeometry geometry{};CoJLongGunGripFrame frame{};std::string error;
    g_long_gun_expected_sequence=frame_sequence;
    const auto fail=[&]() noexcept {
        FailLongGunFrame(frame_sequence);
        const bool hands=g_java_player_bridge.RestoreTrackedHands(&error);
        const bool weapon=hands&&g_java_player_bridge.RestoreTrackedWeapons(&error);
        g_long_gun_quarantined|=!hands||!weapon;
        (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
        (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
        aim.left_origin_valid=aim.right_origin_valid=aim.left_muzzle_verified=aim.right_muzzle_verified=false;
        try{EmitEvent("long_gun_grip","cancelled","frame_sequence="+std::to_string(frame_sequence)+
            ";restore_ok="+std::to_string(hands&&weapon)+";detail="+error);}catch(...){}
        return false;
    };
    if(g_long_gun_quarantined||!ReadLongGunGripGeometry(natural,height,head,left,right,right_tip,geometry))return fail();
    frame=g_long_gun_grip.Refresh(g_java_player_bridge.being_generation(),context,geometry);
    if(!frame.valid)return fail();
    ArmGeometrySample right_arm{},left_arm{};
    if(!ResolveArmElements(g_java_player_bridge.being_generation(),&error)||
        !ReadArmGeometry(false,right_arm,&error)||!ReadArmGeometry(true,left_arm,&error))return fail();
    const ElementWorldBasisTarget natural_right{right_arm.hand_element_position,right_arm.hand_element_up,right_arm.hand_element_forward,true};
    const ElementWorldBasisTarget natural_left{left_arm.hand_element_position,left_arm.hand_element_up,left_arm.hand_element_forward,true};
    ElementWorldBasisTarget tracked_right{};bool unarmed=false;
    if(!g_java_player_bridge.TryPrepareTrackedWeapon(0,geometry.dominant_socket_cm,geometry.dominant_grip_cm,
        frame.plan.muzzle_direction,frame.plan.root.up,natural_right,tracked_right,unarmed,&error)||
        !g_java_player_bridge.BindPreparedLongGunSupport(geometry.native,frame.mapped_support_frame,&error))return fail();
    // The idle-acquired mesh contact stays fixed during native cycling. Map
    // the current native socket anatomy onto that independent contact frame.
    const auto tracked_left=TransformWeaponElementFrame(geometry.native.support,frame.mapped_support_frame,natural_left);
    if(!tracked_left.valid||!g_java_player_bridge.TryApplyIndependentHand(0,natural_right,tracked_right,&error))return fail();
    const bool left_applied=g_java_player_bridge.TryApplyIndependentHand(1,natural_left,tracked_left,&error,&left_fingers);
    ObserveIndependentHandFingers(1,frame_sequence,context,FingerObservationRoute::bimanual,
        left_fingers,true,left_applied);
    if(!left_applied)return fail();
    JavaPlayerPosition muzzle{},direction{};bool active=false;
    // Both parent sockets are final before the single child-weapon commit.
    if(!g_java_player_bridge.ApplyPreparedTrackedWeapon(0,muzzle,&error)||
        !g_java_player_bridge.VerifyTrackedWeapon(0,active,&error)||!active||
        !g_java_player_bridge.TryGetWeaponBarrel(0,muzzle,direction,&error)||
        !g_java_player_bridge.TryPublishWeaponRay(0,muzzle,direction,true,&error))return fail();
    (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
    aim.right_origin=RuntimeVector(muzzle);aim.right_direction=RuntimeVector(direction);
    aim.right_origin_valid=aim.right_direction_valid=aim.right_muzzle_verified=true;
    aim.left_origin_valid=aim.left_muzzle_verified=false;
    (void)g_java_player_bridge.TrySetPerHandAimOrigin(0,muzzle);
    if(ShouldObserveBodyFrame(frame_sequence))try{
        const auto finger_result=g_java_player_bridge.finger_map_result(1);
        EmitEvent("long_gun_grip","applied",
            "frame_sequence="+std::to_string(frame_sequence)+";weapon_id="+std::to_string(geometry.native.weapon_id)+
            ";support_error_m="+std::to_string(frame.support_error_m)+
            ";left_finger_tracking="+std::to_string(left_fingers.available)+
            ";left_finger_quality="+std::to_string(static_cast<int>(left_fingers.quality))+
            ";left_finger_map="+FingerMapResultName(finger_result)+
            ";source=mesh_foreend;native_reload=true;physical_acceptance=unverified");
    }catch(...){}
    return true;
}

// Optional observations borrow only the current scoped weapon/hand transaction.
// Keep pre-native and displayed geometry separate until stereo restoration has
// succeeded. A missing current pinch never falls back to a previous frame.
void CaptureWinchesterLoadingGeometry(CoJReloadGeometrySource source,
    std::uint64_t frame,std::uint64_t generation,std::uint64_t context,
    bool physical_cartridge) noexcept {
    const unsigned slot=source==CoJReloadGeometrySource::pre_native?0U:1U;
    auto& pending=g_winchester_loading_pending[slot];pending={};
    if(generation!=g_java_player_bridge.being_generation())return;
    std::string error;
    const bool observed=g_java_player_bridge.TryObserveWinchesterLoadingSample(
        source,frame,context,physical_cartridge,pending,&error);
    if(!observed&&(g_winchester_loading_attempts<=3||g_manual_reload_geometry_event))try{
        EmitEvent("winchester_loading_capture","unavailable","frame_sequence="+std::to_string(frame)+
            ";source="+(slot==0?"pre_native":"post_overlay")+";detail="+error);
    }catch(...){}
    if(pending.player_generation!=generation)pending={};
}

void PublishWinchesterLoadingGeometry(std::uint64_t frame,std::uint64_t generation,
    std::uint64_t context,bool gameplay,bool native_restored,bool submitted,
    bool mirror_verified,bool graphics_restored,bool mesh_drawn,bool paired_preview) noexcept {
    // A half-applied transaction cannot publish even its earlier natural pose.
    const bool complete=g_winchester_loading_pending[1].valid;
    for(const auto& pending:g_winchester_loading_pending){
        const bool matching_preview=paired_preview&&pending.geometry.source==CoJReloadGeometrySource::post_overlay;
        const bool periodic=g_winchester_loading_periodic&&g_winchester_loading_samples<120;
        if(!complete||(!matching_preview&&!periodic))continue;
        const auto sample=QualifyCoJWinchesterLoadingPublication(pending,frame,generation,context,
            gameplay,native_restored,submitted,mirror_verified,graphics_restored,mesh_drawn);
        if(!sample.valid)continue;
        try {
            const auto& g=sample.geometry;const auto& n=sample.native;
            std::string detail="schema=1;frame_sequence="+std::to_string(frame)+
                ";player_generation="+std::to_string(generation)+";native_context="+std::to_string(context)+
                ";weapon_id="+std::to_string(n.weapon_id)+";weapon_class="+n.weapon_class+
                ";armed_hand=0;source="+(g.source==CoJReloadGeometrySource::pre_native?
                    std::string("pre_native"):std::string("post_overlay"))+
                ";units=cm;native_status="+std::to_string(n.probe_status)+
                ";loaded="+std::to_string(n.ammo_readback)+";reserve="+std::to_string(n.reserve_readback)+
                ";native_phase_stable=1;owner_qualified=1;native_restored=1;pair_verified=1"
                ";socket_admission=false;gate_clearance=unverified;interaction_enabled=false";
            for(unsigned h=0;h<2;++h){
                const std::string suffix=h==0?"_right":"_left";
                detail+=";native_states"+suffix+"=";
                for(unsigned i=0;i<4;++i)detail+=(i?",":"")+std::to_string(n.states[h][i]);
                detail+=";animation_id"+suffix+"="+std::to_string(n.animation_id[h])+
                    ";native_time"+suffix+"="+std::to_string(n.current_time[h])+
                    ";start_time"+suffix+"="+std::to_string(n.start_time[h])+
                    ";play_time"+suffix+"="+std::to_string(n.play_time[h])+
                    ";duration"+suffix+"="+std::to_string(n.duration[h]);
            }
            const auto append_frame=[&](const char* name,const ElementWorldBasisTarget& f){
                detail+=";"+std::string(name)+"="+RuntimeVectorText(f.position)+
                    ";"+name+"_up="+RuntimeVectorText(f.up)+
                    ";"+name+"_forward="+RuntimeVectorText(f.forward);
            };
            append_frame("root",g.root);append_frame("body",g.body);append_frame("loader",g.loader);
            append_frame("holder",g.holder);append_frame("barrel",g.barrel);
            for(unsigned i=0;i<g.lip.size();++i)
                detail+=";lip"+std::to_string(i)+"="+RuntimeVectorText(g.lip[i]);
            detail+=";tip_valid="+std::to_string(sample.tip.valid)+
                ";tip_source="+(sample.tip.valid?std::string("queued_rifle_mesh"):std::string("unavailable"));
            if(sample.tip.valid){
                append_frame("tip",sample.tip);
                const auto& t=sample.tip_observation;
                detail+=";tip_body_local="+RuntimeVectorText(t.body_local_tip)+
                    ";tip_axis_body_local="+RuntimeVectorText(t.body_local_axis)+
                    ";tip_plane_cm="+std::to_string(t.plane_distance_cm)+
                    ";tip_edge_cm="+std::to_string(t.edge_distance_cm)+
                    ";tip_projected_inside="+std::to_string(t.projected_inside);
            }
            EmitEvent("winchester_loading_geometry","observed",detail);
            if(periodic)++g_winchester_loading_samples;
        }catch(...){} // Diagnostics cannot retain or prevent native restoration.
    }
    g_winchester_loading_pending={};
}

// Both spatial mouths follow the currently animated GunBarrel. They are
// intentionally not labelled as native ammo indices until that mapping is proven.
void CaptureRemingtonLoadingGeometry(int hand,CoJReloadGeometrySource source,
    std::uint64_t frame,std::uint64_t generation,std::uint64_t context,int retained_index,
    bool physical_cartridge) noexcept {
    auto& pending=g_remington_loading_pending[hand][source==CoJReloadGeometrySource::pre_native?0:1];
    pending={};
    if(generation!=g_java_player_bridge.being_generation())return;
    (void)g_java_player_bridge.TryObserveRemingtonLoadingSample(hand,source,frame,context,
        retained_index,physical_cartridge,pending);
    if(pending.player_generation!=generation)pending={};
}
void PublishRemingtonLoadingGeometry(std::uint64_t frame,std::uint64_t generation,
    std::uint64_t context,bool gameplay,bool native_restored,bool submitted,
    bool mirror_verified,bool graphics_restored,bool mesh_drawn,bool paired_preview) noexcept {
    for(const auto& hand:g_remington_loading_pending)for(const auto& pending:hand){
        const bool matching_preview=paired_preview&&pending.geometry.source==CoJReloadGeometrySource::post_overlay;
        const bool periodic=g_remington_loading_periodic&&g_remington_loading_samples<120;
        if(!hand[1].valid||(!matching_preview&&!periodic))continue;
        const auto sample=QualifyCoJRemingtonLoadingPublication(pending,frame,generation,context,
            gameplay,native_restored,submitted,mirror_verified,graphics_restored,mesh_drawn);
        if(!sample.valid)continue;
        try {
            const auto& g=sample.geometry;const auto& n=sample.native;
            std::string detail="schema=1;frame_sequence="+std::to_string(frame)+
                ";player_generation="+std::to_string(generation)+";native_context="+std::to_string(context)+
                ";weapon_id="+std::to_string(n.weapon_id)+";weapon_class="+n.weapon_class+
                ";armed_hand="+std::to_string(n.armed_hand)+";source="+
                (g.source==CoJReloadGeometrySource::pre_native?"pre_native":"post_overlay")+
                ";units=cm;native_status="+std::to_string(n.probe_status)+
                ";selected_index="+std::to_string(n.selected_index)+
                ";loaded0="+std::to_string(n.loaded[0])+";loaded1="+std::to_string(n.loaded[1])+
                ";reserve="+std::to_string(n.reserve_readback)+
                ";native_phase_stable=1;owner_qualified=1;native_restored=1;pair_verified=1"
                ";mouth_order=barrel_plus_x_minus_x;ammo_slot_mapping=unverified"
                ";socket_admission=false;gate_clearance=unverified;interaction_enabled=false";
            const auto append=[&](const char* name,const ElementWorldBasisTarget& f){
                detail+=";"+std::string(name)+"="+RuntimeVectorText(f.position)+
                    ";"+name+"_up="+RuntimeVectorText(f.up)+";"+name+"_forward="+RuntimeVectorText(f.forward);
            };
            append("root",g.root);append("body",g.body);append("lock",g.lock);
            append("holder",g.holder);append("barrel",g.barrel);
            append("mouth_plus_x",g.mouths[0]);append("mouth_minus_x",g.mouths[1]);
            for(unsigned h=0;h<2;++h){
                const auto suffix=h==0?std::string("_right"):std::string("_left");
                detail+=";native_states"+suffix+"=";
                for(unsigned i=0;i<4;++i)detail+=(i?",":"")+std::to_string(n.states[h][i]);
                detail+=";animation_id"+suffix+"="+std::to_string(n.animation_id[h])+
                    ";native_time"+suffix+"="+std::to_string(n.current_time[h])+
                    ";start_time"+suffix+"="+std::to_string(n.start_time[h])+
                    ";play_time"+suffix+"="+std::to_string(n.play_time[h])+
                    ";duration"+suffix+"="+std::to_string(n.duration[h]);
            }
            detail+=";tip_valid="+std::to_string(sample.tip.valid)+";tip_source="+
                (sample.tip.valid?"queued_shotgun_mesh":"unavailable");
            if(sample.tip.valid)append("tip",sample.tip);
            EmitEvent("remington_loading_geometry","observed",detail);
            if(periodic)++g_remington_loading_samples;
        }catch(...){}
    }
    g_remington_loading_pending={};
}

struct SchofieldGuideCapture {
    CoJLoadingMouthGuideFrame frame{};
    CoJReloadGeometrySnapshot geometry{};
    CoJReloadTraceSnapshot native{};
    bool paired=false;
};

struct SchofieldEjectionCapture {
    runtime::Pose origin{};
    runtime::Vec3 outward{};
    std::uint64_t start_ms=0,owner_token=0;
    unsigned rounds=0;
};
SchofieldEjectionCapture g_schofield_ejection{};

SchofieldEjectionCapture CaptureSchofieldEjection(const SchofieldGuideCapture& guide,
    std::uint64_t now,std::uint64_t owner_token,unsigned rounds) noexcept {
    const auto& f=guide.frame;
    const auto& drum=guide.geometry.drum;
    using namespace winchester_loading_detail;
    if(!f.allowed||!guide.geometry.valid||guide.geometry.model!=CoJReloadModel::schofield||
        !Rigid(drum)||!now||!owner_token||rounds<1||rounds>6)return {};
    const auto axis=Widen(drum.forward);
    const auto x=Widen(f.right),y=Widen(f.up),z=Widen(f.forward);
    const Vector centre{(drum.position.x-f.origin_cm.x+kCoJSchofieldRearFaceCm*axis.x)*.01,
        (drum.position.y-f.origin_cm.y+kCoJSchofieldRearFaceCm*axis.y)*.01,
        (drum.position.z-f.origin_cm.z+kCoJSchofieldRearFaceCm*axis.z)*.01};
    SchofieldEjectionCapture result{};
    if(!Store(Project(centre,x,y,z),result.origin.position)||
        !Store(Project(axis,x,y,z),result.outward))return {};
    result.origin.position_valid=result.origin.orientation_valid=true;
    result.start_ms=now;result.owner_token=owner_token;result.rounds=rounds;
    return result;
}

bool ApplyTrackedWeapons(
    const CameraRenderStateSnapshot& natural,
    const float height_correction,
    const cojvr::runtime::Pose& head,
    const cojvr::runtime::Pose& left_grip,
    const cojvr::runtime::Pose& right_grip,
    const cojvr::runtime::Pose& left_tip,
    const cojvr::runtime::Pose& right_tip,
    const std::uint64_t frame_sequence,
    ControllerAimFrameObservation& aim,
    const bool independent_hands,
    const runtime::FingerTrackingState& left_fingers,
    const runtime::FingerTrackingState& right_fingers,
    const bool manual_presentation=false,
    const std::uint64_t native_context=0,
    const bool publish_gameplay_rays=true,
    const int cartridge_hand=-1,
    const char* manual_weapon_class=nullptr,
    SchofieldGuideCapture* schofield=nullptr,
    const int retained_cartridge_index=-1,
    const CoJReloadTraceSnapshot* paired_mouth_preview=nullptr) noexcept {
    g_winchester_loading_pending={};
    g_remington_loading_pending={};
    g_winchester_loading_periodic=false;
    g_remington_loading_periodic=false;
    g_reload_cartridge_anchors={};
    g_reload_finger_observations={};
    g_reload_skin_pad_gaps_cm={};
    g_reload_skin_mesh_proximities={};
    g_reload_finger_observation_sequence=frame_sequence;
    if(g_long_gun_grip.attached()&&publish_gameplay_rays){
        if(!independent_hands||manual_presentation){FailLongGunFrame(frame_sequence);return false;}
        return ApplySupportedLongGun(natural,height_correction,head,left_grip,right_grip,right_tip,left_fingers,
            frame_sequence,native_context,aim);
    }
    CameraProbeBasis basis{};
    CameraProbeVector camera{};
    if (!ReadNaturalCameraFrame(natural, basis, camera)) return false;
    basis = BuildTrackingReferenceBasis(basis.forward, basis.up, BodyYawCompensationForCurrentPlayer());
    if (!IsCameraProbeBasisRigidRightHanded(basis)) return false;
    bool reloading = false;
    if (!g_java_player_bridge.TryGetWeaponReloading(reloading) || (reloading&&!manual_presentation)) return false;
    unsigned mapped_hands=0;bool mapped_weapon=false;
    const auto generation=g_java_player_bridge.being_generation();
    const bool winchester_loading=manual_presentation&&manual_weapon_class&&
        (!std::strcmp(manual_weapon_class,"WeaponRifleWinchester")||!std::strcmp(manual_weapon_class,"WeaponRifleWinchesterScope"));
    g_winchester_loading_periodic=winchester_loading&&g_manual_reload_geometry_logging_enabled&&
        g_winchester_loading_samples<120&&g_winchester_loading_attempts<120&&
        (ShouldObserveBodyFrame(frame_sequence)||g_manual_reload_geometry_event);
    if(g_winchester_loading_periodic)++g_winchester_loading_attempts;
    const bool observe_winchester_loading=g_winchester_loading_periodic||(winchester_loading&&paired_mouth_preview);
    const bool remington_loading=manual_presentation&&manual_weapon_class&&
        (!std::strcmp(manual_weapon_class,"WeaponRifleRemington")||!std::strcmp(manual_weapon_class,"WeaponRifleRemingtonSawOff"));
    g_remington_loading_periodic=remington_loading&&g_manual_reload_geometry_logging_enabled&&
        g_remington_loading_samples<120&&g_remington_loading_attempts<120&&
        (ShouldObserveBodyFrame(frame_sequence)||g_manual_reload_geometry_event);
    if(g_remington_loading_periodic)++g_remington_loading_attempts;
    const bool observe_remington_loading=g_remington_loading_periodic||(remington_loading&&paired_mouth_preview);
    const auto observe_remington_index=[&](int hand) noexcept {
        if(paired_mouth_preview&&paired_mouth_preview->armed_hand==hand)
            return paired_mouth_preview->selected_index;
        return cartridge_hand==1-hand?retained_cartridge_index:-1;
    };
    bool boxing_selected=false;
    std::uint32_t boxing_owner=0;
    const bool boxing_pose=independent_hands&&
        g_java_player_bridge.TryObservePhysicalBoxing(boxing_selected,boxing_owner)&&boxing_selected&&boxing_owner;
    for (int hand = 0; hand < 2; ++hand) {
        const bool left = hand == 1;
        const auto& grip = left ? left_grip : right_grip;
        const auto& tip = left ? left_tip : right_tip;
        auto& origin = left ? aim.left_origin : aim.right_origin;
        auto& origin_valid = left ? aim.left_origin_valid : aim.right_origin_valid;
        const auto direction = left ? aim.left_direction : aim.right_direction;
        const bool direction_valid = left ? aim.left_direction_valid : aim.right_direction_valid;
        if (!grip.position_valid || !grip.orientation_valid || !tip.orientation_valid || !direction_valid) continue;
        bool mapped = false;
        const auto grip_world = BuildTrackedAimOrigin(
            {camera.x, camera.y, camera.z},
            {basis.right.x, basis.right.y, basis.right.z},
            {basis.up.x, basis.up.y, basis.up.z},
            {basis.forward.x, basis.forward.y, basis.forward.z},
            head.position, grip.position, height_correction, kGameUnitsPerMeter, mapped);
        if (!mapped) continue;
        const auto local_up = cojvr::runtime::RotateVector(tip.orientation, {0, 1, 0});
        const cojvr::runtime::Vec3 weapon_up{
            basis.right.x*local_up.x + basis.up.x*local_up.y + basis.forward.x*local_up.z,
            basis.right.y*local_up.x + basis.up.y*local_up.y + basis.forward.y*local_up.z,
            basis.right.z*local_up.x + basis.up.z*local_up.y + basis.forward.z*local_up.z};
        ArmGeometrySample arm{};
        std::string error;
        if (!ResolveArmElements(generation,&error) || !ReadArmGeometry(left, arm, &error)) continue;
        const ElementWorldBasisTarget natural_hand{
            arm.hand_element_position,arm.hand_element_up,arm.hand_element_forward,true};
        ElementWorldBasisTarget hand_target{};
        JavaPlayerPosition muzzle{};
        bool applied=false;
        bool whip_published=false;
        bool hand_applied=!independent_hands;
        if (independent_hands) {
            ElementWorldBasisTarget socket{};
            ElementWorldBasisTarget target_socket{};
            if (!g_java_player_bridge.TryReadHandAttachment(hand,socket,&error)) continue;
            bool unarmed_hand=boxing_pose;
            const bool prepared=!boxing_pose&&g_java_player_bridge.TryPrepareTrackedWeapon(
                hand,socket.position,grip_world,direction,weapon_up,natural_hand,hand_target,unarmed_hand,&error);
            const bool observe_reload_geometry=manual_presentation &&
                g_manual_reload_geometry_logging_enabled &&
                (ShouldObserveBodyFrame(frame_sequence)||g_manual_reload_geometry_event);
            const auto emit_reload_geometry=[&](CoJReloadGeometrySource source) {
                const bool ready_candidate=source==CoJReloadGeometrySource::pre_native &&
                    !manual_presentation && !reloading &&
                    g_manual_reload_geometry_logging_enabled &&
                    g_manual_reload.phase()==CoJManualReloadPhase::ready &&
                    generation>0 && (native_context&1U)!=0;
                CoJReloadTraceSnapshot native_ready{};
                bool ready_valid=false;
                if(ready_candidate && g_java_player_bridge.TryObserveReloadTrace(native_ready,true) &&
                    native_ready.valid && native_ready.probe_valid && !native_ready.reloading &&
                    (native_ready.probe_status==0 || native_ready.probe_status==4) &&
                    native_ready.weapon_id>0 && native_ready.armed_hand==hand){
                    auto& ref=g_reload_ready_geometry_reference;
                    if(ref.player!=generation || ref.context!=native_context ||
                        ref.weapon!=native_ready.weapon_id || ref.hand!=hand){
                        ref={generation,native_context,native_ready.weapon_id,hand,0,false};
                    }
                    ready_valid=!ref.emitted && ref.attempts<3;
                }
                if(!observe_reload_geometry && !ready_valid)return;
                try {
                    // A displayed-port ranking needs an independently sampled
                    // native weapon/hand owner on both sides of the JNI read.
                    // It never affects the existing grip-zone reload gesture.
                    const bool probe_candidate=source==CoJReloadGeometrySource::post_overlay &&
                        manual_presentation && generation>0 && (native_context&1U)!=0;
                    CoJReloadTraceSnapshot probe_before{}, probe_after{};
                    const bool probe_before_valid=probe_candidate &&
                        g_java_player_bridge.TryObserveReloadTrace(probe_before,true) &&
                        probe_before.valid && probe_before.probe_valid &&
                        probe_before.weapon_id>0 && probe_before.armed_hand==hand;
                    CoJReloadGeometrySnapshot geometry{};
                    std::string geometry_error;
                    if(ready_valid)++g_reload_ready_geometry_reference.attempts;
                    if(!g_java_player_bridge.TryObserveReloadGeometry(hand,geometry,source,&geometry_error))return;
                    const bool probe_owner_qualified=probe_before_valid &&
                        g_java_player_bridge.TryObserveReloadTrace(probe_after,true) &&
                        probe_after.valid && probe_after.probe_valid &&
                        probe_after.weapon_id==probe_before.weapon_id &&
                        probe_after.armed_hand==probe_before.armed_hand &&
                        probe_after.probe_status==probe_before.probe_status;
                    if(ready_valid){
                        CoJReloadTraceSnapshot confirmed{};
                        if(!g_java_player_bridge.TryObserveReloadTrace(confirmed,true) ||
                            !confirmed.valid || !confirmed.probe_valid || confirmed.reloading ||
                            confirmed.probe_status!=native_ready.probe_status ||
                            confirmed.weapon_id!=native_ready.weapon_id ||
                            confirmed.armed_hand!=native_ready.armed_hand)return;
                    }
                    const auto vector=[](const runtime::Vec3 v){return RuntimeVectorText(v);};
                    std::string detail="frame_sequence="+std::to_string(frame_sequence)+
                        ";hand="+std::to_string(hand)+";manual_session="+std::to_string(!ready_valid)+";source="+
                        (source==CoJReloadGeometrySource::pre_native?"pre_native":"post_overlay")+
                        ";hand_owner="+(source==CoJReloadGeometrySource::pre_native?
                            "pre_overlay_unverified":"vr_scoped_applied")+
                        ";mechanics_owner=native;units=cm;gate_clearance=unverified;interaction_enabled=false;model="+
                        (geometry.model==CoJReloadModel::peacemaker?"peacemaker":
                            geometry.model==CoJReloadModel::schofield?"schofield":"frontier")+
                        ";native_drum_phase_deg="+std::to_string(geometry.native_drum_phase_degrees)+
                        ";native_phase_stable=1"+
                        ";root="+vector(geometry.root.position)+
                        ";root_up="+vector(geometry.root.up)+
                        ";root_forward="+vector(geometry.root.forward)+
                        ";barrel="+vector(geometry.barrel.position)+
                        ";barrel_up="+vector(geometry.barrel.up)+
                        ";barrel_forward="+vector(geometry.barrel.forward)+
                        ";drum="+vector(geometry.drum.position)+
                        ";drum_up="+vector(geometry.drum.up)+
                        ";gate="+vector(geometry.gate.position)+
                        ";gate_up="+vector(geometry.gate.up)+
                        ";gate_forward="+vector(geometry.gate.forward)+
                        ";inward="+vector(geometry.drum.forward)+
                        ";gate_root="+vector(geometry.gate_root.position)+
                        ";gate_root_up="+vector(geometry.gate_root.up)+
                        ";drum_root="+vector(geometry.drum_root.position)+
                        ";drum_root_up="+vector(geometry.drum_root.up)+
                        ";gate_barrel="+vector(geometry.gate_barrel.position)+
                        ";drum_barrel="+vector(geometry.drum_barrel.position);
                    if(ready_valid){
                        detail+=";reference_pose=1;phase=ready;native_status="+std::to_string(native_ready.probe_status)+
                            ";native_observation_valid=1;native_probe_valid=1;native_reloading=0;context_allowed=1"+
                            std::string(";player_generation=")+std::to_string(generation)+
                            ";native_context="+std::to_string(native_context)+
                            ";weapon_id="+std::to_string(native_ready.weapon_id)+
                            ";armed_hand="+std::to_string(hand);
                    }
                    if(source==CoJReloadGeometrySource::post_overlay){
                        for(std::size_t i=0;i<geometry.mouths.size();++i)
                            detail+=";mouth"+std::to_string(i)+"="+vector(geometry.mouths[i].position);
                        if(const auto mask=CoJSchofieldEmptyMask(geometry.schofield_loaded)){
                            detail+=";schofield_loaded="+std::to_string(geometry.schofield_loaded)+
                                ";schofield_display_empty_mask="+std::to_string(*mask);
                        }
                    }
                    if(source==CoJReloadGeometrySource::post_overlay &&
                        geometry.model!=CoJReloadModel::schofield){
                        const auto port=RankCoJReloadGatePivotMouths(geometry,probe_owner_qualified);
                        detail+=";port_reference=gate_element_origin_unverified"
                            ";port_owner_qualified="+std::to_string(probe_owner_qualified)+
                            ";port_rank="+(port.status==CoJReloadPortRankStatus::pivot_only?"pivot_only":
                                port.status==CoJReloadPortRankStatus::ambiguous?"ambiguous":"invalid")+
                            ";port_nearest_mouth="+std::to_string(port.nearest_mouth)+
                            ";port_nearest_cm="+std::to_string(port.nearest_distance_cm)+
                            ";port_runner_up_cm="+std::to_string(port.runner_up_distance_cm)+
                            ";port_separation_cm="+std::to_string(port.separation_cm)+
                            ";port_axial_cm="+std::to_string(port.axial_offset_cm)+
                            ";port_radial_cm="+std::to_string(port.radial_offset_cm)+
                            ";gate_open_confirmed=false;socket_admission=false";
                    }
                    EmitEvent("manual_reload_geometry","observed",detail);
                    if(ready_valid)g_reload_ready_geometry_reference.emitted=true;
                }catch(...) {} // Observation is optional; the scoped restore remains authoritative.
            };
            // Capture the natural weapon before even the parent hand is written.
            if(prepared)emit_reload_geometry(CoJReloadGeometrySource::pre_native);
            if(prepared&&hand==0&&observe_winchester_loading)
                CaptureWinchesterLoadingGeometry(CoJReloadGeometrySource::pre_native,
                    frame_sequence,generation,native_context,false);
            if(prepared&&observe_remington_loading)
                CaptureRemingtonLoadingGeometry(hand,CoJReloadGeometrySource::pre_native,
                    frame_sequence,generation,native_context,observe_remington_index(hand),false);
            if (!prepared && unarmed_hand) {
                // The authored left/right holding socket defines the anatomical
                // grip basis; no arbitrary initial animated/controller pose fit.
                target_socket=BuildTrackedHandSocketFrame(grip.orientation,
                    {basis.right.x,basis.right.y,basis.right.z},
                    {basis.up.x,basis.up.y,basis.up.z},
                    {basis.forward.x,basis.forward.y,basis.forward.z},grip_world);
                hand_target=TransformWeaponElementFrame(socket,target_socket,natural_hand);
            }
            hand_applied=hand_target.valid && g_java_player_bridge.TryApplyIndependentHand(
                hand,natural_hand,hand_target,&error,left?&left_fingers:&right_fingers);
            ObserveIndependentHandFingers(hand,frame_sequence,native_context,
                manual_presentation?FingerObservationRoute::manual:FingerObservationRoute::independent,
                left?left_fingers:right_fingers,hand_target.valid,hand_applied);
            if(manual_presentation&&hand_applied&&hand==cartridge_hand){
                ElementWorldBasisTarget anchor{};
                float skin_gap_cm=0.F;
                const bool sample_geometry=g_manual_reload_geometry_logging_enabled&&
                    !g_reload_cartridge_last_visible;
                CoJReloadSkinMeshProximity proximity{};
                if(g_java_player_bridge.TryReadReloadPinchFrame(hand,anchor,&skin_gap_cm,
                    sample_geometry?&proximity:nullptr)){
                    g_reload_skin_pad_gaps_cm[hand]=skin_gap_cm;
                    if(sample_geometry)g_reload_skin_mesh_proximities[hand]=proximity;
                    g_reload_cartridge_anchors[hand]=BuildCoJReloadCartridgePose(anchor,grip,grip_world,
                        {basis.right.x,basis.right.y,basis.right.z},
                        {basis.up.x,basis.up.y,basis.up.z},{basis.forward.x,basis.forward.y,basis.forward.z});
                    // Snapshot before restoration, only for the next pickup
                    // event. No native pose/time setter or additional write.
                    if(g_manual_reload_geometry_logging_enabled&&!g_reload_cartridge_last_visible)
                        (void)g_java_player_bridge.TryReadReloadFingerObservation(hand,g_reload_finger_observations[hand]);
                }
            }
            if(ShouldObserveBodyFrame(frame_sequence)){
                try{EmitEvent("controller_finger_animation",g_java_player_bridge.finger_animation_active(hand)?"applied":"native",
                    "frame_sequence="+std::to_string(frame_sequence)+";hand="+std::to_string(hand)+
                    ";range=authored_rest_to_fist;transaction=independent_hand;visual_acceptance=unverified");}catch(...){}
            }
            if (hand_applied && prepared) {
                // The native attachment owns the child weapon. Commit its world
                // frames only once every parent hand/socket frame is final.
                applied=g_java_player_bridge.ApplyPreparedTrackedWeapon(hand,muzzle,&error);
                if(applied)emit_reload_geometry(CoJReloadGeometrySource::post_overlay);
                if(applied&&schofield&&hand==schofield->frame.armed_hand){
                    auto& guide=schofield->frame;
                    CoJReloadTraceSnapshot sampled{};
                    if(g_java_player_bridge.TryObserveReloadTrace(sampled,true,-1,schofield->paired?hand:-1,true)&&
                        sampled.weapon_id==guide.weapon&&sampled.armed_hand==hand&&
                        sampled.probe_status==2&&
                        g_java_player_bridge.TryObserveReloadGeometry(hand,schofield->geometry,
                            CoJReloadGeometrySource::post_overlay)&&
                        g_java_player_bridge.being_generation()==generation){
                        schofield->native=sampled;
                        guide.head=head;
                        guide.origin_cm={camera.x,camera.y+height_correction,camera.z};
                        guide.right={basis.right.x,basis.right.y,basis.right.z};
                        guide.up={basis.up.x,basis.up.y,basis.up.z};
                        guide.forward={basis.forward.x,basis.forward.y,basis.forward.z};
                        guide.allowed=true;
                    }
                }
            }
            bool whip=false;
            if (publish_gameplay_rays && hand==0 && hand_applied && !prepared &&
                g_java_player_bridge.TryGetActiveWhip(hand,whip,&error) && whip) {
                whip_published=g_java_player_bridge.TryPublishTrackedWhip(hand,target_socket,&error) &&
                    g_java_player_bridge.TryPublishWeaponRay(hand,JavaVector(grip_world),JavaVector(direction),true,&error);
                if (whip_published) {
                    origin=grip_world;origin_valid=true;aim.right_whip_aim_verified=true;
                    (void)g_java_player_bridge.TrySetPerHandAimOrigin(hand,JavaVector(grip_world));
                } else {
                    (void)g_java_player_bridge.TryPublishWeaponRay(hand,{}, {},false);
                }
                if (ShouldObserveBodyFrame(frame_sequence) || !whip_published) {
                    EmitEvent("controller_whip_tracking",whip_published ? "published" : "unavailable",
                        "frame_sequence="+std::to_string(frame_sequence)+
                        ";holding_socket=tracked;physics_owner=native_AdditionalSynchro;forced_update=false;barrel=false;detail="+error);
                }
            }
            if (!hand_applied || (prepared && !applied)) {
                if (g_java_player_bridge.RestoreTrackedHands(&error)) {
                    (void)g_java_player_bridge.RestoreTrackedWeapons(&error);
                }
                (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
                (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
                aim.left_origin_valid=aim.right_origin_valid=false;
                aim.left_muzzle_verified=aim.right_muzzle_verified=false;
                aim.right_whip_aim_verified=false;
                EmitEvent("body_hand_tracking","unavailable",
                    "frame_sequence="+std::to_string(frame_sequence)+";detail="+error);
                return false;
            }
            if (ShouldObserveBodyFrame(frame_sequence)) {
                std::ostringstream detail;
                detail << "frame_sequence=" << frame_sequence << ";side=" << (left ? "left" : "right")
                       << ";presentation=independent_native_hands;reach_scale=1;upper_arm_write=false"
                       << ";rigid_elements=20;reference=authored_hand_socket"
                       << ";player_generation=" << generation
                       << ";pose_route=" << (prepared ? "weapon" : boxing_pose ? "boxing" : "free")
                       << ";manual_reload=" << (manual_presentation ? "true" : "false")
                       << ";natural_socket_up=" << RuntimeVectorText(socket.up)
                       << ";natural_socket_forward=" << RuntimeVectorText(socket.forward)
                       << ";natural_wrist_up=" << RuntimeVectorText(natural_hand.up)
                       << ";natural_wrist_forward=" << RuntimeVectorText(natural_hand.forward)
                       << ";target_wrist_up=" << RuntimeVectorText(hand_target.up)
                       << ";target_wrist_forward=" << RuntimeVectorText(hand_target.forward)
                       << ";basis_space=game_world;detail=" << error;
                EmitEvent("body_hand_tracking", "applied", detail.str());
            }
        } else {
            applied=g_java_player_bridge.TryApplyTrackedWeapon(
                hand,arm.wrist,grip_world,direction,weapon_up,muzzle,&error);
        }
        const bool visual_only=applied&&g_java_player_bridge.TrackedWeaponVisualOnly(hand);
        const bool published = publish_gameplay_rays && applied && hand_applied && !visual_only && g_java_player_bridge.TryPublishWeaponRay(
            hand, muzzle, JavaVector(direction), true, &error);
        if(hand_applied)mapped_hands|=1U<<hand;
        mapped_weapon|=published||visual_only;
        if (published) {
            origin = RuntimeVector(muzzle);
            origin_valid = true;
            (left ? aim.left_muzzle_verified : aim.right_muzzle_verified) = true;
            (void)g_java_player_bridge.TrySetPerHandAimOrigin(hand, muzzle);
        }
        if (!whip_published && (ShouldObserveBodyFrame(frame_sequence) ||
            (publish_gameplay_rays && applied && !published&&!visual_only))) {
            try {
                EmitEvent("controller_weapon_tracking", published ? "applied" :
                    visual_only||(!publish_gameplay_rays&&applied) ? "visual_only" : "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                    ";side=" + (left ? "left" : "right") +
                    ";grip=" + RuntimeVectorText(grip_world) +
                    ";muzzle=" + RuntimeVectorText(RuntimeVector(muzzle)) +
                    ";direction=" + RuntimeVectorText(direction) +
                    ";writer=FromUpForwardPosElementWorld;origin_owner=per_hand_shot_consumer;detail=" + error);
            } catch (...) {}
        }
    }
    const bool mapped=mapped_hands==3U&&(!publish_gameplay_rays||mapped_weapon);
    if(mapped&&observe_winchester_loading)
        CaptureWinchesterLoadingGeometry(CoJReloadGeometrySource::post_overlay,
            frame_sequence,generation,native_context,cartridge_hand==1);
    if(mapped&&observe_remington_loading)for(int hand=0;hand<2;++hand)
        if(g_remington_loading_pending[hand][0].valid)
            CaptureRemingtonLoadingGeometry(hand,CoJReloadGeometrySource::post_overlay,
                frame_sequence,generation,native_context,observe_remington_index(hand),
                cartridge_hand==1-hand&&retained_cartridge_index>=0);
    return mapped;
}

float UpdatePhysicalViewHeight(
    const CameraRenderStateSnapshot& natural_render_state,
    const bool input_active, const float tracked_head_y_m, const bool physical_crouch,
    const bool controller_crouch, const bool recentered,
    const bool mounted_available, const bool mounted,
    const std::uint64_t frame_sequence) noexcept {
    const auto observed_generation = g_java_player_bridge.being_generation();
    const bool same_owner = observed_generation != 0 &&
        observed_generation == g_physical_view_height_generation;
    if (!mounted_available || mounted) {
        (void)g_physical_view_height_state.RevalidateCorrection(
            0, same_owner, mounted_available, mounted);
        if (!same_owner || (mounted_available && mounted))
            g_physical_view_height_generation = 0;
        return 0;
    }
    CameraProbeBasis basis{};
    CameraProbeVector camera_position{};
    JavaPlayerPosition actor{};
    if (!input_active || !ReadNaturalCameraFrame(
            natural_render_state, basis, camera_position) ||
        !g_java_player_bridge.Refresh() || !g_java_player_bridge.TryGetPosition(actor)) {
        g_physical_view_height_state.Reset();
        g_physical_view_height_generation = 0;
        return 0;
    }
    const auto generation = g_java_player_bridge.being_generation();
    const float correction = g_physical_view_height_state.Update(
        camera_position.y, actor.y, tracked_head_y_m * kGameUnitsPerMeter, physical_crouch, controller_crouch,
        recentered || generation != g_physical_view_height_generation);
    g_physical_view_height_generation = generation;
    if (ShouldObserveBodyFrame(frame_sequence)) {
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";physical_crouch=" << (physical_crouch ? "true" : "false")
                   << ";controller_crouch=" << (controller_crouch ? "true" : "false")
                   << ";native_camera_y=" << camera_position.y
                   << ";actor_y=" << actor.y
                   << ";tracked_head_y_m=" << tracked_head_y_m
                   << ";native_height_correction=" << correction
                   << ";height_owner=physical_hmd;actor_write=false";
            EmitEvent("physical_view_height", "observed", detail.str());
        } catch (...) {
        }
    }
    return correction;
}

void UpdateControllerAim(
    const CameraRenderStateSnapshot& natural_render_state,
    const cojvr::runtime::Pose& relative_head_pose,
    const float physical_view_correction,
    const cojvr::runtime::Pose& left_grip,
    const cojvr::runtime::Pose& right_grip,
    const cojvr::runtime::Pose& left_aim,
    const cojvr::runtime::Pose& right_aim,
    const bool input_active,
    const std::uint64_t frame_sequence,
    ControllerAimFrameObservation& observation) noexcept {
    constexpr int kRightHand = 0;
    constexpr int kLeftHand = 1;
    observation = {};
    if (!input_active) {
        return;
    }
    try {
        CameraProbeBasis basis{};
        CameraProbeVector camera_position{};
        if (!ReadNaturalCameraFrame(natural_render_state, basis, camera_position)) {
            if (ShouldObserveBodyFrame(frame_sequence)) {
                EmitEvent(
                    "controller_aim", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";stage=camera_basis");
            }
            return;
        }
        const CameraProbeBasis leveled = BuildTrackingReferenceBasis(
            basis.forward, basis.up, BodyYawCompensationForCurrentPlayer());
        if (!IsCameraProbeBasisRigidRightHanded(leveled)) {
            return;
        }
        const cojvr::runtime::Vec3 camera_right{
            leveled.right.x, leveled.right.y, leveled.right.z};
        const cojvr::runtime::Vec3 camera_up{
            leveled.up.x, leveled.up.y, leveled.up.z};
        const cojvr::runtime::Vec3 camera_forward{
            leveled.forward.x, leveled.forward.y, leveled.forward.z};

        bool left_direction_valid = false;
        bool right_direction_valid = false;
        const cojvr::runtime::Vec3 left_direction = left_aim.orientation_valid
            ? BuildTrackedAimDirection(
                left_aim.orientation,
                camera_right,
                camera_up,
                camera_forward,
                left_direction_valid)
            : cojvr::runtime::Vec3{};
        const cojvr::runtime::Vec3 right_direction = right_aim.orientation_valid
            ? BuildTrackedAimDirection(
                right_aim.orientation,
                camera_right,
                camera_up,
                camera_forward,
                right_direction_valid)
            : cojvr::runtime::Vec3{};

        bool left_origin_valid = false;
        bool right_origin_valid = false;
        const cojvr::runtime::Vec3 left_origin =
            relative_head_pose.position_valid && left_aim.position_valid
            ? BuildTrackedAimOrigin(
                {camera_position.x, camera_position.y, camera_position.z},
                camera_right,
                camera_up,
                camera_forward,
                relative_head_pose.position,
                left_aim.position,
                physical_view_correction,
                kGameUnitsPerMeter,
                left_origin_valid)
            : cojvr::runtime::Vec3{};
        const cojvr::runtime::Vec3 right_origin =
            relative_head_pose.position_valid && right_aim.position_valid
            ? BuildTrackedAimOrigin(
                {camera_position.x, camera_position.y, camera_position.z},
                camera_right,
                camera_up,
                camera_forward,
                relative_head_pose.position,
                right_aim.position,
                physical_view_correction,
                kGameUnitsPerMeter,
                right_origin_valid)
            : cojvr::runtime::Vec3{};

        const TrackedAimPoseDiagnostics left_pose =
            left_grip.position_valid && left_aim.position_valid && left_aim.orientation_valid
            ? BuildTrackedAimPoseDiagnostics(
                left_aim.orientation, left_grip.position, left_aim.position)
            : TrackedAimPoseDiagnostics{};
        const TrackedAimPoseDiagnostics right_pose =
            right_grip.position_valid && right_aim.position_valid && right_aim.orientation_valid
            ? BuildTrackedAimPoseDiagnostics(
                right_aim.orientation, right_grip.position, right_aim.position)
            : TrackedAimPoseDiagnostics{};

        observation.left_direction = left_direction;
        observation.right_direction = right_direction;
        observation.left_origin = left_origin;
        observation.right_origin = right_origin;
        observation.left_pose = left_pose;
        observation.right_pose = right_pose;
        observation.left_direction_valid = left_direction_valid;
        observation.right_direction_valid = right_direction_valid;
        observation.left_origin_valid = left_origin_valid;
        observation.right_origin_valid = right_origin_valid;

        // Shipped EnumInvHand.class is authoritative for this exact game:
        // _RIGHT=0, _LEFT=1. GetFireDirForWeapon reads the matching entry from
        // m_avLookDirDevForHand and then preserves the game's accuracy/spread.
        std::string left_error;
        std::string right_error;
        const bool left_written = left_direction_valid &&
            g_java_player_bridge.TrySetPerHandAimDirection(
                kLeftHand, JavaVector(left_direction), &left_error);
        const bool right_written = right_direction_valid &&
            g_java_player_bridge.TrySetPerHandAimDirection(
                kRightHand, JavaVector(right_direction), &right_error);
        std::string left_origin_error;
        std::string right_origin_error;
        const bool left_origin_written = left_origin_valid &&
            g_java_player_bridge.TrySetPerHandAimOrigin(
                kLeftHand, JavaVector(left_origin), &left_origin_error);
        const bool right_origin_written = right_origin_valid &&
            g_java_player_bridge.TrySetPerHandAimOrigin(
                kRightHand, JavaVector(right_origin), &right_origin_error);

        if (ShouldObserveBodyFrame(frame_sequence) || !left_written || !right_written ||
            !left_origin_written || !right_origin_written) {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";pose_source=tip"
                   << ";left_orientation_valid="
                   << (left_aim.orientation_valid ? "true" : "false")
                   << ";right_orientation_valid="
                   << (right_aim.orientation_valid ? "true" : "false")
                   << ";left_direction=" << RuntimeVectorText(left_direction)
                   << ";right_direction=" << RuntimeVectorText(right_direction)
                   << ";left_origin_valid=" << (left_origin_valid ? "true" : "false")
                   << ";right_origin_valid=" << (right_origin_valid ? "true" : "false")
                   << ";left_origin=" << RuntimeVectorText(left_origin)
                   << ";right_origin=" << RuntimeVectorText(right_origin)
                   << ";left_visual_origin_written="
                   << (left_origin_written ? "true" : "false")
                   << ";right_visual_origin_written="
                   << (right_origin_written ? "true" : "false")
                   << ";left_hand_index=1;right_hand_index=0"
                   << ";write_boundary=post_game_update_pre_render"
                   << ";tracking_basis=level_recenter_minus_actor_yaw"
                   << ";direction_owner=m_avLookDirDevForHand"
                   << ";fire_origin=measured_weapon_muzzle_cache"
                   << ";visual_origin_owner=m_avAimFromPoint"
                   << ";origin_anchor=native_camera_plus_full_tracking_tip"
                   << ";native_height_correction=" << physical_view_correction
                   << ";fire_origin_release=tracking_menu_or_generation_invalidation"
                   << ";native_accuracy_spread=preserved"
                   << ";network_forced_branch=unused";
            if (!left_error.empty()) detail << ";left_detail=" << left_error;
            if (!right_error.empty()) detail << ";right_detail=" << right_error;
            if (!left_origin_error.empty()) {
                detail << ";left_origin_detail=" << left_origin_error;
            }
            if (!right_origin_error.empty()) {
                detail << ";right_origin_detail=" << right_origin_error;
            }
            EmitEvent(
                "controller_aim",
                left_written && right_written && left_origin_written && right_origin_written
                    ? "applied"
                    : "partial",
                detail.str());
        }
        if (ShouldObserveBodyFrame(frame_sequence)) {
            std::ostringstream geometry;
            geometry << "frame_sequence=" << frame_sequence
                     << ";left_valid=" << (left_pose.valid ? "true" : "false")
                     << ";left_grip_to_tip_distance_m=" << left_pose.grip_to_tip_distance_m
                     << ";left_grip_to_tip_direction="
                     << RuntimeVectorText(left_pose.grip_to_tip_direction)
                     << ";left_dot_pos_x=" << left_pose.dot_positive_x
                     << ";left_dot_neg_x=" << left_pose.dot_negative_x
                     << ";left_dot_pos_y=" << left_pose.dot_positive_y
                     << ";left_dot_neg_y=" << left_pose.dot_negative_y
                     << ";left_dot_pos_z=" << left_pose.dot_positive_z
                     << ";left_dot_neg_z=" << left_pose.dot_negative_z
                     << ";right_valid=" << (right_pose.valid ? "true" : "false")
                     << ";right_grip_to_tip_distance_m=" << right_pose.grip_to_tip_distance_m
                     << ";right_grip_to_tip_direction="
                     << RuntimeVectorText(right_pose.grip_to_tip_direction)
                     << ";right_dot_pos_x=" << right_pose.dot_positive_x
                     << ";right_dot_neg_x=" << right_pose.dot_negative_x
                     << ";right_dot_pos_y=" << right_pose.dot_positive_y
                     << ";right_dot_neg_y=" << right_pose.dot_negative_y
                     << ";right_dot_pos_z=" << right_pose.dot_positive_z
                     << ";right_dot_neg_z=" << right_pose.dot_negative_z
                     << ";axis_reference=grip_to_tip_tracking_space"
                     << ";aim_axis_assumption=negative_z";
            EmitEvent("controller_aim_geometry", "observed", geometry.str());
        }
    } catch (...) {
        EmitEvent(
            "controller_aim", "exception",
            "frame_sequence=" + std::to_string(frame_sequence));
    }
}

void UpdatePlayerLowerBodyObservation(
    const CameraRenderStateSnapshot& natural_render_state,
    const JavaPlayerPosition player_position,
    const std::uint64_t frame_sequence) noexcept {
    if (!ShouldObserveBodyFrame(frame_sequence) || !CurrentCommand().command.movement_trace_enabled) return;

    try {
        CameraProbeBasis basis{};
        CameraProbeVector camera_position{};
        if (!ReadNaturalCameraFrame(natural_render_state, basis, camera_position)) {
            EmitEvent(
                "body_lower_tracking", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";stage=camera_basis;write_enabled=false");
            return;
        }
        (void)camera_position;
        const CameraProbeBasis tracking_basis = BuildTrackingReferenceBasis(
            basis.forward, basis.up, BodyYawCompensationForCurrentPlayer());
        if (!IsCameraProbeBasisRigidRightHanded(tracking_basis)) {
            EmitEvent(
                "body_lower_tracking", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";stage=tracking_reference_basis;write_enabled=false");
            return;
        }

        const SkeletonBinding binding = ExactGameSkeletonBinding();
        JavaPlayerPosition pelvis_joint{};
        std::string pelvis_error;
        if (!g_java_player_bridge.TryGetBoneJointPosition(
                static_cast<std::int8_t>(binding.pelvis), pelvis_joint, &pelvis_error)) {
            EmitEvent(
                "body_lower_tracking", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";stage=pelvis;detail=" + pelvis_error + ";write_enabled=false");
            return;
        }

        const PelvisLocomotionAnchor pelvis_anchor = BuildPelvisLocomotionAnchor(
            RuntimeVector(player_position), RuntimeVector(pelvis_joint));
        if (!pelvis_anchor.valid) {
            EmitEvent(
                "body_lower_tracking", "invalid",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";stage=pelvis_anchor;write_enabled=false");
            return;
        }

        const auto& tracked_body = g_body_tracker.pose();
        const auto observe_leg = [&](const bool left, const cojvr::runtime::Pose& foot_pose) noexcept {
            const char* side = left ? "left" : "right";
            if (!foot_pose.position_valid) {
                EmitEvent(
                    "body_lower_tracking", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + side + ";stage=foot_target;write_enabled=false");
                return;
            }
            try {
                std::string error;
                LegGeometrySample geometry{};
                if (!ReadLegGeometry(left, geometry, &error)) {
                    EmitEvent(
                        "body_lower_tracking", "unavailable",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=skeleton;detail=" + error +
                            ";write_enabled=false");
                    return;
                }

                bool foot_target_valid = false;
                const cojvr::runtime::Vec3 foot_target = BuildTrackedFootTarget(
                    pelvis_anchor.world_target,
                    {tracking_basis.right.x, tracking_basis.right.y, tracking_basis.right.z},
                    {tracking_basis.up.x, tracking_basis.up.y, tracking_basis.up.z},
                    {
                        tracking_basis.forward.x,
                        tracking_basis.forward.y,
                        tracking_basis.forward.z,
                    },
                    tracked_body.pelvis.position,
                    foot_pose.position,
                    kGameUnitsPerMeter,
                    foot_target_valid);
                if (!foot_target_valid) {
                    EmitEvent(
                        "body_lower_tracking", "invalid",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                            ";side=" + side + ";stage=foot_target_mapping;write_enabled=false");
                    return;
                }
                const LegIkPlan plan = BuildLegIkPlan(geometry, foot_target);
                std::ostringstream detail;
                detail << "frame_sequence=" << frame_sequence
                       << ";being_generation=" << g_java_player_bridge.being_generation()
                       << ";side=" << side
                       << ";actor_position=" << RuntimeVectorText(pelvis_anchor.actor_position)
                       << ";pelvis_offset=" << RuntimeVectorText(pelvis_anchor.pelvis_offset)
                       << ";pelvis_target=" << RuntimeVectorText(pelvis_anchor.world_target)
                       << ";hip=" << RuntimeVectorText(geometry.hip)
                       << ";knee=" << RuntimeVectorText(geometry.knee)
                       << ";ankle=" << RuntimeVectorText(geometry.ankle)
                       << ";foot_target=" << RuntimeVectorText(foot_target)
                       << ";thigh_length=" << plan.thigh_length
                       << ";shin_length=" << plan.shin_length
                       << ";plan_valid=" << (plan.valid ? "true" : "false")
                       << ";target_clamped=" << (plan.target_clamped ? "true" : "false")
                       << ";knee_plane_valid=" << (plan.knee_plane_valid ? "true" : "false")
                       << ";write_enabled=false"
                       << ";foot_orientation=natural"
                       << ";basis_source=GetBoneDirVector/GetBonePerpVector"
                       << ";writer=disabled_preflight";
                EmitEvent("body_lower_tracking", plan.valid ? "observed" : "invalid", detail.str());
            } catch (...) {
                EmitEvent(
                    "body_lower_tracking", "exception",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + side + ";write_enabled=false");
            }
        };

        observe_leg(true, tracked_body.left_foot);
        observe_leg(false, tracked_body.right_foot);
    } catch (...) {
        EmitEvent(
            "body_lower_tracking", "exception",
            "frame_sequence=" + std::to_string(frame_sequence) + ";write_enabled=false");
    }
}

struct PlayerBodyPositionUpdate {
    cojvr::runtime::Pose render_head_pose{};
    bool positional_6dof = false;
    const char* translation_mode = "rotation_only_actor_unresolved";
    float camera_yaw_compensation_degrees = 0.0F;
    float pending_actor_yaw_delta_degrees = 0.0F;
    float pending_actor_yaw_target_degrees = 0.0F;
    std::uint64_t actor_yaw_generation = 0;
    bool actor_yaw_update_valid = false;
    bool arm_update_timing_valid = false;
    std::uint64_t arm_update_duration_us = 0;
};

PlayerBodyPositionUpdate UpdatePlayerBodyPosition(
    const CameraRenderStateSnapshot& natural_render_state,
    const cojvr::runtime::Pose& relative_head_pose,
    const float physical_view_correction,
    const bool recentered,
    const std::uint64_t on_foot_owner_generation,
    const bool rifle_scope_owned,
    const std::uint64_t frame_sequence) noexcept {
    PlayerBodyPositionUpdate result{};
    result.render_head_pose = SuppressPhysicalTrackingTranslation(relative_head_pose);
    auto& render_head_pose = result.render_head_pose;
    if (!relative_head_pose.orientation_valid) {
        ResetBodyYawOwnership();
    }
    if (!relative_head_pose.position_valid) {
        ResetBodyYawOwnership();
        result.translation_mode = "tracking_position_invalid";
        return result;
    }

    try {
        std::string error;
        if (!g_java_player_bridge.Refresh(&error)) {
            g_body_player_space_applied = false;
            g_body_player_generation = 0;
            ResetBodyYawOwnership();
            if (ShouldObserveBodyFrame(frame_sequence)) {
                EmitEvent(
                    "body_player_reconciliation", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";stage=player;detail=" + error);
            }
            result.translation_mode = "rotation_only_actor_unresolved";
            return result;
        }

        JavaPlayerPosition player_position{};
        if (!g_java_player_bridge.TryGetPosition(player_position, &error)) {
            g_body_player_space_applied = false;
            g_body_player_generation = 0;
            ResetBodyYawOwnership();
            if (ShouldObserveBodyFrame(frame_sequence)) {
                EmitEvent(
                    "body_player_reconciliation", "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";stage=position;detail=" + error);
            }
            result.translation_mode = "rotation_only_actor_position_unavailable";
            return result;
        }

        ObservePlayerSkeleton(frame_sequence, player_position);

        UpperBodyTrackingOffsets upper_body =
            UpperBodyOffsetsFromHeadPose(relative_head_pose);
        const std::uint64_t generation = g_java_player_bridge.being_generation();
        const bool previous_yaw_owned = g_body_yaw_owned &&
            g_body_yaw_generation == generation;
        const BodyYawOwnershipUpdate body_yaw = BuildBodyYawOwnershipUpdate(
            relative_head_pose,
            BodyYawCompensationForCurrentPlayer(),
            previous_yaw_owned,
            recentered,
            on_foot_owner_generation != 0 && on_foot_owner_generation == generation,
            rifle_scope_owned);
        if (body_yaw.valid) {
            result.camera_yaw_compensation_degrees =
                body_yaw.camera_compensation_degrees;
            result.pending_actor_yaw_delta_degrees = body_yaw.actor_delta_degrees;
            result.pending_actor_yaw_target_degrees = body_yaw.actor_target_degrees;
            result.actor_yaw_generation = generation;
            result.actor_yaw_update_valid = body_yaw.actor_update_allowed;
            if (upper_body.valid) {
                upper_body.head_horizontal_degrees = body_yaw.head_residual_degrees;
                upper_body.spine_horizontal_degrees = body_yaw.spine_residual_degrees;
            }
        }
        bool upper_body_write_ok = false;
        std::string upper_body_error;
        const bool observe_body_actor =
            CurrentCommand().command.movement_trace_enabled && ShouldObserveBodyFrame(frame_sequence);
        BodyActorObservation arm_actor_before{player_position, true};
        if (upper_body.valid) {
            upper_body_write_ok = g_java_player_bridge.TryApplyUpperBodyTracking(
                upper_body.head_horizontal_degrees,
                upper_body.spine_horizontal_degrees,
                upper_body.head_vertical_degrees,
                &upper_body_error);
        } else {
            upper_body_error = "relative HMD orientation is invalid";
        }
        if (observe_body_actor) {
            arm_actor_before = ObserveBodyActorBoundary(
                arm_actor_before, frame_sequence, "upper_body_apply");
        }
        if (ShouldObserveBodyFrame(frame_sequence) || !upper_body_write_ok) {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";being_generation=" << g_java_player_bridge.being_generation()
                   << ";head_yaw_offset=" << upper_body.head_horizontal_degrees
                   << ";spine_yaw_offset=" << upper_body.spine_horizontal_degrees
                   << ";head_pitch_offset=" << upper_body.head_vertical_degrees
                   << ";source=ArmedPlayerBeing.UpdateBodyRotation(FZZ)"
                   << ";recompute_angles=false"
                   << ";state_restored=true";
            if (!upper_body_write_ok) detail << ";detail=" << upper_body_error;
            EmitEvent(
                "body_upper_tracking",
                upper_body_write_ok ? "ok" : (upper_body.valid ? "write_failed" : "invalid"),
                detail.str());
        }

        const auto room_scale = BuildCollisionSafeRoomScaleTranslation(
            relative_head_pose.position);
        if (!room_scale.valid) {
            if (ShouldObserveBodyFrame(frame_sequence)) {
                EmitEvent(
                    "body_player_reconciliation", "invalid",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                        ";mode=camera_only_collision_safe");
            }
            result.translation_mode = "rotation_only_roomscale_invalid";
            return result;
        }
        render_head_pose.position = room_scale.render_head_position;
        render_head_pose.position.y += physical_view_correction / kGameUnitsPerMeter;
        g_body_applied_world_offset = {};
        g_body_applied_tracking_offset = {};
        g_body_player_generation = generation;
        g_body_player_space_applied = false;
        result.positional_6dof = true;
        result.translation_mode = "camera_only_collision_safe";

        // Nest the arm transaction inside the pelvis transaction. Moving the
        // pelvis after solving moves the solved hands a second time through
        // native parent propagation (observed at both eye draws).
        std::string visual_body_error;
        if (!ApplyRoomScaleBodyOffset(
                natural_render_state, relative_head_pose, frame_sequence,
                &visual_body_error) && !visual_body_error.empty()) {
            EmitEvent("body_visual_roomscale", "unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                ";detail=" + visual_body_error);
        }

        // A partial pelvis mutation with failed rollback owns the actor now.
        // Do not begin an inner arm transaction in this same invocation.
        if(g_room_scale_body_offset.active&&g_room_scale_body_offset.faulted)return result;

        const auto arm_command = CurrentCommand().command;
        const bool body_ik_enabled = arm_command.body_ik_enabled && !arm_command.independent_hands_enabled;
        const bool measure_arm_timing = body_ik_enabled || arm_command.movement_trace_enabled;
        const std::uint64_t arm_update_started_us =
            measure_arm_timing ? MonotonicMicroseconds() : 0;
        UpdatePlayerArmTracking(
            natural_render_state,
            RuntimeVector(player_position),
            physical_view_correction,
            body_ik_enabled,
            upper_body_write_ok,
            frame_sequence);
        if (measure_arm_timing) {
            result.arm_update_duration_us = MonotonicMicroseconds() - arm_update_started_us;
            result.arm_update_timing_valid = true;
            ObserveBodyArmTiming(
                frame_sequence, "apply", result.arm_update_duration_us, body_ik_enabled);
        }
        if (observe_body_actor) {
            (void)ObserveBodyActorBoundary(arm_actor_before, frame_sequence, "arm_apply");
        }
        UpdatePlayerLowerBodyObservation(
            natural_render_state,
            player_position,
            frame_sequence);

        if (ShouldObserveBodyFrame(frame_sequence)) {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";being_generation=" << generation
                   << ";recentered=" << (recentered ? "true" : "false")
                   << ";write_needed=false"
                   << ";write_ok=true"
                   << ";actor_write=false"
                   << ";player_before=(" << player_position.x << ',' << player_position.y << ','
                   << player_position.z << ')'
                   << ";player_desired=(" << player_position.x << ','
                   << player_position.y << ',' << player_position.z << ')'
                   << ";tracking_offset=" << RuntimeVectorText(relative_head_pose.position)
                   << ";world_offset=(0,0,0)"
                   << ";render_head_position=" << RuntimeVectorText(render_head_pose.position)
                   << ";native_height_correction=" << physical_view_correction
                   << ";game_units_per_meter=" << kGameUnitsPerMeter
                   << ";mode=camera_only_collision_safe"
                   << ";collision_owner=native_actor";
            EmitEvent(
                "body_player_reconciliation",
                "camera_only",
                detail.str());
        }
    } catch (...) {
        g_body_player_space_applied = false;
        g_body_player_generation = 0;
        ResetBodyYawOwnership();
        EmitEvent(
            "body_player_reconciliation", "exception",
            "frame_sequence=" + std::to_string(frame_sequence));
        result.render_head_pose = SuppressPhysicalTrackingTranslation(relative_head_pose);
        result.positional_6dof = false;
        result.translation_mode = "rotation_only_reconciliation_exception";
    }
    return result;
}

void CommitBodyYawOwnership(
    const PlayerBodyPositionUpdate& update,
    const std::uint64_t frame_sequence) noexcept {
    if (!update.actor_yaw_update_valid) return;

    // Native callbacks can mount/dismount or replace the actor during either
    // eye. Never deliver a queued on-foot HMD turn to that new owner. Keep the
    // previously committed camera/hand reference until a valid update resumes.
    bool mounted = false;
    CoJStationaryWeaponOwner stationary{};
    if (!update.actor_yaw_generation ||
        update.actor_yaw_generation != g_java_player_bridge.being_generation() ||
        !g_java_player_bridge.TryObserveMounted(mounted) || mounted ||
        !g_java_player_bridge.TryObserveStationaryWeapon(stationary) || stationary.active ||
        update.actor_yaw_generation != g_java_player_bridge.being_generation()) return;

    std::string error;
    const bool write_ok = g_java_player_bridge.TryRotateHorizontally(
        update.pending_actor_yaw_delta_degrees,
        &error);
    if (write_ok) {
        g_body_owned_yaw_degrees = update.pending_actor_yaw_target_degrees;
        g_body_yaw_generation = update.actor_yaw_generation;
        g_body_yaw_owned = true;
    }

    if (ShouldObserveBodyFrame(frame_sequence) || !write_ok ||
        std::fabs(update.pending_actor_yaw_delta_degrees) >= 1.0F) {
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";being_generation=" << update.actor_yaw_generation
                   << ";camera_compensation_degrees="
                   << update.camera_yaw_compensation_degrees
                   << ";actor_delta_degrees="
                   << update.pending_actor_yaw_delta_degrees
                   << ";actor_target_degrees="
                   << update.pending_actor_yaw_target_degrees
                   << ";route=PlayerBeing.RotateHorizontally"
                   << ";commit_after_stereo_restore=true";
            if (!error.empty()) detail << ";detail=" << error;
            EmitEvent("body_yaw_tracking", write_ok ? "applied" : "write_failed", detail.str());
        } catch (...) {
        }
    }
}

void ConfigureStereoEyeOverride(
    void* camera,
    const cojvr::runtime::Pose& relative_head_pose,
    const float actor_yaw_compensation_degrees,
    const cojvr::runtime::EyeView& eye,
    const std::uint64_t frame_sequence,
    const std::uint64_t pose_sequence) noexcept {
    g_stereo_eye_override.active = true;
    g_stereo_eye_override.view_hook_active = true;
    g_stereo_eye_override.camera = camera;
    g_stereo_eye_override.relative_head_pose = relative_head_pose;
    g_stereo_eye_override.actor_yaw_compensation_degrees = actor_yaw_compensation_degrees;
    g_stereo_eye_override.eye = &eye;
    g_stereo_eye_override.frame_sequence = frame_sequence;
    g_stereo_eye_override.pose_sequence = pose_sequence;
    g_stereo_eye_override.camera_applied = false;
    g_stereo_eye_override.projection_applied = false;
    g_stereo_eye_override.renderer_camera_match = false;
    g_stereo_eye_override.applied_position = {};
    g_stereo_eye_override.applied_basis = {};
    g_stereo_eye_override.applied_frustum = {};
    g_stereo_eye_override.observation = {};
}

struct CameraOnlyRestoreTransaction {
    void* camera=nullptr;
    CameraRenderStateSnapshot natural{};
};
CameraOnlyRestoreTransaction g_camera_only_restore;

bool RestorePendingCameraOnlyState(void* camera) noexcept {
    if(!g_camera_only_restore.camera)return true;
    // Never restore a retired view's bytes into a replacement camera.
    if(camera!=g_camera_only_restore.camera ||
        !RestoreCameraRenderState(camera,g_camera_only_restore.natural))return false;
    g_camera_only_restore={};
    return true;
}

// A native movie/sequence selects a new authored viewpoint, independent of the
// gameplay actor. Retain only motion after that admitted viewpoint's entry;
// never rebase the shared tracker or change its orientation policy.
struct MovieCameraPositionReference {
    struct Owner {
        std::uint64_t movie=0,context=0,recenter=0,generation=0;
        std::uintptr_t renderer=0,view=0,camera=0,device=0;
        bool operator==(const Owner&) const = default;
    } owner{};
    runtime::Vec3 origin{};
    std::uint64_t entry_pose=0,last_pose=0;
    void Reset() noexcept { *this={}; }
    bool Apply(const runtime::Pose& input,const CameraStereoFrameSample& sample,
        void* renderer,void* view,void* camera,std::uint64_t recenter,runtime::Pose& output) noexcept {
        output={};
        if(!input.orientation_valid||!input.position_valid||
            !sample.hmd_pose.pose.orientation_valid||!sample.hmd_pose.pose.position_valid||
            !std::isfinite(input.position.x)||!std::isfinite(input.position.y)||!std::isfinite(input.position.z)||
            !std::isfinite(sample.hmd_pose.pose.position.x)||!std::isfinite(sample.hmd_pose.pose.position.y)||
            !std::isfinite(sample.hmd_pose.pose.position.z)||
            !sample.cinematic_movie_epoch||!sample.hmd_pose.sequence||!renderer||!view||!camera||
            !sample.render_device_identity||!sample.render_device_generation||
            (last_pose&&sample.hmd_pose.sequence<last_pose)) {
            Reset();return false;
        }
        const Owner next{sample.cinematic_movie_epoch,sample.native_gameplay_context_token,recenter,
            sample.render_device_generation,reinterpret_cast<std::uintptr_t>(renderer),
            reinterpret_cast<std::uintptr_t>(view),reinterpret_cast<std::uintptr_t>(camera),
            sample.render_device_identity};
        if(!entry_pose||!(owner==next)) {
            owner=next;origin=input.position;entry_pose=sample.hmd_pose.sequence;
        }
        last_pose=sample.hmd_pose.sequence;
        output=input;
        output.position={input.position.x-origin.x,input.position.y-origin.y,input.position.z-origin.z};
        if(!std::isfinite(output.position.x)||!std::isfinite(output.position.y)||!std::isfinite(output.position.z)) {
            output={};Reset();return false;
        }
        return true;
    }
};
MovieCameraPositionReference g_movie_camera_position_reference;
struct MovieCameraReferenceFrame {
    bool admitted=false;
    ~MovieCameraReferenceFrame() {
        if(!admitted)g_movie_camera_position_reference.Reset();
    }
};

// The native script has already selected/updated its camera before this render
// callback. Replay only the complete renderer wrapper; never update a movie,
// player, weapon or body for an eye. The original snapshot remains authoritative
// for both passes, including the exact source right axis.
class ScopedRenderResourceObservation {
public:
    ScopedRenderResourceObservation(runtime::Eye eye, std::uint64_t frame,
        void* owner, const char* route) noexcept
        : eye_(eye), frame_(frame), owner_(reinterpret_cast<std::uintptr_t>(owner)), route_(route) {
        if (g_stereo_callbacks.observe_render_pass)
            g_stereo_callbacks.observe_render_pass(g_stereo_callbacks.context,eye_,frame_,owner_,true,false,route_);
    }
    void Complete(bool complete = true) noexcept { complete_ = complete; }
    ~ScopedRenderResourceObservation() {
        if (g_stereo_callbacks.observe_render_pass)
            g_stereo_callbacks.observe_render_pass(g_stereo_callbacks.context,eye_,frame_,owner_,false,complete_,route_);
    }
private:
    runtime::Eye eye_;
    std::uint64_t frame_;
    std::uintptr_t owner_;
    const char* route_;
    bool complete_ = false;
};

struct EyeRenderRestoreTransaction {
    void* context = nullptr;
    bool (*end)(void*, runtime::Eye, std::uint64_t) noexcept = nullptr;
    runtime::Eye eye = runtime::Eye::left;
    std::uint64_t frame = 0;
};
EyeRenderRestoreTransaction g_eye_render_restore;

void InvalidateStereoEyePair() noexcept {
    if(g_stereo_callbacks.invalidate_frame)
        g_stereo_callbacks.invalidate_frame(g_stereo_callbacks.context);
}

bool NativeEyeRenderRestorationPending() noexcept {
    return g_stereo_callbacks.eye_render_restoration_pending &&
        g_stereo_callbacks.eye_render_restoration_pending(g_stereo_callbacks.context);
}

bool EyeRenderRestorationPending() noexcept {
    return g_eye_render_restore.end || NativeEyeRenderRestorationPending();
}

bool RestorePendingEyeRenderResources() noexcept {
    if(!g_eye_render_restore.end) {
        if(!NativeEyeRenderRestorationPending())return true;
        InvalidateStereoEyePair(); // The owner may retry its retained rollback.
        return !NativeEyeRenderRestorationPending();
    }
    const auto pending=g_eye_render_restore;
    const bool ended=pending.end(pending.context,pending.eye,pending.frame);
    const bool failed=!ended || NativeEyeRenderRestorationPending();
    if(failed)InvalidateStereoEyePair();
    // End can reject the eye after restoring it completely. Reject publication,
    // but permit one natural replay when the authoritative query proves safety.
    const bool restoration_pending=g_stereo_callbacks.eye_render_restoration_pending
        ? NativeEyeRenderRestorationPending() : !ended;
    if(!restoration_pending)g_eye_render_restore={};
    return !failed;
}

bool EyeRenderCallbacksEnabled() noexcept {
    return g_stereo_callbacks.begin_eye_render || g_stereo_callbacks.end_eye_render ||
        g_stereo_callbacks.mirror_eye_pair || g_stereo_callbacks.eye_render_restoration_pending;
}

// Unlike the read-only observer, this scope retains the resource family through
// capture. A rejected begin still needs a verified end before natural replay.
class ScopedStereoEyeRender {
public:
    ScopedStereoEyeRender(runtime::Eye eye,std::uint64_t frame) noexcept {
        frame_=frame;
        if(LongGunFrameFailed(frame)||EyeRenderRestorationPending()) {
            InvalidateStereoEyePair();
            return;
        }
        if(!g_stereo_callbacks.begin_eye_render && !g_stereo_callbacks.end_eye_render) {
            begun_=true;
            return;
        }
        if(!g_stereo_callbacks.begin_eye_render || !g_stereo_callbacks.end_eye_render) {
            InvalidateStereoEyePair();
            return;
        }
        g_eye_render_restore={g_stereo_callbacks.context,g_stereo_callbacks.end_eye_render,eye,frame};
        owns_restore_=true;
        begun_=g_stereo_callbacks.begin_eye_render(g_stereo_callbacks.context,eye,frame);
        if(!begun_)InvalidateStereoEyePair();
    }
    ScopedStereoEyeRender(const ScopedStereoEyeRender&)=delete;
    ScopedStereoEyeRender& operator=(const ScopedStereoEyeRender&)=delete;
    ~ScopedStereoEyeRender() { (void)Finish(); }
    bool begun() const noexcept { return begun_&&!LongGunFrameFailed(frame_); }
    bool Finish() noexcept {
        if(!finished_) {
            restored_=owns_restore_ ? RestorePendingEyeRenderResources() : !EyeRenderRestorationPending();
            finished_=true;
        }
        return restored_;
    }
private:
    std::uint64_t frame_=0;
    bool begun_=false,owns_restore_=false,finished_=false,restored_=false;
};

bool MirrorStereoEyePair(std::uint64_t frame) noexcept {
    if(LongGunFrameFailed(frame)||EyeRenderRestorationPending()) {
        InvalidateStereoEyePair();
        return false;
    }
    if(!g_stereo_callbacks.mirror_eye_pair)return true;
    if(g_stereo_callbacks.mirror_eye_pair(g_stereo_callbacks.context,frame)&&!LongGunFrameFailed(frame))return true;
    InvalidateStereoEyePair();
    // The mirror can fail while restoring its own graphics state. Prove that
    // rollback too; a failed end retains the same barrier as an eye failure.
    if(g_stereo_callbacks.end_eye_render) {
        g_eye_render_restore={g_stereo_callbacks.context,g_stereo_callbacks.end_eye_render,
            runtime::Eye::right,frame};
        (void)RestorePendingEyeRenderResources();
    }
    return false;
}

bool NaturalStereoReplayResourcesReady() noexcept {
    return !EyeRenderRestorationPending() && !g_camera_only_restore.camera;
}

bool GameplayStereoPairReady(std::uint64_t frame,bool left,bool right,bool left_restored,
    bool right_restored,bool resources_restored,bool native_restored) noexcept {
    return !LongGunFrameFailed(frame)&&left&&right&&left_restored&&right_restored&&resources_restored&&
        ((!EyeRenderCallbacksEnabled()&&!LongGunFrameExpected(frame))||native_restored);
}

void ObserveNaturalRender(bool complete) noexcept {
    if(g_stereo_callbacks.observe_natural_render)
        g_stereo_callbacks.observe_natural_render(g_stereo_callbacks.context,complete);
}
void ForwardNaturalRender(RenderViewFn original,void* owner,void* view) {
    const bool eligible=view&&IsReadable(static_cast<unsigned char*>(view)+kViewRenderedThisFrameOffset,1)&&
        !*(static_cast<unsigned char*>(view)+kViewRenderedThisFrameOffset);
    original(owner,view);
    ObserveNaturalRender(eligible&&NaturalStereoReplayResourcesReady());
}

bool ReplayNaturalStereoView(const RenderViewFn original,void* owner,void* view,void* camera,
    const CameraRenderStateSnapshot& natural,bool& guard_restored,bool& state_restored) noexcept {
    guard_restored=state_restored=false;
    if(!NaturalStereoReplayResourcesReady())return false;
    g_stereo_eye_override={};
    g_camera_only_restore={camera,natural};
    ScopedNaturalCameraReplay native_only;
    const bool rendered=ReplayFullRenderViewForStereoEye(original,owner,view,guard_restored);
    state_restored=RestorePendingCameraOnlyState(camera);
    const bool complete=rendered && guard_restored && state_restored;
    ObserveNaturalRender(complete);
    return complete;
}

void RenderCameraOnlyStereo(
    const RenderViewFn original, void* owner, void* view, void* camera,
    const CameraRenderStateSnapshot& natural_render_state,
    const CameraStereoFrameSample& sample, const runtime::Pose& relative_head_pose,
    const runtime::Pose& left_grip,const runtime::Pose& right_grip,
    const runtime::Pose& left_tip,const runtime::Pose& right_tip,
    const std::uint64_t frame_sequence, const bool second_eye_enabled,
    const bool movie) noexcept {
    struct ClearEyeOverride {
        ~ClearEyeOverride() { g_stereo_eye_override = {}; }
    } clear_eye_override;
    runtime::Pose render_head_pose=relative_head_pose;
    if(movie) {
        if(!g_movie_camera_position_reference.Apply(relative_head_pose,sample,owner,view,camera,
            g_pose_tracker.last_recenter_sequence(),render_head_pose)) {
            InvalidateStereoEyePair();
            ForwardNaturalRender(original,owner,view);
            return;
        }
    } else g_movie_camera_position_reference.Reset();
    std::array<bool,2> captured{};
    std::array<bool,2> restored{};
    std::array<bool,2> resources_restored{};
    // Value-only eye provenance must survive clearing the transient override.
    std::array<bool,2> camera_applied{};
    std::array<CameraProbeVector,2> eye_positions{};
    bool right_guard_restored=false;
    // Settings retain the already-owned actor yaw in the natural gameplay
    // camera, but never commit another actor rotation. Scripted cameras are
    // independent of the player and therefore receive no actor compensation.
    const float yaw = !movie ? BodyYawCompensationForCurrentPlayer() : 0.0F;
    // Input capture does not transfer visual ownership back to native arms.
    // Reuse the established scoped rigid hand/weapon mapping, without any
    // ballistic/whip publication, native input dispatch or actor/body write.
    CoJPresentationOwner presentation{};
    const auto command=CurrentCommand();
    const bool settings_visuals=!movie &&
        g_java_player_bridge.TryGetActiveGamePresentationOwner(presentation) &&
        presentation.settings_hands_allowed(sample.settings_input_captured) &&
        command.command.independent_hands_enabled && command.command.body_ik_enabled;
    bool hands_mapped=false;
    if(settings_visuals) {
        CameraProbeBasis source_basis{};CameraProbeVector source_position{};
        if(ReadNaturalCameraFrame(natural_render_state,source_basis,source_position)) {
            const auto basis=BuildTrackingReferenceBasis(source_basis.forward,source_basis.up,yaw);
            ControllerAimFrameObservation visual_aim{};
            const runtime::Vec3 right{basis.right.x,basis.right.y,basis.right.z};
            const runtime::Vec3 up{basis.up.x,basis.up.y,basis.up.z};
            const runtime::Vec3 forward{basis.forward.x,basis.forward.y,basis.forward.z};
            visual_aim.left_direction=BuildTrackedAimDirection(left_tip.orientation,right,up,forward,visual_aim.left_direction_valid);
            visual_aim.right_direction=BuildTrackedAimDirection(right_tip.orientation,right,up,forward,visual_aim.right_direction_valid);
            visual_aim.left_direction_valid &= left_tip.orientation_valid;
            visual_aim.right_direction_valid &= right_tip.orientation_valid;
            hands_mapped=ApplyTrackedWeapons(natural_render_state,0,relative_head_pose,
                left_grip,right_grip,left_tip,right_tip,frame_sequence,visual_aim,true,
                sample.left_fingers,sample.right_fingers,false,0,false);
            (void)UpdateLocalHeadVisibility(true,frame_sequence);
        }
    }
    for(std::size_t index=0;index<2;++index) {
        if(index==1 && (!second_eye_enabled || !captured[0] || !restored[0] || !resources_restored[0] ||
            !RenderOwnerStillUsesView(owner,view) || CameraForView(view)!=camera))break;
        g_camera_only_restore={camera,natural_render_state};
        ConfigureStereoEyeOverride(camera,render_head_pose,yaw,sample.eyes[index],
            frame_sequence,sample.hmd_pose.sequence);
        ScopedStereoEyeRender eye_render(sample.eyes[index].eye,frame_sequence);
        bool rendered=eye_render.begun();
        if(rendered) {
            ScopedRenderResourceObservation observation(sample.eyes[index].eye,frame_sequence,owner,
                movie ? "movie" : "settings");
            if(index==0)original(owner,view);
            else rendered=ReplayFullRenderViewForStereoEye(original,owner,view,right_guard_restored);
            observation.Complete(rendered);
        }
        const bool applied=rendered && g_stereo_eye_override.camera_applied &&
            g_stereo_eye_override.projection_applied && g_stereo_eye_override.renderer_camera_match;
        camera_applied[index]=applied;
        if(applied)eye_positions[index]=g_stereo_eye_override.applied_position;
        if(rendered) {
            (index==0?g_diagnostic_left_eye_renders:g_diagnostic_right_eye_renders)
                .fetch_add(1,std::memory_order_acq_rel);
        }
        std::uint64_t hash=0;
        if(applied)captured[index]=g_stereo_callbacks.capture_eye(
            g_stereo_callbacks.context,sample.eyes[index].eye,frame_sequence,&hash);
        resources_restored[index]=eye_render.Finish();
        // Restore even when wrapper, projection or capture fails. A failed
        // restoration prevents both the next eye and publication of the pair.
        restored[index]=RestorePendingCameraOnlyState(camera);
        g_stereo_eye_override={};
    }
    const bool hands_restored=g_java_player_bridge.RestoreTrackedHands();
    const bool weapons_restored=hands_restored && g_java_player_bridge.RestoreTrackedWeapons();
    if((!restored[0] || (captured[1] && !restored[1]) || !hands_restored || !weapons_restored) &&
        g_stereo_callbacks.invalidate_frame)
        g_stereo_callbacks.invalidate_frame(g_stereo_callbacks.context);
    bool submitted=false;
    if(captured[0] && captured[1] && restored[0] && restored[1] && right_guard_restored &&
        resources_restored[0] && resources_restored[1] && hands_restored && weapons_restored &&
        (!movie||(RenderOwnerStillUsesView(owner,view)&&CameraForView(view)==camera)) &&
        MirrorStereoEyePair(frame_sequence)) {
        runtime::StereoHudTextOverlay hud_text{};
        hud_text.frame_sequence=frame_sequence;
        hud_text.eyes=sample.eyes;
        // Movie subtitles use only their naturally scheduled module writer;
        // never inherit actor HUD or its 100 ms gameplay cache in this route.
        if(movie) {
            const bool read=g_java_player_bridge.TryObserveMovieSubtitle(hud_text.text.subtitle);
            hud_text.subtitle_capture={runtime::SubtitleSource::cinematic,sample.cinematic_movie_epoch,
                sample.hmd_pose.sequence,g_pose_tracker.last_recenter_sequence(),read};
        } else {
            const bool read=g_java_player_bridge.TryObserveHudText(hud_text.text);
            hud_text.subtitle_capture={runtime::SubtitleSource::dialogue,g_java_player_bridge.being_generation(),
                sample.hmd_pose.sequence,g_pose_tracker.last_recenter_sequence(),read};
        }
        CameraStereoReticleOverlay reticle{};
        reticle.frame_sequence=frame_sequence;
        submitted=g_stereo_callbacks.submit_frame(g_stereo_callbacks.context,
            frame_sequence,sample.hmd_pose,reticle,hud_text);
        g_diagnostic_stereo_pairs.fetch_add(1,std::memory_order_acq_rel);
    }
    // Restoring matrices cannot undo the eye image already rendered into RT0.
    // A rejected pair gets one natural-camera render-only replay for Present,
    // with no script/player update and no capture/submit of that replay. The
    // proxy retires partial eye resources on the next BeginFrame.
    bool natural_fallback_replayed=false;
    bool natural_guard_restored=false;
    bool natural_state_restored=false;
    if(!submitted && NaturalStereoReplayResourcesReady() && hands_restored && weapons_restored &&
        RenderOwnerStillUsesView(owner,view) && CameraForView(view)==camera) {
        natural_fallback_replayed=ReplayNaturalStereoView(original,owner,view,camera,natural_render_state,
            natural_guard_restored,natural_state_restored);
    }
    if(g_camera_only_restore.camera && g_stereo_callbacks.invalidate_frame)
        g_stereo_callbacks.invalidate_frame(g_stereo_callbacks.context);
    if(!submitted || ShouldLogStereoFrame(frame_sequence)) {
        try {
            CameraProbeBasis natural_basis{};CameraProbeVector natural_position{};
            const bool natural_valid=ReadNaturalCameraFrame(natural_render_state,natural_basis,natural_position);
            EmitEvent("camera_only_stereo",submitted?"submitted":"rejected",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";pose_sequence="+std::to_string(sample.hmd_pose.sequence)+
                ";owner="+(movie?"scripted_movie":"settings")+
                ";movie_epoch="+std::to_string(sample.cinematic_movie_epoch)+
                ";recenter_sequence="+std::to_string(g_pose_tracker.last_recenter_sequence())+
                ";render_owner="+std::to_string(reinterpret_cast<std::uintptr_t>(owner))+
                ";view="+std::to_string(reinterpret_cast<std::uintptr_t>(view))+
                ";camera="+std::to_string(reinterpret_cast<std::uintptr_t>(camera))+
                ";natural_camera_valid="+std::to_string(natural_valid)+
                ";natural_position="+VectorText(natural_position)+
                ";natural_right="+VectorText(natural_basis.right)+
                ";natural_up="+VectorText(natural_basis.up)+
                ";natural_forward="+VectorText(natural_basis.forward)+
                ";raw_head_position="+RuntimeVectorText(sample.hmd_pose.pose.position)+
                ";raw_head_position_valid="+std::to_string(sample.hmd_pose.pose.position_valid)+
                ";relative_head_position="+RuntimeVectorText(relative_head_pose.position)+
                ";relative_head_position_valid="+std::to_string(relative_head_pose.position_valid)+
                ";movie_head_position="+RuntimeVectorText(render_head_pose.position)+
                ";movie_reference_pose_sequence="+std::to_string(g_movie_camera_position_reference.entry_pose)+
                ";render_device="+std::to_string(sample.render_device_identity)+
                ";render_device_generation="+std::to_string(sample.render_device_generation)+
                ";actor_yaw_compensation_degrees="+std::to_string(yaw)+
                ";left_camera_applied="+std::to_string(camera_applied[0])+
                ";left_position="+VectorText(eye_positions[0])+
                ";right_camera_applied="+std::to_string(camera_applied[1])+
                ";right_position="+VectorText(eye_positions[1])+
                ";left_captured="+std::to_string(captured[0])+
                ";right_captured="+std::to_string(captured[1])+
                ";left_restored="+std::to_string(restored[0])+
                ";right_restored="+std::to_string(restored[1])+
                ";left_resources_restored="+std::to_string(resources_restored[0])+
                ";right_resources_restored="+std::to_string(resources_restored[1])+
                ";right_guard_restored="+std::to_string(right_guard_restored)+
                ";natural_fallback_replayed="+std::to_string(natural_fallback_replayed)+
                ";natural_guard_restored="+std::to_string(natural_guard_restored)+
                ";natural_state_restored="+std::to_string(natural_state_restored)+
                ";settings_hands_mapped="+std::to_string(hands_mapped)+
                ";hands_restored="+std::to_string(hands_restored)+
                ";weapons_restored="+std::to_string(weapons_restored)+
                ";render_view_rva=0x30FB0;native_script_updates=0;gameplay_body_writes=false;visual_rays=false");
        } catch(...) {}
    }
    if(g_camera_only_restore.camera||EyeRenderRestorationPending()||!hands_restored||!weapons_restored||
        !RenderOwnerStillUsesView(owner,view)||CameraForView(view)!=camera)
        g_movie_camera_position_reference.Reset();
}

void __fastcall HookRenderViewImpl(void* owner, void*, void* view);
void __fastcall HookRenderView(void* owner, void*, void* view) {
    __try { HookRenderViewImpl(owner,nullptr,view); }
    __except(cojvr::runtime::RecordNativeRenderFault(GetExceptionInformation(),
        g_stereo_frame_sequence.load(std::memory_order_relaxed))) {
        // The filter always continues search; native CrashExit still receives
        // the original fault. This branch is never an automatic recovery path.
    }
}

void __fastcall HookRenderViewImpl(void* owner, void*, void* view) {
    const auto original = g_original_render_view;
    if (!original) return;
    if (g_stereo_eye_override.view_hook_active) {
        original(owner, view);
        return;
    }
    // Every exit before admitted movie rendering retires its positional origin:
    // tracking/focus loss, native rejection, gameplay/settings and rollback faults.
    MovieCameraReferenceFrame movie_reference_frame;

    CoJStationaryFireFrame stationary_fire_frame{g_stationary_fire};
    CoJScopedRifleFireFrame scoped_rifle_fire_frame{g_scoped_rifle_fire};
    CoJStationaryAimFrame stationary_aim_frame{g_stationary_aim};
    struct DynamiteMotionFrame {
        bool sampled=false;
        ~DynamiteMotionFrame() { if (!sampled) g_dynamite_motion.Reset(); }
    } dynamite_frame;
    struct RevolverFlourishFrame {
        bool retained = false;
        ~RevolverFlourishFrame() {
            if (retained) return;
            for (auto& hand : g_revolver_flourish) hand.Reset();
            if (g_stereo_callbacks.publish_flourish_feedback_owners)
                g_stereo_callbacks.publish_flourish_feedback_owners(g_stereo_callbacks.context,{});
        }
    } flourish_frame;

    const CommandSnapshot snapshot = CurrentCommand();
    g_mounted_trace_budget.ObserveEnabled(snapshot.command.movement_trace_enabled);
    ObserveNaturalRender(false);

    // Do not even forward a natural wrapper while a previous eye's native or
    // D3D resource rollback is pending. Retry with its retained eye/frame first.
    (void)RestorePendingEyeRenderResources();
    if(EyeRenderRestorationPending()){
        g_stationary_fire.Interrupt();
        CancelLongGunGrip();
        ResetPhysicalBowDraw("eye_resource_quarantine");g_virtual_holsters.Invalidate();return;
    }

    CoJInputDispatchTraceContext input_trace{};
    input_trace.movement_trace_enabled = snapshot.command.movement_trace_enabled;
    input_trace.process_id = GetCurrentProcessId();
    // Early releases have no current frame/pose. Keep those identities unknown;
    // input samples and renderer devices are owned elsewhere, not inferred here.
    input_trace.sink = [](void*, const CoJInputDispatchDiagnostic& row) noexcept {
        try {
            EmitEvent("gameplay_input_dispatch", row.success ? "ok" : "failed",
                FormatCoJInputDispatchDiagnostic(row));
        } catch (...) { /* Diagnostics cannot interrupt input or restoration. */ }
    };
    const auto cancel_gameplay=[&](const char* reason="render_context_lost") noexcept {
        g_stationary_fire.Interrupt();
        g_stationary_aim.Invalidate();
        CancelLongGunGrip();
        g_virtual_holsters.Invalidate();
        ResetPhysicalBowDraw(reason);
        g_java_player_bridge.InvalidateDuelInput();
        g_duel_tutorial.Reset();
        (void)PublishReloadFeedbackOwner(0, 0, {});
        if(g_stereo_callbacks.publish_tutorial_owner)
            g_stereo_callbacks.publish_tutorial_owner(g_stereo_callbacks.context,0);
        CoJReloadTraceSample trace{};
        trace.sequence=g_stereo_frame_sequence.load(std::memory_order_acquire);
        trace.reason=reason;
        EmitReloadTrace(snapshot.command.reload_trace_enabled,trace);
        g_interaction_action_gate.Cancel();
        g_physical_punch.Reset();
        g_motion_reload.Cancel();
        const auto manual_before=g_manual_reload.phase();
        if(g_manual_reload.Cancel()&&snapshot.command.reload_trace_enabled)
            EmitEvent("manual_reload_session","cancelled","phase_before="+
                std::to_string(static_cast<int>(manual_before))+";phase_after=3;reason="+reason);
        (void)g_java_player_bridge.CancelManualReload();
        g_manual_reload_presentation=false;
        g_reload_pinch_last_hand=-1;
        g_reload_pinch_last_applied=false;
        (void)g_java_player_bridge.ClearSingleRoundReload();
        g_gameplay_controls={}; g_contextual_shoulder={}; g_gameplay_commands={};
        g_gameplay_owner={}; g_physical_crouch_state={};g_mounted_input.Invalidate();
        g_gameplay_owner_release_pending=true;
        if (g_java_player_bridge.TryApplyGameplayInput({},nullptr,
            CoJInputDispatchPhase::all,0.0F,0,&input_trace))
            g_gameplay_owner_release_pending=false;
    };
    const auto reject_render_input_context=[&]() noexcept {
        g_stationary_fire.Interrupt();
        g_stationary_aim.Invalidate();
        CancelLongGunGrip();
        g_virtual_holsters.Invalidate();
        ResetPhysicalBowDraw("render_input_context");
        // These dispatches precede this frame's body/hand/eye transactions.
        // Do not call native cancellation after the selected level was lost.
        g_physical_punch.Reset();g_motion_reload.Cancel();(void)g_manual_reload.Cancel();
        g_manual_reload_presentation=false;
        g_gameplay_controls={};g_contextual_shoulder={};g_gameplay_commands={};g_mounted_input.Invalidate();
        g_gameplay_owner_release_pending=true;
        (void)PublishReloadFeedbackOwner(0,0,{});
        InvalidateStereoEyePair();
        try {
            EmitEvent("render_input_level_context","rejected",
                "native_continuation=false;new_body_eye_transactions=false;native_action_replayed=false");
        } catch(...) { /* Optional rejection telemetry cannot invoke native recovery. */ }
    };
    // The last ray survives native update/shot consumption but never a failed,
    // menu, disabled-tracking or incomplete next render sample.
    (void)g_java_player_bridge.TryPublishWeaponRay(0, {}, {}, false);
    (void)g_java_player_bridge.TryPublishWeaponRay(1, {}, {}, false);
    (void)g_java_player_bridge.TryPublishInteractionRay({}, {}, false);
    // Camera-owned actor leases must retire before any Refresh, natural render,
    // or tracking-disabled exit can replace/advance the captured native owner.
    RestoreAppliedArmRotations(g_stereo_frame_sequence.load(std::memory_order_acquire),"pending_entry");
    if (g_left_arm_rotation.active || g_right_arm_rotation.active) {
        InvalidateStereoEyePair();
        return;
    }
    std::string stale_weapon_error;
    if (!g_java_player_bridge.RestoreTrackedHands(&stale_weapon_error)) {
        cancel_gameplay();
        EmitEvent("body_hand_restore","failed",stale_weapon_error);
        if(!EyeRenderCallbacksEnabled())ForwardNaturalRender(original,owner,view);
        return;
    }
    if (!g_java_player_bridge.RestoreTrackedWeapons(&stale_weapon_error)) {
        cancel_gameplay();
        EmitEvent("controller_weapon_restore", "failed", stale_weapon_error);
        if(!EyeRenderCallbacksEnabled())ForwardNaturalRender(original,owner,view);
        return;
    }
    if (!RestoreRoomScaleBodyOffset(g_stereo_frame_sequence.load(std::memory_order_acquire),"pending_entry")) {
        InvalidateStereoEyePair();
        return;
    }
    if(g_long_gun_quarantined){
        // The native fault still disables new tracked mutations in the bridge,
        // but verified cleanup must not disable ordinary fire forever. Start
        // the existing physical release barrier before any resumed consumer.
        g_long_gun_quarantined=false;
        CancelLongGunGrip();
        g_gameplay_controls={};g_gameplay_commands={};g_mounted_input.Invalidate();
        g_gameplay_owner_release_pending=true;
    }
    if (g_stereo_callbacks.set_capture_readback_enabled) {
        g_stereo_callbacks.set_capture_readback_enabled(
            g_stereo_callbacks.context,
            snapshot.command.capture_readback_enabled &&
                snapshot.command.second_eye_render_enabled);
    }
    // Retained restoration takes priority over disabling tracking/capture.
    if(g_camera_only_restore.camera &&
        !RestorePendingCameraOnlyState(CameraForView(view))) {
        cancel_gameplay("camera_only_restoration_pending");
        (void)UpdateLocalHeadVisibility(false,g_stereo_frame_sequence.load(std::memory_order_acquire));
        if(!EyeRenderCallbacksEnabled())ForwardNaturalRender(original,owner,view);
        return;
    }
    if (!snapshot.command.tracking_enabled || !StereoCallbacksReady()) {
        cancel_gameplay("tracking_disabled_or_callbacks_unavailable");
        (void)UpdateLocalHeadVisibility(
            false,
            g_stereo_frame_sequence.load(std::memory_order_acquire));
        ForwardNaturalRender(original,owner,view);
        return;
    }

    void* camera = CameraForView(view);
    if (!camera) {
        cancel_gameplay();
        ForwardNaturalRender(original,owner,view);
        return;
    }

    CameraRenderStateSnapshot natural_render_state{};
    if (!CaptureCameraRenderState(camera, natural_render_state)) {
        cancel_gameplay();
        EmitEvent(
            "camera_native_stereo_state", "unavailable",
            "camera=" + std::to_string(reinterpret_cast<std::uintptr_t>(camera)));
        ForwardNaturalRender(original,owner,view);
        return;
    }

    CameraStereoFrameSample sample{};
    if (!g_stereo_callbacks.begin_frame(g_stereo_callbacks.context, sample) ||
        !sample.hmd_pose.pose.orientation_valid || sample.hmd_pose.sequence == 0 ||
        sample.eyes[0].eye != cojvr::runtime::Eye::left ||
        sample.eyes[1].eye != cojvr::runtime::Eye::right) {
        cancel_gameplay();
        (void)UpdateLocalHeadVisibility(
            false,
            g_stereo_frame_sequence.load(std::memory_order_acquire));
        ForwardNaturalRender(original,owner,view);
        return;
    }

    g_pose_tracker.SetEnabled(true);
    input_trace.pose_sequence = sample.hmd_pose.sequence;
    input_trace.native_context = sample.native_gameplay_context_token;
    bool explicit_recenter_requested = false;
    if (sample.recenter_requested) {
        g_pose_tracker.RequestRecenter();
        explicit_recenter_requested = true;
        EmitEvent(
            "camera_hmd_recenter_requested", "ok",
            "source=openvr_global_action;pose_sequence=" +
                std::to_string(sample.hmd_pose.sequence));
    }
    if (snapshot.command.recenter &&
        FirstForGeneration(g_recenter_command_generation, snapshot.generation)) {
        g_pose_tracker.RequestRecenter();
        explicit_recenter_requested = true;
    }
    const std::uint64_t prior_recenter = g_pose_tracker.last_recenter_sequence();
    cojvr::runtime::Pose relative_head_pose{};
    if (!g_pose_tracker.Update(sample.hmd_pose) ||
        !g_pose_tracker.CurrentPose(relative_head_pose)) {
        cancel_gameplay();
        (void)UpdateLocalHeadVisibility(
            false,
            g_stereo_frame_sequence.load(std::memory_order_acquire));
        ForwardNaturalRender(original,owner,view);
        return;
    }
    g_body_tracker.SetHeadPose(relative_head_pose);
    g_body_tracker.UpdatePlayerSpace(relative_head_pose);
    cojvr::runtime::Pose relative_left_controller{};
    cojvr::runtime::Pose relative_right_controller{};
    cojvr::runtime::Pose relative_left_aim{};
    cojvr::runtime::Pose relative_right_aim{};
    (void)g_pose_tracker.TransformPose(sample.left_controller, relative_left_controller);
    (void)g_pose_tracker.TransformPose(sample.right_controller, relative_right_controller);
    (void)g_pose_tracker.TransformPose(sample.left_aim, relative_left_aim);
    (void)g_pose_tracker.TransformPose(sample.right_aim, relative_right_aim);
    g_body_tracker.SetHandPoses(relative_left_controller, relative_right_controller);
    const bool recentered = g_pose_tracker.last_recenter_sequence() != 0 &&
        g_pose_tracker.last_recenter_sequence() != prior_recenter;
    if (recentered) {
        // Recenter adopts the current native heading as its reference even if
        // a duel owns rotation and therefore suppresses later actor yaw writes.
        ResetBodyYawOwnership();
        EmitEvent(
            "camera_hmd_recentered", "ok",
            "generation=" + std::to_string(snapshot.generation) +
                ";pose_sequence=" + std::to_string(sample.hmd_pose.sequence) +
                ";stereo=true");
    }

    const std::uint64_t frame_sequence =
        g_stereo_frame_sequence.fetch_add(1, std::memory_order_acq_rel) + 1;
    input_trace.frame_sequence = frame_sequence;
    // This branch precedes native UI/input dispatch and every locomotion,
    // body, hand, weapon and reload pipeline. Recheck on the game owner thread:
    // a proxy's earlier observation cannot authorize a stale cinematic sample.
    CoJPresentationOwner presentation{};
    bool presentation_observed=!sample.cinematic_immersive&&
        g_java_player_bridge.TryGetActiveGamePresentationOwner(presentation);
    if(sample.cinematic_immersive || sample.settings_input_captured ||
        !presentation_observed || presentation.blocked()) {
        cancel_gameplay(sample.settings_input_captured?"settings_input_captured":"native_presentation_owner");
        g_loading_ui_input_gate={};
        g_loading_ui_resume_pending=false;
        g_wheel_selection_gate={};
        g_physical_view_height_state.Reset();
        g_physical_view_height_generation=0;
        RestoreAppliedArmRotations(frame_sequence,"camera_only_entry");
        const bool body_restored=RestoreRoomScaleBodyOffset(frame_sequence,"camera_only_entry");
        const bool head_restored=UpdateLocalHeadVisibility(false,frame_sequence);
        if(sample.cinematic_immersive)
            presentation_observed=g_java_player_bridge.TryGetActiveGamePresentationOwner(presentation);
        const bool restored=body_restored&&head_restored&&
            !g_left_arm_rotation.active&&!g_right_arm_rotation.active&&CameraForView(view)==camera;
        if(!CoJCameraOnlyStereoAllowed(presentation,presentation_observed,
            sample.cinematic_immersive,sample.settings_input_captured,restored,
            g_gameplay_owner_release_pending,sample.cinematic_movie_epoch)) {
            static thread_local unsigned movie_rejections=0;
            if(sample.cinematic_immersive&&movie_rejections<16) {
                ++movie_rejections;
                try {
                    EmitEvent("immersive_movie_camera_only","rejected",
                        "frame_sequence="+std::to_string(frame_sequence)+
                        ";movie_epoch="+std::to_string(presentation.movie_input_epoch)+
                        ";sample_movie_epoch="+std::to_string(sample.cinematic_movie_epoch)+
                        ";owner_observed="+std::to_string(presentation_observed)+
                        ";movie_allowed="+std::to_string(presentation.immersive_movie_allowed())+
                        ";body_restored="+std::to_string(body_restored)+
                        ";head_restored="+std::to_string(head_restored)+
                        ";arms_restored="+std::to_string(!g_left_arm_rotation.active&&!g_right_arm_rotation.active)+
                        ";release_pending="+std::to_string(g_gameplay_owner_release_pending));
                } catch(...) {}
            }
            ForwardNaturalRender(original,owner,view);
            return;
        }
        const bool skip_requested=sample.cinematic_immersive&&!sample.settings_input_captured&&
            sample.cinematic_skip_requested&&sample.cinematic_movie_epoch&&
            sample.cinematic_movie_epoch==presentation.movie_input_epoch;
        if(skip_requested&&g_gameplay_owner_release_pending) {
            (void)g_movie_skip_dispatch.Consume(true,sample.hmd_pose.sequence,sample.native_gameplay_context_token);
        } else if(skip_requested) {
            bool context_restored=false;
            CoJMovieSkipResult skip_result{};skip_result.reason="render_context_unavailable";
            const bool delivered=DispatchWithRenderLevelContext(owner,[&]() noexcept {
                return DispatchCameraMovieSkipPress(sample.hmd_pose.sequence,sample.native_gameplay_context_token,
                    sample.cinematic_movie_epoch,&skip_result);
            },context_restored);
            if(!context_restored){reject_render_input_context();return;}
            EmitEvent("immersive_movie_skip",delivered?"delivered":"not_delivered",
                "frame_sequence="+std::to_string(frame_sequence)+";route=native_module_escape;gameplay=false;attempted="+
                std::to_string(skip_result.attempted)+";reason="+skip_result.reason);
            // The original consumer can replace the movie/camera or start a
            // fade synchronously. Never render another eye with its preimage.
            CoJPresentationOwner after_skip{};
            const bool observed=!skip_result.attempted&&
                g_java_player_bridge.TryGetActiveGamePresentationOwner(after_skip);
            if(!CoJContinueMovieAfterSkip(skip_result,observed,after_skip,sample.cinematic_movie_epoch)){
                ForwardNaturalRender(original,owner,view);
                return;
            }
        }
        // Admission above covers both Movie and black-belt/sequence owners;
        // never infer retention from the existence of a Java Movie object.
        movie_reference_frame.admitted=sample.cinematic_immersive;
        RenderCameraOnlyStereo(original,owner,view,camera,natural_render_state,
            sample,relative_head_pose,relative_left_controller,relative_right_controller,
            relative_left_aim,relative_right_aim,frame_sequence,snapshot.command.second_eye_render_enabled,
            sample.cinematic_immersive);
        return;
    }
    if(recentered && explicit_recenter_requested) {
        (void)RecoverArmTrackingAfterRecenter(frame_sequence,g_pose_tracker.last_recenter_sequence());
    }
    const bool ui_select_pressed =
        sample.ui_select_left_pressed || sample.ui_select_right_pressed ||
        sample.ui_accept_pressed;
    bool game_timer_frozen = false;
    bool game_timer_valid = false;
    std::string game_timer_error;
    game_timer_valid = g_java_player_bridge.TryGetActiveGameTimerFrozen(
        game_timer_frozen, &game_timer_error);
    if (ShouldDispatchCoJNativeUiNavigation(sample.pause_pressed, sample.ui_back_pressed,
            game_timer_valid, game_timer_frozen)) {
        CoJUiDispatchRoute back_route = CoJUiDispatchRoute::none;
        std::string back_error;
        bool context_restored=false;
        const bool backed = DispatchWithRenderLevelContext(owner,[&]() noexcept {
            return g_java_player_bridge.TryDispatchUiBackPress(&back_error,&back_route);
        },context_restored);
        if(!context_restored) { reject_render_input_context();return; }
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";source=" << (sample.pause_pressed ? "right_options" : "right_circle")
                   << ";route="
                   << CoJUiBackDispatchRouteName(back_route);
            if (!back_error.empty()) detail << ";detail=" << back_error;
            EmitEvent("native_stereo_ui_back", backed ? "applied" : "failed", detail.str());
        } catch (...) {
        }
    }
    if (sample.pause_pressed) {
        // Navigation can change timer ownership before this frame dispatches gameplay.
        game_timer_valid = g_java_player_bridge.TryGetActiveGameTimerFrozen(
            game_timer_frozen, &game_timer_error);
    }
    if (frame_sequence <= 8 || (frame_sequence % 30) == 0) {
        CoJSubtitleRuntimeState subtitle_state{};
        std::string subtitle_error;
        const bool subtitle_observed =
            g_java_player_bridge.TryObserveSubtitleState(subtitle_state, &subtitle_error);
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";subtitles_enabled="
                   << (subtitle_state.subtitles_enabled ? "true" : "false")
                   << ";dialog_playing="
                   << (subtitle_state.dialog_playing ? "true" : "false")
                   << ";current_line_visible="
                   << (subtitle_state.current_line_visible ? "true" : "false")
                   << ";dialog_subtitle_visible="
                   << (subtitle_state.dialog_subtitle_visible ? "true" : "false")
                   << ";diagnostic="
                   << CoJSubtitleDiagnosticStateName(
                          subtitle_observed,
                          subtitle_state.subtitles_enabled,
                          subtitle_state.dialog_playing,
                          subtitle_state.dialog_subtitle_visible);
            if (!subtitle_error.empty()) detail << ";detail=" << subtitle_error;
            EmitEvent(
                "subtitle_state",
                subtitle_observed ? "observed" : "unavailable",
                detail.str());
        } catch (...) {
        }
    }
    const CoJLoadingUiInputResult loading_ui_input = g_loading_ui_input_gate.Update(
        game_timer_valid,
        game_timer_frozen,
        ui_select_pressed,
        sample.gameplay.fire_left,
        sample.gameplay.fire_right);
    if (loading_ui_input.dispatch_select) {
        bool current_ui_is_loading = false;
        CoJUiDispatchRoute ui_route = CoJUiDispatchRoute::none;
        std::string ui_error;
        bool context_restored=false;
        const bool dispatched = DispatchWithRenderLevelContext(owner,[&]() noexcept {
            return g_java_player_bridge.TryDispatchUiSelectPress(
                true,&current_ui_is_loading,&ui_error,nullptr,&ui_route);
        },context_restored);
        if(!context_restored) { reject_render_input_context();return; }
        if (dispatched) g_loading_ui_resume_pending = true;
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";source="
                   << (sample.ui_accept_pressed
                           ? "right_cross"
                           : (sample.ui_select_left_pressed ? "left_l2" : "right_r2"))
                   << ";game_timer_valid=" << (game_timer_valid ? "true" : "false")
                   << ";game_timer_frozen=" << (game_timer_frozen ? "true" : "false")
                   << ";current_ui_is_loading="
                   << (current_ui_is_loading ? "true" : "false")
                   << ";fire_suppressed_until_release=true"
                   << ";route=" << CoJUiDispatchRouteName(ui_route);
            if (!ui_error.empty()) detail << ";detail=" << ui_error;
            EmitEvent(
                "loading_ui_select",
                dispatched ? "applied" : "failed",
                detail.str());
        } catch (...) {
        }
    }
    if (g_loading_ui_resume_pending && !ui_select_pressed) {
        bool resumed_timer_frozen = false;
        std::string resumed_timer_error;
        const bool resumed_timer_valid =
            g_java_player_bridge.TryGetActiveGameTimerFrozen(
                resumed_timer_frozen, &resumed_timer_error);
        if (resumed_timer_valid && !resumed_timer_frozen) {
            EmitEvent(
                "loading_ui_resume",
                "observed",
                "frame_sequence=" + std::to_string(frame_sequence) +
                    ";game_timer_valid=true;game_timer_frozen=false;route=LawmanModule.TimerStart");
            g_loading_ui_resume_pending = false;
        }
    }
    // Native blocking-UI ownership is authoritative even when the compositor
    // has not uploaded a flat frame. Apply neutral input policy on this owner
    // thread so no short timer transition can leave the control latch alive.
    bool mounted=false;
    bool mounted_available=sample.gameplay.active &&
        g_java_player_bridge.Refresh(nullptr) && g_java_player_bridge.TryObserveMounted(mounted);
    std::uint64_t mounted_generation = mounted_available ? g_java_player_bridge.being_generation() : 0;
    const auto reset_gameplay_owner=[&]() noexcept {
        g_stationary_fire.Interrupt();
        g_stationary_aim.Invalidate();
        g_virtual_holsters.Invalidate();
        ResetPhysicalBowDraw("gameplay_owner_changed");
        g_physical_punch.Reset();
        (void)PublishReloadFeedbackOwner(0, 0, {});
        CoJReloadTraceSample trace{};
        trace.sequence=g_stereo_frame_sequence.load(std::memory_order_acquire);
        trace.reason="native_gameplay_owner_changed";
        EmitReloadTrace(snapshot.command.reload_trace_enabled,trace);
        g_interaction_action_gate.Cancel();
        g_motion_reload.Cancel();
        const auto manual_before=g_manual_reload.phase();
        if(g_manual_reload.Cancel()&&snapshot.command.reload_trace_enabled)
            EmitEvent("manual_reload_session","cancelled","phase_before="+
                std::to_string(static_cast<int>(manual_before))+";phase_after=3;reason=native_gameplay_owner_changed");
        (void)g_java_player_bridge.CancelManualReload();
        g_manual_reload_presentation=false;
        g_reload_pinch_last_hand=-1;
        g_reload_pinch_last_applied=false;
        (void)g_java_player_bridge.ClearSingleRoundReload();
        g_gameplay_controls={}; g_contextual_shoulder={}; g_gameplay_commands={};
        g_physical_crouch_state={}; g_gameplay_owner_release_pending=true;g_mounted_input.Invalidate();
    };
    if (g_gameplay_owner.Update(mounted_available,mounted,g_java_player_bridge.being_generation()))
        reset_gameplay_owner();
    if (g_gameplay_owner_release_pending && g_java_player_bridge.TryApplyGameplayInput({},nullptr,
        CoJInputDispatchPhase::all,0.0F,0,&input_trace))
        g_gameplay_owner_release_pending=false;
    const auto raw_reload_input = sample.gameplay;
    const bool mounted_motion=mounted_available&&mounted&&raw_reload_input.active&&
        !loading_ui_input.suppress_gameplay&&game_timer_valid&&!game_timer_frozen&&
        (std::abs(raw_reload_input.move.y)>.04F||raw_reload_input.kick);
    runtime::PublishMountedMotion(mounted_motion);
    // Intent and the native owner are observed here; only the presenter can
    // establish whether a fresh pair actually receives peripheral dimming.
    static bool last_mounted_motion=false;
    static unsigned mounted_motion_transitions=0;
    const bool mounted_motion_changed=mounted_motion!=last_mounted_motion;
    last_mounted_motion=mounted_motion;
    if((mounted_motion_changed&&mounted_motion_transitions<256)||
       (mounted_available&&mounted&&ShouldObserveBodyFrame(frame_sequence))) {
        if(mounted_motion_changed&&mounted_motion_transitions<256)++mounted_motion_transitions;
        try {
            std::ostringstream detail;
            detail<<"frame_sequence="<<frame_sequence<<";pose_sequence="<<sample.hmd_pose.sequence
                <<";mounted_available="<<mounted_available<<";mounted="<<mounted
                <<";input_active="<<raw_reload_input.active<<";move_y="<<raw_reload_input.move.y
                <<";kick="<<raw_reload_input.kick<<";loading_suppressed="<<loading_ui_input.suppress_gameplay
                <<";timer_valid="<<game_timer_valid<<";timer_frozen="<<game_timer_frozen
                <<";published="<<mounted_motion<<";lease_ms=150;source=mounted_input_intent";
            EmitEvent("horse_comfort_motion","observed",detail.str());
        } catch (...) {}
    }
    sample.gameplay = g_gameplay_controls.Update(sample.gameplay,
        snapshot.command.vr_gameplay_input_enabled && game_timer_valid && !game_timer_frozen &&
            !g_gameplay_owner_release_pending,
        sample.objectives_requested);
    cojvr::runtime::GameplayInputState gameplay_input = sample.gameplay;
    bool duel_active = false;
    std::string duel_error;
    const bool duel_owner_known = gameplay_input.active &&
        g_java_player_bridge.TryObserveDuel(duel_active, &duel_error);
    if (!duel_owner_known || !duel_active || recentered) {
        g_java_player_bridge.InvalidateDuelInput();
        g_duel_tutorial.Reset();
        if(g_stereo_callbacks.publish_tutorial_owner)
            g_stereo_callbacks.publish_tutorial_owner(g_stereo_callbacks.context,0);
    }
    const bool long_gun_probe_allowed=snapshot.command.reload_trace_enabled && gameplay_input.active &&
        duel_owner_known && !duel_active && mounted_available && !mounted && !recentered &&
        sample.native_gameplay_context_token!=0 &&
        !g_arm_rotation_faulted && !g_left_arm_rotation.active && !g_right_arm_rotation.active &&
        !g_room_scale_body_offset.active && !g_room_scale_body_offset.faulted;
    if(!long_gun_probe_allowed)g_long_gun_probe={};
    else {
        auto& probe=g_long_gun_probe;
        const auto generation=g_java_player_bridge.being_generation();
        const auto context=sample.native_gameplay_context_token;
        const auto now=MonotonicMicroseconds();
        if(probe.generation!=generation || probe.context!=context || now<probe.last_attempt_us) {
            probe={};probe.generation=generation;probe.context=context;
        }
        const bool fire=raw_reload_input.active && raw_reload_input.fire_right;
        if(probe.known_rifle && fire && !probe.fire_down)probe.burst_until_us=now+4000000;
        probe.fire_down=fire;
        const bool burst=probe.known_rifle && now<probe.burst_until_us;
        // Periodic discovery/idle reference plus a bounded 20 Hz burst around
        // trigger intent. Intent is never a native shot acknowledgement.
        if(now && (!burst || now-probe.last_attempt_us>=50000) &&
            (ShouldObserveBodyFrame(frame_sequence) || burst)) {
            probe.last_attempt_us=now;
            CoJLongGunSupportSnapshot observed{};
            const bool read=g_java_player_bridge.TryObserveLongGunSupport(observed);
            if(read && generation==g_java_player_bridge.being_generation()) {
                if(probe.weapon!=observed.weapon_id) {
                    probe.weapon=observed.weapon_id;probe.samples=probe.idle_samples=0;
                    probe.last_sample_us=0;
                }
                if(!probe.known_rifle && fire)probe.burst_until_us=now+4000000;
                probe.known_rifle=true;
                if(probe.samples<240 && (burst || observed.firing || probe.idle_samples<8)) {
                    const auto gap=probe.last_sample_us?now-probe.last_sample_us:0;
                    ++probe.samples;if(!burst && !observed.firing)++probe.idle_samples;
                    probe.last_sample_us=now;
                    try {
                        const auto states=[](const auto& values) {return std::to_string(values[0])+","+
                            std::to_string(values[1])+","+std::to_string(values[2])+","+std::to_string(values[3]);};
                        std::string detail="schema=1;frame_sequence="+std::to_string(frame_sequence)+
                            ";player_generation="+std::to_string(generation)+";native_context="+std::to_string(context)+
                            ";player_id="+std::to_string(observed.player_id)+";weapon_id="+std::to_string(observed.weapon_id)+
                            ";weapon_class="+observed.weapon_class+";sample_us="+std::to_string(now)+
                            ";sample_gap_us="+std::to_string(gap)+";sample_index="+std::to_string(probe.samples)+
                            ";states_right="+states(observed.states[0])+";states_left="+states(observed.states[1])+
                            ";two_handed_right=true,true,true;two_handed_left=false,false,false"+
                            ";phase="+(observed.firing?"ordinary_fire_tuple":"ordinary_idle_tuple")+
                            ";holder_element="+std::to_string(observed.holder_element)+
                            ";support_element="+std::to_string(observed.support_element);
                        const auto append=[&](const char* name,const auto& frame) {
                            detail+=";"+std::string(name)+"="+RuntimeVectorText(frame.position)+
                                ";"+name+"_up="+RuntimeVectorText(frame.up)+
                                ";"+name+"_forward="+RuntimeVectorText(frame.forward);
                        };
                        append("root",observed.root);append("holder",observed.holder);append("support",observed.support);
                        append("support_in_weapon",observed.support_in_weapon);
                        detail+=";source=natural_pre_body;units=cm;read_only=true;contact_admission=false;"
                            "attachment_admission=false;cycle_qualified=false";
                        EmitEvent("rifle_support_reference","observed",detail);
                    }catch(...) {}
                }
            } else if(!burst)probe.known_rifle=false;
        }
    }
    // Winchester uses native rifle reload phases; observe them without applying
    // the pistol 20/21/22 admission rules or changing Square's native dispatch.
    // Intent opens a bounded burst, while a confirmed native reload maintains
    // sampling through its animation. All events are opt-in and value-only.
    const bool winchester_reload_allowed=snapshot.command.reload_trace_enabled &&
        gameplay_input.active && duel_owner_known && !duel_active &&
        mounted_available && !mounted && !recentered &&
        sample.native_gameplay_context_token!=0;
    const auto end_winchester_window=[&](const CoJWinchesterProbeEnd& end) noexcept {
        if(!end.reason)return;
        try{EmitEvent("winchester_native_reload","window_end",
            "schema=1;frame_sequence="+std::to_string(frame_sequence)+
            ";player_generation="+std::to_string(end.generation)+
            ";native_context="+std::to_string(end.context)+
            ";weapon_id="+std::to_string(end.weapon_id)+
            ";weapon_class="+CoJWinchesterClassName(end.weapon_class)+
            ";sample_us="+std::to_string(end.sample_us)+
            ";last_sample_us="+std::to_string(end.last_sample_us)+
            ";sample_index="+std::to_string(end.sample_index)+
            ";reason="+end.reason+";manual_admission=false");}catch(...){}
    };
    if(!winchester_reload_allowed)end_winchester_window(g_winchester_reload_probe.Reset());
    else {
        auto& probe=g_winchester_reload_probe;
        const auto generation=g_java_player_bridge.being_generation();
        const auto context=sample.native_gameplay_context_token;
        const auto now=MonotonicMicroseconds();
        const auto tick=probe.Begin({now,generation,context,
            raw_reload_input.active&&raw_reload_input.reload,
            raw_reload_input.active&&raw_reload_input.fire_right});
        end_winchester_window(tick.end);
        if(tick.poll){
            CoJWinchesterReloadSnapshot observed{};
            const bool read=g_java_player_bridge.TryObserveWinchesterReload(observed);
            const auto witness=probe.Record(read&&generation==g_java_player_bridge.being_generation(),
                {observed.weapon_id,observed.weapon_class,observed.native_reloading,
                 observed.ammo_readback,observed.rifle_reserve});
            end_winchester_window(witness.before);
            if(witness.emit){
                    try {
                        const auto four=[](const auto& v){return std::to_string(v[0])+","+
                            std::to_string(v[1])+","+std::to_string(v[2])+","+std::to_string(v[3]);};
                        const auto three=[](const auto& v){return std::to_string(v[0])+","+
                            std::to_string(v[1])+","+std::to_string(v[2]);};
                        std::string detail="schema=1;frame_sequence="+std::to_string(frame_sequence)+
                            ";player_generation="+std::to_string(generation)+";native_context="+std::to_string(context)+
                            ";player_id="+std::to_string(observed.player_id)+";weapon_id="+std::to_string(observed.weapon_id)+
                            ";weapon_class="+CoJWinchesterClassName(observed.weapon_class)+
                            ";sample_us="+std::to_string(now)+
                            ";sample_gap_us="+std::to_string(witness.sample_gap_us)+";sample_index="+std::to_string(witness.sample_index)+
                            ";states_right="+four(observed.states[0])+";states_left="+four(observed.states[1])+
                            ";weapons_right="+three(observed.weapon_present[0])+";weapons_left="+three(observed.weapon_present[1])+
                            ";two_handed_right="+three(observed.two_handed[0])+
                            ";two_handed_left="+three(observed.two_handed[1])+
                            ";anim_right="+std::to_string(observed.animation_id[0])+
                            ";anim_left="+std::to_string(observed.animation_id[1])+
                            ";anim_time_right="+std::to_string(observed.animation_time[0])+
                            ";anim_time_left="+std::to_string(observed.animation_time[1])+
                            ";anim_duration_right="+std::to_string(observed.animation_duration[0])+
                            ";anim_duration_left="+std::to_string(observed.animation_duration[1])+
                            ";native_reloading="+std::to_string(observed.native_reloading)+
                            ";carrying="+std::to_string(observed.carrying)+
                            ";dead="+std::to_string(observed.dead)+
                            ";ammo_readback="+std::to_string(observed.ammo_readback)+
                            ";rifle_reserve="+std::to_string(observed.rifle_reserve)+
                            ";ammo_readback_delta="+std::to_string(witness.ammo_delta)+
                            ";reserve_delta="+std::to_string(witness.reserve_delta)+
                            ";pose_valid="+std::to_string(observed.pose_valid);
                        if(observed.pose_valid){
                            detail+=";holder_element="+std::to_string(observed.holder_element)+
                                ";support_element="+std::to_string(observed.support_element);
                            const auto append=[&](const char* name,const auto& basis){
                                detail+=";"+std::string(name)+"="+RuntimeVectorText(basis.position)+
                                    ";"+name+"_up="+RuntimeVectorText(basis.up)+
                                    ";"+name+"_forward="+RuntimeVectorText(basis.forward);
                            };
                            append("root",observed.root);
                            append("holder",observed.holder);
                            append("support",observed.support);
                            append("support_in_weapon",observed.support_in_weapon);
                        }
                        detail+=";source=native_read_only;units=cm;manual_admission=false;phase=unclassified";
                        EmitEvent("winchester_native_reload","observed",detail);
                    }catch(...){}
            } else if(witness.unavailable){
                try{EmitEvent("winchester_native_reload","unavailable",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";player_generation="+std::to_string(generation)+
                    ";native_context="+std::to_string(context)+
                    ";owner_or_phase_unavailable=true;manual_admission=false");}catch(...){}
            }
            end_winchester_window(witness.after);
        }
    }
    // New, unresolved indexed-ammunition boundary only. No ordinary-session
    // polling, cross-poll delta inference or manual weapon admission follows.
    if(winchester_reload_allowed&&g_indexed_reload_events<32&&g_indexed_reload_attempts<120){
        const auto now=GetTickCount64();
        if(now>=g_indexed_reload_next_ms){
            g_indexed_reload_next_ms=now+350;++g_indexed_reload_attempts;
            CoJIndexedReloadSnapshot indexed{};
            if(g_java_player_bridge.TryObserveIndexedReload(sample.native_gameplay_context_token,indexed)){
                ++g_indexed_reload_events;
                try{EmitEvent("indexed_native_reload","observed",
                    "schema=1;frame_sequence="+std::to_string(frame_sequence)+
                    ";player_generation="+std::to_string(indexed.context.player_generation)+
                    ";native_context="+std::to_string(indexed.context.native_context)+
                    ";weapon_class="+indexed_reload_detail::GetProfile(indexed.weapon_class).name+
                    ";player_id="+std::to_string(indexed.player_id)+";weapon_id="+std::to_string(indexed.weapon_id)+
                    ";armed_hand="+std::to_string(indexed.armed_hand)+
                    ";loaded="+std::to_string(indexed.loaded[0])+","+std::to_string(indexed.loaded[1])+
                    ";reserve_pistol="+std::to_string(indexed.reserves[0])+
                    ";reserve_rifle="+std::to_string(indexed.reserves[1])+
                    ";reserve_shotgun="+std::to_string(indexed.reserves[2])+
                    ";sample_ms="+std::to_string(now)+
                    ";synchronous_scope=0;transfer_proven=false;manual_admission=false");}catch(...){}
            }
        }
    }
    const bool on_foot_crouch_owner = mounted_available && !mounted;
    const bool physical_crouch = g_physical_crouch_state.Update(
        sample.gameplay.active && relative_head_pose.position_valid && on_foot_crouch_owner,
        recentered,
        relative_head_pose.position.y);
    gameplay_input.crouch = ResolveCoJCrouchAction(
        gameplay_input.crouch, physical_crouch, mounted_available, mounted);
    float physical_view_correction = UpdatePhysicalViewHeight(
        natural_render_state,
        gameplay_input.active && !loading_ui_input.suppress_gameplay && relative_head_pose.position_valid,
        relative_head_pose.position.y, physical_crouch, sample.gameplay.crouch, recentered,
        mounted_available, mounted, frame_sequence);
    float head_relative_move_yaw_degrees = 0.0F;
    bool head_relative_move_valid = false;
    // Observe the exact cached scope owner before locomotion/body policy. The
    // later optics read is fresh after gameplay dispatch (R3 may change Focus).
    const auto scope_body_generation=g_java_player_bridge.being_generation();
    CoJFocusZoom scope_body_focus{};
    const bool rifle_scope_body_owned=gameplay_input.active&&
        snapshot.command.vr_gameplay_input_enabled&&!loading_ui_input.suppress_gameplay&&
        g_java_player_bridge.TryObserveFocusZoom(scope_body_focus)&&
        scope_body_generation!=0&&scope_body_generation==g_java_player_bridge.being_generation()&&
        scope_body_focus.valid&&scope_body_focus.scoped&&scope_body_focus.scope_visible&&
        scope_body_focus.scoped_weapon!=0;
    if (gameplay_input.active && relative_head_pose.orientation_valid) {
        const bool locomotion_yaw_owned = g_body_yaw_owned &&
            g_body_yaw_generation != 0 &&
            g_body_yaw_generation == g_java_player_bridge.being_generation();
        const BodyYawOwnershipUpdate locomotion_body_yaw = BuildBodyYawOwnershipUpdate(
            relative_head_pose,
            BodyYawCompensationForCurrentPlayer(),
            locomotion_yaw_owned,
            recentered,
            mounted_available && !mounted && mounted_generation != 0 &&
                mounted_generation == g_java_player_bridge.being_generation(),rifle_scope_body_owned);
        if (locomotion_body_yaw.valid) {
            // BodyYawOwnershipUpdate uses the game's yaw sign. Runtime stick
            // coordinates use +X right/+Y forward, so invert the residual to
            // obtain positive-right physical head yaw. The dispatcher shapes
            // the controller axes before rotating them into the actor frame.
            head_relative_move_yaw_degrees = locomotion_body_yaw.head_relative_move_yaw_degrees;
            head_relative_move_valid = locomotion_body_yaw.actor_update_allowed;
        }
    }
    if (loading_ui_input.suppress_gameplay) {
        gameplay_input = {};
    } else if (loading_ui_input.suppress_fire) {
        gameplay_input.fire_left = false;
        gameplay_input.fire_right = false;
    }
    // Long-gun claims precede every Action, holster and fire consumer. Keep
    // feeding real physical samples through loss so L1/L2 releases cannot leak.
    CoJLongGunGripInput long_gun_input{};CoJLongGunGripGeometry long_gun_geometry{};
    long_gun_input.player_generation=g_java_player_bridge.being_generation();
    long_gun_input.context=sample.native_gameplay_context_token;
    auto& grip_controls=long_gun_input.controls;
    grip_controls.input_generation=raw_reload_input.input_context_generation;
    grip_controls.sequence=sample.hmd_pose.sequence;
    grip_controls.now_ms=MonotonicMicroseconds()/1000;
    grip_controls.sample_time_ms=g_long_gun_sample_clock.Observe(
        grip_controls.input_generation,grip_controls.sequence,grip_controls.now_ms);
    grip_controls.enabled=snapshot.command.body_ik_enabled&&snapshot.command.independent_hands_enabled&&
        snapshot.command.vr_gameplay_input_enabled;
    grip_controls.grip_available=raw_reload_input.active&&(raw_reload_input.digital_available&(1U<<6))!=0;
    grip_controls.grip_held=raw_reload_input.interact;
    grip_controls.support_trigger_available=raw_reload_input.active&&(raw_reload_input.digital_available&1U)!=0;
    grip_controls.support_trigger_held=raw_reload_input.fire_left;
    grip_controls.recentered=recentered;
    // Capture radius/mismatch are prototype ergonomics; they establish no
    // physical fit or native collision volume. The point is measured each owner.
    grip_controls.acquisition_radius_m=.10F;
    bool long_gun_equipment=false;
    for(bool selected:gameplay_input.equipment_select)long_gun_equipment|=selected;
    grip_controls.eligible=gameplay_input.active&&game_timer_valid&&!game_timer_frozen&&
        mounted_available&&!mounted&&duel_owner_known&&!duel_active&&!loading_ui_input.suppress_gameplay&&
        !g_arm_rotation_faulted&&!g_room_scale_body_offset.faulted&&!g_long_gun_quarantined&&
        g_manual_reload.phase()==CoJManualReloadPhase::ready&&!g_bow_draw_session.active()&&
        !gameplay_input.weapon_radial&&!raw_reload_input.weapon_radial&&!raw_reload_input.reload&&
        !gameplay_input.reload&&!long_gun_equipment&&!gameplay_input.hands&&!gameplay_input.discard_weapon&&
        !gameplay_input.weapon_next&&!gameplay_input.weapon_previous&&!gameplay_input.quick_load&&
        !gameplay_input.quick_save&&(!raw_reload_input.fire_right||g_long_gun_grip.attached());
    if(grip_controls.eligible&&!g_long_gun_grip.attached()){
        CoJInteractionSelection selection{};
        grip_controls.eligible=g_java_player_bridge.TryObserveInteractionSelection(selection)&&selection.valid&&
            selection.executing_id==0;
    }
    grip_controls.tracking_valid=grip_controls.eligible&&ReadLongGunGripGeometry(natural_render_state,
        physical_view_correction,relative_head_pose,relative_left_controller,relative_right_controller,
        relative_right_aim,long_gun_geometry);
    g_long_gun_claim=g_long_gun_grip.Update(long_gun_input,long_gun_geometry);
    if(snapshot.command.reload_trace_enabled){
        auto& trace=g_long_gun_admission_trace;const auto& d=g_long_gun_claim.diagnostic;
        const bool press=grip_controls.grip_available&&grip_controls.grip_held&&!trace.held;
        if(grip_controls.grip_available)trace.held=grip_controls.grip_held;
        if(grip_controls.grip_available&&!grip_controls.grip_held){
            trace.release_sequence=grip_controls.sequence;trace.release_input=grip_controls.input_generation;
            trace.release_epoch=long_gun_geometry.native.object_epoch;trace.release_context=long_gun_input.context;
            trace.release_eligible=grip_controls.eligible;trace.release_spatial=d.spatially_admitted;
        }
        const auto now=MonotonicMicroseconds();
        const bool rifle=long_gun_geometry.native.valid||g_long_gun_probe.known_rifle;
        // Read-only, at most 128 samples per process and 10 Hz during a hold.
        // Capture the preceding observed release too, without admitting it.
        if(rifle&&grip_controls.grip_available&&grip_controls.grip_held&&trace.samples<128&&
            (press||(!trace.last_us)||(now>=trace.last_us&&now-trace.last_us>=100000))){
            ++trace.samples;trace.last_us=now;
            try{std::ostringstream detail;
                const auto contact=BuildCoJLongGunAcquisitionFrame(long_gun_geometry);
                const auto profile=CoJLongGunContact(long_gun_geometry.native.weapon_class);
                detail<<"schema=1;frame_sequence="<<frame_sequence<<";pose_sequence="<<grip_controls.sequence
                    <<";input_generation="<<grip_controls.input_generation<<";player_generation="<<long_gun_input.player_generation
                    <<";native_context="<<long_gun_input.context<<";object_epoch="<<long_gun_geometry.native.object_epoch
                    <<";enabled="<<grip_controls.enabled<<";eligible="<<grip_controls.eligible
                    <<";tracking_valid="<<grip_controls.tracking_valid<<";read_stage="<<long_gun_geometry.read_failure
                    <<";native_qualified="<<d.native_qualified<<";frame_valid="<<d.frame_valid
                    <<";spatially_admitted="<<d.spatially_admitted<<";support_on_original_side="<<d.support_on_original_side
                    <<";native_firing="<<long_gun_geometry.native.firing<<";contact_distance_m="<<d.contact_distance_m
                    <<";contact_source=mesh_foreend;contact_element="<<long_gun_geometry.native.contact_element
                    <<";contact_element_name="<<(profile.element?profile.element:"unavailable")
                    <<";ordinary_contact_valid="<<contact.contact.valid
                    <<";ordinary_contact_x_cm="<<contact.contact.position.x
                    <<";ordinary_contact_y_cm="<<contact.contact.position.y
                    <<";ordinary_contact_z_cm="<<contact.contact.position.z
                    <<";source_span_m="<<d.source_span_m<<";target_span_m="<<d.target_span_m
                    <<";support_error_m="<<d.support_error_m<<";radius_m="<<grip_controls.acquisition_radius_m
                    <<";grip_available="<<grip_controls.grip_available<<";grip_held="<<grip_controls.grip_held
                    <<";trigger_available="<<grip_controls.support_trigger_available
                    <<";trigger_held="<<grip_controls.support_trigger_held<<";now_ms="<<grip_controls.now_ms
                    <<";sample_time_ms="<<grip_controls.sample_time_ms<<";manual_phase="<<static_cast<int>(g_manual_reload.phase())
                    <<";bow_active="<<g_bow_draw_session.active()<<";quarantined="<<g_long_gun_quarantined
                    <<";gameplay_active="<<gameplay_input.active<<";timer_valid="<<game_timer_valid<<";timer_frozen="<<game_timer_frozen
                    <<";mounted_available="<<mounted_available<<";mounted="<<mounted<<";duel_known="<<duel_owner_known
                    <<";duel_active="<<duel_active<<";loading_suppressed="<<loading_ui_input.suppress_gameplay
                    <<";arm_fault="<<g_arm_rotation_faulted<<";body_fault="<<g_room_scale_body_offset.faulted
                    <<";recentered="<<recentered<<";radial="<<gameplay_input.weapon_radial<<";raw_radial="<<raw_reload_input.weapon_radial
                    <<";reload="<<gameplay_input.reload<<";raw_reload="<<raw_reload_input.reload<<";equipment="<<long_gun_equipment
                    <<";hands="<<gameplay_input.hands<<";discard="<<gameplay_input.discard_weapon
                    <<";weapon_next="<<gameplay_input.weapon_next<<";weapon_previous="<<gameplay_input.weapon_previous
                    <<";quick_load="<<gameplay_input.quick_load<<";quick_save="<<gameplay_input.quick_save
                    <<";right_trigger_held="<<raw_reload_input.fire_right
                    <<";stage="<<static_cast<int>(g_long_gun_claim.claim.stage)<<";acquired="<<g_long_gun_claim.claim.acquired
                    <<";release_pose_sequence="<<trace.release_sequence<<";release_input_generation="<<trace.release_input
                    <<";release_object_epoch="<<trace.release_epoch<<";release_context="<<trace.release_context
                    <<";release_eligible="<<trace.release_eligible<<";release_spatial="<<trace.release_spatial
                    <<";read_only=true;physical_acceptance=unverified";
                EmitEvent("long_gun_grip_admission","observed",detail.str());}catch(...){}
        }
    }
    if(g_long_gun_claim.claim.cancelled)(void)g_java_player_bridge.ClearLongGunGripOwner();
    FilterCoJLongGunGripInput(g_long_gun_claim.claim,gameplay_input);
    if(g_long_gun_claim.claim.consume_grip){
        g_interaction_action_gate.Cancel();
        // Match holster arbitration: retire a failed shoulder pulse before it
        // can merge into a frame now owned by a different physical grip intent.
        gameplay_input.digital_available&=~(1U<<9);
    }
    if(g_long_gun_claim.claim.acquired||g_long_gun_claim.claim.cancelled||g_long_gun_claim.claim.released)
        try{EmitEvent("long_gun_grip",g_long_gun_claim.claim.acquired?"acquired":
            g_long_gun_claim.claim.released?"released":"cancelled",
            "frame_sequence="+std::to_string(frame_sequence)+";input_generation="+
            std::to_string(grip_controls.input_generation)+";native_reload=true;physical_acceptance=unverified");}catch(...){}
    g_gameplay_commands.CaptureAndMerge(gameplay_input);
    CoJGameplayUiSnapshot native_gameplay_ui{};
    if (gameplay_input.active && !loading_ui_input.suppress_gameplay &&
        g_java_player_bridge.Refresh(nullptr)) {
        (void)g_java_player_bridge.TryObserveGameplayUi(native_gameplay_ui);
    }
    // Keep a denied gesture visible, but deliver only owned/permitted sectors.
    auto wheel_input = gameplay_input;
    g_wheel_selection_gate.Update(gameplay_input, native_gameplay_ui.inventory);
    CoJVirtualHolsterSample holster_sample{};
    holster_sample.raw=raw_reload_input;
    FilterCoJLongGunGripInput(g_long_gun_claim.claim,holster_sample.raw);
    holster_sample.inventory=native_gameplay_ui.inventory;
    holster_sample.head=relative_head_pose;
    holster_sample.grips={relative_right_controller,relative_left_controller};
    holster_sample.player=g_java_player_bridge.being_generation();
    holster_sample.context=sample.native_gameplay_context_token;
    holster_sample.sequence=sample.hmd_pose.sequence;
    holster_sample.now_us=MonotonicMicroseconds();
    holster_sample.allowed=gameplay_input.active && snapshot.command.body_ik_enabled &&
        snapshot.command.independent_hands_enabled && snapshot.command.vr_gameplay_input_enabled &&
        game_timer_valid && !game_timer_frozen && mounted_available && !mounted &&
        duel_owner_known && !duel_active && !recentered && !loading_ui_input.suppress_gameplay &&
        !g_arm_rotation_faulted && !g_room_scale_body_offset.faulted && !g_bow_draw_session.active();
    // Only a possible press needs synchronous native life/carry/reload/state
    // proof. No JNI mutation or new persistent inventory replica is introduced.
    const bool holster_guides_enabled=runtime::CurrentHolsterGuidesEnabled();
    // A manual session owns ammunition before holsters. Still reserve a grip
    // pressed in a holster zone so a denied attempt cannot become Action/Kick.
    if(holster_sample.allowed && g_manual_reload.phase()==CoJManualReloadPhase::ready &&
        (raw_reload_input.kick||raw_reload_input.interact||holster_guides_enabled)){
        // Passive cached selection only: do not replay a trace or CanActivate.
        // A positive world owner keeps fresh L1 Action even inside a holster.
        (void)g_java_player_bridge.TryObserveInteractionSelection(holster_sample.interaction);
        holster_sample.native_ready=g_java_player_bridge.TryObserveVirtualHolsterReady();
    }
    const int holster_channel=g_virtual_holsters.Update(holster_sample,gameplay_input);
    holster_sample.selection_blocked=g_virtual_holsters.selection_blocked();
    holster_sample.ready_hands=g_virtual_holsters.ready_hands();
    if(holster_channel>=0)try{
        EmitEvent("virtual_holster","requested","frame_sequence="+std::to_string(frame_sequence)+
            ";channel="+std::to_string(holster_channel)+";pose_sequence="+
            std::to_string(holster_sample.sequence)+
            ";source=head_relative_gesture;native_selection=true;socket_contact=false;success=unobserved");
    }catch(...){}
    if (!gameplay_input.active || loading_ui_input.suppress_gameplay) {
        sample.left_fingers = {};
        sample.right_fingers = {};
    }
    // Tip axes drive the tracked weapon. The verified muzzle cache below
    // survives until the native per-hand shot consumers use it.
    ControllerAimFrameObservation aim_observation{};
    if (!loading_ui_input.suppress_gameplay) {
        UpdateControllerAim(
            natural_render_state,
            relative_head_pose,
            physical_view_correction,
            relative_left_controller,
            relative_right_controller,
            relative_left_aim,
            relative_right_aim,
            gameplay_input.active,
            frame_sequence,
            aim_observation);
    }
    const bool gameplay_changed = !g_gameplay_telemetry_initialized ||
        GameplayInputChanged(gameplay_input, g_last_gameplay_telemetry);
    std::string gameplay_input_error;
    // Native F calls CheckTriggers synchronously. Publish the left Sense aim
    // before its dispatch, preserving the native range and selection predicates.
    CameraProbeInteractionRay interaction_ray{};
    CameraProbeBasis interaction_basis{};
    CameraProbeVector interaction_position{};
    JavaPlayerPosition interaction_actor{};
    if (gameplay_input.active && !g_long_gun_claim.claim.consume_grip && g_java_player_bridge.Refresh(nullptr) &&
        g_java_player_bridge.TryGetPosition(interaction_actor, nullptr) &&
        ReadNaturalCameraFrame(natural_render_state, interaction_basis, interaction_position)) {
        auto interaction_pose = relative_head_pose;
        const auto room_scale = BuildCollisionSafeRoomScaleTranslation(relative_head_pose.position);
        if (room_scale.valid) {
            interaction_pose.position = room_scale.render_head_position;
            interaction_pose.position.y += physical_view_correction / kGameUnitsPerMeter;
        } else {
            interaction_pose.position_valid = false;
        }
        const bool yaw_owned = g_body_yaw_owned &&
            g_body_yaw_generation == g_java_player_bridge.being_generation();
        const auto yaw = BuildBodyYawOwnershipUpdate(relative_head_pose,
            BodyYawCompensationForCurrentPlayer(), yaw_owned, recentered);
        interaction_ray = BuildTrackedHandInteractionRay(interaction_position, interaction_basis,
            relative_head_pose,interaction_pose,relative_left_aim,
            yaw.valid ? yaw.camera_compensation_degrees : 0.0F);
    }
    std::string interaction_error;
    const bool interaction_published = g_java_player_bridge.TryPublishInteractionRay(
        {interaction_ray.origin.x, interaction_ray.origin.y, interaction_ray.origin.z},
        {interaction_ray.direction.x, interaction_ray.direction.y, interaction_ray.direction.z},
        interaction_ray.valid, &interaction_error);
    gameplay_input.interact=g_interaction_action_gate.Update(
        gameplay_input.active && interaction_ray.valid && interaction_published,
        raw_reload_input.active && !g_long_gun_claim.claim.consume_grip && (raw_reload_input.digital_available & (1U<<6))!=0,
        raw_reload_input.interact,gameplay_input.interact);
    if (gameplay_input.interact || ShouldObserveBodyFrame(frame_sequence)) {
        try {
            EmitEvent("controller_interaction_gaze", interaction_ray.valid && interaction_published
                ? "published" : "left_hand_unavailable",
                "frame_sequence=" + std::to_string(frame_sequence) +
                ";owner=BeingTriggered.CheckTriggers;source=left_controller_aim;native_range=preserved;detail=" +
                interaction_error);
        } catch (...) {}
    }
    // Observe the exact owner immediately before ordinary native dispatch.
    // Pending interaction/UI/equipment intents cancel rather than retarget a
    // completed journey. No new ammo/state/animation mutation occurs here.
    CoJMotionReloadOwner reload_owner{};
    CoJMotionReloadDiagnostic reload_diagnostic{};
    const bool motion_reload_context = gameplay_input.active &&
        snapshot.command.body_ik_enabled && snapshot.command.independent_hands_enabled &&
        snapshot.command.vr_gameplay_input_enabled && game_timer_valid && !game_timer_frozen &&
        mounted_available && !mounted && !loading_ui_input.suppress_gameplay;
    bool reload_owner_observed = false;
    if (motion_reload_context)
        reload_owner_observed = g_java_player_bridge.TryObserveMotionReloadOwner(
            reload_owner, &reload_diagnostic);
    CoJMotionReloadOwner native_reload_owner{};
    CoJMotionReloadDiagnostic native_reload_diagnostic{};
    if(motion_reload_context && !reload_owner_observed && !reload_diagnostic.player_dead &&
        (reload_diagnostic.reason==CoJMotionReloadRejectReason::dead_or_reloading ||
         reload_diagnostic.reason==CoJMotionReloadRejectReason::two_handed ||
         reload_diagnostic.reason==CoJMotionReloadRejectReason::armed_state)) {
        if(!g_java_player_bridge.TryObserveNativeReloadRecoveryOwner(native_reload_owner,&native_reload_diagnostic)) {
            reload_diagnostic.reason=native_reload_diagnostic.reason==CoJMotionReloadRejectReason::none
                ?CoJMotionReloadRejectReason::jni_failure:native_reload_diagnostic.reason;
            reload_diagnostic.player_dead|=native_reload_diagnostic.player_dead;
            for(int hand=0;hand<2;++hand)
                reload_diagnostic.attacking[hand]|=native_reload_diagnostic.attacking[hand];
        }
    }
    // Grip continuity divides displacement by fresh-sample elapsed time.
    // GetTickCount64 has ~15.6 ms granularity here: two valid 90 Hz poses can
    // share a tick, turning every nonzero carry step into a tracking jump.
    const std::uint64_t reload_now_ms = MonotonicMicroseconds()/1000;
    const bool reload_trigger_held = raw_reload_input.fire_left || raw_reload_input.fire_right;
    const bool reload_diagnostic_changed = reload_diagnostic.reason != g_motion_reload_last_reject;
    if (motion_reload_context && !reload_owner_observed &&
        (reload_diagnostic_changed || (reload_trigger_held &&
            reload_now_ms - g_motion_reload_last_diagnostic_ms >= 500))) {
        try {
            std::ostringstream detail;
            const char* reload_weapon_class = nullptr;
            if (reload_diagnostic.armed_hand == 0 || reload_diagnostic.armed_hand == 1) {
                (void)g_java_player_bridge.TryObserveMotionReloadWeaponClassName(
                    reload_diagnostic.armed_hand, reload_weapon_class);
            }
            detail << "frame_sequence=" << frame_sequence
                   << ";reason=" << CoJMotionReloadRejectReasonName(reload_diagnostic.reason)
                   << ";native_recovery_valid=" << native_reload_owner.valid
                   << ";native_recovery_weapon=" << native_reload_owner.weapon_id
                   << ";armed_hand=" << reload_diagnostic.armed_hand
                   << ";weapon_class=" << (reload_weapon_class ? reload_weapon_class : "unknown")
                   << ";trigger_left=" << raw_reload_input.fire_left
                   << ";trigger_right=" << raw_reload_input.fire_right;
            for (int hand = 0; hand < 2; ++hand) {
                detail << ";h" << hand << "_states="
                       << reload_diagnostic.states[hand][0] << ','
                       << reload_diagnostic.states[hand][1] << ','
                       << reload_diagnostic.states[hand][2] << ','
                       << reload_diagnostic.states[hand][3]
                       << ";h" << hand << "_weapons="
                       << reload_diagnostic.weapon_present[hand][0] << ','
                       << reload_diagnostic.weapon_present[hand][1] << ','
                       << reload_diagnostic.weapon_present[hand][2]
                       << ";h" << hand << "_occupied=" << reload_diagnostic.occupied[hand];
                detail << ";h" << hand << "_recovery_states=";
                for(const int state:native_reload_diagnostic.states[hand])detail << state << ',';
            }
            EmitEvent("motion_reload_owner", "rejected", detail.str());
        } catch (...) {}
        g_motion_reload_last_diagnostic_ms = reload_now_ms;
    }
    if (motion_reload_context) g_motion_reload_last_reject = reload_diagnostic.reason;
    const auto prior_reload_stage = g_motion_reload.stage();
    const auto reload_mode=ResolveCoJReloadMode(snapshot.command.manual_reload_installed,
        g_manual_reload_archive_verified.load(std::memory_order_acquire)&&
            (!snapshot.command.manual_reload_installed||g_java_player_bridge.HasLoadedManualReloadCapability()),
        runtime::CurrentManualReloadPreference());
    const bool legacy_motion_reload=reload_mode==CoJReloadMode::legacy_motion;
    const bool manual_reload_enabled=reload_mode==CoJReloadMode::manual&&snapshot.command.independent_hands_enabled;
    CoJManualReloadInput manual_input{};
    manual_input.enabled=manual_reload_enabled;
    manual_input.schofield_motion=snapshot.command.schofield_motion&&manual_reload_enabled&&
        g_java_player_bridge.HasLoadedSchofieldMotionCapability();
    if((!manual_reload_enabled&&!legacy_motion_reload)||g_manual_reload.native_cleanup_pending()) {
        manual_input.native_cleanup_pending=!g_java_player_bridge.CancelManualReload(nullptr,true)||
            !g_java_player_bridge.ClearSingleRoundReload();
    }
    manual_input.allowed=motion_reload_context;manual_input.recentered=recentered;
    manual_input.player=g_java_player_bridge.being_generation();manual_input.context=sample.native_gameplay_context_token;
    manual_input.sequence=sample.hmd_pose.sequence;manual_input.now=reload_now_ms;manual_input.raw=raw_reload_input;
    manual_input.native_reload_held=g_java_player_bridge.AppliedGameplayCommands().reload;
    manual_input.admission=reload_owner;manual_input.recovery=native_reload_owner;
    // Manual eligibility may reject an alternate/attack state before class
    // lookup. Prove native-only ownership independently; never turn a JNI or
    // identity failure into permission, or enable another manual profile.
    const bool native_fallback_observable=manual_input.enabled&&motion_reload_context&&
        (raw_reload_input.reload||g_manual_reload.waiting_for_shot_reload())&&
        !reload_owner_observed&&!reload_diagnostic.player_dead&&
        (reload_diagnostic.reason==CoJMotionReloadRejectReason::unsupported_weapon||
         reload_diagnostic.reason==CoJMotionReloadRejectReason::armed_state||
         reload_diagnostic.reason==CoJMotionReloadRejectReason::support_state||
         reload_diagnostic.reason==CoJMotionReloadRejectReason::dead_or_reloading);
    const bool native_only_reload=native_fallback_observable&&
        g_java_player_bridge.TryObserveNativeReloadFallback(&manual_input.after_shot);
    manual_input.native_fallback_allowed=(reload_owner.valid&&!reload_owner.SupportsManual())||
        native_only_reload||
        (mounted_available&&mounted)||
        reload_diagnostic.reason==CoJMotionReloadRejectReason::no_armed_weapon||
        reload_diagnostic.reason==CoJMotionReloadRejectReason::support_weapon||
        reload_diagnostic.reason==CoJMotionReloadRejectReason::support_occupied||
        reload_diagnostic.reason==CoJMotionReloadRejectReason::two_handed;
    manual_input.head=relative_head_pose;manual_input.left=relative_left_controller;manual_input.right=relative_right_controller;
    int paired_hand=g_manual_reload.paired_hand();
    if(manual_input.schofield_motion&&motion_reload_context){
        if(paired_hand>=0){
            manual_input.native_fallback_allowed=false;
            (void)g_java_player_bridge.TryObserveDualSchofieldReloadOwner(paired_hand,true,manual_input.recovery);
        }else if(!reload_owner_observed&&g_manual_reload.phase()==CoJManualReloadPhase::ready){
            CoJReloadTraceSnapshot right{};
            if(g_java_player_bridge.TryObserveReloadTrace(right,true,-1,0,true)){
                manual_input.native_fallback_allowed=false;
                const int selected=SelectCoJDualSchofieldHand(right,manual_input.head,manual_input.right,manual_input.left);
                paired_hand=selected<0?0:selected;
                if(raw_reload_input.reload&&selected>=0&&
                    g_java_player_bridge.TryObserveDualSchofieldReloadOwner(paired_hand,false,reload_owner))
                    manual_input.admission=reload_owner;
                if(paired_hand==0)manual_input.native=right;
            }
        }
    }
    if(manual_input.enabled&&motion_reload_context&&!manual_input.native.valid)
        (void)g_java_player_bridge.TryObserveReloadTrace(manual_input.native,true,
            g_manual_reload.selected_index(),paired_hand,manual_input.schofield_motion);
    if(native_fallback_observable&&raw_reload_input.reload) {
        EmitEvent("native_reload_fallback",manual_input.AllowsNativeFallback()?"admitted":manual_input.after_shot.valid?"deferred":"withheld",
            "frame_sequence="+std::to_string(frame_sequence)+
            ";reason="+CoJMotionReloadRejectReasonName(reload_diagnostic.reason)+
            ";player_generation="+std::to_string(manual_input.player)+
            ";native_context="+std::to_string(manual_input.context)+
            ";manual_profile_added=false;ammo_write=false");
    }
    manual_input.armed_aim=manual_input.native.armed_hand==0?relative_right_aim:relative_left_aim;
    const auto reload_feedback_owner = PublishReloadFeedbackOwner(
        manual_input.player, manual_input.context, manual_input.native);
    const auto manual_before=g_manual_reload.phase();
    const auto carry_before=g_manual_reload.gesture_stage();
    const bool carried_before=carry_before==runtime::MotionReloadGestureStage::carrying||
        carry_before==runtime::MotionReloadGestureStage::replenished_carrying;
    const auto* mouth=CoJReloadMouthElement(manual_input.native);
    manual_input.winchester_receiver=snapshot.command.winchester_receiver&&mouth&&std::string_view(mouth)=="GunBody";
    const bool uses_loading_mouth=manual_input.UsesLoadingMouth();
    ReloadMouthCapture mouth_capture{};
    bool mouth_available=false;
    if(uses_loading_mouth&&manual_reload_enabled&&motion_reload_context&&
        manual_input.native.probe_status==2&&(raw_reload_input.digital_available&3U)==3U){
        const auto a=manual_input.left.position,b=manual_input.right.position;
        const bool near_rifle=manual_input.winchester_receiver&&std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<.40F;
        const bool free_trigger=manual_input.native.armed_hand==0?raw_reload_input.fire_left:raw_reload_input.fire_right;
        const bool need_tip=carried_before||free_trigger;
        mouth_available=(near_rifle||need_tip)&&ReadReloadMouthPreview(natural_render_state,
            physical_view_correction,manual_input,relative_left_aim,relative_right_aim,mouth_capture,need_tip);
        if(mouth_available)
            manual_input.receiver=ReloadMouthInput(mouth_capture,manual_input.winchester_receiver);
    }
    auto manual_result=g_manual_reload.Update(gameplay_input,manual_input);
    if(snapshot.command.reload_trace_enabled&&manual_result.schofield_motion){
        const auto& motion=manual_result.schofield_sample;
        static std::uint64_t last_motion_sample_ms=0;
        if(motion.classified||manual_result.start||manual_result.cancel||manual_before!=g_manual_reload.phase()||
            reload_now_ms<last_motion_sample_ms||reload_now_ms-last_motion_sample_ms>=50){
            last_motion_sample_ms=reload_now_ms;
            try{
                std::ostringstream detail;
                detail<<"frame_sequence="<<frame_sequence<<";pose_sequence="<<manual_input.sequence
                    <<";sample_ms="<<reload_now_ms<<";interval_ms="<<motion.interval_ms
                    <<";weapon_id="<<manual_input.native.weapon_id<<";armed_hand="<<manual_input.native.armed_hand
                    <<";player_generation="<<manual_input.player<<";native_context="<<manual_input.context
                    <<";input_generation="<<raw_reload_input.input_context_generation
                    <<";phase_before="<<static_cast<int>(manual_before)
                    <<";phase_after="<<static_cast<int>(g_manual_reload.phase())
                    <<";probe_status="<<manual_input.native.probe_status
                    <<";trigger_available_mask="<<(raw_reload_input.digital_available&3U)
                    <<";fire_left="<<raw_reload_input.fire_left<<";fire_right="<<raw_reload_input.fire_right
                    <<";square="<<raw_reload_input.reload<<";carried="<<carried_before
                    <<";state="<<motion.state<<";down_m="<<motion.down_m<<";back_m="<<motion.back_m
                    <<";aim_y="<<motion.aim_y<<";pitch_delta_rad="<<motion.pitch_delta<<";step_m="<<motion.step_m
                    <<";progress_m="<<motion.progress_m<<";peak_mps="<<motion.peak_mps
                    <<";intent="<<(motion.classified?manual_result.reason:"none");
                EmitEvent("schofield_motion",motion.classified?"classified":"sampled",detail.str());
            }catch(...){}
        }
    }
    bool pair_mouth_preview=false;
    if(snapshot.command.reload_trace_enabled&&manual_result.tracked&&!manual_result.cancel){
        const auto& gesture=manual_result.gesture;
        const bool carrying=gesture.cartridge_held&&gesture.claimed_hand==gesture.cartridge_hand;
        const bool release=carried_before&&gesture.claimed_hand<2&&
            !(gesture.claimed_hand==0?raw_reload_input.fire_right:raw_reload_input.fire_left)&&
            (g_manual_reload.gesture_stage()==runtime::MotionReloadGestureStage::ready||
             g_manual_reload.gesture_stage()==runtime::MotionReloadGestureStage::replenished_ready);
        if(release||(carrying&&manual_result.target.valid&&ShouldObserveBodyFrame(frame_sequence))){
            if(manual_input.winchester_receiver){
                try{EmitEvent("winchester_receiver_contact",manual_result.insert?"release_admitted":"sampled",
                    "frame_sequence="+std::to_string(frame_sequence)+";release="+std::to_string(release)+
                    ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
                    ";weapon_class="+manual_input.native.weapon_class+
                    ";mouth_valid="+std::to_string(manual_input.receiver.mouth_valid)+
                    ";tip_valid="+std::to_string(manual_input.receiver.tip_valid)+
                    ";outside_cm="+std::to_string(manual_input.receiver.outside_cm)+
                    ";alignment="+std::to_string(manual_input.receiver.alignment)+
                    ";within_capture="+std::to_string(manual_input.receiver.within_capture));}catch(...){}
            }
            if(g_reload_mouth_trace_budget.CanSample(manual_input.native,release)){
                ReloadMouthCapture capture{};
                const bool available=uses_loading_mouth?mouth_available:
                    ReadReloadMouthPreview(natural_render_state,physical_view_correction,manual_input,
                        relative_left_aim,relative_right_aim,capture,true);
                if(available){
                    const auto& preview=uses_loading_mouth?mouth_capture.preview:capture.preview;
                    pair_mouth_preview=ObserveReloadMouthPreview(preview,manual_input,frame_sequence,release,
                        manual_result.insert)&&!manual_result.insert;
                }
            }
        }
    }
    if(manual_result.start)g_reload_depth_observation_budget=6;
    runtime::ReloadInsertionFeedback manual_feedback{};
    manual_feedback.input_generation=raw_reload_input.input_context_generation;
    manual_feedback.diagnostics=snapshot.command.reload_trace_enabled;
    manual_feedback.owner_token=reload_feedback_owner;
    std::string manual_error;
    unsigned schofield_ejected_rounds=0;
    auto insertion_pose_native=manual_input.native;
    if(manual_result.cancel&&manual_reload_enabled){
        const bool schofield_close=std::string_view(manual_result.reason)=="schofield_wrist_close";
        if(schofield_close){
            bool context_restored=true;
            const bool completed=DispatchWithRenderLevelContext(owner,[&]() noexcept {
                return g_java_player_bridge.CancelManualReload(&manual_error);
            },context_restored);
            if(!context_restored){reject_render_input_context();return;}
            CoJReloadTraceSnapshot after{};
            const bool observed=g_java_player_bridge.TryObserveReloadTrace(after,true,-1,paired_hand,true)&&
                after.valid&&after.probe_valid&&after.weapon_id==manual_input.native.weapon_id&&
                after.armed_hand==manual_input.native.armed_hand&&
                after.support_weapon_id==manual_input.native.support_weapon_id;
            try{
                EmitEvent("schofield_close","requested",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
                    ";weapon_class="+manual_input.native.weapon_class+
                    ";armed_hand="+std::to_string(manual_input.native.armed_hand)+
                    ";close_completed="+std::to_string(completed)+
                    ";state_observed="+std::to_string(observed)+
                    ";probe_status_after="+std::to_string(observed?after.probe_status:0)+
                    ";ammo_unchanged="+std::to_string(observed&&after.loaded==manual_input.native.loaded&&
                        after.reserves==manual_input.native.reserves&&
                        after.support_loaded==manual_input.native.support_loaded&&
                        after.schofield_spent==manual_input.native.schofield_spent));
            }catch(...){}
        }else (void)g_java_player_bridge.CancelManualReload(&manual_error);
    }
    g_manual_reload_presentation=manual_result.tracked;
    if(manual_result.supervise&&
        !g_java_player_bridge.TryKeepManualReloadAlive(&manual_error)){
        (void)g_manual_reload.Cancel();(void)g_java_player_bridge.CancelManualReload(&manual_error);
        g_manual_reload_presentation=false;manual_result.insert=false;manual_result.unload=false;manual_result.gesture={};
        manual_result.eject_empty=false;
        manual_result.cancel=true;manual_result.reason="native_supervision_failed";
    }
    if(manual_result.eject_empty&&snapshot.command.reload_trace_enabled)try{
        EmitEvent("schofield_empty_eject","visual", "frame_sequence="+std::to_string(frame_sequence)+
            ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
            ";armed_hand="+std::to_string(manual_input.native.armed_hand)+";ammo_write=false");
    }catch(...){}
    if(manual_result.unload){
        auto unload=CoJSchofieldUnloadResult::fault;
        bool context_restored=true;
        const bool completed=DispatchWithRenderLevelContext(owner,[&]() noexcept {
            return g_java_player_bridge.TryUnloadSchofield(unload,&manual_error);
        },context_restored);
        if(!context_restored){reject_render_input_context();return;}
        const auto& before=manual_input.native;
        CoJReloadTraceSnapshot after{};
        const bool same=g_java_player_bridge.TryObserveReloadTrace(after,true,-1,paired_hand,true)&&
            after.valid&&after.probe_valid&&
            manual_input.player==g_java_player_bridge.being_generation()&&
            after.probe_status==2&&after.weapon_id==before.weapon_id&&after.armed_hand==before.armed_hand&&
            after.kind==before.kind&&after.capacities==before.capacities&&before.weapon_class&&
            after.support_weapon_id==before.support_weapon_id&&after.support_loaded==before.support_loaded&&
            after.weapon_class&&IsCoJSchofield(before.weapon_class)&&
            std::string_view(after.weapon_class)==before.weapon_class;
        auto reserve=before.reserves;
        const auto expected_reserve=static_cast<std::int64_t>(reserve[0])+before.ammo_readback;
        const bool confirmed=completed&&unload==CoJSchofieldUnloadResult::returned_to_reserve&&
            same&&after.loaded==std::array<int,2>{}&&after.schofield_spent==0&&
            after.reserves[0]==expected_reserve&&after.reserves[1]==reserve[1]&&after.reserves[2]==reserve[2];
        const bool reserve_full=unload==CoJSchofieldUnloadResult::reserve_full;
        const bool declined=completed&&(reserve_full||unload==CoJSchofieldUnloadResult::guard_declined)&&
            same&&after.loaded==before.loaded&&after.reserves==reserve&&
            after.schofield_spent==(reserve_full?0:before.schofield_spent);
        if(!confirmed&&!declined){
            (void)g_manual_reload.Cancel();(void)g_java_player_bridge.CancelManualReload();
            g_manual_reload_presentation=false;manual_result.tracked=false;manual_result.cancel=true;
            manual_result.reason="schofield_unload_uncertain";
        }
        if(confirmed){
            g_manual_reload.NoteSchofieldUnloadConfirmed();
            insertion_pose_native=after;
            schofield_ejected_rounds=static_cast<unsigned>(before.ammo_readback+before.schofield_spent);
        }
        if(declined){
            if(reserve_full)schofield_ejected_rounds=static_cast<unsigned>(before.schofield_spent);
            manual_result.unload_refusal=reserve_full?CoJReloadRefusal::reserve_full:CoJReloadRefusal::native_guard;
            manual_feedback.unload_refused=true;
            manual_feedback.hand=static_cast<std::uint8_t>(before.armed_hand);
            manual_feedback.event_sequence=frame_sequence;
        }
        const char* reason=confirmed?(before.ammo_readback?"returned_to_reserve":"spent_cases_ejected"):
            declined?(reserve_full?"reserve_full":"native_guard"):
            !completed?"dispatch_failed":unload==CoJSchofieldUnloadResult::fault?"native_fault":"readback_mismatch";
        try{
            EmitEvent("schofield_unload",confirmed?"accepted":declined?"declined":"uncertain",
                "frame_sequence="+std::to_string(frame_sequence)+";weapon_id="+std::to_string(before.weapon_id)+
                ";weapon_class="+before.weapon_class+
                ";armed_hand="+std::to_string(before.armed_hand)+";reason="+reason+
                ";loaded_before="+std::to_string(before.ammo_readback)+";loaded_after="+std::to_string(after.ammo_readback)+
                ";spent_before="+std::to_string(before.schofield_spent)+";spent_after="+std::to_string(after.schofield_spent)+
                ";support_loaded_before="+std::to_string(before.support_loaded)+
                ";support_loaded_after="+std::to_string(after.support_loaded)+
                ";reserve_before="+std::to_string(before.reserve_readback)+";reserve_after="+std::to_string(after.reserve_readback)+
                ";native_call_completed="+std::to_string(completed)+";same_wait_owner="+std::to_string(same)+
                ";feedback="+(confirmed?"ejection_qualified":declined?"refusal_qualified":"none"));
        }catch(...){}
    }
    if(manual_result.eject_empty||schofield_ejected_rounds){
        manual_feedback.ejected=true;
        manual_feedback.hand=static_cast<std::uint8_t>(manual_input.native.armed_hand);
        manual_feedback.event_sequence=frame_sequence;
    }
    if(manual_result.insert){
        bool accepted=false;
        bool context_restored=true;
        const bool completed=manual_result.schofield_motion?
            DispatchWithRenderLevelContext(owner,[&]() noexcept {
                return g_java_player_bridge.TryInsertSchofieldBundle(accepted,&manual_error);
            },context_restored):g_java_player_bridge.TryInsertManualRound(accepted,&manual_error,manual_result.selected_index);
        if(!context_restored){reject_render_input_context();return;}
        g_manual_reload.CompleteInsertion(completed,accepted,manual_result);
        if(manual_result.cancel){(void)g_java_player_bridge.CancelManualReload();
            g_manual_reload_presentation=false;}
        CoJReloadTraceSnapshot after{};
        (void)g_java_player_bridge.TryObserveReloadTrace(after,true,manual_result.selected_index,
            paired_hand,manual_result.schofield_motion);
        insertion_pose_native=after;
        manual_feedback.owner_token=PublishReloadFeedbackOwner(
            manual_input.player, manual_input.context, after);
        if(CoJUnitManualInsertionObserved(completed,accepted,manual_input.native,after,manual_result.selected_index,
            manual_result.schofield_motion)){
            manual_feedback.accepted=true;
            manual_feedback.hand=static_cast<std::uint8_t>(manual_result.chest_insert?
                manual_input.native.armed_hand:1-manual_input.native.armed_hand);
            manual_feedback.event_sequence=frame_sequence;
            const auto appearance=CoJHeldReloadCartridgeAppearance(manual_input.native,manual_result.selected_index);
            if(appearance==runtime::ReloadCartridgeAppearance::rifle)
                manual_feedback.pulse=runtime::ReloadInsertionPulse::crisp;
            if(appearance==runtime::ReloadCartridgeAppearance::shotgun)
                manual_feedback.pulse=runtime::ReloadInsertionPulse::firm;
        }
        if(snapshot.command.reload_trace_enabled)try{
            const auto counts=[](const auto& values){std::string text;
                for(const auto value:values){if(!text.empty())text+=',';text+=std::to_string(value);}return text;};
            EmitEvent("manual_reload_insertion",completed&&accepted?"accepted":"rejected",
            "frame_sequence="+std::to_string(frame_sequence)+";weapon_id="+std::to_string(manual_input.native.weapon_id)+
            ";weapon_class="+std::string(manual_input.native.weapon_class?manual_input.native.weapon_class:"unknown")+
            ";reload_mode="+std::string(manual_input.native.kind==CoJManualReloadKind::indexed?"indexed":
                manual_input.native.kind==CoJManualReloadKind::clip?"clip":"unit")+
            ";selected_index="+std::to_string(manual_result.selected_index)+
            ";loaded_before="+counts(manual_input.native.loaded)+";loaded_after="+counts(after.loaded)+
            ";reserves_before="+counts(manual_input.native.reserves)+";reserves_after="+counts(after.reserves)+
            ";capacities="+counts(manual_input.native.capacities)+
            ";reserve_indices="+counts(manual_input.native.reserve_indices)+
            ";native_body_cycle="+std::to_string(manual_input.native.native_body_cycle)+
            ";schofield_hold_open="+std::to_string(manual_result.schofield_motion)+
            ";insertion_input="+(manual_result.chest_insert?"chest":"cartridge_release")+
            ";support_weapon_id="+std::to_string(manual_input.native.support_weapon_id)+
            ";support_loaded_before="+std::to_string(manual_input.native.support_loaded)+
            ";support_loaded_after="+std::to_string(after.support_loaded)+
            ";probe_status_after="+std::to_string(after.probe_status)+
            ";ammo_before="+std::to_string(manual_input.native.ammo_readback)+";ammo_after="+std::to_string(after.ammo_readback)+
            ";reserve_kind="+std::string(CoJReloadReserveName(manual_input.native.reserve_kind))+";reserve_before="+std::to_string(manual_input.native.reserve_readback)+";reserve_after="+std::to_string(after.reserve_readback)+
            ";after_valid="+std::to_string(after.valid)+";native_call_completed="+std::to_string(completed)+
            ";feedback_qualified="+std::to_string(manual_feedback.accepted)+
            ";feedback_owner="+std::to_string(manual_feedback.owner_token)+
            ";transfer_owner="+std::string(manual_input.native.kind==CoJManualReloadKind::indexed?
                "guarded_selected_index":"PawnArmed.WeaponReload")+";retry=false;detail="+manual_error);}catch(...){}
    }
    if(manual_result.tracked&&!manual_result.cancel&&manual_result.gesture.insertion_zone_entered){
        manual_feedback.zone_entered=true;
        manual_feedback.hand=manual_result.gesture.cartridge_hand;
        manual_feedback.event_sequence=frame_sequence;
    }
    if(snapshot.command.reload_trace_enabled&&
        (manual_result.gesture.insertion_zone_entered||manual_result.gesture.insertion_zone_exited)){
        try{EmitEvent("manual_reload_zone",manual_result.gesture.insertion_zone_entered?"entered":"exited",
            "frame_sequence="+std::to_string(frame_sequence)+
            ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
            ";hand="+std::to_string(manual_result.gesture.cartridge_hand)+
            ";release_qualified="+std::to_string(manual_result.gesture.insertion_ready)+
            ";geometry="+manual_input.InsertionTargetName()+
            ";ammo_write=false");}catch(...){}
    }
    if (manual_result.cancel || !g_manual_reload_presentation)
        (void)PublishReloadFeedbackOwner(0, 0, {});
    g_manual_reload_geometry_logging_enabled=snapshot.command.reload_trace_enabled&&
        manual_reload_enabled;
    if(!g_manual_reload_geometry_logging_enabled ||
        g_manual_reload.phase()!=CoJManualReloadPhase::ready)
        g_reload_ready_geometry_reference={};
    g_manual_reload_geometry_event=snapshot.command.reload_trace_enabled&&
        (manual_before!=g_manual_reload.phase()||manual_result.insert||manual_result.unload);
    if(snapshot.command.reload_trace_enabled&&(g_manual_reload_geometry_event||manual_result.start||manual_result.cancel)){
        try{EmitEvent("manual_reload_session","observed",
            "frame_sequence="+std::to_string(frame_sequence)+";phase_before="+std::to_string(static_cast<int>(manual_before))+
            ";phase_after="+std::to_string(static_cast<int>(g_manual_reload.phase()))+
            ";reason="+manual_result.reason+";weapon_id="+std::to_string(manual_input.native.weapon_id)+
            ";start="+std::to_string(manual_result.start)+";cancel="+std::to_string(manual_result.cancel)+
            ";vr_presentation_requested="+std::to_string(g_manual_reload_presentation)+
            ";ammo_write=false;native_watchdog=1.5;actual_draw_owner=unobserved");}catch(...){}
    }
    auto motion_reload = g_motion_reload.Update(gameplay_input, raw_reload_input,
        reload_owner, reload_diagnostic, g_java_player_bridge.being_generation(),
        relative_head_pose, relative_left_controller, relative_right_controller,
        motion_reload_context&&legacy_motion_reload&&!manual_result.transition_controls, recentered, sample.hmd_pose.sequence, reload_now_ms,
        sample.native_gameplay_context_token,native_reload_owner);
    if(manual_reload_enabled)motion_reload=manual_result.gesture;
    if (snapshot.command.reload_trace_enabled) {
        CoJReloadTraceSample trace{};
        trace.player=g_java_player_bridge.being_generation();
        trace.context=sample.native_gameplay_context_token; trace.sequence=frame_sequence;
        trace.allowed=motion_reload_context; trace.gesture=manual_reload_enabled?
            g_manual_reload.gesture_stage():g_motion_reload.stage();
        trace.cartridge=motion_reload.cartridge_held;
        trace.manual_session=manual_reload_enabled;
        trace.vr_presentation_requested=g_manual_reload_presentation;
        trace.request=gameplay_input.reload && !g_java_player_bridge.AppliedGameplayCommands().reload;
        const bool poses_available=relative_head_pose.position_valid && relative_head_pose.orientation_valid &&
            relative_left_controller.position_valid && relative_left_controller.orientation_valid &&
            relative_right_controller.position_valid && relative_right_controller.orientation_valid;
        const bool input_conflict=raw_reload_input.weapon_radial || gameplay_input.interact ||
            gameplay_input.quick_load || gameplay_input.quick_save || gameplay_input.weapon_next ||
            gameplay_input.weapon_previous || gameplay_input.hands || gameplay_input.discard_weapon ||
            gameplay_input.objectives || gameplay_input.logs || gameplay_input.alternate_fire ||
            std::any_of(gameplay_input.equipment_select.begin(),gameplay_input.equipment_select.end(),
                [](bool pressed){return pressed;});
        trace.reason=manual_reload_enabled&&std::strcmp(manual_result.reason,"none")!=0?
            manual_result.reason:!motion_reload_context ? "gameplay_context_lost" : recentered ? "recenter" :
            !poses_available ? "tracking_unavailable" : input_conflict ? "input_conflict" :
            CoJMotionReloadRejectReasonName(reload_diagnostic.reason);
        if (motion_reload_context && !g_java_player_bridge.TryObserveReloadTrace(
                trace.native,snapshot.command.reload_wait_probe_installed||manual_reload_enabled,-1,paired_hand))
            trace.reason="native_observation_unavailable";
        trace.winchester_receiver=manual_input.winchester_receiver;
        trace.receiver_contact=trace.winchester_receiver&&carried_before&&manual_input.receiver.mouth_valid&&
            manual_input.receiver.tip_valid&&manual_input.receiver.within_capture&&
            (manual_result.insert||manual_result.gesture.insertion_ready);
        if (!uses_loading_mouth && trace.cartridge && motion_reload.cartridge_hand<2) {
            const auto& support=motion_reload.cartridge_hand==0?relative_right_controller:relative_left_controller;
            const auto& gun=motion_reload.cartridge_hand==0?relative_left_controller:relative_right_controller;
            const auto a=support.position, b=gun.position;
            const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
            const double radius=trace.manual_session?kCoJManualGripInsertionRadiusM:runtime::kDefaultReloadGripRadiusM;
            trace.in_zone=support.position_valid && gun.position_valid &&
                std::isfinite(x) && std::isfinite(y) && std::isfinite(z) && x*x+y*y+z*z<=radius*radius;
        }
        EmitReloadTrace(true,trace);
    } else {
        g_reload_trace_events.Reset();
    }
    // A still-held prior Square request cannot count as a new native edge.
    // A discarded gesture is never retained for a later owner or retry.
    if (legacy_motion_reload && motion_reload.reload && g_java_player_bridge.AppliedGameplayCommands().reload)
        gameplay_input.reload = sample.gameplay.reload;
    if (prior_reload_stage != g_motion_reload.stage() || motion_reload.reload) {
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";stage=" << static_cast<int>(g_motion_reload.stage())
                   << ";armed_hand=" << reload_owner.armed_hand
                   << ";weapon_id=" << reload_owner.weapon_id
                   << ";owner_valid=" << reload_owner.valid
                   << ";consumed_trigger_mask=" << static_cast<int>(motion_reload.consumed_trigger_mask)
                   << ";reload_requested=" << motion_reload.reload
                   << ";native_animation_owner=true;ammo_write=false";
            EmitEvent("motion_reload_gesture", "observed", detail.str());
        } catch (...) {}
    }
    g_gameplay_commands.PrepareDispatch(gameplay_input,g_java_player_bridge.AppliedGameplayCommands());
    // A pending ticket belongs only to this immediate action31 delivery. The
    // patched native request consumes it into native completion ownership;
    // cancelling pending later cannot turn an accepted round into a full loop.
    const bool single_round_request = (manual_reload_enabled?manual_result.start&&reload_owner.SupportsManual():
        legacy_motion_reload&&motion_reload.reload&&reload_owner.single_round_supported) &&
        gameplay_input.reload && !g_java_player_bridge.AppliedGameplayCommands().reload;
    bool reload_ticket_ready = g_java_player_bridge.ClearSingleRoundReload(&gameplay_input_error);
    if (reload_ticket_ready && single_round_request)
        reload_ticket_ready = g_java_player_bridge.TryArmSingleRoundReload(reload_owner, &gameplay_input_error);
    const bool manual_ticket_ready=manual_result.start&&single_round_request&&reload_ticket_ready;
    if(manual_ticket_ready)g_java_player_bridge.NoteManualReloadRequest();
    if (!reload_ticket_ready||(manual_result.start&&!manual_ticket_ready)) gameplay_input.reload = false;
    bool schofield_opened=false;
    if(manual_ticket_ready&&manual_result.schofield_motion){
        gameplay_input.reload=false;
        bool accepted=false,context_restored=true;
        const bool completed=DispatchWithRenderLevelContext(owner,[&]() noexcept {
            return reload_owner.support_weapon_id?
                g_java_player_bridge.TryOpenDualSchofield(reload_owner.armed_hand,accepted,&gameplay_input_error):
                g_java_player_bridge.TryOpenSchofield(reload_owner.armed_hand,accepted,&gameplay_input_error);
        },context_restored);
        if(!context_restored){reject_render_input_context();return;}
        schofield_opened=completed&&accepted;
        try{
            EmitEvent("schofield_open",schofield_opened?"accepted":"rejected",
                "frame_sequence="+std::to_string(frame_sequence)+";weapon_id="+std::to_string(reload_owner.weapon_id)+
                ";armed_hand="+std::to_string(reload_owner.armed_hand)+
                ";loaded="+std::to_string(manual_input.native.ammo_readback)+
                ";reserve="+std::to_string(manual_input.native.reserve_readback)+
                ";call_completed="+std::to_string(completed)+";detail="+
                (completed?std::string{}:gameplay_input_error));
        }catch(...){}
    }
    const bool interaction_pressed = gameplay_input.active && gameplay_input.interact &&
        !g_java_player_bridge.AppliedGameplayCommands().interact;
    CoJInteractionSelection interaction_before{};
    if(interaction_pressed)
        (void)g_java_player_bridge.TryObserveInteractionSelection(interaction_before);
    const auto input_time_us = MonotonicMicroseconds();
    if(duel_owner_known && duel_active && !g_room_scale_body_offset.active &&
        ShouldObserveBodyFrame(frame_sequence)) {
        // Exact inventory placement sockets, observed before any body/hand
        // overlay. A socket origin is not yet a hand-contact volume. Gather
        // both authored sides during the same duel used for posture testing.
        const auto generation=g_java_player_bridge.being_generation();
        CameraProbeBasis natural_basis{};CameraProbeVector camera_position{};
        const bool camera_known=ReadNaturalCameraFrame(natural_render_state,natural_basis,camera_position);
        const auto tracking_basis=camera_known?BuildTrackingReferenceBasis(
            natural_basis.forward,natural_basis.up,BodyYawCompensationForCurrentPlayer()):CameraProbeBasis{};
        bool grip_valid=false,offset_valid=false;
        runtime::Vec3 grip_world{},body_offset{};
        if(camera_known && IsCameraProbeBasisRigidRightHanded(tracking_basis) &&
            relative_head_pose.position_valid && relative_right_controller.position_valid) {
            const runtime::Vec3 right{tracking_basis.right.x,tracking_basis.right.y,tracking_basis.right.z};
            const runtime::Vec3 up{tracking_basis.up.x,tracking_basis.up.y,tracking_basis.up.z};
            const runtime::Vec3 forward{tracking_basis.forward.x,tracking_basis.forward.y,tracking_basis.forward.z};
            grip_world=BuildTrackedAimOrigin({camera_position.x,camera_position.y,camera_position.z},
                right,up,forward,relative_head_pose.position,relative_right_controller.position,
                physical_view_correction,kGameUnitsPerMeter,grip_valid);
            body_offset=BuildCoJVisualBodyOffset(relative_head_pose.position,right,forward,
                kGameUnitsPerMeter,offset_valid);
        }
        const bool model_known=g_room_scale_body_offset.being_generation==generation &&
            g_room_scale_body_offset.model_observed;
        bool setback_valid=false;
        const auto setback=BuildCoJVisualBodySetback(model_known && g_room_scale_body_offset.verified_ray,
            snapshot.command.independent_hands_enabled,{natural_basis.forward.x,natural_basis.forward.y,natural_basis.forward.z},
            kGameUnitsPerMeter,setback_valid);
        if(setback_valid){body_offset.x+=setback.x;body_offset.z+=setback.z;}
        for(const char* name:{"HolsterR","HolsterL"}) {
            int element=-1;JavaPlayerPosition p{},u{},f{};
            if(!g_java_player_bridge.TryGetMeshElementByName(name,element,nullptr) ||
                !g_java_player_bridge.TryGetElementWorldBasis(element,p,u,f,nullptr) ||
                generation!=g_java_player_bridge.being_generation())continue;
            try {
                EmitEvent("duel_holster_frame","observed",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";player_generation="+std::to_string(generation)+
                    ";pose_sequence="+std::to_string(sample.hmd_pose.sequence)+
                    ";native_context="+std::to_string(sample.native_gameplay_context_token)+
                    ";socket="+name+";element="+std::to_string(element)+
                    ";position="+RuntimeVectorText({p.x,p.y,p.z})+
                    ";up="+RuntimeVectorText({u.x,u.y,u.z})+
                    ";forward="+RuntimeVectorText({f.x,f.y,f.z})+
                    ";grip_world_valid="+std::to_string(grip_valid)+
                    ";right_grip_world="+RuntimeVectorText(grip_world)+
                    ";visual_offset_valid="+std::to_string(offset_valid && model_known && setback_valid &&
                        snapshot.command.body_ik_enabled && !g_room_scale_body_offset.faulted)+
                    ";expected_visual_body_offset="+RuntimeVectorText(body_offset)+
                    ";source=natural_pre_body;units=cm;read_only=true;contact_admission=false");
            } catch(...) {}
        }
    }
    CoJDuelTutorialSample duel_tutorial_sample{};
    const bool duel_input_ok = !duel_owner_known || !duel_active ||
        g_java_player_bridge.TryApplyDuelInput(gameplay_input, input_time_us,
            relative_right_aim, sample.hmd_pose.sequence, &duel_error,&duel_tutorial_sample);
    duel_tutorial_sample.frame_sequence=frame_sequence;duel_tutorial_sample.recentered=recentered;
    // Preview the same release-qualified shoulder owner by value. The sole
    // real shoulder update remains after F's fresh mount observation below.
    // Walk (action14) belongs to this pre-shoulder batch; run (18) stays later.
    auto mounted_shoulder_preview=g_contextual_shoulder;
    auto mounted_gait_intent=gameplay_input;
    mounted_shoulder_preview.Update(mounted_gait_intent,mounted_available,mounted,mounted_generation);
    gameplay_input=g_mounted_input.Update(gameplay_input,mounted_available,mounted,
        mounted_generation,mounted_gait_intent.run);
    auto ordinary_input = gameplay_input;
    CoJStationaryWeaponOwner stationary_before_input{};
    const bool stationary_before_known=gameplay_input.active&&
        g_java_player_bridge.TryObserveStationaryWeapon(stationary_before_input);
    if (!duel_owner_known || duel_active || !stationary_before_known || stationary_before_input.active) {
        // Native RotateHorizontally becomes duel aim while prepared. It cannot
        // simultaneously own ordinary smooth turning or body-follow yaw.
        ordinary_input.turn = {};
        ordinary_input.turn_available = false;
    }
    const bool cleanup_release=manual_input.native_cleanup_pending;
    const bool native_reload_edge=ordinary_input.reload&&!manual_result.start&&!single_round_request&&
        !g_java_player_bridge.AppliedGameplayCommands().reload;
    bool input_context_restored=true;
    const bool dispatched = snapshot.command.vr_gameplay_input_enabled &&
        (cleanup_release||(duel_input_ok&&reload_ticket_ready)) && DispatchWithRenderLevelContext(owner,[&]() noexcept {
            // Cleanup failure withholds new input. Deliver neutral actions on
            // the same native owner so an earlier Square/fire cannot stick.
            // Active neutral skips the inactive-input cleanup precondition.
            if(cleanup_release)
                return g_java_player_bridge.TryApplyGameplayInput({.active=true},&gameplay_input_error,
                    CoJInputDispatchPhase::all,0.0F,input_time_us,&input_trace);
            return g_java_player_bridge.TryApplyGameplayInput(ordinary_input,&gameplay_input_error,
                CoJInputDispatchPhase::pre_shoulder,head_relative_move_yaw_degrees,input_time_us,&input_trace);
        },input_context_restored);
    bool gameplay_input_ok=dispatched&&!cleanup_release;
    if(!input_context_restored) { reject_render_input_context();return; }
    if(snapshot.command.reload_trace_enabled&&native_reload_edge)try{
        const bool applied=gameplay_input_ok&&g_java_player_bridge.AppliedGameplayCommands().reload;
        EmitEvent("native_reload_dispatch",applied?"applied":"withheld",
            "frame_sequence="+std::to_string(frame_sequence)+
            ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
            ";manual_enabled="+std::to_string(manual_input.enabled)+
            ";owner_reason="+CoJMotionReloadRejectReasonName(reload_diagnostic.reason));
    }catch(...){}
    if (!duel_input_ok && gameplay_input_error.empty()) gameplay_input_error = duel_error;
    if (ShouldObserveBodyFrame(frame_sequence) || !duel_input_ok) {
        EmitEvent("duel_input", duel_input_ok ? "observed" : "failed",
            "frame_sequence=" + std::to_string(frame_sequence) +
            ";owner_known=" + std::to_string(duel_owner_known) +
            ";active=" + std::to_string(duel_active) +
            ";ordinary_yaw_allowed=" + std::to_string(duel_owner_known && !duel_active) +
            ";route=GameInputController.OnInputMouseAxis;detail=" + duel_error);
    }
    if(interaction_pressed) {
        CoJInteractionSelection interaction_after{};
        (void)g_java_player_bridge.TryObserveInteractionSelection(interaction_after);
        try {
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";dispatch_completed=" << gameplay_input_ok
                   << ";gaze_published=" << (interaction_ray.valid && interaction_published);
            const auto append=[&](const char* prefix,const CoJInteractionSelection& selection) {
                detail << ';' << prefix << "_valid=" << selection.valid
                       << ';' << prefix << "_active_id=" << selection.active_id
                       << ';' << prefix << "_executing_id=" << selection.executing_id
                       << ';' << prefix << "_element=" << selection.active_element
                       << ';' << prefix << "_range_valid=" << selection.range_valid
                       << ';' << prefix << "_range_cm=" << selection.native_range_cm
                       << ';' << prefix << "_disabled_valid=" << selection.disabled_valid
                       << ';' << prefix << "_disabled=" << selection.detection_disabled;
            };
            append("before",interaction_before);append("after",interaction_after);
            detail << ";source=cached_native_selection;trace_replayed=false;action_success=unproven";
            EmitEvent("controller_interaction_selection","observed",detail.str());
        } catch (...) {}
    }
    const bool reload_ticket_cleared = g_java_player_bridge.ClearSingleRoundReload();
    if (single_round_request)
        g_motion_reload.NoteSingleRoundDispatch(gameplay_input_ok && reload_ticket_cleared);
    const bool manual_start_delivered=gameplay_input_ok&&reload_ticket_cleared&&manual_ticket_ready&&
        (!manual_result.schofield_motion||schofield_opened);
    if(manual_result.start){
        g_manual_reload.NoteStart(manual_start_delivered);
        if(!manual_start_delivered)(void)g_java_player_bridge.CancelManualReload();
    }
    if (single_round_request || !reload_ticket_cleared) {
        try {
            const bool dispatched=manual_result.start?manual_start_delivered:(gameplay_input_ok&&reload_ticket_cleared);
            EmitEvent("manual_reload_round", dispatched ? "requested" : "rejected",
                "frame_sequence=" + std::to_string(frame_sequence) +
                ";weapon_id=" + std::to_string(reload_owner.weapon_id) +
                ";pending_cleared=" + std::to_string(reload_ticket_cleared) +
                ";transfer_owner=native_completion;ammo_write=false");
        } catch (...) {}
    }
    g_gameplay_commands.Acknowledge(gameplay_input,g_java_player_bridge.AppliedGameplayCommands());
    // Objectives/logs can acquire a blocking UI inside non-fire dispatch.
    // Release its remaining intents before the later muzzle/fire phase.
    bool post_input_frozen = false;
    if (gameplay_input.active && (!g_java_player_bridge.TryGetActiveGamePresentationBlocked(
            post_input_frozen, nullptr) || post_input_frozen)) {
        (void)g_gameplay_controls.Update({}, false);
        gameplay_input = {};
        sample.left_fingers = {};
        sample.right_fingers = {};
        g_wheel_selection_gate.Update(gameplay_input, {});
        (void)g_java_player_bridge.TryPublishInteractionRay({}, {}, false);
        (void)g_java_player_bridge.TryApplyGameplayInput({}, nullptr,
            CoJInputDispatchPhase::non_fire,0.0F,0,&input_trace);
        // A native action can acquire mission-end/pause ownership after the
        // initial sample. Yield this very frame before actor/body/eye writes.
        cancel_gameplay("post_dispatch_blocking_ui_or_observation_loss");
        (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
        (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
        (void)UpdateLocalHeadVisibility(false,frame_sequence);
        ForwardNaturalRender(original,owner,view);
        return;
    }
    // F can synchronously mount/dismount the player. Re-read the authoritative
    // owner after interaction/UI dispatch before delivering either shoulder action.
    mounted_available=gameplay_input.active && g_java_player_bridge.Refresh(nullptr) &&
        g_java_player_bridge.TryObserveMounted(mounted);
    mounted_generation = mounted_available ? g_java_player_bridge.being_generation() : 0;
    if (g_gameplay_owner.Update(mounted_available,mounted,g_java_player_bridge.being_generation())) {
        reset_gameplay_owner(); gameplay_input={}; sample.gameplay={};
        if (g_java_player_bridge.TryApplyGameplayInput({},nullptr,
            CoJInputDispatchPhase::all,0.0F,0,&input_trace)) g_gameplay_owner_release_pending=false;
    }
    const bool same_height_owner = g_java_player_bridge.being_generation() != 0 &&
        g_java_player_bridge.being_generation() == g_physical_view_height_generation;
    physical_view_correction = g_physical_view_height_state.RevalidateCorrection(
        physical_view_correction, same_height_owner, mounted_available, mounted);
    if (!same_height_owner || (mounted_available && mounted))
        g_physical_view_height_generation = 0;
    g_contextual_shoulder.Update(gameplay_input,mounted_available,mounted,
        g_java_player_bridge.being_generation());
    g_gameplay_commands.CaptureShoulder(gameplay_input);
    if (snapshot.command.vr_gameplay_input_enabled) {
        auto shoulder_input=gameplay_input;
        if (gameplay_input_ok) g_gameplay_commands.PrepareDispatch(shoulder_input,
            g_java_player_bridge.AppliedGameplayCommands(),true);
        if (!gameplay_input_ok) { shoulder_input.kick=false; shoulder_input.run=false; }
        const bool shoulder_ok=g_java_player_bridge.TryApplyGameplayInput(shoulder_input,
            &gameplay_input_error,CoJInputDispatchPhase::shoulder,0.0F,0,&input_trace);
        // A failed pre-shoulder batch postpones a pulse; a neutral release must
        // not acknowledge it as a context cancellation.
        if (gameplay_input_ok)
            g_gameplay_commands.Acknowledge(shoulder_input,
                g_java_player_bridge.AppliedGameplayCommands(),true);
        gameplay_input_ok &= shoulder_ok;
    }
    // Explicit diagnostics retain their old budget. Ordinary mounted comfort
    // changes get a separate capped response burst, never the full trace.
    // Neither adds input, simulation updates or retained native references.
    // Contextual shoulder dispatch precedes it; velocities may still describe
    // the previous simulation tick and must not be treated as input causality.
    const bool mounted_trace_eligible=gameplay_input.active&&mounted_available&&mounted&&
        mounted_generation==g_java_player_bridge.being_generation()&&
        (sample.native_gameplay_context_token&1U)!=0&&!recentered;
    const auto mounted_observation_us=mounted_trace_eligible&&
        !(snapshot.command.movement_trace_enabled?g_mounted_trace_budget.exhausted():
            g_mounted_change_budget.exhausted())?MonotonicMicroseconds():0;
    const bool mounted_change_observation=g_mounted_change_budget.Admit(
        mounted_trace_eligible&&!snapshot.command.movement_trace_enabled,
        mounted_generation,raw_reload_input.input_context_generation,
        frame_sequence,mounted_observation_us,ordinary_input.move,ordinary_input.walk,gameplay_input.run);
    const bool mounted_full_observation=g_mounted_trace_budget.Admit(snapshot.command.movement_trace_enabled,
        mounted_trace_eligible,frame_sequence,mounted_observation_us);
    if(mounted_full_observation||mounted_change_observation) {
        CoJMountedMotionSnapshot native{};
        const bool observed=g_java_player_bridge.TryObserveMountedMotion(native);
        // Capture actual player position and the pre-VR camera frame under
        // the same attempt budget. A double position read rejects torn JNI
        // observations; failures only suppress the optional spatial sample.
        CameraProbeBasis natural_camera_basis{};
        CameraProbeVector natural_camera_position{};
        JavaPlayerPosition rider_position_a{},rider_position_b{};
        const bool spatial_observed=observed&&
            ReadNaturalCameraFrame(natural_render_state,natural_camera_basis,natural_camera_position)&&
            g_java_player_bridge.TryGetPosition(rider_position_a,nullptr)&&
            g_java_player_bridge.TryGetPosition(rider_position_b,nullptr)&&
            native.player_generation==g_java_player_bridge.being_generation()&&
            std::isfinite(rider_position_a.x)&&std::isfinite(rider_position_a.y)&&
            std::isfinite(rider_position_a.z)&&std::isfinite(rider_position_b.x)&&
            std::isfinite(rider_position_b.y)&&std::isfinite(rider_position_b.z)&&
            std::abs(rider_position_a.x-rider_position_b.x)<=0.1F&&
            std::abs(rider_position_a.y-rider_position_b.y)<=0.1F&&
            std::abs(rider_position_a.z-rider_position_b.z)<=0.1F;
        try {
            std::ostringstream detail;
            detail.imbue(std::locale::classic());
            detail<<std::boolalpha<<"frame_sequence="<<frame_sequence
                <<";pose_sequence="<<sample.hmd_pose.sequence
                <<";native_context="<<sample.native_gameplay_context_token
                <<";input_context_generation="<<raw_reload_input.input_context_generation
                <<";monotonic_us="<<mounted_observation_us<<";input_time_us="<<input_time_us
                <<";raw_move="<<raw_reload_input.move.x<<','<<raw_reload_input.move.y
                <<";raw_turn="<<raw_reload_input.turn.x<<','<<raw_reload_input.turn.y
                <<";raw_move_available="<<raw_reload_input.move_available
                <<";raw_turn_available="<<raw_reload_input.turn_available
                <<";mapped_move="<<ordinary_input.move.x<<','<<ordinary_input.move.y
                <<";mapped_turn="<<ordinary_input.turn.x<<','<<ordinary_input.turn.y
                <<";mapped_active="<<ordinary_input.active
                <<";mapped_move_available="<<ordinary_input.move_available
                <<";mapped_turn_available="<<ordinary_input.turn_available
                <<";mapped_digital_available="<<ordinary_input.digital_available
                <<";raw_contextual_shoulder_held="<<raw_reload_input.kick<<";mapped_run="<<gameplay_input.run
                <<";vr_gameplay_input_enabled="<<snapshot.command.vr_gameplay_input_enabled
                <<";input_dispatch_ok="<<gameplay_input_ok
                <<";head_relative_move_yaw_degrees="<<head_relative_move_yaw_degrees
                <<";sample_valid="<<observed;
            if(observed) {
                detail<<";player_generation="<<native.player_generation
                    <<";player_id="<<native.player_id<<";horse_id="<<native.horse_id
                    <<";native_forward_request="<<native.forward_request
                    <<";native_side_request="<<native.side_request
                    <<";native_turn_degrees_s="<<native.turn_rate_degrees_s
                    <<";native_speed_key_state="<<native.speed_key_state
                    <<";native_speed_state="<<native.speed_state
                    <<";native_run="<<native.run<<";rider_run="<<native.rider_run
                    <<";native_can_move="<<native.can_move<<";native_tied="<<native.tied
                    <<";native_new_player_control="<<native.new_player_control
                    <<";native_cached_velocity_cm_s="<<native.velocity_cm_s.x<<','<<native.velocity_cm_s.y<<','<<native.velocity_cm_s.z
                    <<";rider_cached_velocity_cm_s="<<native.rider_velocity_cm_s.x<<','<<native.rider_velocity_cm_s.y<<','<<native.rider_velocity_cm_s.z;
            }
            detail<<";spatial_observation_version=1;spatial_valid="<<spatial_observed;
            if(spatial_observed) {
                // Keep sub-centimetre changes visible at large world coords.
                detail<<std::setprecision(std::numeric_limits<float>::max_digits10)
                    <<";rider_world_position_cm="<<rider_position_b.x<<','<<rider_position_b.y<<','<<rider_position_b.z
                    <<";natural_camera_position_cm="<<natural_camera_position.x<<','<<natural_camera_position.y<<','<<natural_camera_position.z
                    <<";natural_camera_forward="<<natural_camera_basis.forward.x<<','<<natural_camera_basis.forward.y<<','<<natural_camera_basis.forward.z;
            }
            if(mounted_change_observation) {
                detail<<";comfort_schema=1;mapped_walk="<<ordinary_input.walk;
                if(observed)detail<<";native_horse_look_direction="<<native.look_direction.x<<','
                    <<native.look_direction.y<<','<<native.look_direction.z;
            }
            detail<<";record_index="<<(mounted_change_observation?g_mounted_change_budget.attempts():g_mounted_trace_budget.attempts())
                <<";record_limit="<<(mounted_change_observation?128:2048)
                <<";budget_exhausted="<<(mounted_change_observation?g_mounted_change_budget.exhausted():g_mounted_trace_budget.exhausted())
                <<";source=post_input_pre_simulation_cached_fields;read_only=true;same_frame_response_proven=false";
            EmitEvent(mounted_change_observation?"mounted_comfort_motion":"mounted_native_motion",
                observed?"observed":"unavailable",detail.str());
        } catch (...) { /* Diagnostic failure cannot change gameplay. */ }
    }
    CoJStationaryWeaponOwner stationary_aim_owner{};
    const bool stationary_aim_known=gameplay_input.active&&gameplay_input_ok&&
        g_java_player_bridge.TryObserveStationaryWeapon(stationary_aim_owner);
    const auto stationary_generation = stationary_aim_known ? g_java_player_bridge.being_generation() : 0;
    auto stationary_aim_input=gameplay_input;
    stationary_aim_input.active=stationary_aim_input.active&&gameplay_input_ok&&duel_owner_known&&!duel_active&&
        snapshot.command.vr_gameplay_input_enabled&&!recentered&&!loading_ui_input.suppress_gameplay&&
        !loading_ui_input.suppress_fire&&!g_long_gun_quarantined&&g_long_gun_failed_sequence!=frame_sequence;
    const auto stationary_degrees=g_stationary_aim.Update(stationary_aim_known,stationary_aim_owner,
        g_java_player_bridge.being_generation(),sample.hmd_pose.sequence,input_time_us,stationary_aim_input);
    bool stationary_axes_dispatched=false;
    if(stationary_degrees.x!=0||stationary_degrees.y!=0){
        bool stationary_context_restored=true;
        const bool axes_ok=DispatchWithRenderLevelContext(owner,[&]() noexcept {
            return g_java_player_bridge.TryDispatchStationaryAim(stationary_aim_owner,stationary_degrees,
                stationary_axes_dispatched,&gameplay_input_error);
        },stationary_context_restored);
        if(!stationary_context_restored){reject_render_input_context();return;}
        if(!axes_ok||!stationary_axes_dispatched)g_stationary_aim.Invalidate();
        gameplay_input_ok&=axes_ok;
    }
    if(stationary_aim_owner.active&&ShouldObserveBodyFrame(frame_sequence)){
        EmitEvent("stationary_aim","observed","frame_sequence="+std::to_string(frame_sequence)+
            ";cannon_id="+std::to_string(stationary_aim_owner.cannon)+
            ";stick="+std::to_string(gameplay_input.turn.x)+","+std::to_string(gameplay_input.turn.y)+
            ";requested_degrees="+std::to_string(stationary_degrees.x)+","+std::to_string(stationary_degrees.y)+
            ";dispatched="+std::to_string(stationary_axes_dispatched)+
            ";route=GameInputController.OnInputMouseAxis;native_limits=preserved;physical_precision=unverified");
    }
    if (!gameplay_input.active) g_gameplay_commands={};
    if ((snapshot.command.vr_gameplay_input_enabled && !gameplay_input_ok) ||
        gameplay_changed || ShouldObserveBodyFrame(frame_sequence)) {
        try {
            std::ostringstream gameplay_detail;
            gameplay_detail << "frame_sequence=" << frame_sequence
                            << ";active=" << (gameplay_input.active ? "true" : "false")
                            << ";move=" << gameplay_input.move.x << ',' << gameplay_input.move.y
                            << ";turn=" << gameplay_input.turn.x << ',' << gameplay_input.turn.y
                            << ";fire_left=" << (gameplay_input.fire_left ? "true" : "false")
                            << ";fire_right=" << (gameplay_input.fire_right ? "true" : "false")
                            << ";jump=" << (gameplay_input.jump ? "true" : "false")
                            << ";reload=" << (gameplay_input.reload ? "true" : "false")
                            << ";run=" << (gameplay_input.run ? "true" : "false")
                            << ";mounted_available=" << mounted_available
                            << ";mounted=" << mounted
                            << ";crouch=" << (gameplay_input.crouch ? "true" : "false")
                            << ";physical_crouch=" << (physical_crouch ? "true" : "false")
                            << ";interact=" << (gameplay_input.interact ? "true" : "false")
                            << ";weapon_next="
                            << (gameplay_input.weapon_next ? "true" : "false")
                            << ";weapon_previous="
                            << (gameplay_input.weapon_previous ? "true" : "false")
                            << ";kick=" << (gameplay_input.kick ? "true" : "false")
                            << ";radial=" << gameplay_input.weapon_radial
                            << ";focus=" << gameplay_input.focus
                            << ";walk=" << gameplay_input.walk
                            << ";alternate_fire=" << gameplay_input.alternate_fire
                            << ";hands=" << gameplay_input.hands
                            << ";discard=" << gameplay_input.discard_weapon
                            << ";objectives=" << gameplay_input.objectives
                            << ";logs=" << gameplay_input.logs
                            << ";quick_save=" << gameplay_input.quick_save
                            << ";quick_load=" << gameplay_input.quick_load
                            << ";lean=" << gameplay_input.lean_left << ',' << gameplay_input.lean_right
                            << ";equipment=" << gameplay_input.equipment_select[0]
                            << gameplay_input.equipment_select[1] << gameplay_input.equipment_select[2]
                            << gameplay_input.equipment_select[3] << gameplay_input.equipment_select[4]
                            << gameplay_input.equipment_select[5]
                            << ";ui_select_pressed=" << (ui_select_pressed ? "true" : "false")
                            << ";loading_fire_suppressed="
                            << (loading_ui_input.suppress_fire ? "true" : "false")
                            << ";blocking_ui_gameplay_suppressed="
                            << (loading_ui_input.suppress_gameplay ? "true" : "false")
                            << ";head_relative_move="
                            << (head_relative_move_valid ? "true" : "false")
                            << ";head_relative_move_yaw_degrees="
                            << head_relative_move_yaw_degrees
                            << ";vr_gameplay_input_enabled="
                            << (snapshot.command.vr_gameplay_input_enabled ? "true" : "false")
                            << ";input_ownership="
                            << (snapshot.command.vr_gameplay_input_enabled
                                    ? "shared_vr_game"
                                    : "native_game_exclusive")
                            << ";locomotion_policy=coj_inputanalog_per_axis_deadzone_0.04_then_head_relative"
                            << ";route=GameInputController.InputAction.Translate";
            if (g_java_player_bridge.last_analog_transaction_applied()) {
                gameplay_detail
                    << ";analog_transaction=LockApplyControllerState+dispatch+UnlockApplyControllerState+ApplyControllerState";
            }
            gameplay_detail
                            << ";turn_mode=" << (runtime::CurrentTurnMode()==runtime::TurnMode::snap?"snap":"smooth")
                            << ";turn_degrees="
                            << g_java_player_bridge.last_turn_degrees()
                            << ";turn_route=PlayerBeing.RotateHorizontally";
            if (!gameplay_input_error.empty()) {
                gameplay_detail << ";detail=" << gameplay_input_error;
            }
            EmitEvent(
                "gameplay_input",
                !snapshot.command.vr_gameplay_input_enabled
                    ? "native_only"
                    : (gameplay_input_ok ? "applied" : "unavailable"),
                gameplay_detail.str());
        } catch (...) {
        }
    }
    SchofieldGuideCapture schofield_guide{};
    if (gameplay_input_ok || !snapshot.command.vr_gameplay_input_enabled) {
        g_last_gameplay_telemetry = gameplay_input;
        g_gameplay_telemetry_initialized = true;
    }
    ObservePostLoadLiveness(natural_render_state, frame_sequence);
    if (ShouldObserveBodyFrame(frame_sequence)) {
        try {
            std::ostringstream body_input;
            body_input << "frame_sequence=" << frame_sequence
                       << ";controller_pose_source=handgrip"
                       << ";raw_role_fallback=false"
                       << ";left_position_valid="
                       << (relative_left_controller.position_valid ? "true" : "false")
                       << ";left_orientation_valid="
                       << (relative_left_controller.orientation_valid ? "true" : "false")
                       << ";left_position=" << RuntimeVectorText(relative_left_controller.position)
                       << ";right_position_valid="
                       << (relative_right_controller.position_valid ? "true" : "false")
                       << ";right_orientation_valid="
                       << (relative_right_controller.orientation_valid ? "true" : "false")
                       << ";right_position=" << RuntimeVectorText(relative_right_controller.position)
                       << ";aim_pose_source=tip"
                       << ";left_aim_orientation_valid="
                       << (relative_left_aim.orientation_valid ? "true" : "false")
                       << ";right_aim_orientation_valid="
                       << (relative_right_aim.orientation_valid ? "true" : "false");
            body_input << ";pose_sequence=" << sample.hmd_pose.sequence
                       << ";input_context=" << sample.gameplay.input_context_generation
                       << ";orientation_space=runtime_tracking_xyzw";
            const auto append_orientation = [&](const char* key, const runtime::Pose& pose) {
                body_input << ';' << key << '=';
                if (!pose.orientation_valid) {
                    body_input << "unavailable";
                    return;
                }
                const auto& q = pose.orientation;
                body_input << std::fixed << std::setprecision(6)
                           << '(' << q.x << ',' << q.y << ',' << q.z << ',' << q.w << ')';
            };
            append_orientation("left_grip_orientation", sample.left_controller);
            append_orientation("right_grip_orientation", sample.right_controller);
            append_orientation("left_tip_orientation", sample.left_aim);
            append_orientation("right_tip_orientation", sample.right_aim);
            EmitEvent("body_tracking_input", "observed", body_input.str());
            const auto finger_detail = [&](const runtime::FingerTrackingState& fingers) {
                std::ostringstream values;
                values << "available=" << fingers.available
                    << ";quality=" << static_cast<int>(fingers.quality) << ";curls=";
                for (const auto curl : fingers.curls) values << curl << ',';
                return values.str();
            };
            EmitEvent("controller_finger_input", "observed",
                "frame_sequence=" + std::to_string(frame_sequence) +
                ";left_" + finger_detail(sample.left_fingers) +
                ";right_" + finger_detail(sample.right_fingers) +
                ";bone_mutation=false;source=openvr_skeletal_summary");
        } catch (...) {
        }
    }
    PlayerBodyPositionUpdate body_position_update{};
    if (loading_ui_input.suppress_gameplay) {
        body_position_update.render_head_pose =
            SuppressPhysicalTrackingTranslation(relative_head_pose);
        body_position_update.translation_mode = "blocking_ui_no_body_mutation";
    } else {
        body_position_update = UpdatePlayerBodyPosition(
            natural_render_state, relative_head_pose, physical_view_correction,
            recentered,
            mounted_available && !mounted ? mounted_generation : 0,
            rifle_scope_body_owned&&scope_body_generation==g_java_player_bridge.being_generation(),
            frame_sequence);
    }
    if((g_room_scale_body_offset.active&&g_room_scale_body_offset.faulted)||
        (g_arm_rotation_faulted&&(g_left_arm_rotation.active||g_right_arm_rotation.active))){
        // Preserve every retained preimage. Cancellation callbacks may themselves
        // mutate native pose, so defer them to the quarantined entry retry.
        CancelLongGunGrip();
        g_gameplay_owner_release_pending=true;
        (void)PublishReloadFeedbackOwner(0,0,{});
        (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
        (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
        InvalidateStereoEyePair();
        return;
    }
    bool bow_pose_pair_mapped=false;
    auto visual_left_fingers=sample.left_fingers;
    auto visual_right_fingers=sample.right_fingers;
    CoJReloadInsertionPoseInput insertion_pose{};
    insertion_pose.allowed=gameplay_input.active&&!loading_ui_input.suppress_gameplay&&
        snapshot.command.vr_gameplay_input_enabled&&motion_reload_context&&
        manual_reload_enabled&&g_manual_reload_presentation&&
        !manual_result.cancel&&raw_reload_input.active&&(raw_reload_input.digital_available&3U)==3U&&
        insertion_pose_native.valid&&insertion_pose_native.probe_valid&&
        (insertion_pose_native.probe_status==1||insertion_pose_native.probe_status==2);
    insertion_pose.recentered=recentered;insertion_pose.player=manual_input.player;
    insertion_pose.context=manual_input.context;insertion_pose.weapon=insertion_pose_native.weapon_id;
    insertion_pose.input_generation=raw_reload_input.input_context_generation;
    insertion_pose.sequence=manual_input.sequence;insertion_pose.now=reload_now_ms;
    insertion_pose.insertion_event=manual_feedback.accepted?manual_feedback.event_sequence:0;
    insertion_pose.armed_hand=insertion_pose_native.armed_hand;
    insertion_pose.support_trigger_held=insertion_pose.armed_hand==0?raw_reload_input.fire_left:
        raw_reload_input.fire_right;
    insertion_pose.cartridge_held=CoJReloadInsertionHasCartridge(
        motion_reload,insertion_pose.armed_hand,insertion_pose.support_trigger_held);
    insertion_pose.left=relative_left_controller;insertion_pose.right=relative_right_controller;
    const int insertion_pose_hand=g_reload_insertion_pose.Apply(
        insertion_pose,visual_left_fingers,visual_right_fingers);
    if (gameplay_input.active && !loading_ui_input.suppress_gameplay &&
        snapshot.command.vr_gameplay_input_enabled) {
        CoJReloadPinchInput pinch{};
        pinch.manual_load=motion_reload_context&&manual_reload_enabled&&
            g_manual_reload_presentation&&(g_manual_reload.phase()==CoJManualReloadPhase::manual_load||
                manual_result.preparing_next)&&
            manual_input.native.valid&&manual_input.native.probe_valid;
        pinch.cartridge_held=motion_reload.cartridge_held;
        pinch.cartridge_hand=motion_reload.cartridge_hand;
        pinch.armed_hand=manual_input.native.armed_hand;
        pinch.claimed_hand=motion_reload.claimed_hand;
        pinch.trigger_held=motion_reload.cartridge_hand==0?raw_reload_input.fire_right:
            motion_reload.cartridge_hand==1?raw_reload_input.fire_left:false;
        pinch.left=relative_left_controller;
        pinch.right=relative_right_controller;
        const bool pinch_requested=insertion_pose_hand<0&&
            ApplyCoJReloadPinch(pinch,visual_left_fingers,visual_right_fingers);
        const bool capture_schofield=manual_result.schofield_motion&&
            g_manual_reload_presentation&&g_manual_reload.phase()==CoJManualReloadPhase::manual_load&&
            manual_input.native.armed_hand>=0&&manual_input.native.armed_hand<=1;
        if(capture_schofield){
            schofield_guide.frame.frame=frame_sequence;
            schofield_guide.frame.player=manual_input.player;
            schofield_guide.frame.context=manual_input.context;
            schofield_guide.frame.weapon=manual_input.native.weapon_id;
            schofield_guide.frame.armed_hand=manual_input.native.armed_hand;
            schofield_guide.paired=manual_input.native.support_weapon_id!=0;
        }
        const bool mapped=ApplyTrackedWeapons(natural_render_state, physical_view_correction,
            relative_head_pose, relative_left_controller, relative_right_controller,
            relative_left_aim, relative_right_aim, frame_sequence, aim_observation,
            snapshot.command.independent_hands_enabled && snapshot.command.body_ik_enabled,
            visual_left_fingers,visual_right_fingers,g_manual_reload_presentation,
            sample.native_gameplay_context_token,true,
            pinch_requested?pinch.cartridge_hand:-1,
            manual_input.native.valid?manual_input.native.weapon_class:nullptr,
            capture_schofield?&schofield_guide:nullptr,manual_result.selected_index,
            pair_mouth_preview?&manual_input.native:nullptr);
        if(!mapped)schofield_guide.frame.allowed=false;
        bow_pose_pair_mapped=mapped;
        const bool insertion_pose_applied=insertion_pose_hand>=0&&mapped&&
            g_java_player_bridge.finger_animation_active(insertion_pose_hand);
        // A rigid hand can map successfully while native eligibility rejects
        // its finger write. Do not resume an old push if that gate recovers.
        if(insertion_pose_hand>=0&&!insertion_pose_applied)g_reload_insertion_pose.Cancel();
        if(snapshot.command.reload_trace_enabled&&
           (insertion_pose_hand!=g_reload_insertion_pose_last_hand||
            insertion_pose_applied!=g_reload_insertion_pose_last_applied)){
            EmitEvent("manual_reload_insertion_pose",insertion_pose_applied?"applied":
                insertion_pose_hand>=0?"unavailable":"idle",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";support_hand="+std::to_string(insertion_pose_hand)+
                ";weapon_id="+std::to_string(insertion_pose.weapon)+
                ";native_empty_hand_gate=preserved;ammo_write=false;duration_ms=180;thumb_peak=.75");
        }
        g_reload_insertion_pose_last_hand=insertion_pose_hand;
        g_reload_insertion_pose_last_applied=insertion_pose_applied;
        const int pinch_hand=pinch_requested?pinch.cartridge_hand:-1;
        const bool pinch_applied=pinch_requested&&mapped&&
            g_java_player_bridge.finger_animation_active(pinch.cartridge_hand);
        if(snapshot.command.reload_trace_enabled&&
            (pinch_hand!=g_reload_pinch_last_hand||pinch_applied!=g_reload_pinch_last_applied)) {
            EmitEvent("manual_reload_pinch",pinch_applied?"applied":pinch_requested?"unavailable":"idle",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";support_hand="+std::to_string(pinch.cartridge_hand)+
                ";armed_hand="+std::to_string(pinch.armed_hand)+
                ";native_empty_hand_gate=preserved;pose=estimated_authored_rest_fist");
        }
        g_reload_pinch_last_hand=pinch_hand;
        g_reload_pinch_last_applied=pinch_applied;
        if(g_manual_reload_presentation){
            if(snapshot.command.reload_trace_enabled&&(g_manual_reload_geometry_event||!mapped))
                EmitEvent("manual_reload_presentation",mapped?"applied":"unavailable",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";weapon_owner="+(mapped?"vr_scoped":"unavailable")+
                    ";right_hand_owner="+(mapped?"vr_scoped":"unavailable")+
                    ";left_hand_owner="+(mapped?"vr_scoped":"unavailable")+
                    ";mechanics_owner=native;draw_verification=separate_eye_guard");
            if(!mapped){
                (void)PublishReloadFeedbackOwner(0, 0, {});
                (void)g_manual_reload.Cancel();
                // Restore parent hands then child weapon before native callbacks.
                // Failed restoration retains ownership and stops supervision.
                (void)g_java_player_bridge.CancelManualReload();
                g_manual_reload_presentation=false;
                if(snapshot.command.reload_trace_enabled)EmitEvent("manual_reload_session","cancelled",
                    "reason=presentation_failed;ammo_write=false;retry=false");
            }
        }
    }
    runtime::BowDrawFeedback bow_feedback{};
    CoJBowStringGuideSample bow_string_guide{};
    // Native hand-state transitions can consume a ray as soon as fire is
    // delivered. Resolve the parent hand/socket and verified muzzle first;
    // dispatch no locomotion, snap-turn, reload or weapon switch a second time.
    std::uint32_t scoped_rifle_frame_weapon=0;
    if (snapshot.command.vr_gameplay_input_enabled && !cleanup_release) {
        auto fire_input=gameplay_input;
        if (!gameplay_input_ok) fire_input={};
        auto fire_raw=raw_reload_input;
        // Special fire routes read physical triggers again. A fenced channel
        // is unavailable to those routes, including mirrored native actions.
        fire_raw.digital_available&=~manual_result.transition_controls;
        CoJStationaryWeaponOwner stationary_owner{};
        const bool stationary_known=fire_input.active&&
            g_java_player_bridge.TryObserveStationaryWeapon(stationary_owner);
        // Read after non-fire equipment actions, so a same-frame switch cannot
        // send the free trigger to a newly selected rifle via native Attack's
        // other-hand fallback. Grip/pose/reload eligibility is independent.
        // Keep raw input intact for ammunition and the bow's later synthesis.
        CoJLongGunFireRouting rifle_fire{};
        const bool fire_owner_known=fire_input.active&&
            g_java_player_bridge.TryObserveLongGunFireOwnership(rifle_fire);
        if(fire_input.active&&!fire_owner_known)rifle_fire={true,true};
        g_long_gun_free_trigger.Filter(fire_raw,sample.hmd_pose.sequence,
            fire_input.active?rifle_fire:CoJLongGunFireRouting{},fire_input);
        FilterCoJLongGunGripInput(g_long_gun_claim.claim,fire_input);
        if(g_long_gun_failed_sequence==frame_sequence||g_long_gun_quarantined){
            fire_input.fire_left=fire_input.fire_right=false;
        }
        bool boxing_selected=false;
        std::uint32_t boxing_owner=0;
        std::string boxing_error;
        const bool boxing_observed=fire_input.active&&!loading_ui_input.suppress_gameplay&&
            g_java_player_bridge.TryObservePhysicalBoxing(boxing_selected,boxing_owner,&boxing_error);
        runtime::MotionPunchInput punch{};
        punch.allowed=stationary_known&&!stationary_owner.active&&boxing_observed&&boxing_selected&&boxing_owner&&fire_input.active&&
            snapshot.command.independent_hands_enabled&&snapshot.command.body_ik_enabled&&
            !g_manual_reload_presentation&&mounted_available&&!mounted;
        punch.owner=boxing_owner;punch.player_generation=g_java_player_bridge.being_generation();
        punch.context=sample.native_gameplay_context_token;
        punch.recentered=recentered;punch.sequence=sample.hmd_pose.sequence;
        // A 90 Hz unique pose can share a coarse GetTickCount64 tick with its
        // predecessor. Use the high-resolution monotonic delivery clock; keep
        // the gesture's millisecond units and its existing freshness limits.
        punch.now_ms=MonotonicMicroseconds()/1000;
        punch.head=relative_head_pose;punch.grip={relative_right_controller,relative_left_controller};
        runtime::ApplyMotionPunchClaims(punch,fire_input);
        const auto contact=g_physical_punch.Update(punch);
        CameraProbeBasis fist_native_source{};CameraProbeVector fist_native_position{};
        CameraProbeBasis fist_reference{};
        const bool fist_reference_valid=ReadNaturalCameraFrame(natural_render_state,fist_native_source,fist_native_position)&&
            IsCameraProbeBasisRigidRightHanded(fist_reference=BuildTrackingReferenceBasis(
                fist_native_source.forward,fist_native_source.up,BodyYawCompensationForCurrentPlayer()));
        struct FistSample {
            std::array<runtime::Vec3,4> points{};
            CoJFistContactIdentity identity{};
        };
        static std::array<FistSample,2> fist_samples{};
        static std::uint64_t punch_diagnostic_ms=0;
        static std::array<std::array<std::uint64_t,5>,2> stage_counts{};
        static std::array<std::array<std::uint64_t,14>,2> reason_counts{};
        static std::array<std::array<std::uint64_t,5>,2> probe_counts{}; // clear, contact, attacked, failed, skipped
        constexpr const char* stages[]{"blocked","awaiting_release","open","ready","contact_latched"};
        constexpr const char* reasons[]{"none","not_allowed","recentered","invalid_owner","invalid_head",
            "owner_changed","repeated_pose","sequence_regressed","time_discontinuity","claim_unavailable",
            "invalid_grip","motion_discontinuity","missing_completion","native_failure"};
        for(std::size_t h=0;h<2;++h){
            const auto& d=contact.diagnostic[h];
            ++stage_counts[h][static_cast<std::size_t>(d.stage)];
            ++reason_counts[h][static_cast<std::size_t>(d.reason)];
            auto& previous=fist_samples[h];
            if(contact.geometry_reset[h])previous={};
            // Read the same scoped skin frames that the eye renderer sees.
            // Open poses establish a current geometric baseline; duplicates
            // cannot move that baseline or replay a collision query.
            if(!punch.allowed||d.reason==runtime::MotionPunchContactReason::repeated_pose||
                !punch.claim_available[h]||!punch.grip[h].position_valid){
                if(contact.request[h]){
                    (void)g_physical_punch.Complete(h,contact.request_sequence[h],-1);
                    ++probe_counts[h][3];
                }
                continue;
            }
            CoJFistContactGeometry geometry{};
            std::string punch_error;
            const bool visual=g_java_player_bridge.TryReadFistContactGeometry(static_cast<int>(h),geometry,&punch_error);
            CoJFistContactIdentity identity{punch.sequence,punch.player_generation,boxing_owner,
                punch.context,punch.input_generation,BodyYawCompensationForCurrentPlayer(),fist_reference_valid};
            identity.reference_basis={runtime::Vec3{fist_reference.right.x,fist_reference.right.y,fist_reference.right.z},
                runtime::Vec3{fist_reference.up.x,fist_reference.up.y,fist_reference.up.z},
                runtime::Vec3{fist_reference.forward.x,fist_reference.forward.y,fist_reference.forward.z}};
            const bool continuous=CoJFistContactContinuous(previous.identity,identity,
                contact.previous_pose_sequence[h])&&g_java_player_bridge.last_turn_degrees()==0.F;
            CoJFistContactSweep sweep{};
            if(visual)sweep=BuildCoJFistContactSweep(previous.points,geometry.contacts_cm,continuous);
            if(visual)previous={geometry.contacts_cm,identity};
            else previous={};
            if(!contact.request[h])continue;
            if(visual&&!sweep.valid){
                // A game-space discontinuity cannot become a hit chord. Keep
                // the contact latch and rebaseline without a trigger-release fence.
                (void)g_physical_punch.SkipGeometry(h,contact.request_sequence[h]);
                ++probe_counts[h][4];continue;
            }
            std::array<std::array<JavaPlayerPosition,2>,7> segments{};
            for(std::size_t i=0;i<sweep.count;++i)
                segments[i]={JavaVector(sweep.segments[i][0]),JavaVector(sweep.segments[i][1])};
            const bool allow_attack=contact.allow_attack[h]&&continuous&&sweep.valid;
            CoJPhysicalPunchDiagnostics before{},after{};
            if(allow_attack)(void)g_java_player_bridge.TryObservePhysicalPunchDiagnostics(before);
            const auto result=visual&&sweep.valid?
                g_java_player_bridge.TryPhysicalPunchContact(static_cast<int>(h),boxing_owner,allow_attack,
                    std::span<const std::array<JavaPlayerPosition,2>>(segments.data(),sweep.count),&punch_error):
                CoJPunchContactResult::unavailable;
            (void)g_physical_punch.Complete(h,contact.request_sequence[h],static_cast<int>(result));
            const auto result_index=result==CoJPunchContactResult::unavailable?3U:static_cast<unsigned>(result);
            ++probe_counts[h][result_index];
            if(result==CoJPunchContactResult::attacked||result==CoJPunchContactResult::unavailable||
                (allow_attack&&result==CoJPunchContactResult::contact)){
                const bool counters=g_java_player_bridge.TryObservePhysicalPunchDiagnostics(after)&&
                    before.valid&&after.valid&&before.owner_id==boxing_owner&&after.owner_id==before.owner_id&&
                    before.native_hand==after.native_hand&&before.being_generation==punch.player_generation&&
                    after.being_generation==punch.player_generation&&
                    g_java_player_bridge.being_generation()==punch.player_generation&&
                    before.melee_entries>=0&&before.hit_calls>=0&&
                    after.melee_entries>=before.melee_entries&&after.hit_calls>=before.hit_calls;
                try {
                    const std::string native_detail=counters?
                        ";native_melee_entries="+std::to_string(static_cast<long long>(after.melee_entries)-before.melee_entries)+
                        ";native_hit_calls="+std::to_string(static_cast<long long>(after.hit_calls)-before.hit_calls):
                        ";native_counters=unavailable";
                    EmitEvent("physical_punch",result==CoJPunchContactResult::attacked?"attempted":
                        result==CoJPunchContactResult::contact?"contact_without_attack":"unavailable",
                        "frame_sequence="+std::to_string(frame_sequence)+";hand="+std::to_string(h)+
                        ";weapon_owner="+std::to_string(boxing_owner)+";pose_sequence="+std::to_string(punch.sequence)+
                        ";segments="+std::to_string(sweep.count)+";allow_attack="+std::to_string(allow_attack)+
                        ";contact_status="+std::to_string(static_cast<int>(result))+native_detail+
                        ";collision=current_displayed_knuckle_skin;damage=native;health_damage=unobserved;detail="+punch_error);
                } catch (...) { /* Optional telemetry never owns input release. */ }
            }
        }
        if(!punch_diagnostic_ms||punch.now_ms<punch_diagnostic_ms||punch.now_ms-punch_diagnostic_ms>=1000){
            punch_diagnostic_ms=punch.now_ms;
            try {
                std::ostringstream detail;
                detail<<"frame_sequence="<<frame_sequence<<";pose_sequence="<<punch.sequence<<";dt_ms="<<contact.dt_ms
                    <<";policy=current_contact;allowed="<<punch.allowed<<";boxing_observed="<<boxing_observed
                    <<";boxing_selected="<<boxing_selected<<";weapon_owner="<<boxing_owner
                    <<";player_generation="<<punch.player_generation<<";context="<<punch.context
                    <<";input_generation="<<punch.input_generation<<";claim_available="<<punch.claim_available[0]<<','<<punch.claim_available[1]
                    <<";admitted_claims="<<punch.closed[0]<<','<<punch.closed[1];
                for(std::size_t h=0;h<2;++h){const auto& d=contact.diagnostic[h];
                    detail<<";h"<<h<<"_stage="<<stages[static_cast<std::size_t>(d.stage)]
                        <<";h"<<h<<"_reason="<<reasons[static_cast<std::size_t>(d.reason)]
                        <<";h"<<h<<"_speed_mps="<<d.speed_mps<<','<<d.world_speed_mps
                        <<";h"<<h<<"_stage_samples=";
                    for(std::size_t i=0;i<stage_counts[h].size();++i)if(stage_counts[h][i])detail<<stages[i]<<':'<<stage_counts[h][i]<<',';
                    detail<<";h"<<h<<"_reason_samples=";
                    for(std::size_t i=0;i<reason_counts[h].size();++i)if(reason_counts[h][i])detail<<reasons[i]<<':'<<reason_counts[h][i]<<',';
                    detail<<";h"<<h<<"_probes_clear_contact_attacked_failed_skipped=";
                    for(auto count:probe_counts[h])detail<<count<<',';
                }
                EmitEvent("physical_punch_state",punch.allowed?"observed":"blocked",detail.str());
            } catch (...) { /* Optional diagnostics cannot abort native restoration. */ }
            stage_counts={};reason_counts={};probe_counts={};
        }
        if(boxing_selected||!boxing_observed){fire_input.fire_left=false;fire_input.fire_right=false;}
        CoJBowDrawSessionInput bow_input{};
        int bow_hand=-1;
        bow_input.selected=g_java_player_bridge.TryObserveBowAimOwner(bow_hand);
        bow_input.player=g_java_player_bridge.being_generation();
        bow_input.context=sample.native_gameplay_context_token;
        bow_input.input_generation=raw_reload_input.input_context_generation;
        bow_input.sequence=sample.hmd_pose.sequence;
        bow_input.now_ms=MonotonicMicroseconds()/1000;
        bow_input.recentered=recentered;
        bow_input.right_available=fire_raw.active&&(fire_raw.digital_available&2U)!=0;
        bow_input.right_held=raw_reload_input.fire_right;
        CameraProbeBasis bow_basis{};CameraProbeVector bow_camera{};
        const bool bow_camera_valid=ReadNaturalCameraFrame(natural_render_state,bow_basis,bow_camera);
        if(bow_camera_valid)bow_basis=BuildTrackingReferenceBasis(
            bow_basis.forward,bow_basis.up,BodyYawCompensationForCurrentPlayer());
        const auto bow_world=[&](runtime::Vec3 point,bool& valid) noexcept {
            auto world=BuildTrackedAimOrigin({bow_camera.x,bow_camera.y,bow_camera.z},
                {bow_basis.right.x,bow_basis.right.y,bow_basis.right.z},
                {bow_basis.up.x,bow_basis.up.y,bow_basis.up.z},
                {bow_basis.forward.x,bow_basis.forward.y,bow_basis.forward.z},
                relative_head_pose.position,point,physical_view_correction,kGameUnitsPerMeter,valid);
            return runtime::Vec3{world.x/kGameUnitsPerMeter,world.y/kGameUnitsPerMeter,world.z/kGameUnitsPerMeter};
        };
        bool bow_head=false,bow_left=false,bow_right=false;
        if(bow_input.selected&&bow_camera_valid){
            bow_input.head_world_m=bow_world(relative_head_pose.position,bow_head);
            bow_input.left_world_m=bow_world(relative_left_controller.position,bow_left);
            bow_input.right_world_m=bow_world(relative_right_controller.position,bow_right);
        }
        bow_input.allowed=(manual_result.transition_controls&2U)==0&&stationary_known&&!stationary_owner.active&&bow_input.selected&&bow_hand==1&&fire_input.active&&gameplay_input_ok&&
            boxing_observed&&!boxing_selected&&bow_pose_pair_mapped&&
            CoJBowDrawControlsAvailable(raw_reload_input,gameplay_input)&&
            !loading_ui_input.suppress_gameplay&&!loading_ui_input.suppress_fire&&
            snapshot.command.independent_hands_enabled&&snapshot.command.body_ik_enabled&&
            !g_manual_reload_presentation&&mounted_available&&mounted_generation==bow_input.player&&!g_arm_rotation_faulted&&
            !g_room_scale_body_offset.faulted&&
            relative_head_pose.position_valid&&relative_head_pose.orientation_valid&&
            relative_left_controller.position_valid&&relative_left_controller.orientation_valid&&
            relative_right_controller.position_valid&&relative_right_controller.orientation_valid&&
            aim_observation.left_muzzle_verified&&bow_head&&bow_left&&bow_right&&
            g_java_player_bridge.TryObserveBowDraw(mounted,bow_input.native)&&
            bow_input.native.gate!=CoJBowDrawNativeGate::mounted_denied;
        CoJWeaponShotDiagnostics bow_shots{};
        bow_input.counter_valid=bow_input.allowed&&
            g_java_player_bridge.TryObserveWeaponShotDiagnostics(1,bow_shots)&&bow_shots.valid&&
            bow_shots.owner_id==bow_input.native.weapon_id;
        bow_input.attack_entries=bow_shots.values[0];
        auto bow_result=g_bow_draw_session.Update(bow_input);
        if(!g_java_player_bridge.TryPublishBowDrawHold(
            bow_result.gesture.drawing||bow_result.dispatch.pending)){
            ResetPhysicalBowDraw("native_hold_publication");
            bow_result.dispatch.claimed=true;
            bow_result.dispatch.right=bow_result.dispatch.left=false;
            bow_result.dispatch.cancelled=true;bow_result.reason="native_hold_publication";
            bow_result.feedback={};bow_result.owner_token=0;
            bow_result.nock_world_m={};bow_result.nock_pose_sequence=0;
            bow_result.nock_weapon_id=0;bow_result.nock_reference_valid=false;
        }
        if(bow_input.allowed&&bow_result.nock_reference_valid){
            bow_string_guide.bow=bow_result;
            bow_string_guide.head_world_m=bow_input.head_world_m;
            bow_string_guide.camera_right={bow_basis.right.x,bow_basis.right.y,bow_basis.right.z};
            bow_string_guide.camera_up={bow_basis.up.x,bow_basis.up.y,bow_basis.up.z};
            bow_string_guide.camera_forward={bow_basis.forward.x,bow_basis.forward.y,bow_basis.forward.z};
            bow_string_guide.head=relative_head_pose;
            bow_string_guide.right_hand=relative_right_controller;
            bow_string_guide.pose_sequence=bow_input.sequence;
            bow_string_guide.allowed=true;
        }
        bow_feedback=bow_result.feedback;bow_feedback.event_sequence=frame_sequence;
        if(g_stereo_callbacks.publish_bow_feedback_owner)
            g_stereo_callbacks.publish_bow_feedback_owner(g_stereo_callbacks.context,bow_result.owner_token);
        if(bow_result.dispatch.claimed){
            fire_input.fire_right=bow_result.dispatch.right;
            fire_input.fire_left=bow_result.dispatch.left;
        }
        static std::uint64_t last_bow_sample_ms=0;
        static int last_bow_native_state=-1;
        static auto last_bow_native_gate=CoJBowDrawNativeGate::unavailable;
        static bool last_bow_right_held=false;
        const auto bow_gap_ms=bow_input.now_ms>=last_bow_sample_ms?bow_input.now_ms-last_bow_sample_ms:0;
        const bool bow_native_changed=bow_input.native.current_state!=last_bow_native_state||
            bow_input.native.gate!=last_bow_native_gate;
        const bool mounted_bow_trigger_edge=mounted&&bow_input.right_held!=last_bow_right_held;
        last_bow_sample_ms=bow_input.now_ms;last_bow_native_state=bow_input.native.current_state;
        last_bow_native_gate=bow_input.native.gate;last_bow_right_held=bow_input.right_held;
        if((bow_input.selected&&(ShouldObserveBodyFrame(frame_sequence)||bow_native_changed||
            mounted_bow_trigger_edge||bow_result.gesture.grab||bow_result.gesture.release||
            bow_result.dispatch.shot_requested))||
            bow_result.dispatch.cancelled||bow_result.gesture.cancelled){
            EmitEvent("physical_bow_draw",bow_result.dispatch.shot_requested?"shot_requested":
                bow_result.gesture.drawing?"drawing":bow_input.allowed?"idle":"unavailable",
                "frame_sequence="+std::to_string(frame_sequence)+";weapon_id="+std::to_string(bow_input.native.weapon_id)+
                ";native_state="+std::to_string(bow_input.native.current_state)+
                ";gate="+CoJBowDrawNativeGateName(bow_input.native.gate)+
                ";draw="+std::to_string(bow_result.gesture.normalized_draw)+
                ";reason="+bow_result.reason+
                ";gesture_cancelled="+std::to_string(bow_result.gesture.cancelled)+
                ";dispatch_cancelled="+std::to_string(bow_result.dispatch.cancelled)+
                ";sample_gap_ms="+std::to_string(bow_gap_ms)+
                ";pose_sequence="+std::to_string(bow_input.sequence)+
                ";input_generation="+std::to_string(bow_input.input_generation)+
                ";mounted_available="+std::to_string(mounted_available)+
                ";mounted="+std::to_string(mounted)+
                ";raw_r1="+std::to_string(raw_reload_input.kick)+
                ";mapped_run="+std::to_string(gameplay_input.run)+
                ";raw_r2="+std::to_string(bow_input.right_held)+
                ";r2_available="+std::to_string(bow_input.right_available)+
                ";allowed="+std::to_string(bow_input.allowed)+
                ";pose_pair="+std::to_string(bow_pose_pair_mapped)+
                ";controls="+std::to_string(CoJBowDrawControlsAvailable(raw_reload_input,gameplay_input))+
                ";left_ray="+std::to_string(aim_observation.left_muzzle_verified)+
                ";native_right_held="+std::to_string(bow_input.native.held_right)+
                ";axial_draw_m="+std::to_string(bow_result.gesture.axial_draw_m)+
                ";lateral_m="+std::to_string(bow_result.gesture.lateral_m)+
                ";native_attack_entries="+std::to_string(bow_input.attack_entries)+
                ";counter_valid="+std::to_string(bow_input.counter_valid)+
                ";pending="+std::to_string(bow_result.dispatch.pending)+
                ";physical_trigger=right;native_shot_channel=left;arrow_spawn_confirmed=false");
        }
        // Stationary ownership supersedes inventory filters: the game retains
        // hand weapons while HumanBeing.Attack(1) controls its Cannon. Recheck
        // after optional native observers and route only through Translate.
        CoJStationaryWeaponOwner stationary_current{};
        const bool stationary_current_known=fire_input.active&&stationary_known&&
            g_java_player_bridge.TryObserveStationaryWeapon(stationary_current)&&
            stationary_current.active==stationary_owner.active&&
            stationary_current.cannon==stationary_owner.cannon;
        CoJLongGunFireRouting scoped_current{};
        const bool scoped_known=fire_owner_known&&fire_input.active&&
            g_java_player_bridge.TryObserveLongGunFireOwnership(scoped_current)&&
            scoped_current.right_button1_weapon==rifle_fire.right_button1_weapon;
        const bool scoped_safe=stationary_current_known&&!stationary_current.active&&
            !recentered&&!loading_ui_input.suppress_gameplay&&!loading_ui_input.suppress_fire&&
            g_long_gun_failed_sequence!=frame_sequence&&!g_long_gun_quarantined;
        g_scoped_rifle_fire.Filter(scoped_known,scoped_current,
            g_java_player_bridge.being_generation(),sample.native_gameplay_context_token,
            sample.hmd_pose.sequence,fire_raw,fire_input,scoped_safe);
        if(scoped_known&&scoped_safe)scoped_rifle_frame_weapon=scoped_current.right_button1_weapon;
        if(scoped_current.right_button1_weapon&&
            (ShouldObserveBodyFrame(frame_sequence)||raw_reload_input.fire_right||raw_reload_input.reload)){
            static std::uint64_t last_scoped_input_ms=0;
            const auto now=GetTickCount64();
            if(ShouldObserveBodyFrame(frame_sequence)||now-last_scoped_input_ms>=1000){
                last_scoped_input_ms=now;
                EmitEvent("scoped_rifle_input",scoped_known&&scoped_safe?"routed":"withheld",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";weapon_id="+std::to_string(scoped_current.right_button1_weapon)+
                    ";raw_r2="+std::to_string(raw_reload_input.fire_right)+
                    ";native_action9="+std::to_string(fire_input.fire_left)+
                    ";native_action10="+std::to_string(fire_input.fire_right)+
                    ";reload_requested="+std::to_string(raw_reload_input.reload)+
                    ";native_reload_mapped="+std::to_string(gameplay_input.reload)+
                    ";route=InputDigital.Translate;native_eligibility=preserved;shot_confirmed=false");
            }
        }
        if(recentered)fire_input.fire_left=fire_input.fire_right=false;
        auto stationary_raw=fire_raw;
        if(recentered||loading_ui_input.suppress_gameplay)stationary_raw.active=false;
        const bool stationary_routed=g_stationary_fire.Filter(stationary_current_known,stationary_current,
            g_java_player_bridge.being_generation(),sample.native_gameplay_context_token,
            sample.hmd_pose.sequence,stationary_raw,fire_input,
            !recentered&&!loading_ui_input.suppress_gameplay&&!loading_ui_input.suppress_fire&&
            g_long_gun_failed_sequence!=frame_sequence&&!g_long_gun_quarantined);
        static std::uint32_t last_stationary_cannon=0;
        static bool last_stationary_shot=false;
        const bool stationary_changed=stationary_current.cannon!=last_stationary_cannon||
            fire_input.fire_left!=last_stationary_shot;
        if((stationary_routed||last_stationary_cannon)&&
            (stationary_changed||ShouldObserveBodyFrame(frame_sequence))){
            EmitEvent("stationary_fire",stationary_current_known?"routed":"withheld",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";player_generation="+std::to_string(g_java_player_bridge.being_generation())+
                ";cannon_id="+std::to_string(stationary_current.cannon)+
                ";active="+std::to_string(stationary_current.active)+
                ";raw_r2="+std::to_string(raw_reload_input.fire_right)+
                ";native_action9="+std::to_string(fire_input.fire_left)+
                ";native_action10="+std::to_string(fire_input.fire_right)+
                ";route=InputDigital.Translate;shot_confirmed=false");
        }
        last_stationary_cannon=stationary_current.cannon;last_stationary_shot=fire_input.fire_left;
        std::uint64_t dynamite_owner=0;
        std::uint32_t dynamite_weapon_id=0;
        const auto dynamite_player=g_java_player_bridge.being_generation();
        const bool dynamite_allowed=snapshot.command.dynamite_motion &&
            snapshot.command.independent_hands_enabled && snapshot.command.body_ik_enabled &&
            gameplay_input_ok && fire_input.active && scoped_safe && !stationary_routed &&
            mounted_available && !mounted && mounted_generation==dynamite_player &&
            duel_owner_known && !duel_active && (sample.native_gameplay_context_token&1U) &&
            boxing_observed && !boxing_selected && !bow_input.selected &&
            !g_manual_reload_presentation && !manual_result.transition_controls &&
            !manual_result.start && !single_round_request &&
            CoJDynamiteMotionControlsClear(raw_reload_input) &&
            CoJDynamiteMotionControlsClear(gameplay_input) &&
            !fire_input.fire_left && !fire_input.fire_right &&
            g_java_player_bridge.TryObserveDynamiteMotionOwner(dynamite_owner,&dynamite_weapon_id);
        dynamite_frame.sampled=true;
        const bool dynamite_swing=g_dynamite_motion.Update({
            .owner=dynamite_owner, .player=dynamite_player,
            .context=sample.native_gameplay_context_token,
            .input_generation=raw_reload_input.input_context_generation,
            .sequence=sample.hmd_pose.sequence, .time_us=MonotonicMicroseconds(),
            .head=relative_head_pose, .right=relative_right_controller,
            .allowed=dynamite_allowed,
            .physical_fire=raw_reload_input.fire_left || raw_reload_input.fire_right});
        if(manual_result.dry_fire_mask&&scoped_safe&&duel_owner_known&&!duel_active&&fire_input.active){
            for(int hand=0;hand<2;++hand){
                if((manual_result.dry_fire_mask&(1U<<hand))==0)continue;
                bool accepted=false,context_restored=true;
                const bool completed=DispatchWithRenderLevelContext(owner,[&]() noexcept {
                    return g_java_player_bridge.TryPlayManualDryFire(hand,accepted);
                },context_restored);
                if(!context_restored){reject_render_input_context();return;}
                if(snapshot.command.reload_trace_enabled)try{
                    EmitEvent("manual_dry_fire",completed&&accepted?"requested":"withheld",
                        "frame_sequence="+std::to_string(frame_sequence)+";armed_hand="+std::to_string(hand));
                }catch(...){}
            }
        }
        std::string fire_error;
        CoJFirePresses pressed;
        const bool fire_ok=g_java_player_bridge.TryApplyGameplayInput(
            fire_input,&fire_error,CoJInputDispatchPhase::fire,0.0F,0,&input_trace,&pressed,
            dynamite_swing?dynamite_owner:0);
        if (!fire_ok) g_dynamite_motion.Reset();
        if (dynamite_swing) try {
            EmitEvent("dynamite_motion",pressed.dynamite_motion?"requested":"withheld",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";pose_sequence="+std::to_string(sample.hmd_pose.sequence)+
                ";owner_epoch="+std::to_string(dynamite_owner)+
                ";weapon_id="+std::to_string(dynamite_weapon_id)+
                ";player_generation="+std::to_string(dynamite_player)+
                ";native_action=10;release_delivered="+std::to_string(fire_ok && pressed.dynamite_motion));
        } catch (...) {}
        stationary_fire_frame.ReachedFireBoundary();
        stationary_aim_frame.ReachedFireBoundary();
        scoped_rifle_fire_frame.ReachedFireBoundary();
        if(!fire_ok)g_scoped_rifle_fire.Interrupt();
        if(!fire_ok){g_stationary_aim.Invalidate();g_stationary_fire.Interrupt();ResetPhysicalBowDraw("fire_dispatch");bow_feedback={};}
        if (!fire_ok || pressed.left || pressed.right || ShouldObserveBodyFrame(frame_sequence)) {
            const bool fire_with_verified_muzzle =
                (pressed.left && aim_observation.left_muzzle_verified) ||
                (pressed.right && aim_observation.right_muzzle_verified);
            EmitEvent("controller_fire_dispatch",fire_ok ? "applied" : "unavailable",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";phase=after_weapon_pose_attempt;verified_left_muzzle="+
                (aim_observation.left_muzzle_verified ? "true" : "false")+
                ";verified_right_muzzle="+(aim_observation.right_muzzle_verified ? "true" : "false")+
                ";non_fire_actions=false;dispatched_fire_with_verified_muzzle="+
                (fire_with_verified_muzzle ? "true" : "false")+";detail="+fire_error);
        }
    }else {g_stationary_aim.Invalidate();g_stationary_fire.Interrupt();g_physical_punch.Reset();ResetPhysicalBowDraw("input_disabled");}
    (void)UpdateLocalHeadVisibility(true, frame_sequence);
    const bool visual_body_offset_applied = g_room_scale_body_offset.active;
    // Cold globals plus bounded early-shot emitter observations. Re-resolve the
    // active weapon on this game thread; never retain an emitter/native pointer.
    static CoJNativeFxObservationWindow fx_window;
    std::array<CoJWeaponShotDiagnostics,2> fx_shots{};
    std::array<bool,2> sample_emitters{};
    const auto fx_now=GetTickCount64();
    // Accepted shot/FX placement no longer needs periodic native emitter walks
    // or duplicate barrel comparisons in ordinary play. Keep these observers
    // behind the existing graphics diagnostic opt-in; muzzle safety is separate.
    const bool fx_gameplay=snapshot.command.render_resource_probe_enabled &&
        gameplay_input.active && !loading_ui_input.suppress_gameplay;
    if (fx_gameplay || (snapshot.command.dynamite_motion &&
        gameplay_input.active && !loading_ui_input.suppress_gameplay)) {
        auto trace = g_dynamite_trace;
        if (g_java_player_bridge.TryObserveDynamiteTrace(trace)) {
            const bool owner_changed = trace.player_generation != g_dynamite_trace.player_generation;
            const bool begin = trace.begin_serial && (owner_changed || trace.begin_serial != g_dynamite_trace.begin_serial);
            const bool release = trace.release_serial && (owner_changed || trace.release_serial != g_dynamite_trace.release_serial);
            g_dynamite_trace = trace;
            if (begin || release) try {
                const auto stamp = "observed_frame=" + std::to_string(frame_sequence) +
                    ";player_generation=" + std::to_string(trace.player_generation);
                if (begin)
                    EmitEvent("dynamite_lifecycle", "attack_begin", stamp +
                        ";weapon_id=" + std::to_string(trace.begin_weapon) +
                        ";serial=" + std::to_string(trace.begin_serial) +
                        ";fuse_seconds=" + std::to_string(trace.fuse_seconds) +
                        ";spark_handle=" + std::to_string(trace.spark_handle) +
                        ";smoke_handle=" + std::to_string(trace.smoke_handle));
                if (release)
                    EmitEvent("dynamite_lifecycle", "native_release", stamp +
                        ";weapon_id=" + std::to_string(trace.released_weapon) +
                        ";serial=" + std::to_string(trace.release_serial) +
                        ";origin_cm=" + RuntimeVectorText(trace.origin_cm) +
                        ";requested_velocity_cm_s=" + RuntimeVectorText(trace.velocity_cm_s));
            } catch (...) {}
        }
    }
    if (!fx_gameplay) {
        fx_window.Invalidate(0); fx_window.Invalidate(1);
    } else if (fx_window.NeedsPoll(fx_now) &&
        (gameplay_input.fire_left || gameplay_input.fire_right ||
         fx_window.HasOpenWindow(fx_now) || ShouldObserveBodyFrame(frame_sequence))) {
        for (int hand=0;hand<2;++hand) {
            if (g_java_player_bridge.TryObserveWeaponShotDiagnostics(hand,fx_shots[hand]))
                sample_emitters[hand]=fx_window.Observe(hand,fx_shots[hand].owner_id,
                    fx_shots[hand].values[2],fx_now);
            else fx_window.Invalidate(hand);
        }
    }
    const bool observe_fx = fx_gameplay && ShouldObserveBodyFrame(frame_sequence);
    const auto observe_native_fx = [&](CoJNativeFxPhase phase, const char* phase_name) noexcept {
        if (!observe_fx && !sample_emitters[0] && !sample_emitters[1]) return;
        try {
            CoJNativeFxRequest request{};
            request.engine_base = reinterpret_cast<std::uintptr_t>(g_engine_base);
            request.exact_build_validated = g_engine_base &&
                g_installed.load(std::memory_order_acquire);
            request.phase = phase;
            if (observe_fx) {
            const auto fx = ReadCoJNativeFxSnapshot(request);
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence << ";phase=" << phase_name
                   << ";global_reason=" << CoJNativeFxReadReasonName(fx.global_reason)
                   << ";global_fx=";
            if (fx.global_fx) detail << *fx.global_fx; else detail << "unknown";
            detail << ";camera_reason=" << CoJNativeFxReadReasonName(fx.camera_reason)
                   << ";fx_camera=";
            if (fx.fx_camera_address) detail << "0x" << std::hex << *fx.fx_camera_address;
            else detail << "unknown";
            detail << ";eye_camera=0x" << std::hex << reinterpret_cast<std::uintptr_t>(camera)
                   << ";lookup_reason=" << CoJNativeFxReadReasonName(fx.lookup_reason)
                   << ";emitter_alive=unknown;particles=unknown;mutation=false;visual_acceptance=unverified";
            EmitEvent("native_fx_render_state", "observed_globals", detail.str());
            }
            for (int hand=0;hand<2;++hand) {
                if (!sample_emitters[hand]) continue;
                request.owner_id=fx_shots[hand].owner_id;
                for (int kind=0;kind<2;++kind) {
                    request.handle=static_cast<std::uint32_t>(fx_shots[hand].fx_handles[kind]);
                    const auto fx=ReadCoJNativeFxSnapshot(request);
                    std::ostringstream d;
                    d << "frame_sequence=" << frame_sequence << ";phase=" << phase_name
                      << ";side=" << (hand==0 ? "right" : "left")
                      << ";kind=" << (kind==0 ? "comb" : "smoke")
                      << ";fx_entries=" << fx_shots[hand].values[2]
                      << ";owner_id=" << request.owner_id << ";handle=" << request.handle
                      << ";lookup_reason=" << CoJNativeFxReadReasonName(fx.lookup_reason);
                    if (fx.emitter) {
                        const auto& e=*fx.emitter;
                        d << ";emitter=" << e.emitter_address << ";manager=" << e.manager_address
                          << ";type_rva=" << e.vtable_rva << ";clock=" << e.clock
                          << ";birth=" << e.birth << ";lifetime=" << e.lifetime
                          << ";time_scale=" << e.time_scale << ";enabled=" << e.enabled
                          << ";render_enabled=" << e.render_enabled << ";live=" << e.live
                          << ";emitted=" << e.emitted << ";expired=" << e.expired
                          << ";position=" << e.position[0] << "," << e.position[1] << "," << e.position[2]
                          << ";previous_position=" << e.previous_position[0] << ","
                          << e.previous_position[1] << "," << e.previous_position[2];
                    } else d << ";particles=unknown";
                    d << ";mutation=false;visual_acceptance=unverified";
                    EmitEvent("native_fx_emitter_state",fx.emitter ? "observed" : "unavailable",d.str());
                }
            }
        } catch (...) {
            // Diagnostics must never prevent camera/body/weapon restoration.
        }
    };
    observe_native_fx(CoJNativeFxPhase::frame, "pre_render");
    if (observe_fx) {
        try {
            for (int hand = 0; hand < 2; ++hand) {
                CoJWeaponShotDiagnostics shot_state{};
                std::string shot_error;
                const bool shot_observed = g_java_player_bridge.TryObserveWeaponShotDiagnostics(
                    hand, shot_state, &shot_error);
                if (shot_observed) {
                    const int status = shot_state.values[3];
                    EmitEvent("native_weapon_shot_state", "observed",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + (hand == 1 ? std::string("left") : std::string("right")) +
                        ";attack_entries=" + std::to_string(shot_state.values[0]) +
                        ";hit_entries=" + std::to_string(shot_state.values[1]) +
                        ";fx_entries=" + std::to_string(shot_state.values[2]) +
                        ";fx_configured_mask=" + std::to_string(status & 3) +
                        ";fx_created_mask=" + std::to_string((status >> 2) & 3) +
                        ";fx_committed_mask=" + std::to_string((status >> 4) & 3) +
                        ";fx_failed_mask=" + std::to_string((status >> 6) & 3) +
                        ";shot_suppressed_fx=" + std::to_string(shot_state.values[4]) +
                        ";comb_handle=" + std::to_string(shot_state.fx_handles[0]) +
                        ";smoke_handle=" + std::to_string(shot_state.fx_handles[1]) +
                        ";handle_scope=last_committed_not_liveness" +
                        ";counter_scope=active_weapon_instance;per_shot=false" +
                        ";mutation=false;spread_query=false;visual_acceptance=unverified");
                } else {
                    EmitEvent("native_weapon_shot_state", "unavailable",
                        "frame_sequence=" + std::to_string(frame_sequence) +
                        ";side=" + (hand == 1 ? std::string("left") : std::string("right")) +
                        ";reason=" + (shot_error.empty() ?
                            std::string("no_active_weapon_or_diagnostics") : shot_error) +
                        ";mutation=false;visual_acceptance=unverified");
                }
                JavaPlayerPosition barrel_origin{}, barrel_direction{};
                CoJWeaponAttackOrigins attack_origins{};
                std::string barrel_error;
                const bool barrel_valid = g_java_player_bridge.TryGetWeaponBarrel(
                    hand, barrel_origin, barrel_direction, &barrel_error, &attack_origins);
                const bool left = hand == 1;
                const auto& tip_origin = left
                    ? aim_observation.left_origin : aim_observation.right_origin;
                const auto& tip_direction = left
                    ? aim_observation.left_direction : aim_observation.right_direction;
                const bool tip_valid = left
                    ? aim_observation.left_origin_valid && aim_observation.left_direction_valid
                    : aim_observation.right_origin_valid && aim_observation.right_direction_valid;
                std::ostringstream detail;
                detail << "frame_sequence=" << frame_sequence
                       << ";side=" << (left ? "left" : "right")
                       << ";phase=body_overlay_pre_render"
                       << ";barrel_valid=" << (barrel_valid ? "true" : "false")
                       << ";barrel_origin=" << RuntimeVectorText(RuntimeVector(barrel_origin))
                       << ";barrel_direction=" << RuntimeVectorText(RuntimeVector(barrel_direction))
                       << ";tip_valid=" << (tip_valid ? "true" : "false")
                       << ";tip_origin=" << RuntimeVectorText(tip_origin)
                       << ";tip_direction=" << RuntimeVectorText(tip_direction)
                       << ";ballistic_origin_valid="
                       << (attack_origins.ballistic_valid ? "true" : "false")
                       << ";ballistic_origin="
                       << RuntimeVectorText(RuntimeVector(attack_origins.ballistic_origin))
                       << ";visual_origin_valid="
                       << (attack_origins.visual_valid ? "true" : "false")
                       << ";visual_origin="
                       << RuntimeVectorText(RuntimeVector(attack_origins.visual_origin))
                       << ";source=Weapon.GetBarrelOrigin/GetBarrelDir"
                       << ";origin_sources=Weapon.GetOwnerAttackOrigin/GetOwnerAttackOriginVisualization"
                       << ";mutation=false;spread_query=false;ballistic_consumption=unverified";
                if (!barrel_error.empty()) detail << ";detail=" << barrel_error;
                EmitEvent("controller_weapon_barrel",
                    barrel_valid ? "observed" : "unavailable", detail.str());
            }
        } catch (...) {
            // Observational allocation failures must not skip overlay restore.
        }
    }
    const bool observe_body_actor =
        snapshot.command.movement_trace_enabled && ShouldObserveBodyFrame(frame_sequence);
    BodyActorObservation body_actor{};
    if (observe_body_actor) body_actor = ReadBodyActorObservation();
    if (observe_body_actor) {
        body_actor = ObserveBodyActorBoundary(body_actor, frame_sequence, "roomscale_apply");
    }
    const auto lower_body_probe = BeginLowerBodyRenderProbe(
        snapshot.command.movement_trace_enabled && gameplay_input.active && gameplay_input_ok && mounted_available && !mounted &&
            stationary_aim_known && !stationary_aim_owner.active && stationary_generation == mounted_generation,
        sample, frame_sequence, mounted_generation);
    // Local gait experiment and its separate read-only phase-clock diagnostic.
    const bool physical_walk_pose=snapshot.command.movement_trace_phase=="vr-physical-walk-pose";
    auto& walk_budget=physical_walk_pose?g_physical_walk_pose_budget:g_physical_walk_observation_budget;
    if(snapshot.command.movement_trace_enabled&&(physical_walk_pose||
        (snapshot.command.movement_trace_phase=="vr-physical-walk"&&walk_budget))){
        const bool trace_walk=walk_budget>0;
        const bool owner_eligible=gameplay_input.active&&gameplay_input_ok&&mounted_available&&!mounted&&
            stationary_aim_known&&!stationary_aim_owner.active&&stationary_generation==mounted_generation&&
            duel_owner_known&&!duel_active&&!gameplay_input.crouch&&!physical_crouch&&!gameplay_input.jump&&!recentered&&
            (sample.native_gameplay_context_token&1U)&&g_room_scale_body_offset.active&&
            !g_room_scale_body_offset.faulted&&g_room_scale_body_offset.being_generation==mounted_generation&&
            std::fabs(sample.gameplay.move.x)<=.04F&&std::fabs(sample.gameplay.move.y)<=.04F;
        CameraProbeBasis native_basis{};CameraProbeVector native_position{};
        CoJMovementObservation movement{};
        if(owner_eligible&&!physical_walk_pose)--walk_budget;
        const bool observed=owner_eligible&&g_java_player_bridge.MatchesActiveCampaignBeing(mounted_generation)&&
            ReadNaturalCameraFrame(natural_render_state,native_basis,native_position)&&
            g_java_player_bridge.TryObserveMovement(movement)&&
            g_java_player_bridge.MatchesActiveCampaignBeing(mounted_generation);
        const bool eligible=observed&&CoJOdeWalkStateGrounded(movement.ode_walk_state)&&!movement.jumping&&
            std::hypot(movement.forward_speed,movement.side_speed)<=.01F&&
            std::hypot(movement.wanted_local_speed.x,movement.wanted_local_speed.z)<=.01F;
        const auto tracking=BuildTrackingReferenceBasis(native_basis.forward,native_basis.up,BodyYawCompensationForCurrentPlayer());
        const auto body=LevelCameraBasisForVr(native_basis.forward,native_basis.up);
        const auto walk_now=MonotonicMicroseconds();
        auto phase=g_physical_walk_phase.Update(relative_head_pose,tracking,body,frame_sequence,
            sample.hmd_pose.sequence,walk_now,mounted_generation,sample.native_gameplay_context_token,
            g_pose_tracker.last_recenter_sequence(),eligible);
        if(physical_walk_pose)phase=g_physical_walk_pose_clock.Update(phase,walk_now,eligible);
        if(physical_walk_pose)ApplyPhysicalWalkExperiment(snapshot.command.physical_walk_profile_path,
            phase,walk_now,mounted_generation,frame_sequence,eligible&&snapshot.command.second_eye_render_enabled);
        else g_physical_walk_playback={};
        if(g_lower_body_pose.active&&g_lower_body_pose.faulted){
            g_gameplay_owner_release_pending=true;
            InvalidateStereoEyePair();
            return;
        }
        if(trace_walk&&observed&&(!physical_walk_pose||phase.direction!=PhysicalWalkDirection::none||
            phase.discontinuity||g_physical_walk_playback.weight>0.F)){
            try{
                std::ostringstream d;
                d<<std::setprecision(std::numeric_limits<float>::max_digits10)
                 <<"frame_sequence="<<frame_sequence<<";pose_sequence="<<sample.hmd_pose.sequence
                 <<";being_generation="<<mounted_generation<<";eligible="<<eligible
                 <<";fresh="<<phase.fresh<<";discontinuity="<<phase.discontinuity
                 <<";direction_changed="<<phase.direction_changed<<";track="<<PhysicalWalkTrackName(phase.direction)
                 <<";right_cm="<<phase.right_cm<<";forward_cm="<<phase.forward_cm
                 <<";speed_mps="<<phase.speed_mps<<";distance_cm="<<phase.distance_cm<<";phase="<<phase.phase
                 <<";ode_walk_state="<<movement.ode_walk_state<<";native_forward="<<movement.forward_speed
                 <<";native_side="<<movement.side_speed<<";read_only="<<(!physical_walk_pose)<<";foot_contact=unverified";
                EmitEvent("body_physical_walk_phase","observed",d.str());
            }catch(...){}
        }
    }else {g_physical_walk_phase={};g_physical_walk_pose_clock={};g_physical_walk_playback={};}
    cojvr::runtime::Pose render_head_pose = body_position_update.render_head_pose;
    std::uint64_t left_hash = 0;
    std::uint64_t right_hash = 0;
    bool left_captured = false;
    bool right_captured = false;
    bool submitted = false;
    std::optional<runtime::ReloadCartridgeAppearance> queued_cartridge;
    bool right_rendered = false;
    bool right_full_view_pass = false;
    bool right_view_guard_restored = false;

    // One native focus cache sample for both render passes. Physical optics
    // remain in sample.eyes for the menu, compass, wrist card and wheel.
    auto render_eyes = sample.eyes;
    CoJFocusZoom focus_zoom{};
    const bool focus_available = gameplay_input.active &&
        snapshot.command.vr_gameplay_input_enabled && !loading_ui_input.suppress_gameplay &&
        g_java_player_bridge.TryObserveFocusZoom(focus_zoom);
    const bool focus_applied = BuildCoJFocusRenderEyes(sample.eyes, focus_zoom, render_eyes);
    bool scoped_view=false;
    if(focus_available&&focus_applied&&focus_zoom.scope_visible){
        CameraProbeBasis natural_basis{};CameraProbeVector natural_position{};
        CameraProbeWeaponRay scoped_ray{
            {aim_observation.right_origin.x,aim_observation.right_origin.y,aim_observation.right_origin.z},
            {aim_observation.right_direction.x,aim_observation.right_direction.y,aim_observation.right_direction.z},
            aim_observation.right_origin_valid,aim_observation.right_direction_valid,aim_observation.right_muzzle_verified};
        auto centered=render_eyes;
        auto centered_head=render_head_pose;
        scoped_view=focus_zoom.scoped_weapon&&focus_zoom.scoped_weapon==scoped_rifle_frame_weapon&&
            ReadNaturalCameraFrame(natural_render_state,natural_basis,natural_position)&&
            BuildCoJScopedRifleRenderEyes(natural_basis,natural_position,render_head_pose,
                body_position_update.camera_yaw_compensation_degrees,sample.eyes,render_eyes,scoped_ray,
                natural_render_state.frustum[4],natural_render_state.frustum[5],centered,centered_head);
        // Tracking loss or an unverified muzzle returns to physical optics.
        // Commit scope eyes and controller-owned camera orientation together.
        render_eyes=scoped_view?centered:sample.eyes;
        if(scoped_view)render_head_pose=centered_head;
    }
    const float scene_magnification = focus_available && focus_applied &&
        (!focus_zoom.scope_visible || scoped_view) ? focus_zoom.magnification : 1.F;
    if (ShouldObserveBodyFrame(frame_sequence)) {
        try {
            EmitEvent("native_focus_zoom", focus_available && focus_applied ? "observed" : "native_fallback",
                "frame_sequence=" + std::to_string(frame_sequence) +
                ";factor=" + std::to_string(focus_zoom.factor) +
                ";maximum=" + std::to_string(focus_zoom.maximum) +
                ";magnification=" + std::to_string(focus_zoom.magnification) +
                ";scope_view="+std::to_string(scoped_view)+
                ";scope_weapon="+std::to_string(focus_zoom.scoped_weapon)+
                ";scene_baseline_scale="+std::to_string(1.F/scene_magnification)+
                ";scope_principal_points=physical;scope_aim_shift=common_binocular"+
                ";scope_angular_owner=rifle_controller"+
                ";scope_body_yaw_frozen="+std::to_string(rifle_scope_body_owned)+
                ";source=cached_native_optics;native_update=false;ui_optics=physical");
        } catch (...) {}
    }
    if(EyeRenderCallbacksEnabled())g_camera_only_restore={camera,natural_render_state};
    ConfigureStereoEyeOverride(
        camera,
        render_head_pose,
        body_position_update.camera_yaw_compensation_degrees,
        render_eyes[0],
        frame_sequence,
        sample.hmd_pose.sequence);
    const bool observe_reload_depth=snapshot.command.reload_trace_enabled&&
        manual_reload_enabled&&g_reload_depth_observation_budget>0&&
        g_stereo_callbacks.observe_reload_depth&&manual_result.tracked&&
        manual_result.gesture.cartridge_held&&!g_reload_cartridge_last_visible&&
        manual_result.gesture.claimed_hand==manual_result.gesture.cartridge_hand&&
        (manual_result.gesture.cartridge_hand==0?raw_reload_input.fire_right:
         manual_result.gesture.cartridge_hand==1?raw_reload_input.fire_left:false);
    ObserveIndependentHandRenderState(frame_sequence,"pre_eye",
        aim_observation.left_origin_valid,aim_observation.right_origin_valid,
        aim_observation.left_muzzle_verified,aim_observation.right_muzzle_verified,aim_observation.right_whip_aim_verified);
    ObserveLowerBodyRenderProbe(lower_body_probe, sample, frame_sequence, "pre_eye");
    std::array<std::optional<RevolverFlourishVisualMap>,2> flourish_maps{};
    std::array<std::uint32_t,2> flourish_weapons{};
    std::array<std::uint64_t,2> flourish_feedback_owners{};
    unsigned flourish_mask = 0, flourish_turns = 0, flourish_up = 0, flourish_down = 0;
    const auto flourish_context = sample.native_gameplay_context_token;
    const auto flourish_input_generation = raw_reload_input.input_context_generation;
    const auto flourish_player = g_java_player_bridge.being_generation();
    if (snapshot.command.revolver_flourish && snapshot.command.body_ik_enabled &&
        snapshot.command.independent_hands_enabled && snapshot.command.second_eye_render_enabled &&
        snapshot.command.capture_readback_enabled && snapshot.command.vr_gameplay_input_enabled &&
        gameplay_input_ok && !loading_ui_input.suppress_gameplay && !recentered &&
        mounted_available && !mounted && mounted_generation == flourish_player &&
        stationary_aim_known && !stationary_aim_owner.active && duel_owner_known && !duel_active &&
        (flourish_context & 1U) && flourish_input_generation &&
        !g_manual_reload_presentation && !manual_result.transition_controls && !manual_result.start &&
        !raw_reload_input.kick && !raw_reload_input.jump &&
        CoJDynamiteMotionControlsClear(raw_reload_input) && CoJDynamiteMotionControlsClear(gameplay_input)) {
        const double now = double(MonotonicMicroseconds()) / 1'000'000.0;
        for (int hand=0; hand<2; ++hand) {
            const bool left = hand==1;
            auto& state = g_revolver_flourish[hand];
            if (state.player!=flourish_player || state.context!=flourish_context ||
                state.input_generation!=flourish_input_generation) {
                state.Reset();
                state.player = flourish_player;
                state.context = flourish_context;
                state.input_generation = flourish_input_generation;
            }
            const auto& grip = left?relative_left_controller:relative_right_controller;
            const auto& aim = left?sample.left_aim:sample.right_aim;
            const auto contact = raw_reload_input.flourish_touch[hand];
            if (!contact || !grip.position_valid || !grip.orientation_valid || !aim.orientation_valid ||
                !(left?aim_observation.left_muzzle_verified:aim_observation.right_muzzle_verified)) {
                state.Reset();
                continue;
            }
            if (!*contact && state.owner &&
                !state.playing && now >= state.feedback_until) {
                (void)state.gesture.Update(false,aim,sample.hmd_pose.sequence,now,false);
                (void)state.clock.update({frame_sequence,now,RevolverFlourishDirection::none,
                    true,state.owner,flourish_context});
                continue;
            }
            const auto id = g_java_player_bridge.ObserveRevolverFlourishOwner(hand,flourish_player);
            if (!id || (state.owner && id!=state.owner)) {
                state.Reset();
                continue;
            }
            if (!state.owner) {
                state.owner = id;
                state.feedback_owner = ++g_revolver_flourish_feedback_epoch;
            }
            const auto requested = state.gesture.Update(contact,aim,sample.hmd_pose.sequence,now,state.playing);
            const auto result = state.clock.update({frame_sequence,now,requested,true,id,flourish_context});
            state.playing = result.visual.active;
            if (result.visual.active) {
                flourish_maps[hand] = g_java_player_bridge.PrepareRevolverFlourish(hand,result.visual);
                if (!flourish_maps[hand]) {
                    state.Reset();
                    continue;
                }
                flourish_mask |= 1U<<hand;
                if (requested == RevolverFlourishDirection::up) flourish_up |= 1U<<hand;
                if (requested == RevolverFlourishDirection::down) flourish_down |= 1U<<hand;
            }
            if (result.pulse) {
                flourish_turns |= 1U<<hand;
                state.feedback_until = now+.1;
            }
            if (result.visual.active || result.pulse) flourish_weapons[hand] = id;
            if (now < state.feedback_until) flourish_feedback_owners[hand] = state.feedback_owner;
        }
        flourish_frame.retained = true;
    }
    if (g_stereo_callbacks.publish_flourish_feedback_owners)
        g_stereo_callbacks.publish_flourish_feedback_owners(g_stereo_callbacks.context,flourish_feedback_owners);
    const auto render_flourish_eye = [&](auto draw) {
        if (!(flourish_mask || flourish_turns)) return draw();
        struct EyeRestore {
            bool finished = false;
            ~EyeRestore() { if (!finished) (void)g_java_player_bridge.RestoreRevolverFlourishes(); }
        } restore;
        bool rendered = true;
        for (int hand=0; hand<2 && rendered; ++hand) {
            if (!flourish_weapons[hand]) continue;
            rendered = g_java_player_bridge.ObserveRevolverFlourishOwner(hand,flourish_player)==flourish_weapons[hand] &&
                (!flourish_maps[hand] || g_java_player_bridge.ApplyRevolverFlourish(hand,*flourish_maps[hand]));
        }
        if (rendered) rendered = draw();
        for (int hand=0; hand<2 && rendered; ++hand) {
            if (!flourish_weapons[hand]) continue;
            rendered = g_java_player_bridge.ObserveRevolverFlourishOwner(hand,flourish_player)==flourish_weapons[hand] &&
                (!flourish_maps[hand] || g_java_player_bridge.VerifyRevolverFlourish(hand,*flourish_maps[hand]));
        }
        const bool restored = g_java_player_bridge.RestoreRevolverFlourishes();
        restore.finished = restored;
        return rendered && restored;
    };
    ScopedStereoEyeRender left_eye_render(runtime::Eye::left,frame_sequence);
    bool left_view_rendered = false;
    if(left_eye_render.begun()) {
        ScopedRenderResourceObservation observation(runtime::Eye::left,frame_sequence,owner,"gameplay");
        left_view_rendered = render_flourish_eye([&] { original(owner,view); return true; });
        observation.Complete(left_view_rendered);
    }
    if(left_view_rendered && observe_reload_depth){
        g_stereo_callbacks.observe_reload_depth(g_stereo_callbacks.context,runtime::Eye::left,frame_sequence);
        --g_reload_depth_observation_budget;
    }
    if(left_view_rendered) {
        ObserveLowerBodyRenderProbe(lower_body_probe, sample, frame_sequence, "left_view_returned");
        observe_native_fx(CoJNativeFxPhase::left_eye, "left_eye_complete");
        g_diagnostic_left_eye_renders.fetch_add(1, std::memory_order_acq_rel);
        ObserveIndependentHandRenderState(frame_sequence,"left_eye_complete",
            aim_observation.left_origin_valid,aim_observation.right_origin_valid,
            aim_observation.left_muzzle_verified,aim_observation.right_muzzle_verified,aim_observation.right_whip_aim_verified);
        ObserveAppliedArmRenderState(
            true, g_left_arm_rotation, frame_sequence, "left_eye_complete");
        ObserveAppliedArmRenderState(
            false, g_right_arm_rotation, frame_sequence, "left_eye_complete");
    }
    const bool left_camera_applied = g_stereo_eye_override.camera_applied;
    const bool left_projection_applied = g_stereo_eye_override.projection_applied;
    const bool left_renderer_camera_match = g_stereo_eye_override.renderer_camera_match;
    const CameraProbeVector left_applied_position = g_stereo_eye_override.applied_position;
    const CameraProbeBasis left_applied_basis = g_stereo_eye_override.applied_basis;
    const CameraProbeFrustum left_applied_frustum = g_stereo_eye_override.applied_frustum;
    const StereoCameraObservation left_camera_observation = g_stereo_eye_override.observation;
    if (left_view_rendered && left_camera_applied && left_projection_applied) {
        left_captured = g_stereo_callbacks.capture_eye(
            g_stereo_callbacks.context, cojvr::runtime::Eye::left,
            frame_sequence, &left_hash);
    }
    const bool left_resources_restored=left_eye_render.Finish();
    const bool left_state_restored = EyeRenderCallbacksEnabled()
        ? RestorePendingCameraOnlyState(camera) : RestoreCameraRenderState(camera, natural_render_state);

    bool right_state_restored = false;
    bool right_resources_restored = false;
    bool right_eye_attempted = false;
    bool right_renderer_camera_match = false;
    CameraProbeVector right_applied_position{};
    CameraProbeBasis right_applied_basis{};
    CameraProbeFrustum right_applied_frustum{};
    StereoCameraObservation right_camera_observation{};
    if (snapshot.command.second_eye_render_enabled && left_captured &&
        left_state_restored && left_resources_restored && RenderOwnerStillUsesView(owner, view)) {
        right_eye_attempted=true;
        if(EyeRenderCallbacksEnabled())g_camera_only_restore={camera,natural_render_state};
        ConfigureStereoEyeOverride(
            camera,
            render_head_pose,
            body_position_update.camera_yaw_compensation_degrees,
            render_eyes[1],
            frame_sequence,
            sample.hmd_pose.sequence);
        ScopedStereoEyeRender right_eye_render(runtime::Eye::right,frame_sequence);
        if(right_eye_render.begun()) {
            ScopedRenderResourceObservation observation(runtime::Eye::right,frame_sequence,owner,"gameplay");
            right_full_view_pass = render_flourish_eye([&] {
                return ReplayFullRenderViewForStereoEye(original,owner,view,right_view_guard_restored);
            });
            observation.Complete(right_full_view_pass);
        }
        if (right_full_view_pass)
            observe_native_fx(CoJNativeFxPhase::right_eye, "right_eye_complete");
        if (right_full_view_pass) {
            ObserveLowerBodyRenderProbe(lower_body_probe, sample, frame_sequence, "right_view_returned");
            g_diagnostic_right_eye_renders.fetch_add(1, std::memory_order_acq_rel);
            ObserveIndependentHandRenderState(frame_sequence,"right_eye_complete",
                aim_observation.left_origin_valid,aim_observation.right_origin_valid,
                aim_observation.left_muzzle_verified,aim_observation.right_muzzle_verified,aim_observation.right_whip_aim_verified);
        }
        if(right_eye_render.begun()) {
            ObserveAppliedArmRenderState(
                true, g_left_arm_rotation, frame_sequence, "right_eye_complete");
            ObserveAppliedArmRenderState(
                false, g_right_arm_rotation, frame_sequence, "right_eye_complete");
        }
        right_rendered = right_full_view_pass &&
            g_stereo_eye_override.camera_applied &&
            g_stereo_eye_override.projection_applied;
        right_renderer_camera_match = g_stereo_eye_override.renderer_camera_match;
        right_applied_position = g_stereo_eye_override.applied_position;
        right_applied_basis = g_stereo_eye_override.applied_basis;
        right_applied_frustum = g_stereo_eye_override.applied_frustum;
        right_camera_observation = g_stereo_eye_override.observation;
        if (right_rendered) {
            if(observe_reload_depth&&g_reload_depth_observation_budget>0){
                g_stereo_callbacks.observe_reload_depth(g_stereo_callbacks.context,runtime::Eye::right,frame_sequence);
                --g_reload_depth_observation_budget;
            }
            right_captured = g_stereo_callbacks.capture_eye(
                g_stereo_callbacks.context, cojvr::runtime::Eye::right,
                frame_sequence, &right_hash);
        }
        right_resources_restored=right_eye_render.Finish();
        right_state_restored = EyeRenderCallbacksEnabled()
            ? RestorePendingCameraOnlyState(camera) : RestoreCameraRenderState(camera, natural_render_state);
    }

    if (observe_body_actor) {
        body_actor = ObserveBodyActorBoundary(body_actor, frame_sequence, "stereo_render");
    }
    ObserveIndependentHandRenderState(frame_sequence,"stereo_complete",
        aim_observation.left_origin_valid,aim_observation.right_origin_valid,
        aim_observation.left_muzzle_verified,aim_observation.right_muzzle_verified,aim_observation.right_whip_aim_verified);
    // The element overlay is relative to the live animated render hierarchy.
    // Restore the complete arm overlay first, then its outer pelvis overlay.
    // Absolute arm frames themselves are restored parent before child because
    // each native parent write propagates to descendants.
    const bool measure_arm_restore_timing =
        snapshot.command.body_ik_enabled || snapshot.command.movement_trace_enabled;
    const std::uint64_t arm_restore_started_us =
        measure_arm_restore_timing ? MonotonicMicroseconds() : 0;
    RestoreAppliedArmRotations(frame_sequence);
    std::string hand_restore_error;
    const bool hands_restored=g_java_player_bridge.RestoreTrackedHands(&hand_restore_error);
    if (!hands_restored || (snapshot.command.independent_hands_enabled && ShouldObserveBodyFrame(frame_sequence))) {
        EmitEvent("body_hand_restore",hands_restored ? "ok" : "failed",
            "frame_sequence="+std::to_string(frame_sequence)+
            ";transaction=post_stereo_capture;elements_restored="+(hands_restored ? "true" : "false")+
            ";visibility_restored="+(hands_restored ? "true" : "false")+";detail="+hand_restore_error);
    }
    if (!hands_restored) {
        ResetPhysicalBowDraw("hand_restore");
        (void)PublishReloadFeedbackOwner(0, 0, {});
        (void)g_java_player_bridge.TryPublishWeaponRay(0,{}, {},false);
        (void)g_java_player_bridge.TryPublishWeaponRay(1,{}, {},false);
        aim_observation.left_muzzle_verified=aim_observation.right_muzzle_verified=false;
        aim_observation.left_origin_valid=aim_observation.right_origin_valid=false;
        aim_observation.right_whip_aim_verified=false;
    }
    std::string weapon_restore_error;
    const bool weapon_restored = hands_restored && g_java_player_bridge.RestoreTrackedWeapons(&weapon_restore_error);
    if (!weapon_restored || ShouldObserveBodyFrame(frame_sequence)) {
        EmitEvent("controller_weapon_restore", weapon_restored ? "ok" : "failed",
            "frame_sequence=" + std::to_string(frame_sequence) + ";detail=" + weapon_restore_error);
    }
    if (!weapon_restored) {
        ResetPhysicalBowDraw("weapon_restore");
        (void)PublishReloadFeedbackOwner(0, 0, {});
        (void)g_java_player_bridge.TryPublishWeaponRay(0, {}, {}, false);
        (void)g_java_player_bridge.TryPublishWeaponRay(1, {}, {}, false);
        aim_observation.left_muzzle_verified=aim_observation.right_muzzle_verified=false;
        aim_observation.left_origin_valid=aim_observation.right_origin_valid=false;
        aim_observation.right_whip_aim_verified=false;
    }
    const std::uint64_t arm_restore_duration_us = measure_arm_restore_timing
        ? MonotonicMicroseconds() - arm_restore_started_us : 0;
    if (measure_arm_restore_timing) {
        ObserveBodyArmTiming(
            frame_sequence, "restore", arm_restore_duration_us, snapshot.command.body_ik_enabled);
    }
    if (observe_body_actor) {
        body_actor = ObserveBodyActorBoundary(body_actor, frame_sequence, "arm_restore");
    }
    if (visual_body_offset_applied && !g_left_arm_rotation.active && !g_right_arm_rotation.active &&
        !RestoreRoomScaleBodyOffset(frame_sequence, "stereo_complete")) {
        g_arm_rotation_faulted = true;
    }
    if (observe_body_actor) {
        (void)ObserveBodyActorBoundary(body_actor, frame_sequence, "roomscale_restore");
    }
    const bool body_restore_pending = !hands_restored || !weapon_restored ||
        g_left_arm_rotation.active || g_right_arm_rotation.active || g_room_scale_body_offset.active || g_lower_body_pose.active;
    ObserveLowerBodyRenderProbe(lower_body_probe, sample, frame_sequence,
        body_restore_pending ? "body_restore_pending" : "post_body_restore", g_arm_rotation_faulted);

    const bool eye_resources_restored=left_resources_restored && right_resources_restored;
    if(LongGunFrameExpected(frame_sequence)&&(!hands_restored||!weapon_restored||
        LongGunFrameFailed(frame_sequence))){
        CancelLongGunGrip();g_long_gun_quarantined|=!hands_restored||!weapon_restored;
    }
    const bool native_paths_restored=left_state_restored && (!right_eye_attempted || right_state_restored) &&
        hands_restored && weapon_restored && !g_arm_rotation_faulted &&
        !g_left_arm_rotation.active && !g_right_arm_rotation.active && !g_room_scale_body_offset.active && !g_lower_body_pose.active;
    // Keep legacy submission policy when callbacks are disabled. An independent
    // family can only be mirrored/published after every native overlay is back.
    const bool flourish_sampled = flourish_mask || flourish_turns;
    const bool eye_pair_ready=(!flourish_sampled || native_paths_restored) &&
        GameplayStereoPairReady(frame_sequence,left_captured,right_captured,
        left_state_restored,right_state_restored,eye_resources_restored,native_paths_restored);
    const bool mirror_ready=eye_pair_ready && MirrorStereoEyePair(frame_sequence);
    if(LongGunFrameFailed(frame_sequence)||(EyeRenderCallbacksEnabled()&&!native_paths_restored))InvalidateStereoEyePair();

    if (!eye_pair_ready || !gameplay_input_ok) {
        (void)PublishReloadFeedbackOwner(0, 0, {});
    }
    if(!CompletePhysicalBowFrame(eye_pair_ready,gameplay_input_ok,native_paths_restored,
        left_resources_restored&&(!right_eye_attempted||right_resources_restored)&&
            !EyeRenderRestorationPending(),g_bow_verification_failed_sequence!=frame_sequence))bow_feedback={};

    CameraStereoReticleOverlay gameplay_reticle{};
    gameplay_reticle.frame_sequence = frame_sequence;
    // Keep the passive whip observation lifetime aligned with the stereo
    // presentation context, including frames where the reticle is not built.
    static CoJWhipSnapshot last_whip{};
    static std::uint64_t last_whip_generation=0;
    const bool reticle_context_ready=left_captured && right_captured &&
        left_state_restored && right_state_restored &&
        gameplay_input.active && snapshot.command.vr_gameplay_input_enabled &&
        !loading_ui_input.suppress_gameplay;
    if (reticle_context_ready) {
        CameraProbeWeaponRay left_ray{
            {aim_observation.left_origin.x,aim_observation.left_origin.y,aim_observation.left_origin.z},
            {aim_observation.left_direction.x,aim_observation.left_direction.y,aim_observation.left_direction.z},
            aim_observation.left_origin_valid,aim_observation.left_direction_valid,
            aim_observation.left_muzzle_verified};
        CameraProbeWeaponRay right_ray{
            {aim_observation.right_origin.x,aim_observation.right_origin.y,aim_observation.right_origin.z},
            {aim_observation.right_direction.x,aim_observation.right_direction.y,aim_observation.right_direction.z},
            aim_observation.right_origin_valid,aim_observation.right_direction_valid,
            aim_observation.right_muzzle_verified,aim_observation.right_whip_aim_verified};
        auto selected_hands = SelectWeaponReticleHands(left_ray, right_ray);
        CoJStationaryWeaponOwner stationary_reticle_owner{};
        const bool stationary_reticle_known=g_java_player_bridge.TryObserveStationaryWeapon(stationary_reticle_owner);
        if(!stationary_reticle_known)selected_hands=CoJWeaponReticleHands::none;
        if(stationary_reticle_owner.active){
            left_ray={};right_ray={};selected_hands=CoJWeaponReticleHands::none;
            CoJStationaryAimRay barrel;
            std::string stationary_reticle_error;
            if(stationary_aim_known&&stationary_aim_owner.active&&
                stationary_aim_owner.cannon==stationary_reticle_owner.cannon&&
                g_java_player_bridge.TryObserveStationaryAim(barrel,&stationary_reticle_error)&&
                barrel.cannon==stationary_reticle_owner.cannon){
                right_ray={{barrel.origin.x,barrel.origin.y,barrel.origin.z},
                    {barrel.direction.x,barrel.direction.y,barrel.direction.z},true,true};
                selected_hands=CoJWeaponReticleHands::right;
            }
            if(ShouldObserveBodyFrame(frame_sequence))EmitEvent("stationary_reticle","observed",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";cannon_id="+std::to_string(stationary_reticle_owner.cannon)+
                ";ray_valid="+std::to_string(barrel.valid)+
                ";origin_cm="+RuntimeVectorText(barrel.origin)+
                ";direction="+RuntimeVectorText(barrel.direction)+
                ";source=native_barrel_frame;random_spread_sampled=false;hit_point=false;detail="+stationary_reticle_error);
        }
        // Observe the game's own whip decisions after the paired eyes and
        // hand/weapon presentation have been restored. Native aim eligibility
        // and actual rope attachment are independent signals. Neither drives
        // a stereo eligibility cue until their rays are physically correlated.
        const auto whip_generation=g_java_player_bridge.being_generation();
        const bool whip_ray_ready=eye_pair_ready&&gameplay_input_ok&&
            right_ray.whip_aim_verified&&
            (selected_hands==CoJWeaponReticleHands::right||
             selected_hands==CoJWeaponReticleHands::both);
        if(whip_ray_ready||last_whip.valid){
            CoJWhipSnapshot whip{};
            const bool observed=whip_ray_ready&&g_java_player_bridge.TryObserveWhip(whip)&&
                whip_generation==g_java_player_bridge.being_generation();
            if(!observed)whip={};
            const bool changed=last_whip_generation!=whip_generation||last_whip.valid!=whip.valid||
                (observed&&(last_whip.aim_valid!=whip.aim_valid||
                    last_whip.clutched!=whip.clutched||last_whip.hanging!=whip.hanging||
                    last_whip.current_part_in_hand!=whip.current_part_in_hand||
                    last_whip.destination_part_in_hand!=whip.destination_part_in_hand||
                    last_whip.clutch_element!=whip.clutch_element||
                    last_whip.anchor_mesh_present!=whip.anchor_mesh_present||
                    last_whip.collision_present!=whip.collision_present||
                    last_whip.can_fire!=whip.can_fire||last_whip.in_range!=whip.in_range||
                    last_whip.target_valid!=whip.target_valid||
                    last_whip.clutch_eligible!=whip.clutch_eligible));
            if(changed||ShouldObserveBodyFrame(frame_sequence)){
                EmitEvent("native_whip",observed?"observed":"unavailable",
                    "frame_sequence="+std::to_string(frame_sequence)+
                    ";being_generation="+std::to_string(whip_generation)+
                    ";hand=0;tracked_ray="+std::to_string(whip_ray_ready)+
                    ";vr_origin_cm="+RuntimeVectorText({right_ray.origin.x,right_ray.origin.y,right_ray.origin.z})+
                    ";vr_direction="+RuntimeVectorText({right_ray.direction.x,right_ray.direction.y,right_ray.direction.z})+
                    ";native_aim_valid="+std::to_string(whip.aim_valid)+
                    ";native_trace_age_s="+std::to_string(whip.trace_age_seconds)+
                    ";native_start_cm="+RuntimeVectorText(whip.trace_start_cm)+
                    ";native_end_cm="+RuntimeVectorText(whip.trace_end_cm)+
                    ";native_collision="+std::to_string(whip.collision_present)+
                    ";native_can_fire="+std::to_string(whip.can_fire)+
                    ";native_in_range="+std::to_string(whip.in_range)+
                    ";native_target_valid="+std::to_string(whip.target_valid)+
                    ";native_clutch_eligible="+std::to_string(whip.clutch_eligible)+
                    ";actual_clutched="+std::to_string(whip.clutched)+
                    ";native_hanging="+std::to_string(whip.hanging)+
                    ";anchor_mesh="+std::to_string(whip.anchor_mesh_present)+
                    ";anchor_local_valid="+std::to_string(whip.local_anchor_valid)+
                    ";anchor_local_cm="+RuntimeVectorText(whip.local_anchor_cm)+
                    ";clutch_element="+std::to_string(whip.clutch_element)+
                    ";current_part="+std::to_string(whip.current_part_in_hand)+
                    ";destination_part="+std::to_string(whip.destination_part_in_hand)+
                    ";ray_correlation=unverified;trace_replayed=false");
            }
            last_whip=whip;
            last_whip_generation=whip_generation;
        }
        const float near_limit = std::max(
            left_applied_frustum.near_plane, right_applied_frustum.near_plane);
        const float far_limit = std::min(
            left_applied_frustum.far_plane, right_applied_frustum.far_plane);
        const float reticle_depth = std::min(5000.0F, far_limit * 0.95F);
        for (std::size_t hand = 0; hand < gameplay_reticle.weapons.size(); ++hand) {
            const bool selected = selected_hands == CoJWeaponReticleHands::both ||
                selected_hands == (hand == 0 ? CoJWeaponReticleHands::right : CoJWeaponReticleHands::left);
            const auto& ray = hand == 0 ? right_ray : left_ray;
            auto& marker = gameplay_reticle.weapons[hand];
            if (selected && reticle_depth > near_limit &&
                ProjectWorldAimRayToEyeReticle(
                    ray.origin,
                    ray.direction,
                    left_applied_position,
                    left_applied_basis,
                    left_applied_frustum,
                    reticle_depth,
                    marker.eyes[0]) &&
                ProjectWorldAimRayToEyeReticle(
                    ray.origin,
                    ray.direction,
                    right_applied_position,
                    right_applied_basis,
                    right_applied_frustum,
                    reticle_depth,
                    marker.eyes[1])) {
                marker.active = true;
                if (ray.muzzle_verified) {
                    CoJNoShootSnapshot native_warning{};
                    const auto native_hand = static_cast<int>(hand);
                    const bool observed=g_java_player_bridge.TryObserveNoShoot(native_hand,native_warning);
                    const auto warning_assessment=AssessCoJNoShootRay(native_warning,native_hand,
                        {ray.origin.x,ray.origin.y,ray.origin.z},{ray.direction.x,ray.direction.y,ray.direction.z});
                    marker.no_shoot=observed&&warning_assessment.reason==CoJNoShootRayReason::matched;
                    if (ShouldObserveBodyFrame(frame_sequence)) {
                        EmitEvent("native_no_shoot", "observed",
                            "frame_sequence="+std::to_string(frame_sequence)+
                            ";hand="+std::to_string(hand)+";valid="+std::to_string(native_warning.valid)+
                            ";native_visible="+std::to_string(native_warning.warning_visible)+
                            ";ray_coherent="+std::to_string(marker.no_shoot)+
                            ";ray_gate="+CoJNoShootRayReasonName(warning_assessment.reason)+
                            ";origin_drift_cm="+std::to_string(warning_assessment.origin_drift_cm)+
                            ";direction_cosine="+std::to_string(warning_assessment.direction_cosine)+
                            ";reason="+std::to_string(native_warning.reason)+
                            ";age_seconds="+std::to_string(native_warning.age_seconds)+";trace_replayed=false");
                    }
                }
            }
        }
    }
    if (!reticle_context_ready && last_whip.valid) {
        EmitEvent("native_whip","unavailable",
            "frame_sequence="+std::to_string(frame_sequence)+
            ";being_generation="+std::to_string(g_java_player_bridge.being_generation())+
            ";hand=0;reason=reticle_context_lost;ray_correlation=unverified;trace_replayed=false");
        last_whip={};
        last_whip_generation=g_java_player_bridge.being_generation();
    }

    const auto& scope_marker=gameplay_reticle.weapons[0];
    gameplay_reticle.scope_view=scoped_view&&
        BuildCoJScopeLenses(sample.eyes,scope_marker,gameplay_reticle.scope_lenses);
    if (ShouldObserveBodyFrame(frame_sequence)) {
        EmitEvent("weapon_reticles", "observed",
            "frame_sequence=" + std::to_string(frame_sequence) +
            ";right=" + std::to_string(gameplay_reticle.weapons[0].active) +
            ";left=" + std::to_string(gameplay_reticle.weapons[1].active) +
            ";scope_view="+std::to_string(gameplay_reticle.scope_view)+
            ";scope_centres_uv="+std::to_string(gameplay_reticle.scope_lenses[0].center_u)+","+
                std::to_string(gameplay_reticle.scope_lenses[0].center_v)+","+
                std::to_string(gameplay_reticle.scope_lenses[1].center_u)+","+
                std::to_string(gameplay_reticle.scope_lenses[1].center_v)+
            ";right_no_shoot=" + std::to_string(gameplay_reticle.weapons[0].no_shoot) +
            ";left_no_shoot=" + std::to_string(gameplay_reticle.weapons[1].no_shoot));
    }

    if (mirror_ready) {
        runtime::StereoHudTextOverlay hud_text{};
        hud_text.frame_sequence = frame_sequence;
        hud_text.eyes = sample.eyes;
        hud_text.reload_feedback=manual_feedback;
        hud_text.bow_feedback=bow_feedback;
        if (flourish_turns) hud_text.flourish_feedback = {
            .event_sequence=frame_sequence,
            .input_generation=flourish_input_generation,
            .native_context=flourish_context,
            .owners=flourish_feedback_owners,
            .hand_mask=static_cast<std::uint8_t>(flourish_turns),
        };
        if(!gameplay_input.active||loading_ui_input.suppress_gameplay||
            !hands_restored||!weapon_restored||g_arm_rotation_faulted||
            g_bow_verification_failed_sequence==frame_sequence||!eye_pair_ready){
            hud_text.bow_feedback={};ResetPhysicalBowDraw("hud_pair_admission");
        }
        if(!gameplay_input.active||loading_ui_input.suppress_gameplay||
            !g_manual_reload_presentation||!hands_restored||!weapon_restored||g_arm_rotation_faulted) {
            hud_text.reload_feedback.accepted=false;
            hud_text.reload_feedback.zone_entered=false;
            hud_text.reload_feedback.ejected=false;
            (void)PublishReloadFeedbackOwner(0, 0, {});
        }
        const bool manual_cartridge=manual_reload_enabled;
        const auto appearance=CoJHeldReloadCartridgeAppearance(manual_input.native,manual_result.selected_index,
            manual_result.preparing_next);
        const bool physically_held=motion_reload.claimed_hand==motion_reload.cartridge_hand&&
            (motion_reload.cartridge_hand==0?raw_reload_input.fire_right:
             motion_reload.cartridge_hand==1?raw_reload_input.fire_left:false);
        const bool anchored=motion_reload.cartridge_hand<2&&
            g_reload_cartridge_anchors[motion_reload.cartridge_hand].position_valid;
        const bool cartridge_visible = gameplay_input.active && motion_reload_context &&
            (manual_cartridge ?
                g_manual_reload_presentation&&(g_manual_reload.phase()==CoJManualReloadPhase::manual_load||
                    manual_result.preparing_next) :
                legacy_motion_reload&&reload_owner.single_round_supported) && motion_reload.cartridge_held &&
            motion_reload.cartridge_hand < 2&&
            (!manual_cartridge||(appearance&&physically_held&&anchored&&hands_restored&&weapon_restored));
        auto cartridge_pose = motion_reload.cartridge_hand == 0
            ? relative_right_controller : relative_left_controller;
        cartridge_pose.position = motion_reload.cartridge_position;
        if(manual_cartridge&&anchored)cartridge_pose=g_reload_cartridge_anchors[motion_reload.cartridge_hand];
        const bool clip_bundle=manual_cartridge&&manual_input.native.kind==CoJManualReloadKind::clip;
        const auto look=appearance.value_or(runtime::ReloadCartridgeAppearance::pistol);
        const char* mesh_name=clip_bundle?"textured_round_bundle":
            look==runtime::ReloadCartridgeAppearance::rifle?"textured_rifle_cartridge":
            look==runtime::ReloadCartridgeAppearance::shotgun?"textured_shotgun_shell":"cc0_textured_357";
        const int clip_rounds=clip_bundle?std::min(manual_input.native.capacities[0]-manual_input.native.loaded[0],
            manual_input.native.reserve_readback):0;
        const bool drawn=clip_bundle?
            runtime::BuildReloadCartridgeBundleOverlay(relative_head_pose,cartridge_pose,
                clip_rounds>0?static_cast<unsigned>(clip_rounds):0U,cartridge_visible,hud_text):manual_cartridge?
                runtime::BuildReloadCartridgeOverlay(relative_head_pose,cartridge_pose,cartridge_visible,hud_text,look):
                runtime::BuildReloadCartridgeProxyOverlay(relative_head_pose,cartridge_pose,cartridge_visible,hud_text);
        if(drawn&&manual_cartridge&&!clip_bundle)queued_cartridge=look;
        const bool show_ejection=gameplay_input.active&&!loading_ui_input.suppress_gameplay&&!recentered&&
            hands_restored&&weapon_restored&&!g_arm_rotation_faulted&&g_manual_reload_presentation&&
            manual_result.schofield_motion&&!cartridge_visible;
        if(!show_ejection||g_schofield_ejection.owner_token!=manual_feedback.owner_token||
            reload_now_ms<g_schofield_ejection.start_ms||
            reload_now_ms-g_schofield_ejection.start_ms>=runtime::kReloadCartridgeFallMs)
            g_schofield_ejection={};
        if(show_ejection&&schofield_ejected_rounds)
            g_schofield_ejection=CaptureSchofieldEjection(schofield_guide,reload_now_ms,
                manual_feedback.owner_token,schofield_ejected_rounds);
        const bool ejection_drawn=g_schofield_ejection.rounds&&runtime::BuildReloadCartridgeFallOverlay(relative_head_pose,
            g_schofield_ejection.origin,g_schofield_ejection.outward,g_schofield_ejection.rounds,
            reload_now_ms-g_schofield_ejection.start_ms,hud_text);
        if(schofield_ejected_rounds&&snapshot.command.reload_trace_enabled)try{
            EmitEvent("schofield_ejection_mesh",ejection_drawn?"queued":"unavailable",
                "frame_sequence="+std::to_string(frame_sequence)+";rounds="+std::to_string(schofield_ejected_rounds));
        }catch(...){}
        if(manual_cartridge&&snapshot.command.reload_trace_enabled&&drawn!=g_reload_cartridge_last_visible){
            EmitEvent("manual_reload_cartridge",drawn?"visible":"hidden",
                "frame_sequence="+std::to_string(frame_sequence)+
                ";hand="+std::to_string(motion_reload.cartridge_hand)+
                ";mesh="+std::string(mesh_name)+
                ";rounds="+std::to_string(clip_bundle?clip_rounds:1)+";anchor="+
                (manual_cartridge?std::string("verified_skin_pad_frame"):std::string("support_grip"))+
                ";anchor_valid="+std::to_string(anchored)+
                ";axis=projected_distal_mean;position="+RuntimeVectorText(cartridge_pose.position)+
                ";tip_axis="+RuntimeVectorText(runtime::RotateVector(cartridge_pose.orientation,{0,0,-1}))+
                ";physical_claim="+std::to_string(physically_held)+
                ";finger_contact=headset_unverified;scene_depth=false");
            if(drawn&&!g_arm_rotation_faulted&&motion_reload.cartridge_hand<2){
                const auto fingers=g_reload_finger_observation_sequence==frame_sequence?
                    g_reload_finger_observations[motion_reload.cartridge_hand]:CoJReloadFingerObservation{};
                std::string detail="frame_sequence="+std::to_string(frame_sequence)+
                    ";hand="+std::to_string(motion_reload.cartridge_hand)+
                    ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
                    ";armed_hand="+std::to_string(manual_input.native.armed_hand)+
                    ";native_context="+std::to_string(manual_input.context)+
                    ";owner_snapshot_valid="+std::to_string(manual_input.native.valid&&manual_input.native.probe_valid)+
                    ";player_generation="+std::to_string(g_java_player_bridge.being_generation())+
                    ";units=cm;basis=each_hand_local;sampling=pre_restore_verified;mutation=false;finger_pad_contact=false"+
                    std::string(";mesh_proximity_scope=")+(clip_bundle?"unavailable_bundle":
                        look==runtime::ReloadCartridgeAppearance::pistol?"single_textured_cartridge":"unavailable_variant");
                if(fingers.valid)for(std::size_t digit=0;digit<2;++digit){
                    const std::string name=digit==0?"thumb":"index";
                    for(const bool native:{true,false}){
                        const auto& frame=(native?fingers.native:fingers.displayed)[digit];
                        const auto prefix=";"+name+(native?"_native":"_displayed");
                        detail+=prefix+"_position="+RuntimeVectorText(frame.position)+
                            prefix+"_up="+RuntimeVectorText(frame.up)+
                            prefix+"_forward="+RuntimeVectorText(frame.forward);
                    }
                }
                if(!clip_bundle&&look==runtime::ReloadCartridgeAppearance::pistol&&
                    fingers.valid&&g_reload_finger_observation_sequence==frame_sequence&&
                    g_reload_skin_pad_gaps_cm[motion_reload.cartridge_hand]>.0F){
                    detail+=";skin_pad_gap_cm="+
                        std::to_string(g_reload_skin_pad_gaps_cm[motion_reload.cartridge_hand]);
                    const float span_cm=CoJReloadCartridgeTransverseSpanCm();
                    if(span_cm>0.F)detail+=";case_span_cm="+std::to_string(span_cm);
                    const auto proximity=g_reload_skin_mesh_proximities[motion_reload.cartridge_hand];
                    if(proximity.valid){
                        detail+=";thumb_mesh_surface_distance_cm="+std::to_string(proximity.thumb_distance_cm)+
                            ";index_mesh_surface_distance_cm="+std::to_string(proximity.index_distance_cm)+
                            ";thumb_station_from_base_cm="+std::to_string(proximity.thumb_station_from_base_cm)+
                            ";index_station_from_base_cm="+std::to_string(proximity.index_station_from_base_cm);
                    }
                }
                EmitEvent("manual_reload_finger_reference",fingers.valid?"observed":"unavailable",detail);
            }
        }
        g_reload_cartridge_last_visible=drawn;
        if (!loading_ui_input.suppress_gameplay) {
            const bool observed = g_java_player_bridge.TryObserveHudText(hud_text.text);
            hud_text.subtitle_capture={runtime::SubtitleSource::dialogue,g_java_player_bridge.being_generation(),
                sample.hmd_pose.sequence,g_pose_tracker.last_recenter_sequence(),observed};
            CameraProbeBasis ui_basis{};
            CameraProbeVector ui_position{};
            if (ReadNaturalCameraFrame(natural_render_state, ui_basis, ui_position)) {
                const auto reference = BuildTrackingReferenceBasis(ui_basis.forward, ui_basis.up,
                    body_position_update.camera_yaw_compensation_degrees);
                wheel_input.active = gameplay_input.active;
                BuildCoJGameplayUiOverlay(native_gameplay_ui, wheel_input, relative_head_pose,
                    relative_left_controller, {reference.right.x, reference.right.y, reference.right.z},
                    {reference.forward.x, reference.forward.y, reference.forward.z}, hud_text);
            }
            (void)runtime::BuildInteractionHandOverlay(relative_head_pose,relative_left_aim,
                gameplay_input.active && gameplay_input.interact &&
                interaction_ray.valid && interaction_published && !hud_text.ui.wheel.active,
                hud_text);
            // Same capture/reference as selection; presenter may hide queued
            // hints immediately after the preference is disabled.
            if(gameplay_input_ok&&eye_pair_ready&&!hud_text.ui.wheel.active&&
                g_java_player_bridge.being_generation()==holster_sample.player){
                // Ammunition owns the hands during a manual session. Avoid
                // superimposing unavailable holster rings on its pickup marker.
                if(!g_manual_reload_presentation)
                    (void)BuildCoJHolsterGuides(holster_sample,holster_guides_enabled,hud_text);
                const bool guide_candidate=holster_guides_enabled&&!g_long_gun_grip.attached()&&long_gun_geometry.native.valid&&
                    grip_controls.eligible&&grip_controls.tracking_valid&&!long_gun_geometry.native.firing&&
                    g_java_player_bridge.IsLongGunGripGuideOwnerCurrent(long_gun_geometry.native);
                const bool guide_drawn=guide_candidate&&AppendCoJLongGunGripGuide(long_gun_input,long_gun_geometry,relative_head_pose,
                        relative_right_controller,true,false,hud_text);
                if(holster_guides_enabled&&hands_restored&&weapon_restored&&!g_arm_rotation_faulted&&
                    !g_manual_reload_presentation&&!g_room_scale_body_offset.faulted&&
                    g_bow_verification_failed_sequence!=frame_sequence&&
                    hud_text.bow_feedback.owner_token&&
                    hud_text.bow_feedback.owner_token==bow_string_guide.bow.owner_token&&
                    g_bow_draw_session.owner_token()==bow_string_guide.bow.owner_token)
                    (void)AppendCoJBowStringGuide(bow_string_guide,true,hud_text);
                if(snapshot.command.reload_trace_enabled&&long_gun_geometry.native.valid&&ShouldObserveBodyFrame(frame_sequence))
                    try{EmitEvent("long_gun_grip_guide",guide_drawn?"captured":"hidden",
                        "frame_sequence="+std::to_string(frame_sequence)+";pose_sequence="+std::to_string(grip_controls.sequence)+
                        ";source_epoch="+std::to_string(long_gun_geometry.native.object_epoch)+
                        ";preference="+std::to_string(holster_guides_enabled)+
                        ";owner_admitted="+std::to_string(guide_candidate)+";attached="+std::to_string(g_long_gun_grip.attached())+
                        ";contact_distance_m="+std::to_string(g_long_gun_claim.diagnostic.contact_distance_m)+
                        ";source=ordinary_acquisition_contact;physical_acceptance=unverified");}catch(...){}
            }
            if(gameplay_input_ok&&eye_pair_ready&&!hud_text.ui.wheel.active&&
                hands_restored&&weapon_restored&&!g_arm_rotation_faulted&&g_manual_reload_presentation&&
                g_java_player_bridge.being_generation()==manual_input.player){
                (void)AppendCoJAmmunitionPickupGuide(manual_input,manual_result,holster_guides_enabled,hud_text);
                auto& guide=schofield_guide.frame;
                guide.restored=hands_restored&&weapon_restored&&!g_room_scale_body_offset.faulted;
                const bool chamber_guide_drawn=guide.context==sample.native_gameplay_context_token&&
                    guide.player==g_java_player_bridge.being_generation()&&
                    AppendCoJSchofieldChamberGuides(guide,schofield_guide.geometry,
                        schofield_guide.native,true,hud_text,holster_guides_enabled,
                        manual_result.gesture.cartridge_held);
                if(chamber_guide_drawn&&snapshot.command.reload_trace_enabled&&ShouldObserveBodyFrame(frame_sequence))
                    EmitEvent("schofield_chamber_guide","captured",
                        "frame_sequence="+std::to_string(frame_sequence)+
                        ";weapon_id="+std::to_string(guide.weapon)+
                        ";loaded_count="+std::to_string(schofield_guide.geometry.schofield_loaded)+
                        ";spent_count="+std::to_string(schofield_guide.native.schofield_spent)+
                        ";armed_hand="+std::to_string(guide.armed_hand)+
                        ";paired="+std::to_string(schofield_guide.paired)+
                        ";face=rear_positive_z");
                if(!g_room_scale_body_offset.faulted)
                    (void)AppendCoJManualReloadTargetGuide(manual_input,manual_result,frame_sequence,
                        holster_guides_enabled,hud_text);
                // Optional text deadlines are consumed on the presenter's
                // GetTickCount64 clock; retain QPC only for gesture continuity.
                auto coaching_input=manual_input;coaching_input.now=GetTickCount64();
                const bool reload_notice=g_reload_context_hints.Append(coaching_input,manual_result,manual_feedback.owner_token,
                    runtime::CurrentActionPrompts(),g_java_player_bridge.GetUiLanguage(),holster_guides_enabled,hud_text);
                if(snapshot.command.reload_trace_enabled&&manual_feedback.unload_refused)
                    EmitEvent("schofield_refusal_notice",reload_notice&&hud_text.reload_result_notice?"queued":"unavailable",
                        "frame_sequence="+std::to_string(frame_sequence)+
                        ";weapon_id="+std::to_string(manual_input.native.weapon_id)+
                        ";armed_hand="+std::to_string(manual_input.native.armed_hand));
            }else g_reload_context_hints.Reset();
            duel_tutorial_sample.hud_observed=observed;
            duel_tutorial_sample.presentation_time_ms=GetTickCount64();
            if(gameplay_input_ok&&duel_input_ok&&eye_pair_ready&&hands_restored&&weapon_restored&&
                !g_arm_rotation_faulted&&!g_room_scale_body_offset.faulted&&!g_manual_reload_presentation&&
                !recentered&&duel_owner_known&&duel_active&&
                g_java_player_bridge.IsDuelTutorialOwnerCurrent(duel_tutorial_sample))
                (void)g_duel_tutorial.Append(duel_tutorial_sample,runtime::CurrentActionPrompts(),
                    g_java_player_bridge.GetUiLanguage(),holster_guides_enabled,hud_text);
            else g_duel_tutorial.Reset();
            if(g_stereo_callbacks.publish_tutorial_owner)
                g_stereo_callbacks.publish_tutorial_owner(g_stereo_callbacks.context,g_duel_tutorial.owner_token());
            if (ShouldObserveBodyFrame(frame_sequence)) {
                EmitEvent("native_hud_text", observed ? "observed" : "unavailable",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                    ";hint_chars=" + std::to_string(hud_text.text.hint.length) +
                    ";interaction_chars=" + std::to_string(hud_text.text.interaction.length) +
                    ";subtitle_chars=" + std::to_string(hud_text.text.subtitle.length));
                EmitEvent("native_wrist_status", "observed",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                    ";native_active=" + std::to_string(native_gameplay_ui.status.active) +
                    ";lines=" + std::to_string(native_gameplay_ui.status.line_count) +
                    ";surface_valid=" + std::to_string(hud_text.status_surface_valid));
                EmitEvent("native_critical_hud", "observed",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                    ";timer_chars=" + std::to_string(hud_text.mission_timer.length) +
                    ";notice_chars=" + std::to_string(hud_text.mission_notices.length) +
                    ";native_threats=" + std::to_string(native_gameplay_ui.threat_count) +
                    ";projected_threats=" + std::to_string(hud_text.threats.count) +
                    ";mutation=false;clock=native;fade=native");
                EmitEvent("native_gameplay_ui", "observed",
                    "frame_sequence=" + std::to_string(frame_sequence) +
                    ";inventory_valid=" + std::to_string(native_gameplay_ui.inventory.valid) +
                    ";available_mask=" + std::to_string(native_gameplay_ui.inventory.available_mask) +
                    ";wheel_active=" + std::to_string(hud_text.ui.wheel.active) +
                    ";compass_active=" + std::to_string(hud_text.ui.compass.active) +
                    ";waypoints=" + std::to_string(hud_text.ui.compass.marker_count) +
                    ";mutation=false;eligibility=native_final_authority");
            }
        }
        submitted = g_stereo_callbacks.submit_frame(
            g_stereo_callbacks.context, frame_sequence, sample.hmd_pose, gameplay_reticle, hud_text);
    }
    if (flourish_sampled) {
        if (!submitted) {
            flourish_frame.retained = false;
            InvalidateStereoEyePair();
        }
        if (!submitted || flourish_turns || flourish_up || flourish_down || ShouldObserveBodyFrame(frame_sequence)) {
            EmitEvent("revolver_flourish",submitted?"queued":"rejected",
                "frame_sequence="+std::to_string(frame_sequence)+";hand_mask="+std::to_string(flourish_mask)+
                ";completed_mask="+std::to_string(submitted?flourish_turns:0)+
                ";started_up_mask="+std::to_string(submitted?flourish_up:0)+
                ";started_down_mask="+std::to_string(submitted?flourish_down:0)+
                ";ordinary_pose_restored="+std::to_string(native_paths_restored));
        }
    }
    PublishWinchesterLoadingGeometry(frame_sequence,g_java_player_bridge.being_generation(),
        sample.native_gameplay_context_token,gameplay_input_ok&&g_manual_reload_presentation,
        native_paths_restored,submitted,mirror_ready,!EyeRenderRestorationPending(),
        queued_cartridge==runtime::ReloadCartridgeAppearance::rifle,pair_mouth_preview);
    PublishRemingtonLoadingGeometry(frame_sequence,g_java_player_bridge.being_generation(),
        sample.native_gameplay_context_token,gameplay_input_ok&&g_manual_reload_presentation,
        native_paths_restored,submitted,mirror_ready,!EyeRenderRestorationPending(),
        queued_cartridge==runtime::ReloadCartridgeAppearance::shotgun,pair_mouth_preview);
    if (left_camera_applied && right_rendered && !LongGunFrameFailed(frame_sequence)&&
        (!EyeRenderCallbacksEnabled() || mirror_ready)) {
        g_diagnostic_stereo_pairs.fetch_add(1, std::memory_order_acq_rel);
    }
    // Independent eye resources and rejected cosmetic pairs both need a
    // natural desktop render, once every rollback is complete.
    if((EyeRenderCallbacksEnabled() || flourish_sampled) && !submitted && NaturalStereoReplayResourcesReady() &&
        left_state_restored && (!right_eye_attempted || right_state_restored) &&
        hands_restored && weapon_restored && !g_arm_rotation_faulted &&
        !g_left_arm_rotation.active && !g_right_arm_rotation.active && !g_room_scale_body_offset.active &&
        !g_lower_body_pose.active &&
        RenderOwnerStillUsesView(owner,view) && CameraForView(view)==camera) {
        bool natural_guard_restored=false;
        bool natural_state_restored=false;
        if(!ReplayNaturalStereoView(original,owner,view,camera,natural_render_state,
            natural_guard_restored,natural_state_restored))InvalidateStereoEyePair();
    }
    if(duel_owner_known && !duel_active &&
        !(focus_available&&focus_zoom.valid&&focus_zoom.scoped&&focus_zoom.scope_visible&&
            focus_zoom.scoped_weapon!=0)&&
        (!EyeRenderCallbacksEnabled() ||
        (eye_resources_restored && native_paths_restored && NaturalStereoReplayResourcesReady()))) {
        bool duel_now = false;
        // Interaction/native callbacks may have entered a duel during the pair.
        // Refresh ownership before an actual nonzero actor yaw mutation.
        if (std::fabs(body_position_update.pending_actor_yaw_delta_degrees) <= 1.0e-5F ||
            (g_java_player_bridge.TryObserveDuel(duel_now) && !duel_now))
            CommitBodyYawOwnership(body_position_update, frame_sequence);
    }

    // Observe the camera/actor boundary after a snap or recenter. Use only
    // captured poses and completed eye frames; never refresh, rotate or replay
    // a native owner for diagnostics. The burst expires after 180 stereo frames.
    const float turn_degrees = snapshot.command.vr_gameplay_input_enabled && gameplay_input_ok
        ? g_java_player_bridge.last_turn_degrees() : 0.0F;
    if (recentered) {
        g_camera_pose_trace_frames_remaining = 180;
    }
    const bool pose_trace_burst = g_camera_pose_trace_frames_remaining != 0;
    if (pose_trace_burst) --g_camera_pose_trace_frames_remaining;
    if (pose_trace_burst || ShouldObserveBodyFrame(frame_sequence)) {
        try {
            CameraProbeBasis natural_basis{};
            CameraProbeVector natural_position{};
            const bool natural_valid = ReadNaturalCameraFrame(
                natural_render_state, natural_basis, natural_position);
            const auto raw = sample.hmd_pose.pose.orientation;
            const auto relative = relative_head_pose.orientation;
            std::ostringstream detail;
            detail << std::fixed << std::setprecision(6)
                   << "frame_sequence=" << frame_sequence
                   << ";pose_sequence=" << sample.hmd_pose.sequence
                   << ";timestamp_us=" << MonotonicMicroseconds()
                   << ";burst=" << (pose_trace_burst ? "true" : "false")
                   << ";camera=" << reinterpret_cast<std::uintptr_t>(camera)
                   << ";being_generation=" << body_position_update.actor_yaw_generation
                   << ";recentered=" << (recentered ? "true" : "false")
                   << ";turn_mode=" << (runtime::CurrentTurnMode()==runtime::TurnMode::snap?"snap":"smooth")
                   << ";turn_degrees=" << turn_degrees
                   << ";raw_orientation=(" << raw.x << ',' << raw.y << ',' << raw.z << ',' << raw.w << ')'
                   << ";relative_orientation=(" << relative.x << ',' << relative.y << ',' << relative.z << ',' << relative.w << ')'
                   << ";natural_valid=" << (natural_valid ? "true" : "false")
                   << ";natural_right=" << VectorText(natural_basis.right)
                   << ";natural_up=" << VectorText(natural_basis.up)
                   << ";natural_forward=" << VectorText(natural_basis.forward)
                   << ";left_right=" << VectorText(left_applied_basis.right)
                   << ";left_up=" << VectorText(left_applied_basis.up)
                   << ";left_forward=" << VectorText(left_applied_basis.forward)
                   << ";right_right=" << VectorText(right_applied_basis.right)
                   << ";right_up=" << VectorText(right_applied_basis.up)
                   << ";right_forward=" << VectorText(right_applied_basis.forward)
                   << ";camera_compensation_degrees=" << body_position_update.camera_yaw_compensation_degrees
                   << ";actor_delta_degrees=" << body_position_update.pending_actor_yaw_delta_degrees
                   << ";actor_target_degrees=" << body_position_update.pending_actor_yaw_target_degrees
                   << ";actor_committed_degrees=" << g_body_owned_yaw_degrees
                   << ";left_applied=" << (left_camera_applied ? "true" : "false")
                   << ";right_applied=" << (right_rendered ? "true" : "false")
                   << ";left_restored=" << (left_state_restored ? "true" : "false")
                   << ";right_restored=" << (right_state_restored ? "true" : "false")
                   << ";submitted=" << (submitted ? "true" : "false")
                   << ";mutation=false";
            EmitEvent("camera_pose_coherence", "observed", detail.str());
        } catch (...) {
            // Diagnostic formatting must not affect rendering or restoration.
        }
    }

    if (snapshot.command.movement_trace_enabled) {
        try {
            CameraProbeBasis natural_basis{};
            CameraProbeVector natural_position{};
            const bool natural_camera_valid = ReadNaturalCameraFrame(
                natural_render_state, natural_basis, natural_position);
            CameraStereoDiagnosticCounters counters{};
            const bool counters_valid = g_stereo_callbacks.diagnostic_counters &&
                g_stereo_callbacks.diagnostic_counters(
                    g_stereo_callbacks.context, counters);
            JavaPlayerPosition actor_position{};
            bool actor_valid = false;
            {
                std::lock_guard actor_lock(g_diagnostic_actor_mutex);
                actor_position = g_diagnostic_actor_position;
                actor_valid = g_diagnostic_actor_valid;
            }
            std::ostringstream detail;
            detail << std::fixed << std::setprecision(6)
                   << "phase=" << snapshot.command.movement_trace_phase
                   << ";timestamp_us=" << MonotonicMicroseconds()
                   << ";frame_sequence=" << frame_sequence
                   << ";body_ik_enabled=" << (snapshot.command.body_ik_enabled ? "true" : "false")
                   << ";body_observation_frame=" << (ShouldObserveBodyFrame(frame_sequence) ? "true" : "false")
                   << ";body_arm_apply_timing_valid=" << (body_position_update.arm_update_timing_valid ? "true" : "false")
                   << ";body_arm_apply_us=" << body_position_update.arm_update_duration_us
                   << ";body_arm_restore_us=" << arm_restore_duration_us
                   << ";game_update_count="
                   << g_diagnostic_game_updates.load(std::memory_order_acquire)
                   << ";left_eye_render_count="
                   << g_diagnostic_left_eye_renders.load(std::memory_order_acquire)
                   << ";right_eye_render_count="
                   << g_diagnostic_right_eye_renders.load(std::memory_order_acquire)
                   << ";stereo_pair_count="
                   << g_diagnostic_stereo_pairs.load(std::memory_order_acquire)
                   << ";left_rendered=" << (left_camera_applied ? "true" : "false")
                   << ";right_rendered=" << (right_rendered ? "true" : "false")
                   << ";submitted=" << (submitted ? "true" : "false")
                   << ";capture_readback_enabled="
                   << (snapshot.command.capture_readback_enabled ? "true" : "false")
                   << ";effective_capture_readback_enabled="
                   << (snapshot.command.capture_readback_enabled &&
                               snapshot.command.second_eye_render_enabled
                           ? "true"
                           : "false")
                   << ";second_eye_render_enabled="
                   << (snapshot.command.second_eye_render_enabled ? "true" : "false")
                   << ";natural_camera_valid="
                   << (natural_camera_valid ? "true" : "false")
                   << ";actor_valid=" << (actor_valid ? "true" : "false")
                   << ";actor=(" << actor_position.x << ',' << actor_position.y << ','
                   << actor_position.z << ')'
                   << ";natural_camera=(" << natural_position.x << ',' << natural_position.y
                   << ',' << natural_position.z << ')'
                   << ";left_final_camera=(" << left_applied_position.x << ','
                   << left_applied_position.y << ',' << left_applied_position.z << ')'
                   << ";right_final_camera=(" << right_applied_position.x << ','
                   << right_applied_position.y << ',' << right_applied_position.z << ')'
                   << ";transport_counters_valid=" << (counters_valid ? "true" : "false")
                   << ";frames_fenced=" << counters.frames_fenced
                   << ";frames_collected=" << counters.frames_collected
                   << ";frames_uploaded=" << counters.frames_uploaded
                   << ";new_submissions=" << counters.new_submissions
                   << ";repeat_submissions=" << counters.repeat_submissions;
            EmitEvent("movement_render_sample", "ok", detail.str());
        } catch (...) {
        }
    }

    g_stereo_eye_override = {};
    if (ShouldLogStereoFrame(frame_sequence) || !submitted) {
        try {
            const auto& left_eye = sample.eyes[0];
            const auto& right_eye = sample.eyes[1];
            std::ostringstream detail;
            detail << "frame_sequence=" << frame_sequence
                   << ";pose_sequence=" << sample.hmd_pose.sequence
                   << ";camera=0x" << std::hex << reinterpret_cast<std::uintptr_t>(camera)
                   << ";view=0x" << reinterpret_cast<std::uintptr_t>(view)
                   << std::dec
                   << ";left_camera_applied=" << (left_camera_applied ? "true" : "false")
                   << ";left_projection_applied=" << (left_projection_applied ? "true" : "false")
                   << ";left_captured=" << (left_captured ? "true" : "false")
                   << ";left_state_restored=" << (left_state_restored ? "true" : "false")
                   << ";right_rendered=" << (right_rendered ? "true" : "false")
                   << ";right_full_view_pass=" << (right_full_view_pass ? "true" : "false")
                   << ";right_view_guard_restored="
                   << (right_view_guard_restored ? "true" : "false")
                   << ";right_captured=" << (right_captured ? "true" : "false")
                   << ";right_state_restored=" << (right_state_restored ? "true" : "false")
                   << ";left_resources_restored=" << (left_resources_restored ? "true" : "false")
                   << ";right_resources_restored=" << (right_resources_restored ? "true" : "false")
                   << ";mirror_ready=" << (mirror_ready ? "true" : "false")
                   << ";submitted=" << (submitted ? "true" : "false")
                   << ";transport_accepted=" << (submitted ? "true" : "false")
                   << ";content_hash_deferred="
                   << ((left_hash == 0 && right_hash == 0) ? "true" : "false")
                   << ";left_renderer_camera_match="
                   << (left_renderer_camera_match ? "true" : "false")
                   << ";right_renderer_camera_match="
                   << (right_renderer_camera_match ? "true" : "false")
                   << ";left_hash=" << left_hash
                   << ";right_hash=" << right_hash
                   << ";distinct_eye_content="
                   << ((left_hash != 0 && right_hash != 0 && left_hash != right_hash) ? "true" : "false")
                   << ";left_eye_x=" << left_eye.eye_to_head.position.x
                   << ";right_eye_x=" << right_eye.eye_to_head.position.x
                   << ";left_eye_position=" << RuntimeVectorText(left_eye.eye_to_head.position)
                   << ";right_eye_position=" << RuntimeVectorText(right_eye.eye_to_head.position)
                   << ";relative_head_position="
                   << RuntimeVectorText(relative_head_pose.position)
                   << ";render_head_position="
                   << RuntimeVectorText(render_head_pose.position)
                   << ";head_position_valid="
                   << (relative_head_pose.position_valid ? "true" : "false")
                   << ";positional_6dof="
                   << (body_position_update.positional_6dof ? "true" : "false")
                   << ";translation_mode=" << body_position_update.translation_mode
                   << ";game_units_per_meter=" << kGameUnitsPerMeter
                   << ";left_applied_position=" << VectorText(left_applied_position)
                   << ";right_applied_position=" << VectorText(right_applied_position)
                   << ";render_device=" << sample.render_device_identity
                   << ";render_device_generation=" << sample.render_device_generation
                   << ";left_render_eye_position=" << RuntimeVectorText(render_eyes[0].eye_to_head.position)
                   << ";right_render_eye_position=" << RuntimeVectorText(render_eyes[1].eye_to_head.position)
                   << ";scene_magnification=" << std::to_string(scene_magnification)
                   << ";scope_view=" << (scoped_view ? "true" : "false")
                   << ";left_fov=" << left_eye.fov.angle_left << ',' << left_eye.fov.angle_right
                   << ',' << left_eye.fov.angle_down << ',' << left_eye.fov.angle_up
                   << ";right_fov=" << right_eye.fov.angle_left << ',' << right_eye.fov.angle_right
                   << ',' << right_eye.fov.angle_down << ',' << right_eye.fov.angle_up
                   << ";left_frustum=" << left_applied_frustum.left << ','
                   << left_applied_frustum.right << ',' << left_applied_frustum.bottom << ','
                   << left_applied_frustum.top << ',' << left_applied_frustum.near_plane << ','
                   << left_applied_frustum.far_plane
                   << ";right_frustum=" << right_applied_frustum.left << ','
                   << right_applied_frustum.right << ',' << right_applied_frustum.bottom << ','
                   << right_applied_frustum.top << ',' << right_applied_frustum.near_plane << ','
                   << right_applied_frustum.far_plane
                   << ";render_view_rva=0x" << std::hex << kRenderViewRva
                   << ";render_core_rva=0x" << kRenderViewCoreRva;
            AppendStereoCameraObservation(detail, "left", left_camera_observation, left_applied_basis);
            AppendStereoCameraObservation(detail, "right", right_camera_observation, right_applied_basis);
            EmitEvent("camera_native_stereo_frame", submitted ? "ok" : "incomplete", detail.str());
        } catch (...) {
        }
    }
}

void __fastcall HookSetFov(
    void* camera,
    void*,
    const float fov_radians,
    const std::uint32_t projection_arg_1,
    const std::uint32_t projection_arg_2,
    const std::uint32_t projection_flags) {
    const auto original = g_original_set_fov;
    if (!original) return;
    const CommandSnapshot snapshot = CurrentCommand();
    const bool render_update = g_render_update_override.camera == camera;
    const bool stereo_projection = render_update && g_stereo_eye_override.active &&
        g_stereo_eye_override.camera == camera && g_stereo_eye_override.eye != nullptr &&
        g_projection_builder != nullptr;
    const bool diagnostic_fov = render_update && !snapshot.command.tracking_enabled &&
        snapshot.command.enabled && snapshot.command.override_fov;
    const float applied_radians = diagnostic_fov
        ? snapshot.command.fov_degrees * kDegreesToRadians
        : fov_radians;
    original(
        camera, applied_radians, projection_arg_1, projection_arg_2, projection_flags);

    if (stereo_projection) {
        auto* bytes = static_cast<std::byte*>(camera);
        auto* left = reinterpret_cast<float*>(bytes + kCameraFrustumLeftOffset);
        auto* right = reinterpret_cast<float*>(bytes + kCameraFrustumRightOffset);
        auto* bottom = reinterpret_cast<float*>(bytes + kCameraFrustumBottomOffset);
        auto* top = reinterpret_cast<float*>(bytes + kCameraFrustumTopOffset);
        auto* near_plane = reinterpret_cast<float*>(bytes + kCameraNearOffset);
        auto* far_plane = reinterpret_cast<float*>(bytes + kCameraFarOffset);
        CameraProbeFrustum frustum{};
        if (IsWritable(left, sizeof(float)) && IsWritable(right, sizeof(float)) &&
            IsWritable(bottom, sizeof(float)) && IsWritable(top, sizeof(float)) &&
            IsReadable(near_plane, sizeof(float)) && IsReadable(far_plane, sizeof(float)) &&
            BuildCameraProbeFrustum(
                g_stereo_eye_override.eye->fov, *near_plane, *far_plane, frustum)) {
            *left = frustum.left;
            *right = frustum.right;
            *bottom = frustum.bottom;
            *top = frustum.top;
            g_projection_builder(camera);
            g_stereo_eye_override.projection_applied = true;
            g_stereo_eye_override.applied_frustum = frustum;
            if(ShouldObserveBodyFrame(g_stereo_eye_override.frame_sequence)){
                try {EmitEvent("camera_zoom_projection","observed",
                    "frame_sequence="+std::to_string(g_stereo_eye_override.frame_sequence)+
                    ";pose_sequence="+std::to_string(g_stereo_eye_override.pose_sequence)+
                    ";eye="+std::to_string(static_cast<unsigned>(g_stereo_eye_override.eye->eye))+
                    ";incoming_native_fov_radians="+std::to_string(fov_radians)+
                    ";eye_tangents="+std::to_string(frustum.left/frustum.near_plane)+","+
                        std::to_string(frustum.right/frustum.near_plane)+","+
                        std::to_string(frustum.bottom/frustum.near_plane)+","+
                        std::to_string(frustum.top/frustum.near_plane)+
                    ";source=native_set_fov_then_scoped_eye_projection;quality_attribution=false");}catch(...){}
            }
        }
    }

    if (diagnostic_fov &&
        FirstForGeneration(g_fov_logged_generation, snapshot.generation)) {
        std::ostringstream detail;
        detail << "generation=" << snapshot.generation
               << ";camera=0x" << std::hex << reinterpret_cast<std::uintptr_t>(camera)
               << std::dec
               << ";natural_degrees=" << fov_radians * kRadiansToDegrees
               << ";applied_degrees=" << snapshot.command.fov_degrees;
        EmitEvent("camera_probe_fov_applied", "ok", detail.str());
    }
}

} // namespace

bool DispatchCameraUiSelectPress(
    const bool require_loading_ui,
    bool* current_ui_is_loading,
    std::string* error,
    bool* paused_hint_dismissed,
    CoJUiDispatchRoute* route) noexcept {
    return g_java_player_bridge.TryDispatchUiSelectPress(
        require_loading_ui, current_ui_is_loading, error, paused_hint_dismissed, route);
}

bool DispatchCameraUiPointerSelectPress(
    const bool require_loading_ui,
    bool* current_ui_is_loading,
    std::string* error,
    bool* paused_hint_dismissed,
    CoJUiDispatchRoute* route) noexcept {
    return g_java_player_bridge.TryDispatchUiPointerSelectPress(
        require_loading_ui, &DispatchNativeUiMouseButton, current_ui_is_loading,
        error, paused_hint_dismissed, route);
}

bool DispatchCameraUiPointerMotion(
    const float pixel_x,
    const float pixel_y,
    std::string* error,
    bool* input_consumed) noexcept {
    return g_java_player_bridge.TryProcessUiPointer(
        pixel_x, pixel_y, error, &DispatchNativeUiMouse, input_consumed);
}

bool ObserveCameraMainMenuActive(std::uint32_t* owner) noexcept {
    bool active = false;
    return g_java_player_bridge.TryObserveMainMenu(active, nullptr, owner) && active;
}

void ProcessCameraNativeSettings(bool input_allowed) noexcept {
    static std::string last_error;
    if(!g_installed.load(std::memory_order_acquire)){
        (void)g_java_player_bridge.TryProcessNativeSettings(false);return;
    }
    std::string error;
    const bool ok=g_java_player_bridge.TryProcessNativeSettings(input_allowed,&error);
    if(!ok&&error!=last_error)EmitEvent("native_vr_settings","failed",error);
    last_error=ok?std::string{}:std::move(error);
}

bool ObserveCameraUiPointerPosition(
    CameraProbeVector& position,
    std::string* error,
    std::int32_t* ui_index) noexcept {
    position = {};
    JavaPlayerPosition observed{};
    if (!g_java_player_bridge.TryReadUiPointer(observed, error, ui_index)) return false;
    position = {observed.x, observed.y, observed.z};
    return true;
}

bool DispatchCameraUiBackPress(
    std::string* error,
    CoJUiDispatchRoute* route) noexcept {
    return g_java_player_bridge.TryDispatchUiBackPress(error, route);
}

bool DispatchCameraMovieSkipPress(std::uint64_t tracking_sequence,std::uint64_t native_context,
    std::uint64_t movie_epoch,CoJMovieSkipResult* result) noexcept {
    if(result){*result={};result->reason="input_edge_rejected";}
    if(!g_installed.load(std::memory_order_acquire)||
        !g_movie_skip_dispatch.Consume(true,tracking_sequence,native_context))return false;
    if(g_gameplay_owner_release_pending) {
        if(result)result->reason="gameplay_release_pending";
        return false;
    }
    return g_java_player_bridge.TryDispatchMovieSkipPress(movie_epoch,result);
}

bool ObserveCameraGameTimerFrozen(
    bool& frozen,
    std::string* error) noexcept {
    return g_java_player_bridge.TryGetActiveGameTimerFrozen(frozen, error);
}

bool ObserveCameraGamePresentationBlocked(
    bool& blocked,std::string* error) noexcept {
    return g_java_player_bridge.TryGetActiveGamePresentationBlocked(blocked,error);
}

bool ObserveCameraGamePresentationOwner(
    CoJPresentationOwner& owner,std::string* error) noexcept {
    return g_java_player_bridge.TryGetActiveGamePresentationOwner(owner,error);
}

CoJUiLanguage ObserveCameraUiLanguage() noexcept {
    return g_java_player_bridge.GetUiLanguage();
}

std::uint64_t ObserveCameraPlayerGeneration() noexcept {
    return g_java_player_bridge.being_generation();
}

const char* CoJSubtitleDiagnosticStateName(
    const bool observation_available,
    const bool subtitles_enabled,
    const bool dialog_playing,
    const bool dialog_subtitle_visible) noexcept {
    if (!observation_available) return "unavailable";
    if (!subtitles_enabled) return "disabled";
    if (!dialog_playing) return "idle";
    return dialog_subtitle_visible ? "java_visible" : "java_hidden";
}

bool ParseCameraProbeCommand(
    const std::string_view text,
    CameraProbeCommand& command,
    std::string* error) noexcept {
    CameraProbeCommand parsed{};
    std::string independent_extent;
    bool independent_present=false;
    if(!ReadString(text,"independentEyeResolution",independent_extent,independent_present)||
        (independent_present&&independent_extent!="off"&&independent_extent!="2560x1440"&&
         independent_extent!="2560x1920")) {
        SetError(error,"independentEyeResolution must be off, 2560x1440 or 2560x1920");return false;
    }
    parsed.independent_eye_height=independent_extent=="2560x1920"?1920:
        independent_extent=="2560x1440"?1440:0;
    bool enabled_present = false;
    bool resource_probe_present = false;
    if (!ReadBool(text,"renderResourceProbeEnabled",parsed.render_resource_probe_enabled,resource_probe_present)) {
        SetError(error,"renderResourceProbeEnabled must be true or false"); return false;
    }
    bool sampled_depth_present = false;
    constexpr std::string_view sampled_depth_key = "sampledSceneDepthEnabled";
    if (!ReadBool(text,sampled_depth_key,parsed.sampled_scene_depth_enabled,sampled_depth_present)) {
        SetError(error,"sampledSceneDepthEnabled must be true or false"); return false;
    }
    if (sampled_depth_present) {
        auto end = *ValueOffset(text,sampled_depth_key) + (parsed.sampled_scene_depth_enabled ? 4U : 5U);
        while (end < text.size() && (text[end]==' ' || text[end]=='\t' || text[end]=='\r' || text[end]=='\n')) ++end;
        if (end >= text.size() || (text[end]!=',' && text[end]!='}')) {
            SetError(error,"sampledSceneDepthEnabled requires a complete boolean token"); return false;
        }
    }
    bool sequence_present=false;
    constexpr std::string_view sequence_key="sampledTemporalSequenceEnabled";
    if(!ReadBool(text,sequence_key,parsed.sampled_temporal_sequence_enabled,sequence_present)){
        SetError(error,"sampledTemporalSequenceEnabled must be true or false");return false;
    }
    if(sequence_present){
        const auto end=text.find_first_not_of(" \t\r\n",*ValueOffset(text,sequence_key)+
            (parsed.sampled_temporal_sequence_enabled?4U:5U));
        if(end==std::string_view::npos||(text[end]!=','&&text[end]!='}')){
            SetError(error,"sampledTemporalSequenceEnabled requires a complete boolean token");return false;
        }
    }
    if(parsed.sampled_temporal_sequence_enabled&&!parsed.sampled_scene_depth_enabled){
        SetError(error,"sampledTemporalSequenceEnabled requires sampledSceneDepthEnabled");return false;
    }
    bool luma_probe_present = false;
    if (!ReadBool(text,"frameLumaProbeEnabled",parsed.frame_luma_probe_enabled,luma_probe_present)) {
        SetError(error,"frameLumaProbeEnabled must be true or false"); return false;
    }
    if (luma_probe_present) {
        // This startup opt-in authorizes GPU diagnostics. Unlike legacy control
        // fields, accept only a complete boolean token, never "truejunk".
        auto end = *ValueOffset(text,"frameLumaProbeEnabled") +
            (parsed.frame_luma_probe_enabled ? 4U : 5U);
        while (end < text.size() && (text[end]==' ' || text[end]=='\t' || text[end]=='\r' || text[end]=='\n')) ++end;
        if (end >= text.size() || (text[end]!=',' && text[end]!='}')) {
            SetError(error,"frameLumaProbeEnabled requires a complete boolean token"); return false;
        }
    }
    if (!ReadBool(text, "enabled", parsed.enabled, enabled_present) || !enabled_present) {
        SetError(error, "enabled must be true or false");
        return false;
    }

    bool fov_present = false;
    if (!ReadFloat(text, "fovDegrees", parsed.fov_degrees, fov_present)) {
        SetError(error, "fovDegrees must be a finite number");
        return false;
    }
    parsed.override_fov = fov_present;

    bool yaw_present = false;
    if (!ReadFloat(text, "yawDegrees", parsed.yaw_degrees, yaw_present)) {
        SetError(error, "yawDegrees must be a finite number");
        return false;
    }
    bool pitch_present = false;
    if (!ReadFloat(text, "pitchDegrees", parsed.pitch_degrees, pitch_present)) {
        SetError(error, "pitchDegrees must be a finite number");
        return false;
    }
    bool tracking_present = false;
    if (!ReadBool(text, "trackingEnabled", parsed.tracking_enabled, tracking_present)) {
        SetError(error, "trackingEnabled must be true or false");
        return false;
    }
    bool body_ik_present = false;
    if (!ReadBool(text, "bodyIkEnabled", parsed.body_ik_enabled, body_ik_present)) {
        SetError(error, "bodyIkEnabled must be true or false");
        return false;
    }
    bool recenter_present = false;
    bool independent_hands_present = false;
    if (!ReadBool(text,"independentHandsEnabled",parsed.independent_hands_enabled,independent_hands_present)) {
        SetError(error,"independentHandsEnabled must be true or false");return false;
    }
    if (!ReadBool(text, "recenter", parsed.recenter, recenter_present)) {
        SetError(error, "recenter must be true or false");
        return false;
    }
    bool movement_trace_present = false;
    bool reload_trace_present = false;
    bool reload_probe_present = false;
    if (!ReadBool(text,"reloadWaitProbeInstalled",parsed.reload_wait_probe_installed,reload_probe_present)) {
        SetError(error,"reloadWaitProbeInstalled must be true or false"); return false;
    }
    bool manual_present=false;
    if(!ReadBool(text,"manualReloadInstalled",parsed.manual_reload_installed,manual_present)){
        SetError(error,"manualReloadInstalled must be true or false");return false;
    }
    bool schofield_motion_present=false;
    if(!ReadBool(text,"schofieldMotion",parsed.schofield_motion,schofield_motion_present)){
        SetError(error,"schofieldMotion must be true or false");return false;
    }
    bool dynamite_motion_present=false;
    if(!ReadBool(text,"dynamiteMotion",parsed.dynamite_motion,dynamite_motion_present)){
        SetError(error,"dynamiteMotion must be true or false");return false;
    }
    bool revolver_flourish_present=false;
    if(!ReadBool(text,"revolverFlourish",parsed.revolver_flourish,revolver_flourish_present)){
        SetError(error,"revolverFlourish must be true or false");return false;
    }
    bool winchester_receiver_present=false;
    if(!ReadBool(text,"winchesterReceiver",parsed.winchester_receiver,winchester_receiver_present)){
        SetError(error,"winchesterReceiver must be true or false");return false;
    }
    if (!ReadBool(text,"reloadTraceEnabled",parsed.reload_trace_enabled,reload_trace_present)) {
        SetError(error,"reloadTraceEnabled must be true or false"); return false;
    }
    if (!ReadBool(
            text, "movementTraceEnabled", parsed.movement_trace_enabled,
            movement_trace_present)) {
        SetError(error, "movementTraceEnabled must be true or false");
        return false;
    }
    bool movement_phase_present = false;
    if (!ReadString(
            text, "movementTracePhase", parsed.movement_trace_phase,
            movement_phase_present)) {
        SetError(error, "movementTracePhase must be a 1-48 character label");
        return false;
    }
    if(!ReadPhysicalWalkProfilePath(text,parsed.physical_walk_profile_path)){
        SetError(error,"physicalWalkProfilePath must be an absolute forward-slash path");return false;
    }
    bool gameplay_input_present = false;
    if (!ReadBool(
            text, "vrGameplayInputEnabled", parsed.vr_gameplay_input_enabled,
            gameplay_input_present)) {
        SetError(error, "vrGameplayInputEnabled must be true or false");
        return false;
    }
    bool capture_readback_present = false;
    if (!ReadBool(
            text, "captureReadbackEnabled", parsed.capture_readback_enabled,
            capture_readback_present)) {
        SetError(error, "captureReadbackEnabled must be true or false");
        return false;
    }
    bool second_eye_present = false;
    if (!ReadBool(
            text, "secondEyeRenderEnabled", parsed.second_eye_render_enabled,
            second_eye_present)) {
        SetError(error, "secondEyeRenderEnabled must be true or false");
        return false;
    }
    (void)yaw_present;
    (void)pitch_present;
    (void)tracking_present;
    (void)body_ik_present;
    (void)recenter_present;
    (void)movement_trace_present;
    (void)reload_trace_present;
    (void)movement_phase_present;
    (void)gameplay_input_present;
    (void)capture_readback_present;
    (void)second_eye_present;

    if (parsed.override_fov &&
        (parsed.fov_degrees < 30.0F || parsed.fov_degrees > 140.0F)) {
        SetError(error, "fovDegrees must be between 30 and 140");
        return false;
    }
    if (parsed.yaw_degrees < -60.0F || parsed.yaw_degrees > 60.0F) {
        SetError(error, "yawDegrees must be between -60 and 60");
        return false;
    }
    if (parsed.pitch_degrees < -45.0F || parsed.pitch_degrees > 45.0F) {
        SetError(error, "pitchDegrees must be between -45 and 45");
        return false;
    }
    command = parsed;
    if (error) error->clear();
    return true;
}

CameraProbeBasis ApplyCameraProbeOrientation(
    CameraProbeVector forward,
    CameraProbeVector up,
    const float yaw_degrees,
    const float pitch_degrees) noexcept {
    forward = Normalize(forward, {0.0F, 0.0F, 1.0F});
    up = Normalize(up, {0.0F, 1.0F, 0.0F});

    const float yaw = yaw_degrees * kDegreesToRadians;
    forward = Normalize(RotateAroundAxis(forward, up, yaw), forward);
    CameraProbeVector right = Normalize(Cross(up, forward), {1.0F, 0.0F, 0.0F});

    const float pitch = pitch_degrees * kDegreesToRadians;
    forward = Normalize(RotateAroundAxis(forward, right, pitch), forward);
    up = Normalize(RotateAroundAxis(up, right, pitch), up);
    right = Normalize(Cross(up, forward), right);
    up = Normalize(Cross(forward, right), up);
    return {forward, up, right};
}

CameraProbeBasis ApplyCameraPoseOrientation(
    CameraProbeVector forward,
    CameraProbeVector up,
    const cojvr::runtime::Quaternion relative_orientation,
    const float actor_yaw_compensation_degrees) noexcept {
    const RelativeAngles physical = HeadAngles(relative_orientation);
    const CameraProbeBasis leveled = LevelCameraBasisForVr(forward, up);

    // HeadAngles is positive when physical -Z forward turns toward tracking-space +X
    // (the user's right). Exact-build disassembly still requires the native source basis
    // at camera+0x44 to be RIGHT/UP/FORWARD with right = up x forward. However, live run
    // 20260916T104036Z-24b3e3010d4c proved that feeding that physical yaw with the same
    // sign into the paired CoJ world/view source rotates the visible camera horizontally
    // in the opposite direction, while pitch, handedness and scene visibility remain
    // correct. Negate only the HMD yaw at this game-specific adapter. Pitch keeps the
    // live-observed sign. The source forward axis is the view's backward axis,
    // so physical roll is applied around its negative viewing direction.
    // Keeping roll in the rendered basis also keeps the image orientation consistent
    // with the full HMD render pose submitted for OpenVR reprojection.
    const float local_game_yaw = std::remainder(
        -physical.yaw_degrees - actor_yaw_compensation_degrees,
        360.0F);
    CameraProbeBasis applied = ApplyCameraProbeOrientation(
        leveled.forward, leveled.up, local_game_yaw, physical.pitch_degrees);
    const float roll = -physical.roll_degrees * kDegreesToRadians;
    applied.up = Normalize(RotateAroundAxis(applied.up, applied.forward, roll), applied.up);
    applied.right = Normalize(Cross(applied.up, applied.forward), applied.right);
    applied.up = Normalize(Cross(applied.forward, applied.right), applied.up);
    return applied;
}

CameraProbeBasis BuildTrackingReferenceBasis(
    const CameraProbeVector forward,
    const CameraProbeVector up,
    const float actor_owned_yaw_degrees) noexcept {
    if (!std::isfinite(actor_owned_yaw_degrees)) return {};
    const CameraProbeBasis leveled = LevelCameraBasisForVr(forward, up);
    if (!IsCameraProbeBasisRigidRightHanded(leveled)) return {};
    return ApplyCameraProbeOrientation(
        leveled.forward, leveled.up, -actor_owned_yaw_degrees, 0.0F);
}

float CameraProbeBasisDeterminant(const CameraProbeBasis basis) noexcept {
    return Dot(basis.right, Cross(basis.up, basis.forward));
}

bool IsCameraProbeBasisRigidRightHanded(const CameraProbeBasis basis) noexcept {
    constexpr float kUnitTolerance = 0.01F;
    constexpr float kOrthogonalTolerance = 0.01F;
    constexpr float kDeterminantTolerance = 0.02F;
    const float right_length = Length(basis.right);
    const float up_length = Length(basis.up);
    const float forward_length = Length(basis.forward);
    const float determinant = CameraProbeBasisDeterminant(basis);
    return std::isfinite(right_length) && std::isfinite(up_length) &&
        std::isfinite(forward_length) && std::isfinite(determinant) &&
        std::fabs(right_length - 1.0F) <= kUnitTolerance &&
        std::fabs(up_length - 1.0F) <= kUnitTolerance &&
        std::fabs(forward_length - 1.0F) <= kUnitTolerance &&
        std::fabs(Dot(basis.right, basis.up)) <= kOrthogonalTolerance &&
        std::fabs(Dot(basis.right, basis.forward)) <= kOrthogonalTolerance &&
        std::fabs(Dot(basis.up, basis.forward)) <= kOrthogonalTolerance &&
        std::fabs(determinant - 1.0F) <= kDeterminantTolerance;
}

bool IsMovementTraceCameraReady(
    const CameraProbeBasis basis,
    const bool renderer_camera_match,
    const bool source_world_homogeneous_layout,
    const bool source_view_homogeneous_layout) noexcept {
    return renderer_camera_match && IsCameraProbeBasisRigidRightHanded(basis) &&
        source_world_homogeneous_layout && source_view_homogeneous_layout;
}

CoJMovementJumpTransition AdvanceCoJMovementJumpPhase(
    const CoJMovementJumpPhase phase,
    const bool grounded,
    const bool jumping,
    const float native_vertical_speed) noexcept {
    CoJMovementJumpTransition result{phase};
    switch (phase) {
    case CoJMovementJumpPhase::grounded_stable:
        if (jumping) {
            result.begin_candidate = true;
            result.confirm_jump = true;
            result.phase = native_vertical_speed > 0.0F
                ? CoJMovementJumpPhase::airborne_ascending
                : CoJMovementJumpPhase::airborne_descending;
        } else if (!grounded) {
            result.begin_candidate = true;
            result.phase = CoJMovementJumpPhase::awaiting_native_confirmation;
        }
        break;
    case CoJMovementJumpPhase::awaiting_native_confirmation:
        if (jumping) {
            result.confirm_jump = true;
            result.phase = native_vertical_speed > 0.0F
                ? CoJMovementJumpPhase::airborne_ascending
                : CoJMovementJumpPhase::airborne_descending;
        } else if (grounded) {
            result.reject_candidate = true;
            result.phase = CoJMovementJumpPhase::grounded_stable;
        }
        break;
    case CoJMovementJumpPhase::airborne_ascending:
        if (grounded) {
            result.phase = CoJMovementJumpPhase::landed_waiting_release;
        } else if (native_vertical_speed <= 0.0F) {
            result.reached_apex = true;
            result.phase = CoJMovementJumpPhase::airborne_descending;
        }
        break;
    case CoJMovementJumpPhase::airborne_descending:
        if (grounded) {
            result.phase = CoJMovementJumpPhase::landed_waiting_release;
        }
        break;
    case CoJMovementJumpPhase::landed_waiting_release:
        if (!grounded && jumping) {
            result.phase = CoJMovementJumpPhase::airborne_descending;
        } else if (grounded && !jumping) {
            result.complete_jump = true;
            result.phase = CoJMovementJumpPhase::grounded_stable;
        }
        break;
    }
    return result;
}

CoJNativeTemporalOptics BuildCoJNativeTemporalOptics(
    const runtime::TemporalMatrix& view, const runtime::TemporalMatrix& projection,
    const runtime::TemporalMatrix& view_projection, const CameraProbeFrustum& f,
    const std::uint64_t recenter_sequence) noexcept {
    if (!recenter_sequence || !(f.near_plane > 0 && f.far_plane > f.near_plane &&
        f.right > f.left && f.top > f.bottom) || !std::isfinite(f.far_plane)) return {};
    const auto near_plane = f.near_plane;
    const float width = f.right - f.left, height = f.top - f.bottom;
    const bool infinite = projection[10] == -1.0F && projection[14] == -near_plane;
    const float depth_scale = infinite ? -1.0F : f.far_plane / (near_plane - f.far_plane);
    const runtime::TemporalMatrix expected{
        2*near_plane/width,0,0,0, 0,2*near_plane/height,0,0,
        (f.left+f.right)/width,(f.top+f.bottom)/height,depth_scale,-1,
        0,0,near_plane*depth_scale,0};
    const auto close = [](double actual, double target) {
        return std::isfinite(actual) && std::isfinite(target) &&
            std::abs(actual-target) <= 2e-5 * std::max(1.0, std::abs(target));
    };
    if (view[3]!=0 || view[7]!=0 || view[11]!=0 || view[15]!=1) return {};
    for (std::size_t i=0; i<projection.size(); ++i)
        if (!close(projection[i],expected[i])) return {};
    for (unsigned row=0; row<4; ++row) {
        for (unsigned col=0; col<4; ++col) {
            double value=0;
            for (unsigned k=0; k<4; ++k)
                value += static_cast<double>(view[row*4+k])*projection[k*4+col];
            if (!close(view_projection[row*4+col],value)) return {};
        }
    }
    auto metres=view_projection;
    for (unsigned i=0; i<12; ++i) metres[i]*=kGameUnitsPerMeter;
    runtime::TemporalMatrix inverse_check;
    if (!runtime::TemporalReprojection(metres,runtime::TemporalIdentity(),inverse_check)) return {};
    return {metres,recenter_sequence,near_plane/kGameUnitsPerMeter,f.far_plane/kGameUnitsPerMeter,infinite,true};
}

CoJNativeTemporalOptics ObserveCoJNativeTemporalOptics(
    const unsigned eye, const std::uint64_t frame, const std::uint64_t pose,
    const CoJTemporalOpticsBoundary boundary) noexcept {
    const auto& scope=g_stereo_eye_override;
    if (!scope.active || !scope.view_hook_active || !scope.camera || !scope.eye ||
        static_cast<unsigned>(scope.eye->eye)!=eye || scope.frame_sequence!=frame ||
        scope.pose_sequence!=pose || !scope.camera_applied || !scope.projection_applied ||
        !scope.renderer_camera_match ||
        (boundary!=CoJTemporalOpticsBoundary::completed_eye && !RendererReferencesCamera(scope.camera)))
        return {};
    // The full native wrapper can restore the renderer's previous camera
    // (+1AC/+1B0) before final RT0 capture. Its retained eye scope is still
    // active here. Independently read the eye's matrices again; the source
    // adapter must still require exact equality with its depth-boundary read.
    const auto* camera=static_cast<const std::byte*>(scope.camera);
    runtime::TemporalMatrix view, projection, view_projection;
    if (!IsReadable(camera+kCameraViewMatrixOffset,kCameraMatrixBytes) ||
        !IsReadable(camera+kCameraProjectionMatrixOffset,kCameraMatrixBytes) ||
        !IsReadable(camera+kCameraViewProjectionMatrixOffset,kCameraMatrixBytes)) return {};
    std::memcpy(view.data(),camera+kCameraViewMatrixOffset,kCameraMatrixBytes);
    std::memcpy(projection.data(),camera+kCameraProjectionMatrixOffset,kCameraMatrixBytes);
    std::memcpy(view_projection.data(),camera+kCameraViewProjectionMatrixOffset,kCameraMatrixBytes);
    return BuildCoJNativeTemporalOptics(view,projection,view_projection,scope.applied_frustum,
        g_pose_tracker.last_recenter_sequence());
}

bool BuildCameraProbeFrustum(
    const cojvr::runtime::EyeFov fov,
    const float near_plane,
    const float far_plane,
    CameraProbeFrustum& frustum) noexcept {
    frustum = {};
    constexpr float kMaxAngle = 1.55334306F; // 89 degrees; rejects tan singularities.
    if (!std::isfinite(fov.angle_left) || !std::isfinite(fov.angle_right) ||
        !std::isfinite(fov.angle_up) || !std::isfinite(fov.angle_down) ||
        !std::isfinite(near_plane) || !std::isfinite(far_plane) ||
        near_plane <= 0.0F || far_plane <= near_plane ||
        std::fabs(fov.angle_left) >= kMaxAngle ||
        std::fabs(fov.angle_right) >= kMaxAngle ||
        std::fabs(fov.angle_up) >= kMaxAngle ||
        std::fabs(fov.angle_down) >= kMaxAngle) {
        return false;
    }

    CameraProbeFrustum candidate{
        std::tan(fov.angle_left) * near_plane,
        std::tan(fov.angle_right) * near_plane,
        std::tan(fov.angle_down) * near_plane,
        std::tan(fov.angle_up) * near_plane,
        near_plane,
        far_plane,
    };
    if (!std::isfinite(candidate.left) || !std::isfinite(candidate.right) ||
        !std::isfinite(candidate.bottom) || !std::isfinite(candidate.top) ||
        candidate.left >= candidate.right || candidate.bottom >= candidate.top) {
        return false;
    }
    frustum = candidate;
    return true;
}

CoJWeaponReticleHands SelectWeaponReticleHands(
    const CameraProbeWeaponRay& left,
    const CameraProbeWeaponRay& right) noexcept {
    const bool left_valid = left.muzzle_verified && left.origin_valid && left.direction_valid;
    const bool right_valid = (right.muzzle_verified || right.whip_aim_verified) && right.origin_valid && right.direction_valid;
    if (left_valid && right_valid) return CoJWeaponReticleHands::both;
    if (left_valid) return CoJWeaponReticleHands::left;
    return right_valid ? CoJWeaponReticleHands::right : CoJWeaponReticleHands::none;
}

bool ProjectWorldAimRayToEyeReticle(
    const CameraProbeVector ray_origin,
    const CameraProbeVector ray_direction,
    const CameraProbeVector eye_position,
    const CameraProbeBasis eye_basis,
    const CameraProbeFrustum frustum,
    const float projection_depth,
    CameraProbeReticlePoint& reticle) noexcept {
    reticle = {};
    const float direction_length = Length(ray_direction);
    if (!IsCameraProbeBasisRigidRightHanded(eye_basis) ||
        !std::isfinite(direction_length) || direction_length <= 1.0e-5F ||
        !std::isfinite(projection_depth) ||
        !std::isfinite(frustum.left) || !std::isfinite(frustum.right) ||
        !std::isfinite(frustum.bottom) || !std::isfinite(frustum.top) ||
        !std::isfinite(frustum.near_plane) || !std::isfinite(frustum.far_plane) ||
        frustum.near_plane <= 0.0F || frustum.far_plane <= frustum.near_plane ||
        frustum.left >= frustum.right || frustum.bottom >= frustum.top ||
        projection_depth <= frustum.near_plane || projection_depth > frustum.far_plane) {
        return false;
    }

    const CameraProbeVector direction{
        ray_direction.x / direction_length,
        ray_direction.y / direction_length,
        ray_direction.z / direction_length};
    const CameraProbeVector origin_from_eye{
        ray_origin.x - eye_position.x,
        ray_origin.y - eye_position.y,
        ray_origin.z - eye_position.z};
    // Chrome's source matrix stores the camera's backward axis. Gameplay
    // look/weapon rays travel along its negative, as do tracked hands.
    const float origin_depth = -Dot(origin_from_eye, eye_basis.forward);
    const float direction_depth = -Dot(direction, eye_basis.forward);
    if (!std::isfinite(origin_depth) || !std::isfinite(direction_depth) ||
        direction_depth <= 1.0e-5F) {
        return false;
    }

    const float distance = (projection_depth - origin_depth) / direction_depth;
    if (!std::isfinite(distance) || distance <= 0.0F) return false;

    const CameraProbeVector target_from_eye{
        origin_from_eye.x + direction.x * distance,
        origin_from_eye.y + direction.y * distance,
        origin_from_eye.z + direction.z * distance};
    const float target_depth = -Dot(target_from_eye, eye_basis.forward);
    if (!std::isfinite(target_depth) || target_depth <= frustum.near_plane) return false;

    const float near_scale = frustum.near_plane / target_depth;
    const float near_x = Dot(target_from_eye, eye_basis.right) * near_scale;
    const float near_y = Dot(target_from_eye, eye_basis.up) * near_scale;
    const float u = (near_x - frustum.left) / (frustum.right - frustum.left);
    const float v = 1.0F -
        (near_y - frustum.bottom) / (frustum.top - frustum.bottom);
    if (!std::isfinite(u) || !std::isfinite(v) ||
        u < 0.0F || u > 1.0F || v < 0.0F || v > 1.0F) {
        return false;
    }

    reticle = {.valid = true, .u = u, .v = v};
    return true;
}

CameraProbeVector ApplyCameraEyeOffset(
    const CameraProbeVector head_position,
    const CameraProbeBasis head_basis,
    const cojvr::runtime::Vec3 eye_to_head_position) noexcept {
    // Neutral XR coordinates are +X right, +Y up and -Z forward. Chrome's
    // source matrix stores the view's backward axis (the same convention as
    // gameplay reticle depth and tracked skeleton targets). Reflecting Z here
    // moved the camera away from a forward target and opposite the pelvis.
    // XR metres become CoJ centimetres only in this game adapter.
    const cojvr::runtime::Vec3 game_offset{
        eye_to_head_position.x * kGameUnitsPerMeter,
        eye_to_head_position.y * kGameUnitsPerMeter,
        eye_to_head_position.z * kGameUnitsPerMeter,
    };
    return {
        head_position.x + head_basis.right.x * game_offset.x +
            head_basis.up.x * game_offset.y + head_basis.forward.x * game_offset.z,
        head_position.y + head_basis.right.y * game_offset.x +
            head_basis.up.y * game_offset.y + head_basis.forward.y * game_offset.z,
        head_position.z + head_basis.right.z * game_offset.x +
            head_basis.up.z * game_offset.y + head_basis.forward.z * game_offset.z,
    };
}

CameraProbeInteractionRay BuildTrackedInteractionRay(
    const CameraProbeVector camera_position, const CameraProbeBasis natural_basis,
    const cojvr::runtime::Pose& render_head_pose,
    const float actor_yaw_compensation_degrees) noexcept {
    const auto finite = [](const auto& vector) noexcept {
        return std::isfinite(vector.x) && std::isfinite(vector.y) && std::isfinite(vector.z);
    };
    const auto& orientation = render_head_pose.orientation;
    const float norm = orientation.x*orientation.x + orientation.y*orientation.y +
        orientation.z*orientation.z + orientation.w*orientation.w;
    if (!render_head_pose.orientation_valid || !render_head_pose.position_valid ||
        !finite(camera_position) || !finite(render_head_pose.position) ||
        !finite(orientation) || !std::isfinite(orientation.w) ||
        !std::isfinite(actor_yaw_compensation_degrees) || std::fabs(norm - 1.0F) > .01F ||
        !IsCameraProbeBasisRigidRightHanded(natural_basis)) return {};
    const auto applied = ApplyCameraPoseOrientation(natural_basis.forward, natural_basis.up,
        orientation, actor_yaw_compensation_degrees);
    const auto reference = BuildTrackingReferenceBasis(natural_basis.forward, natural_basis.up,
        actor_yaw_compensation_degrees);
    const auto origin = ApplyCameraTrackingOffset(camera_position, reference, render_head_pose.position);
    if (!finite(origin) || !IsCameraProbeBasisRigidRightHanded(applied)) return {};
    return {origin, {-applied.forward.x, -applied.forward.y, -applied.forward.z}, true};
}

CameraProbeInteractionRay BuildTrackedHandInteractionRay(
    const CameraProbeVector camera_position,const CameraProbeBasis natural_basis,
    const runtime::Pose& tracked_head,const runtime::Pose& render_head,
    const runtime::Pose& left_aim,const float yaw) noexcept {
    const auto finite=[](const auto& p) noexcept {
        return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
    };
    if(!tracked_head.position_valid || !render_head.position_valid ||
        !finite(tracked_head.position) || !finite(render_head.position))return {};
    auto corrected=left_aim;
    corrected.position.x+=render_head.position.x-tracked_head.position.x;
    corrected.position.y+=render_head.position.y-tracked_head.position.y;
    corrected.position.z+=render_head.position.z-tracked_head.position.z;
    return BuildTrackedInteractionRay(camera_position,natural_basis,corrected,yaw);
}

bool CoJInteractionActionGate::Update(bool ray_available,bool button_available,
    bool raw_held,bool mapped_held) noexcept {
    if(!ray_available || !button_available) {
        release_required_=true;return false;
    }
    if(!raw_held)release_required_=false;
    return !release_required_ && raw_held && mapped_held;
}

CameraProbeVector ApplyCameraTrackingOffset(
    const CameraProbeVector camera_position,
    const CameraProbeBasis recenter_basis,
    const cojvr::runtime::Vec3 relative_head_position) noexcept {
    // Relative tracking positions use the same neutral +X right, +Y up,
    // -Z forward convention as eye-to-head offsets, but remain anchored to
    // the natural/recentered game-camera basis rather than rotating with the
    // current head orientation.
    return ApplyCameraEyeOffset(camera_position, recenter_basis, relative_head_position);
}

cojvr::runtime::Pose SuppressPhysicalTrackingTranslation(
    cojvr::runtime::Pose pose) noexcept {
    if (pose.position_valid) {
        pose.position = {};
    }
    return pose;
}

bool ShouldRetainCoJBodyRestoreTransaction(const bool restored) noexcept {
    return !restored;
}

bool IsSupportedChromeEngineHash(const std::string_view sha256) noexcept {
    if (sha256.size() != kInspectedChromeEngine3Sha256.size()) return false;
    for (std::size_t index = 0; index < sha256.size(); ++index) {
        char lhs = sha256[index];
        char rhs = kInspectedChromeEngine3Sha256[index];
        if (lhs >= 'a' && lhs <= 'f') lhs = static_cast<char>(lhs - 'a' + 'A');
        if (rhs >= 'a' && rhs <= 'f') rhs = static_cast<char>(rhs - 'a' + 'A');
        if (lhs != rhs) return false;
    }
    return true;
}

CoJPostprocessResourceSnapshot ObserveInstalledCoJPostprocessResources() noexcept {
    const DWORD saved_error = GetLastError();
    const auto base = g_ppfx_engine_base.load(std::memory_order_acquire);
    const bool admitted = base && g_installed.load(std::memory_order_acquire);
    const CoJPostprocessMemoryReader reader{
        [](void*, std::uint32_t address, void* destination, std::size_t bytes) noexcept {
            const DWORD error = GetLastError();
            SIZE_T copied = 0;
            const bool ok = ReadProcessMemory(GetCurrentProcess(),
                reinterpret_cast<const void*>(static_cast<std::uintptr_t>(address)),
                destination, bytes, &copied) && copied == bytes;
            SetLastError(error);
            return ok;
        }, nullptr};
    auto snapshot = ObserveCoJPostprocessResources(reader, base, admitted);
    if (base != g_ppfx_engine_base.load(std::memory_order_acquire) ||
        (admitted && !g_installed.load(std::memory_order_acquire))) {
        snapshot.valid = false;
        snapshot.status = CoJPostprocessObservationStatus::changed_roots;
    }
    SetLastError(saved_error);
    return snapshot;
}

CoJHudDiagnosticPermission CachedHudDiagnosticPermission(void*) noexcept {
    const DWORD error = GetLastError();
    CoJHudDiagnosticPermission permission{};
    {
        std::unique_lock lock(g_command_mutex, std::try_to_lock);
        if (lock.owns_lock()) permission = {true, g_command.render_resource_probe_enabled,
            g_command_generation, g_stereo_frame_sequence.load(std::memory_order_acquire)};
    }
    SetLastError(error);
    return permission;
}

void ObserveHudBoundary(void*, const CoJHudBoundaryEvent& event) noexcept {
    // This callback performs optional D3D state queries and synchronous logging,
    // not HUD presentation. A retained callback must not bypass diagnostic opt-in.
    if (!CurrentCommand().command.render_resource_probe_enabled) return;
    const auto frame = g_stereo_frame_sequence.load(std::memory_order_acquire);
    if (g_stereo_callbacks.observe_hud_boundary)
        g_stereo_callbacks.observe_hud_boundary(g_stereo_callbacks.context, event, frame);
}

CameraProbeInstallStatus InitializeCameraProbe(
    const std::filesystem::path& control_path,
    const CameraProbeEventCallback callback,
    cojvr::runtime::PoseSource* pose_source,
    const CameraStereoRuntimeCallbacks stereo_callbacks) noexcept {
    g_event_callback = callback;
    g_pose_source = pose_source;
    g_stereo_callbacks = stereo_callbacks;
    if (g_initialized.exchange(true, std::memory_order_acq_rel)) {
        return g_installed.load(std::memory_order_acquire)
            ? CameraProbeInstallStatus::already_installed
            : CameraProbeInstallStatus::hook_failed;
    }

    try {
        const auto host = cojvr::runtime::InspectCurrentHost();
        if (!host || !host->IsKnownExactBuild() || !host->known_build ||
            host->known_build->game != cojvr::runtime::GameId::call_of_juarez_dx9) {
            EmitEvent("camera_probe_install", "host_rejected", "exact CoJ DX9 build required");
            return CameraProbeInstallStatus::host_rejected;
        }

        HMODULE engine = GetModuleHandleW(L"ChromeEngine3.dll");
        if (!engine) {
            EmitEvent("camera_probe_install", "engine_missing", "ChromeEngine3.dll is not loaded");
            return CameraProbeInstallStatus::engine_missing;
        }
        std::vector<wchar_t> engine_path_buffer(32768);
        const DWORD engine_path_length = GetModuleFileNameW(
            engine, engine_path_buffer.data(), static_cast<DWORD>(engine_path_buffer.size()));
        if (engine_path_length == 0 || engine_path_length >= engine_path_buffer.size()) {
            EmitEvent("camera_probe_install", "engine_rejected", "engine path unavailable");
            return CameraProbeInstallStatus::engine_rejected;
        }
        const std::filesystem::path engine_path(
            std::wstring_view(engine_path_buffer.data(), engine_path_length));
        const auto engine_hash = cojvr::runtime::Sha256File(engine_path);
        if (!engine_hash || !IsSupportedChromeEngineHash(*engine_hash)) {
            EmitEvent(
                "camera_probe_install", "engine_rejected",
                "sha256=" + (engine_hash ? *engine_hash : std::string("unavailable")));
            return CameraProbeInstallStatus::engine_rejected;
        }

        g_engine_base = reinterpret_cast<std::byte*>(engine);
        g_camera_vtable = reinterpret_cast<void**>(g_engine_base + kBaseCameraVtableRva);
        g_invert_matrix = reinterpret_cast<InvertMatrixFn>(g_engine_base + kInvertMatrixRva);
        g_projection_builder = reinterpret_cast<ProjectionBuilderFn>(
            g_engine_base + kProjectionBuilderRva);
        const auto expected_render_update = reinterpret_cast<void*>(g_engine_base + kRenderCameraUpdateRva);
        const auto expected_set_fov = reinterpret_cast<void*>(g_engine_base + kSetFovRva);
        if (!IsReadable(g_camera_vtable, sizeof(void*) * (kSetFovSlot + 1)) ||
            g_camera_vtable[kRenderCameraUpdateSlot] != expected_render_update ||
            g_camera_vtable[kSetFovSlot] != expected_set_fov) {
            EmitEvent(
                "camera_probe_install", "profile_mismatch",
                "CBaseCamera vtable does not match inspected RVAs");
            g_camera_vtable = nullptr;
            g_invert_matrix = nullptr;
            g_projection_builder = nullptr;
            g_engine_base = nullptr;
            return CameraProbeInstallStatus::profile_mismatch;
        }

        if (StereoCallbacksReady()) {
            g_render_view_entry = reinterpret_cast<void**>(g_engine_base + kRenderViewEntryRva);
            const auto expected_render_view = reinterpret_cast<void*>(g_engine_base + kRenderViewRva);
            if (!IsReadable(g_render_view_entry, sizeof(void*)) ||
                *g_render_view_entry != expected_render_view) {
                EmitEvent(
                    "camera_probe_install", "profile_mismatch",
                    "ChromeEngine render-view vtable entry does not match inspected RVA");
                g_render_view_entry = nullptr;
                g_projection_builder = nullptr;
                g_camera_vtable = nullptr;
                g_invert_matrix = nullptr;
                g_engine_base = nullptr;
                return CameraProbeInstallStatus::profile_mismatch;
            }
            g_original_render_view = reinterpret_cast<RenderViewFn>(*g_render_view_entry);
        }

        const bool manual_archive_verified=StereoCallbacksReady()&&VerifyManualReloadArchive(*host);
        g_manual_reload_archive_verified.store(manual_archive_verified,std::memory_order_release);
        g_control_path = control_path;
        g_java_player_bridge.SetUiLanguage(ReadCoJUiLanguage(control_path.parent_path()/L"Game.ini"));
        g_original_render_camera_update = reinterpret_cast<RenderCameraUpdateFn>(
            g_camera_vtable[kRenderCameraUpdateSlot]);
        g_original_set_fov = reinterpret_cast<SetFovFn>(g_camera_vtable[kSetFovSlot]);
        const std::array requests{
            cojvr::backends::d3d9::HookSlotRequest{
                kRenderCameraUpdateSlot, reinterpret_cast<void*>(&HookRenderCameraUpdate)},
            cojvr::backends::d3d9::HookSlotRequest{
                kSetFovSlot, reinterpret_cast<void*>(&HookSetFov)},
        };
        const auto outcome = g_camera_hooks.Install(g_camera_vtable, requests);
        if (outcome.result != cojvr::backends::d3d9::HookRegistryResult::Installed &&
            outcome.result != cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled) {
            EmitEvent(
                "camera_probe_install", "hook_failed",
                "modified_slots=" + std::to_string(outcome.modified_slots));
            return CameraProbeInstallStatus::hook_failed;
        }
        if (g_render_view_entry) {
            const std::array view_requests{
                cojvr::backends::d3d9::HookSlotRequest{
                    0, reinterpret_cast<void*>(&HookRenderView)},
            };
            const auto view_outcome = g_render_view_hooks.Install(
                g_render_view_entry, view_requests);
            if (view_outcome.result != cojvr::backends::d3d9::HookRegistryResult::Installed &&
                view_outcome.result != cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled) {
                (void)g_camera_hooks.Restore(g_camera_vtable);
                EmitEvent(
                    "camera_probe_install", "hook_failed",
                    "render_view_modified_slots=" +
                        std::to_string(view_outcome.modified_slots));
                return CameraProbeInstallStatus::hook_failed;
            }
        }
        g_ppfx_engine_base.store(static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(engine)), std::memory_order_release);
        g_installed.store(true, std::memory_order_release);
        if (g_stereo_callbacks.observe_hud_boundary) {
            const CoJHudBoundaryHookTargets targets{
                reinterpret_cast<void**>(g_engine_base + kLevelSpritesEntryRva),
                g_engine_base + kLevelSpritesRva,
                reinterpret_cast<void**>(g_engine_base + kSpriteFlushEntryRva),
                g_engine_base + kSpriteFlushRva};
            const bool readable = IsReadable(targets.sprites_entry, sizeof(void*)) &&
                IsReadable(targets.flush_entry, sizeof(void*));
            const bool hud_installed = readable && InstallCoJHudBoundaryProbe(
                targets, true, &ObserveHudBoundary, nullptr,
                backends::d3d9::VtableMemoryOperations::Native(), &CachedHudDiagnosticPermission, nullptr);
            EmitEvent("camera_hud_probe_install", hud_installed ? "installed" : "disabled",
                "passive=true;render_replay=false;rt_mutation=false");
        }
        std::ostringstream detail;
        detail << "engine_sha256=" << *engine_hash
               << ";manual_reload_archive_verified=" << manual_archive_verified
               << ";vtable_rva=0x" << std::hex << kBaseCameraVtableRva
               << ";render_update_rva=0x" << kRenderCameraUpdateRva
               << ";set_fov_rva=0x" << kSetFovRva
               << ";render_view_rva=0x" << kRenderViewRva
               << ";render_view_core_rva=0x" << kRenderViewCoreRva
               << ";control_path=" << control_path.string()
               << ";pose_source=" << (g_pose_source ? "available" : "none")
               << ";native_stereo=" << (g_render_view_entry ? "available" : "disabled");
        EmitEvent("camera_probe_install", "installed", detail.str());
        return outcome.result == cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled
            ? CameraProbeInstallStatus::already_installed
            : CameraProbeInstallStatus::installed;
    } catch (...) {
        EmitEvent("camera_probe_install", "hook_failed", "unexpected exception");
        return CameraProbeInstallStatus::hook_failed;
    }
}

CameraProbeHookState InspectCameraProbe() noexcept {
    CameraProbeHookState state{};
    state.initialized = g_initialized.load(std::memory_order_acquire);
    state.installed = g_installed.load(std::memory_order_acquire);
    if (!g_camera_vtable) return state;
    const auto slots = g_camera_hooks.Inspect(g_camera_vtable);
    for (const auto& slot : slots) {
        if (slot.index == kRenderCameraUpdateSlot) state.render_update_owned = slot.owned;
        if (slot.index == kSetFovSlot) state.set_fov_owned = slot.owned;
    }
    if (g_render_view_entry) {
        const auto view_slots = g_render_view_hooks.Inspect(g_render_view_entry);
        state.render_view_owned = view_slots.size() == 1 && view_slots.front().owned;
    }
    return state;
}

void ShutdownCameraProbe() noexcept {
    // Do not remove hooks, actor bindings or preimages while a camera-owned
    // native body transaction still needs its original owner for restoration.
    if (g_left_arm_rotation.active || g_right_arm_rotation.active || g_room_scale_body_offset.active) {
        const auto sequence=g_stereo_frame_sequence.load(std::memory_order_acquire);
        RestoreAppliedArmRotations(sequence,"shutdown");
        if (g_left_arm_rotation.active || g_right_arm_rotation.active ||
            !g_java_player_bridge.RestoreTrackedHands() ||
            !g_java_player_bridge.RestoreTrackedWeapons() ||
            !RestoreRoomScaleBodyOffset(sequence,"shutdown")) {
            EmitEvent("camera_body_restore","incomplete","shutdown_retains_actor_and_preimage=true");
            return;
        }
    }
    ResetPhysicalBowDraw("shutdown");
    CoJReloadTraceSample trace{};
    trace.sequence=g_stereo_frame_sequence.load(std::memory_order_acquire);
    trace.reason="mod_shutdown";
    EmitReloadTrace(CurrentCommand().command.reload_trace_enabled,trace);
    ShutdownMovementTraceObserverNoJni();
    EmitEvent("camera_hud_probe_restore",
        RestoreCoJHudBoundaryProbe() ? "restored" : "incomplete", "passive=true");
    try {
        bool view_restored = true;
        std::size_t view_restored_slots = 0;
        if (g_render_view_entry) {
            const auto view_outcome = g_render_view_hooks.Restore(g_render_view_entry);
            view_restored =
                view_outcome.result == cojvr::backends::d3d9::HookRegistryResult::Installed ||
                view_outcome.result == cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled;
            view_restored_slots = view_outcome.modified_slots;
        }
        if (g_camera_vtable) {
            const auto outcome = g_camera_hooks.Restore(g_camera_vtable);
            const bool camera_restored =
                outcome.result == cojvr::backends::d3d9::HookRegistryResult::Installed ||
                outcome.result == cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled;
            EmitEvent(
                "camera_probe_restore",
                camera_restored && view_restored ? "restored" : "incomplete",
                "camera_restored_slots=" + std::to_string(outcome.modified_slots) +
                    ";view_restored_slots=" + std::to_string(view_restored_slots));
        }
    } catch (...) {
        EmitEvent("camera_probe_restore", "exception", "restore_exception");
    }
    g_ppfx_engine_base.store(0, std::memory_order_release);
    g_installed.store(false, std::memory_order_release);
    g_initialized.store(false, std::memory_order_release);
    g_camera_vtable = nullptr;
    g_render_view_entry = nullptr;
    g_engine_base = nullptr;
    g_original_render_camera_update = nullptr;
    g_invert_matrix = nullptr;
    g_projection_builder = nullptr;
    g_original_render_view = nullptr;
    g_original_set_fov = nullptr;
    g_render_update_override = {};
    g_stereo_eye_override = {};
    g_pose_tracker.SetEnabled(false);
    g_movie_camera_position_reference.Reset();
    (void)UpdateLocalHeadVisibility(
        false,
        g_stereo_frame_sequence.load(std::memory_order_acquire),
        true);
    (void)RestoreRoomScaleBodyOffset(
        g_stereo_frame_sequence.load(std::memory_order_acquire),
        "shutdown");
    CancelLongGunGrip();
    g_long_gun_expected_sequence=g_long_gun_failed_sequence=0;
    g_java_player_bridge.Reset();
    g_dynamite_trace = {};
    g_dynamite_motion.Reset();
    for (auto& hand : g_revolver_flourish) hand.Reset();
    g_gameplay_controls = {};g_mounted_input.Invalidate();
    g_contextual_shoulder = {};
    g_gameplay_owner={}; g_gameplay_commands={}; g_gameplay_owner_release_pending=false;
    g_motion_reload = {};
    g_manual_reload = {};g_manual_reload_presentation=false;g_manual_reload_geometry_event=false;
    g_schofield_ejection={};
    g_reload_insertion_pose={};g_reload_insertion_pose_last_hand=-1;
    g_reload_insertion_pose_last_applied=false;
    g_manual_reload_geometry_logging_enabled=false;
    g_long_gun_probe={};
    g_long_gun_free_trigger={};
    g_stationary_fire={};
    g_scoped_rifle_fire={};
    g_stationary_aim={};
    g_long_gun_admission_trace={};
    g_winchester_reload_probe={};
    g_winchester_loading_pending={};g_winchester_loading_samples=0;g_winchester_loading_attempts=0;
    g_winchester_loading_periodic=false;
    g_reload_mouth_trace_budget={};
    g_remington_loading_pending={};g_remington_loading_samples=0;g_remington_loading_attempts=0;
    g_remington_loading_periodic=false;
    g_mounted_trace_budget={};g_mounted_change_budget={};
    g_reload_pinch_last_hand=-1;g_reload_pinch_last_applied=false;
    g_reload_ready_geometry_reference={};
    g_reload_trace_events.Reset();
    g_arm_span_calibration.Reset();
    g_arm_span_generation = 0;
    g_loading_ui_input_gate.Reset();
    g_physical_crouch_state.Reset();
    g_physical_view_height_state.Reset();
    g_physical_view_height_generation = 0;
    g_loading_ui_resume_pending = false;
    ResetLocalHeadVisibilityForGeneration(0);
    g_body_applied_world_offset = {};
    g_body_applied_tracking_offset = {};
    g_body_player_generation = 0;
    g_body_player_space_applied = false;
    ResetBodyYawOwnership();
    g_arm_element_cache = {};
    g_camera_pose_trace_frames_remaining = 0;
    g_wheel_selection_gate = {};
    g_virtual_holsters = {};
    g_left_hand_orientation = {};
    g_right_hand_orientation = {};
    g_left_arm_rotation = {};
    g_right_arm_rotation = {};
    g_left_arm_geometry_continuity = {};
    g_right_arm_geometry_continuity = {};
    g_arm_rotation_faulted = false;
    g_room_scale_body_offset = {};
    g_lower_body_pose = {};
    g_physical_walk_phase = {};
    g_physical_walk_pose_clock={};
    g_physical_walk_playback={};
    g_physical_walk_binding={};
    g_physical_walk_model.reset();
    g_physical_walk_profile_loaded_path.clear();
    g_physical_walk_profile_ready=false;
    g_physical_walk_writer_faulted=false;
    g_physical_walk_observation_budget=600;
    g_physical_walk_pose_budget=3600;
    g_last_gameplay_telemetry = {};
    g_gameplay_telemetry_initialized = false;
    g_pose_source = nullptr;
    g_stereo_callbacks = {};
    g_recenter_command_generation.store(0, std::memory_order_release);
    g_last_hmd_logged_sequence.store(0, std::memory_order_release);
    g_hmd_logged_count.store(0, std::memory_order_release);
    g_meaningful_roll_logged.store(false, std::memory_order_release);
    g_stereo_frame_sequence.store(0, std::memory_order_release);
    g_stereo_logged_count.store(0, std::memory_order_release);
    g_diagnostic_left_eye_renders.store(0, std::memory_order_release);
    g_diagnostic_right_eye_renders.store(0, std::memory_order_release);
    g_diagnostic_stereo_pairs.store(0, std::memory_order_release);
    g_diagnostic_game_updates.store(0, std::memory_order_release);
    {
        std::lock_guard actor_lock(g_diagnostic_actor_mutex);
        g_diagnostic_actor_position = {};
        g_diagnostic_actor_valid = false;
    }
}

const char* CameraProbeInstallStatusName(const CameraProbeInstallStatus status) noexcept {
    switch (status) {
    case CameraProbeInstallStatus::installed: return "installed";
    case CameraProbeInstallStatus::already_installed: return "already_installed";
    case CameraProbeInstallStatus::host_rejected: return "host_rejected";
    case CameraProbeInstallStatus::engine_missing: return "engine_missing";
    case CameraProbeInstallStatus::engine_rejected: return "engine_rejected";
    case CameraProbeInstallStatus::profile_mismatch: return "profile_mismatch";
    case CameraProbeInstallStatus::hook_failed: return "hook_failed";
    }
    return "unknown";
}

} // namespace cojvr::games::call_of_juarez
