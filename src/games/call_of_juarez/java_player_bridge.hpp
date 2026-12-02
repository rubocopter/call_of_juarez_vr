#pragma once
#include "games/call_of_juarez/fist_contact_geometry.hpp"
#include <span>

#include "runtime/vr_types.hpp"
#include "runtime/gameplay_utility.hpp"
#include "runtime/turn_preference.hpp"
#include "runtime/hud_text.hpp"
#include "games/call_of_juarez/body_adapter.hpp"
#include "games/call_of_juarez/gameplay_ui_reader.hpp"
#include "games/call_of_juarez/focus_zoom.hpp"
#include "games/call_of_juarez/motion_reload_owner.hpp"
#include "games/call_of_juarez/reload_geometry.hpp"
#include "games/call_of_juarez/revolver_flourish.hpp"
#include "games/call_of_juarez/winchester_loading_geometry.hpp"
#include "games/call_of_juarez/long_gun_observer.hpp"
#include "games/call_of_juarez/long_gun_fire.hpp"
#include "games/call_of_juarez/stationary_weapon.hpp"
#include "games/call_of_juarez/stationary_aim.hpp"
#include "games/call_of_juarez/winchester_reload_observer.hpp"
#include "games/call_of_juarez/indexed_reload_observer.hpp"
#include "games/call_of_juarez/bow_aim.hpp"
#include "games/call_of_juarez/bow_draw_native.hpp"
#include "games/call_of_juarez/reload_trace.hpp"
#include "games/call_of_juarez/interaction_selection.hpp"
#include "games/call_of_juarez/presentation_owner.hpp"
#include "games/call_of_juarez/movie_input.hpp"
#include "games/call_of_juarez/duel_tutorial.hpp"
#include "games/call_of_juarez/movie_input_owner.hpp"
#include "games/call_of_juarez/duel_input.hpp"
#include "games/call_of_juarez/native_settings_bridge.hpp"
#include "games/call_of_juarez/input_dispatch_diagnostics.hpp"
#include "games/call_of_juarez/mounted_motion_observer.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace cojvr::games::call_of_juarez {
struct CoJWinchesterLoadingSample;
struct CoJRemingtonLoadingSample;
struct CoJReloadMouthPreview;
struct CoJRemingtonLoadingGeometry;

struct JavaPlayerPosition {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

struct CoJWeaponAttackOrigins {
    JavaPlayerPosition ballistic_origin{};
    JavaPlayerPosition visual_origin{};
    bool ballistic_valid = false;
    bool visual_valid = false;
};

struct CoJWeaponShotDiagnostics {
    std::array<int, 5> values{}; // attack entries, hits, FX entries, FX status, suppressed FX
    std::array<int, 2> fx_handles{}; // last committed comb/smoke; not retained emitter pointers
    std::uint32_t owner_id = 0; // fresh active Weapon.GetThisID, game-thread observation only
    bool valid = false;
};

struct CoJDynamiteTrace {
    std::uint64_t player_generation = 0;
    std::uint32_t begin_serial = 0;
    std::uint32_t begin_weapon = 0;
    float fuse_seconds = -1.0F;
    int spark_handle = 0;
    int smoke_handle = 0;
    std::uint32_t release_serial = 0;
    std::uint32_t released_weapon = 0;
    runtime::Vec3 origin_cm{};
    runtime::Vec3 velocity_cm_s{};
};

// Value-only, game-thread snapshot for exact WeaponHands. valid describes both
// counters; a failed optional counter read may retain independently resolved
// owner/hand/generation. Entry/Hit-call counts are not health-damage evidence.
struct CoJPhysicalPunchDiagnostics {
    bool valid = false;
    std::uint32_t owner_id = 0;
    int native_hand = -1;
    int melee_entries = 0;
    int hit_calls = 0;
    std::uint64_t being_generation = 0;
};

enum class CoJPunchContactResult : int {
    unavailable = -1, clear = 0, contact = 1, attacked = 2
};

// Exact-build native sprite-tree mouse delivery. The Java object ID is the
// shipped GameObject.GetThisID handle, valid only during the game-thread call.
using CoJNativeUiMouseDispatch = bool(*)(
    std::uint32_t object_id, float pixel_x, float pixel_y, std::string* error) noexcept;
using CoJNativeUiMouseButtonDispatch = bool(*)(
    std::uint32_t object_id, std::string* error) noexcept;

struct CoJJniDiagnosticState {
    bool vm_cached = false;
    bool environment_observed = false;
    bool thread_attached_by_bridge = false;
    std::uint64_t being_generation = 0;
};

struct CoJMovementObservation {
    JavaPlayerPosition position{};
    JavaPlayerPosition wanted_local_speed{};
    float game_time = 0.0F;
    float game_time_delta = 0.0F;
    float forward_speed = 0.0F;
    float side_speed = 0.0F;
    float current_vertical_speed = 0.0F;
    float jump_height = 0.0F;
    float stair_height = 0.0F;
    int speed_state = 0;
    int ode_walk_state = 0;
    bool run = false;
    bool can_run = false;
    bool can_jump = false;
    bool jumping = false;
};

[[nodiscard]] const char* CoJMovementSpeedStateName(int speed_state) noexcept;
[[nodiscard]] bool CoJOdeWalkStateGrounded(int ode_walk_state) noexcept;

struct CoJGameplayActionValue {
    int action = -1;
    float value = 0.0F;
};
struct CoJFirePresses {
    bool left=false,right=false;
    bool dynamite_motion=false;
};

// Single-player shoulder ownership. IsRidingHorse is an exact-game predicate;
// unknown observation, player replacement and mount changes require release.
class CoJContextualShoulderState final {
public:
    void Update(runtime::GameplayInputState& input, bool observation_available,
        bool mounted, std::uint64_t player_generation) noexcept;
private:
    bool known_=false, mounted_=false, release_required_=true, pressed_=false;
    std::uint64_t generation_=0;
};

// A native controller reset on owner/mount changes invalidates synthetic toggles.
class CoJGameplayOwnerState final {
public:
    [[nodiscard]] bool Update(bool available, bool mounted, std::uint64_t generation) noexcept;
private:
    bool known_=false, mounted_=false;
    std::uint64_t generation_=0;
};

// Retain generated pulses across a failed dispatch, cancel them on context loss,
// and acknowledge each native action independently after partial delivery.
class CoJGameplayCommandQueue final {
public:
    void CaptureAndMerge(runtime::GameplayInputState& input) noexcept;
    void CaptureShoulder(runtime::GameplayInputState& input) noexcept;
    void PrepareDispatch(runtime::GameplayInputState& input,
        const runtime::GameplayInputState& applied, bool shoulder_phase = false) noexcept;
    void Acknowledge(const runtime::GameplayInputState& attempted,
        const runtime::GameplayInputState& delivered, bool shoulder_phase = false) noexcept;
private:
    runtime::GameplayInputState pending_{}, releasing_{};
    std::uint64_t context_generation_=0;
    bool objectives_pressed_=false;
};

struct CoJGameplayTargetSelection {
    int action = -1;
    int index = -1;
    bool valid = false;
};

struct CoJSubtitleRuntimeState {
    bool subtitles_enabled = false;
    bool dialog_playing = false;
    bool current_line_visible = false;
    bool dialog_subtitle_visible = false;
};

enum class CoJUiDispatchRoute {
    none,
    paused_hint,
    global_menu,
    active_game_menu,
    active_game_module,
    loading_ui,
    intro_skip,
};

enum class CoJCurrentUiResolution {
    resolved,
    unavailable,
    error,
};

[[nodiscard]] const char* CoJUiDispatchRouteName(CoJUiDispatchRoute route) noexcept;
[[nodiscard]] const char* CoJUiBackDispatchRouteName(CoJUiDispatchRoute route) noexcept;

struct CoJUiBackDispatchPolicy {
    bool dispatch = false;
    int key_code = 1;
    bool press = true;
    bool release = true;
};

[[nodiscard]] CoJUiBackDispatchPolicy BuildCoJUiBackDispatchPolicy(
    bool current_ui_available) noexcept;
[[nodiscard]] bool ShouldDispatchCoJNativeUiNavigation(
    bool pause_pressed, bool back_pressed,
    bool game_timer_valid, bool game_timer_frozen) noexcept;
[[nodiscard]] bool ShouldFallbackCoJUiBack(
    CoJCurrentUiResolution resolution) noexcept;

struct CoJUiPointerDispatchPolicy {
    bool dispatch_cursor = false;
    bool dispatch_process_mouse = false;
};

[[nodiscard]] CoJUiPointerDispatchPolicy BuildCoJUiPointerDispatchPolicy(
    bool menu_available,
    bool current_ui_available) noexcept;

struct CoJSnapTurnState {
    bool latched = false;

    // Return one CoJ yaw step (right stick +X -> negative/native right turn)
    // when the right stick crosses the engage
    // threshold. The stick must return near centre before another step can fire.
    [[nodiscard]] float Update(
        const cojvr::runtime::GameplayInputState& state) noexcept;
};

struct CoJLoadingUiInputResult {
    bool dispatch_select = false;
    bool suppress_fire = false;
    bool suppress_gameplay = false;
};

// Exact-game safety policy for GameUILoading::WaitForUserInput.  A Sense
// UI-select press may satisfy the frozen loading gate. While the game timer is
// frozen all gameplay input/body mutation is neutralized; the physical trigger
// remains neutralized until release so the same press cannot become a gameplay
// shot when TimerStart resumes the simulation.
class CoJLoadingUiInputGate final {
public:
    [[nodiscard]] CoJLoadingUiInputResult Update(
        bool timer_state_valid,
        bool timer_frozen,
        bool ui_select_pressed,
        bool fire_left,
        bool fire_right) noexcept;
    void Reset() noexcept;

private:
    bool fire_release_required_ = false;
};

// MainMenuModule can be transiently unavailable during startup/menu changes.
// Keep one physical select edge alive only while the trigger remains held so
// the exact Java UI route can be retried without generating extra selections.
class CoJUiSelectRetryState final {
public:
    void Observe(bool pressed_edge, bool select_held) noexcept;
    [[nodiscard]] bool ShouldDispatch(
        bool pointer_active,
        bool timer_frozen) const noexcept;
    void Complete(bool dispatched) noexcept;

private:
    bool pending_ = false;
    bool held_ = false;
};

// Exact Call of Juarez action IDs from Data/InputActions.def/InputSettings.
// Stick axes are decomposed into the game's directional action model while
// button semantics stay independent from the physical XR controller profile.
[[nodiscard]] std::array<CoJGameplayActionValue, 33> BuildCoJGameplayActionValues(
    const cojvr::runtime::GameplayInputState& state,
    float head_relative_move_yaw_degrees = 0.0F) noexcept;
[[nodiscard]] bool UseDirectAnalogCoJLocomotion(int action) noexcept;
[[nodiscard]] bool ShouldDispatchCoJGameplayAction(CoJInputDispatchPhase phase, int action) noexcept;
[[nodiscard]] cojvr::runtime::GameplayInputState MergeCoJGameplayInputPhase(
    const cojvr::runtime::GameplayInputState& previous,
    const cojvr::runtime::GameplayInputState& current, CoJInputDispatchPhase phase) noexcept;
[[nodiscard]] CoJGameplayTargetSelection BuildCoJGameplayTargetSelection(
    int action,
    int target_type,
    int target_count) noexcept;
[[nodiscard]] bool ShouldYieldCoJArmIkForNativeReload(
    bool observation_available,
    bool reloading) noexcept;

// Thin adapter over the Java 1.4 VM already owned by ChromeEngine3. It never
// creates or loads a second VM. All lookups fail closed when the current game
// state does not expose an unambiguous player being. Multiplayer discovery
// uses Session/NetPlayer; the exact single-player campaign fallback uses
// LawmanGame.sm_cActiveGameModule -> LawmanModuleSingle.GetMainPlayer().
enum class CoJSchofieldUnloadResult : std::int32_t {
    fault=-1, guard_declined=0, returned_to_reserve=1, reserve_full=2
};

class JavaPlayerBridge final {
public:
    void SetUiLanguage(CoJUiLanguage language) noexcept {
        ui_language_=language;
        hud_text_sample_tick_=gameplay_ui_sample_tick_=0;
        hud_text_player_generation_=gameplay_ui_player_generation_=0;
        hud_text_cache_={};gameplay_ui_cache_={};
        hud_text_sample_valid_=gameplay_ui_sample_valid_=false;
    }
    [[nodiscard]] bool TryGetActiveWhip(int hand, bool& active, std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryPublishTrackedWhip(int hand, const ElementWorldBasisTarget& socket,
        std::string* error=nullptr) noexcept;
    [[nodiscard]] bool ClearTrackedWhip(bool release=false, std::string* error=nullptr) noexcept;
    [[nodiscard]] bool VerifyTrackedWhip(bool& active, std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryApplyTrackedWeapon(
        int hand, cojvr::runtime::Vec3 wrist, cojvr::runtime::Vec3 grip,
        cojvr::runtime::Vec3 direction, cojvr::runtime::Vec3 up,
        JavaPlayerPosition& muzzle, std::string* error = nullptr,
        const ElementWorldBasisTarget* natural_hand = nullptr,
        ElementWorldBasisTarget* tracked_hand = nullptr) noexcept;
    [[nodiscard]] bool TryApplyIndependentHand(int hand,
        const ElementWorldBasisTarget& natural_hand, const ElementWorldBasisTarget& tracked_hand,
        std::string* error = nullptr, const runtime::FingerTrackingState* fingers = nullptr) noexcept;
    enum class FingerMapResult { not_requested, unavailable, native_rejected, pose_rejected, applied, transaction_failed };
    [[nodiscard]] FingerMapResult finger_map_result(int hand) const noexcept {
        return hand>=0&&hand<2?finger_map_results_[hand]:FingerMapResult::not_requested;
    }
    [[nodiscard]] bool TryCanAnimateEmptyHand(int hand) noexcept;
    [[nodiscard]] bool finger_animation_active(int hand) const noexcept {
        return hand>=0&&hand<2&&hand_overlays_[hand].frames.fingers_active();
    }
    [[nodiscard]] bool TryReadHandAttachment(int hand, ElementWorldBasisTarget& frame,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryReadFistContactGeometry(int hand,CoJFistContactGeometry& geometry,
        std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryReadReloadPinchAnchor(int hand,runtime::Vec3& world) noexcept;
    [[nodiscard]] bool TryReadReloadPinchFrame(int hand,ElementWorldBasisTarget& world,
        float* skin_gap_cm=nullptr,CoJReloadSkinMeshProximity* proximity=nullptr) noexcept;
    [[nodiscard]] bool TryReadReloadFingerObservation(int hand,CoJReloadFingerObservation& out) noexcept;
    [[nodiscard]] bool TryPrepareTrackedWeapon(int hand, cojvr::runtime::Vec3 socket,
        cojvr::runtime::Vec3 grip, cojvr::runtime::Vec3 direction, cojvr::runtime::Vec3 up,
        const ElementWorldBasisTarget& natural_hand, ElementWorldBasisTarget& tracked_hand,
        bool& unarmed_hand,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool ApplyPreparedTrackedWeapon(int hand, JavaPlayerPosition& muzzle,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TrackedWeaponVisualOnly(int hand) const noexcept;
    [[nodiscard]] bool BindPreparedLongGunSupport(const CoJLongGunSupportSnapshot& natural,
        const ElementWorldBasisTarget& mapped_support,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool VerifyTrackedWeapon(int hand, bool& active,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] std::uint32_t ObserveRevolverFlourishOwner(int hand,
        std::uint64_t player) noexcept;
    [[nodiscard]] std::optional<RevolverFlourishVisualMap> PrepareRevolverFlourish(
        int hand, RevolverFlourishPose pose) noexcept;
    [[nodiscard]] bool ApplyRevolverFlourish(int hand, const RevolverFlourishVisualMap& map) noexcept;
    [[nodiscard]] bool VerifyRevolverFlourish(int hand, const RevolverFlourishVisualMap& map) noexcept;
    [[nodiscard]] bool RestoreRevolverFlourishes() noexcept;
    [[nodiscard]] bool RestoreTrackedHands(std::string* error = nullptr) noexcept;
    [[nodiscard]] bool VerifyTrackedHand(int hand, bool& active, std::string* error = nullptr) noexcept;
    void OnVisualBodyOffsetRestored(cojvr::runtime::Vec3 removed_offset) noexcept;
    [[nodiscard]] bool RestoreTrackedWeapons(std::string* error = nullptr, int only_hand = -1) noexcept;
    [[nodiscard]] bool TryPublishWeaponRay(
        int hand, const JavaPlayerPosition& origin, const JavaPlayerPosition& direction,
        bool valid, std::string* error = nullptr) noexcept;
    void Reset() noexcept;
    [[nodiscard]] bool Refresh(std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetPosition(
        JavaPlayerPosition& position, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryObserveMovement(
        CoJMovementObservation& observation,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetMovementClock(
        float& game_time,
        float& game_time_delta,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TrySetPosition(
        const JavaPlayerPosition& position, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetMeshElement(
        std::int8_t bone, int& element, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetMeshElementByName(
        const char* name, int& element, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetMeshElementHidden(
        int element, bool& hidden, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TrySetMeshElementHidden(
        int element, bool hidden, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetBoneJointPosition(
        std::int8_t bone, JavaPlayerPosition& position, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetBoneDirection(
        std::int8_t bone, JavaPlayerPosition& direction, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetBonePerpendicular(
        std::int8_t bone, JavaPlayerPosition& direction, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetElementWorldBasis(
        int element,
        JavaPlayerPosition& position,
        JavaPlayerPosition& up,
        JavaPlayerPosition& forward,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TrySetElementWorldBasis(
        int element,
        const JavaPlayerPosition& up,
        const JavaPlayerPosition& forward,
        const JavaPlayerPosition& position,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryRotateElementWithChildren(
        int element,
        const JavaPlayerPosition& axis,
        float angle_degrees,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryRotateBone(
        std::int8_t bone,
        const JavaPlayerPosition& axis,
        float angle_degrees,
        bool update_hierarchy,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetActiveGameTimerFrozen(
        bool& frozen, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetActiveGamePresentationBlocked(
        bool& blocked, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetActiveGamePresentationOwner(
        CoJPresentationOwner& owner, std::string* error = nullptr) noexcept;
    [[nodiscard]] CoJUiLanguage GetUiLanguage() const noexcept { return ui_language_; }
    [[nodiscard]] bool TryObserveSubtitleState(
        CoJSubtitleRuntimeState& state, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryGetWeaponReloading(
        bool& reloading, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryObserveDynamiteTrace(CoJDynamiteTrace& trace) noexcept;
    [[nodiscard]] bool TryObserveDynamiteMotionOwner(std::uint64_t& owner,
        std::uint32_t* native_weapon_id = nullptr) noexcept;
    [[nodiscard]] bool TryObserveWeaponShotDiagnostics(
        int hand, CoJWeaponShotDiagnostics& state, std::string* error = nullptr) noexcept;
    // Read a measured firearm barrel, or the exact stable bow's native root
    // fallback (+Z) when it has no Barrel. Other missing barrels fail closed.
    [[nodiscard]] bool TryGetWeaponBarrel(
        int hand, JavaPlayerPosition& origin, JavaPlayerPosition& direction,
        std::string* error = nullptr,
        CoJWeaponAttackOrigins* attack_origins = nullptr,
        ElementWorldBasisTarget* barrel_frame = nullptr,
        void* expected_weapon = nullptr) noexcept;
    // Exact stable native hand owner; ActiveWeapon aliases gain no second map.
    [[nodiscard]] bool TryObserveBowAimOwner(int& hand,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryObserveBowDraw(bool mounted, CoJBowDrawNativeObservation& observation) noexcept;
    [[nodiscard]] bool TryPublishBowDrawHold(bool held, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryApplyUpperBodyTracking(
        float head_horizontal_offset_degrees,
        float spine_horizontal_offset_degrees,
        float head_vertical_offset_degrees,
        std::string* error = nullptr) noexcept;

    [[nodiscard]] bool TryObserveHudText(runtime::HudTextSnapshot& text) noexcept;
    [[nodiscard]] bool TryObserveMovieSubtitle(runtime::HudText& text) noexcept;
    [[nodiscard]] bool TryObserveGameplayUi(CoJGameplayUiSnapshot& ui) noexcept;
    [[nodiscard]] bool TryObserveFocusZoom(CoJFocusZoom& zoom) noexcept;
    [[nodiscard]] bool TryObserveLongGunSupport(CoJLongGunSupportSnapshot& observation) noexcept;
    [[nodiscard]] bool IsLongGunGripGuideOwnerCurrent(const CoJLongGunSupportSnapshot& expected) noexcept;
    [[nodiscard]] bool TryObserveLongGunFireOwnership(CoJLongGunFireRouting& routing) noexcept;
    // Retire candidate/attachment identity independently of the per-eye element
    // overlays. Failed JNI cleanup keeps its reference for a later retry.
    [[nodiscard]] bool ClearLongGunGripOwner(std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryObserveWinchesterReload(CoJWinchesterReloadSnapshot& observation) noexcept;
    [[nodiscard]] bool TryObserveIndexedReload(std::uint64_t native_context,
        CoJIndexedReloadSnapshot& observation) noexcept;
    [[nodiscard]] bool TryObserveMotionReloadOwner(CoJMotionReloadOwner& owner,
        CoJMotionReloadDiagnostic* diagnostic = nullptr) noexcept;
    [[nodiscard]] bool TryObserveNativeReloadFallback(CoJMotionReloadOwner* after_shot = nullptr) noexcept;
    [[nodiscard]] bool TryObserveReloadTrace(CoJReloadTraceSnapshot& trace,
        bool include_wait_probe = false, int selected_index = -1, int paired_hand=-1,
        bool read_schofield_cases=false) noexcept;
    [[nodiscard]] bool TryObserveDualSchofieldReloadOwner(int hand,bool recovery,
        CoJMotionReloadOwner& owner) noexcept;
    // Only the explicitly staged manual derivative has these exact helpers.
    void NoteManualReloadRequest() noexcept {
        manual_reload_owned_=true;
        manual_reload_request_pending_=true;
    }
    [[nodiscard]] bool HasLoadedManualReloadCapability(std::string* error=nullptr) noexcept;
    [[nodiscard]] bool HasLoadedSchofieldMotionCapability() const noexcept;
    [[nodiscard]] bool TryKeepManualReloadAlive(std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryOpenSchofield(int hand,bool& accepted,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryOpenDualSchofield(int hand,bool& accepted,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryPlayManualDryFire(int hand,bool& accepted,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryUnloadSchofield(CoJSchofieldUnloadResult& result,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryInsertSchofieldBundle(bool& accepted,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryInsertManualRound(bool& accepted,std::string* error=nullptr,
        int selected_index=-1) noexcept;
    [[nodiscard]] bool CancelManualReload(std::string* error=nullptr,bool wait_for_retirement=false) noexcept;
    [[nodiscard]] bool TryObserveNativeReloadRecoveryOwner(CoJMotionReloadOwner& owner,
        CoJMotionReloadDiagnostic* diagnostic = nullptr) noexcept;
    [[nodiscard]] bool TryObserveInteractionSelection(CoJInteractionSelection& selection) noexcept;
    // Exact-build/local game-owner call only, immediately before action 31.
    // Exact unit/indexed/clip profiles support manual tickets. The caller must
    // gate non-manual legacy pacing on single_round_supported, not SupportsManual.
    // Java consumes pending into its native-owned active ticket on admission.
    // Arm, immediately dispatch action31, then clear pending on either outcome.
    // Also clear on Square, failed gesture, context loss or local-owner release.
    // Observations never clear it; active survives until native completion.
    [[nodiscard]] bool TryArmSingleRoundReload(CoJMotionReloadOwner owner,
        std::string* error = nullptr) noexcept;
    // No owned pending publication is a successful no-op without JNI work.
    // Failed publication/cancellation remains owned until a null write succeeds.
    [[nodiscard]] bool ClearSingleRoundReload(std::string* error = nullptr) noexcept;
    // Read-only observed native frames (before any scoped weapon/hand writes) or
    // displayed overlay frames. Source is mandatory; never mix baselines.
    // Never admits a physical socket, changes a gate or owns ammunition.
    [[nodiscard]] bool TryObserveReloadGeometry(int hand, CoJReloadGeometrySnapshot& geometry,
        CoJReloadGeometrySource source, std::string* error = nullptr) noexcept;
    // One synchronous input-space prediction. Retains no overlay or JNI owner.
    [[nodiscard]] bool TryPreviewManualReloadMouths(const CoJReloadTraceSnapshot& native,
        runtime::Vec3 grip, runtime::Vec3 direction, runtime::Vec3 up,
        const ElementWorldBasisTarget& support_socket, CoJReloadMouthPreview& preview) noexcept;
    [[nodiscard]] bool TryObserveWinchesterLoadingGeometry(int hand, CoJWinchesterLoadingGeometry& geometry,
        CoJReloadGeometrySource source, std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryObserveWinchesterLoadingSample(CoJReloadGeometrySource source,
        std::uint64_t frame,std::uint64_t context,bool physical_cartridge,
        CoJWinchesterLoadingSample& out,std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryObserveRemingtonLoadingGeometry(int hand,CoJRemingtonLoadingGeometry& geometry,
        CoJReloadGeometrySource source,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryObserveRemingtonLoadingSample(int hand,CoJReloadGeometrySource source,
        std::uint64_t frame,std::uint64_t context,int retained_cartridge_index,bool physical_cartridge,
        CoJRemingtonLoadingSample& out,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryObserveMotionReloadWeaponClassName(int hand,
        const char*& class_name) noexcept;
    [[nodiscard]] bool TryObserveMounted(bool& mounted) noexcept;
    [[nodiscard]] bool TryObserveMountedMotion(CoJMountedMotionSnapshot& observation) noexcept;
    [[nodiscard]] bool TryObserveStationaryWeapon(CoJStationaryWeaponOwner& owner) noexcept;
    [[nodiscard]] bool TryObserveStationaryAim(CoJStationaryAimRay& ray,std::string* error=nullptr) noexcept;
    [[nodiscard]] bool TryDispatchStationaryAim(CoJStationaryWeaponOwner owner,runtime::Vec2 degrees,
        bool& dispatched,std::string* error=nullptr) noexcept;
    // Read-only life/carry/reload and stable idle/empty hand-state proof.
    // Caller additionally owns gameplay, duel, tracking and inventory admission.
    [[nodiscard]] bool TryObserveVirtualHolsterReady() noexcept;
    // Read-only exact local duel ownership (including native fade/init phases).
    // Observation failure is unknown ownership: callers must also yield yaw.
    [[nodiscard]] bool TryObserveDuel(bool& duel_active, std::string* error=nullptr) noexcept;
    // Call once at the normal pre-input boundary, with the original turn axes.
    // No global JNI references, retained Java input or gameplay-clock writes.
    [[nodiscard]] bool TryApplyDuelInput(const runtime::GameplayInputState& state,
        std::uint64_t monotonic_us,const runtime::Pose& right_aim,
        std::uint64_t pose_sequence,std::string* error=nullptr,CoJDuelTutorialSample* tutorial=nullptr) noexcept;
    [[nodiscard]] bool IsDuelTutorialOwnerCurrent(const CoJDuelTutorialSample& tutorial) noexcept;
    void InvalidateDuelInput() noexcept { duel_input_state_.Invalidate(); }
    [[nodiscard]] bool TryObserveNoShoot(int hand, CoJNoShootSnapshot& ui) noexcept;
    [[nodiscard]] bool TryObserveWhip(CoJWhipSnapshot& whip) noexcept;
    // Exact BeingTriggered.CheckTriggers cache. Only its local getter helpers
    // use this gaze ray; native look, ballistics, range and trigger rules remain
    // owned by the game. Context loss clears both nullable instance fields.
    [[nodiscard]] bool TryPublishInteractionRay(const JavaPlayerPosition& origin,
        const JavaPlayerPosition& direction, bool valid,
        std::string* error = nullptr) noexcept;
    // Rotate the exact PlayerBeing root through the same shipped route already
    // used by headset-validated snap turn. VR body yaw commits this only after
    // the stereo eye overlays have been restored for the current frame.
    [[nodiscard]] bool TryRotateHorizontally(
        float degrees,
        std::string* error = nullptr,
        CoJInputDispatchDiagnostic* diagnostic = nullptr) noexcept;
    // Feed semantic VR gameplay intent through the game's own configured
    // InputAction objects. This never synthesizes process-global keyboard or
    // mouse input; digital transitions and analog values are translated on
    // the game JVM thread using the active CoJ bindings.
    [[nodiscard]] bool TryApplyGameplayInput(
        const cojvr::runtime::GameplayInputState& state,
        std::string* error = nullptr,
        CoJInputDispatchPhase phase = CoJInputDispatchPhase::all,
        float head_relative_move_yaw_degrees = 0.0F,
        std::uint64_t monotonic_us = 0,
        const CoJInputDispatchTraceContext* trace = nullptr,
        CoJFirePresses* fire_presses = nullptr,
        std::uint64_t dynamite_motion_owner = 0) noexcept;
    [[nodiscard]] runtime::GameplayInputState AppliedGameplayCommands() const noexcept;
    // Route an intentional VR UI-select press through the currently visible
    // CoJ UI. GameUILoading owns an exact OnInputKey route for its exclusive
    // "press a key" gate; ordinary menus keep their Enter helper route.
    [[nodiscard]] bool TryDispatchUiSelectPress(
        bool require_loading_ui,
        bool* current_ui_is_loading = nullptr,
        std::string* error = nullptr,
        bool* paused_hint_dismissed = nullptr,
        CoJUiDispatchRoute* route = nullptr) noexcept;
    // Route a ray-trigger press through the same native mouse context used by
    // hover. Startup/loading and paused hints retain their dedicated shipped
    // input paths; ordinary menu roots dispatch native left mouse instead of
    // the keyboard/global Enter helper.
    [[nodiscard]] bool TryDispatchUiPointerSelectPress(
        bool require_loading_ui,
        CoJNativeUiMouseButtonDispatch dispatch_button,
        bool* current_ui_is_loading = nullptr,
        std::string* error = nullptr,
        bool* paused_hint_dismissed = nullptr,
        CoJUiDispatchRoute* route = nullptr) noexcept;
    [[nodiscard]] bool TryDispatchUiBackPress(
        std::string* error = nullptr,
        CoJUiDispatchRoute* route = nullptr) noexcept;
    // Original Escape consumer only while the verified native movie permits
    // skipping. Delivery is not proof that its fade/transition has completed.
    [[nodiscard]] bool TryDispatchMovieSkipPress(std::uint64_t expected_movie_epoch,
        CoJMovieSkipResult* result=nullptr) noexcept;
    // Deliver through the current UI's exact native sprite-tree mouse dispatcher
    // before moving its cursor sprite. A current UI requires that dispatcher;
    // cursor-only startup states remain distinguishable via input_consumed.
    // This is invoked from the game Present thread.
    [[nodiscard]] bool TryProcessUiPointer(
        float pixel_x,
        float pixel_y,
        std::string* error = nullptr,
        CoJNativeUiMouseDispatch dispatch_mouse = nullptr,
        bool* input_consumed = nullptr) noexcept;
    // Read-only existing global MenuMain admission; no GetUI/LoadUI or input.
    [[nodiscard]] bool TryObserveMainMenu(bool& active, std::string* error = nullptr,
        std::uint32_t* owner = nullptr) noexcept;
    [[nodiscard]] bool TryProcessNativeSettings(bool input_allowed,
        std::string* error = nullptr) noexcept;
    // Observe the current UI's native GetMousePos (X/Z mapped to X/Y), falling
    // back to cursor sprite position only when no current UI exists. Call on
    // the game thread; failure clears all output.
    [[nodiscard]] bool TryReadUiPointer(
        JavaPlayerPosition& position,
        std::string* error = nullptr,
        std::int32_t* ui_index = nullptr) noexcept;
    // Override the exact per-hand look direction consumed by
    // GetFireDirForWeapon. The game's next UpdateLookAndAimDirs pass naturally
    // replaces this value, so loss of VR input fails back to native aiming.
    [[nodiscard]] bool TrySetPerHandAimDirection(
        int hand,
        const JavaPlayerPosition& direction,
        std::string* error = nullptr) noexcept;
    // Hash-qualified WeaponHands only. Owner is an opaque native GetThisID;
    // endpoints are centimetres in the game world and live only during Attack.
    [[nodiscard]] bool TryObservePhysicalBoxing(bool& selected, std::uint32_t& owner,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryResolvePhysicalPunchNativeHand(std::uint32_t owner, int& native_hand,
        std::string* error = nullptr) noexcept;
    // False clears counters/valid but retains a successfully resolved identity
    // when only counters are unavailable. Owner/generation loss clears all.
    // Deltas require valid snapshots with matching owner, hand and generation.
    [[nodiscard]] bool TryObservePhysicalPunchDiagnostics(CoJPhysicalPunchDiagnostics& state,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryPhysicalPunch(int hand, std::uint32_t owner,
        const JavaPlayerPosition& start, const JavaPlayerPosition& end,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] bool TryPhysicalPunchPath(int hand,std::uint32_t owner,
        std::span<const JavaPlayerPosition> points,std::string* error=nullptr) noexcept;
    // Independent current world-space centimetre pairs, including static
    // contact-patch rays. No completed-stroke distance or continuity requirement.
    // Only attacked confirms native melee entry; it does not confirm damage.
    [[nodiscard]] CoJPunchContactResult TryPhysicalPunchContact(int hand,std::uint32_t owner,
        bool allow_attack,std::span<const std::array<JavaPlayerPosition,2>> segments,
        std::string* error=nullptr) noexcept;
    // Update the exact per-hand visualization origin consumed by
    // GetFireOriginVisualizationForWeapon -> GetFireOriginVisualizationForHand.
    // Verified weapon rays use the separate nullable shot-consumer cache.
    [[nodiscard]] bool TrySetPerHandAimOrigin(
        int hand,
        const JavaPlayerPosition& origin,
        std::string* error = nullptr) noexcept;
    [[nodiscard]] float last_turn_degrees() const noexcept {
        return last_turn_degrees_;
    }
    [[nodiscard]] bool last_analog_transaction_applied() const noexcept {
        return last_analog_transaction_applied_;
    }
    // Detach the current thread from the JVM if it was attached by this bridge.
    // Should be called when a thread that used JNI operations is about to exit.
    void DetachCurrentThread() noexcept;

    // Cached state only: failure telemetry must not make new JNI calls.
    [[nodiscard]] CoJJniDiagnosticState jni_diagnostic_state() const noexcept;
    void SetDetailedExceptionDiagnostics(bool enabled) noexcept {
        detailed_exception_diagnostics_ = enabled;
    }

    [[nodiscard]] bool player_available() const noexcept { return being_ != nullptr; }
    [[nodiscard]] std::uint64_t being_generation() const noexcept { return being_generation_; }
    // Read-only identity check against the active campaign module. Does not
    // replace the cached player, even while a body restore lease is retained.
    [[nodiscard]] bool MatchesActiveCampaignBeing(std::uint64_t generation) noexcept;
    // Game-thread camera/body transactions retain this bridge's actor GlobalRef.
    // Replacement/clear/reset are quarantined until every verified restore releases.
    [[nodiscard]] bool RetainBodyRestoreOwner(std::uint64_t generation) noexcept;
    [[nodiscard]] bool ReleaseBodyRestoreOwner(std::uint64_t generation) noexcept;
    [[nodiscard]] bool single_player_fallback_used() const noexcept {
        return single_player_fallback_used_;
    }
    [[nodiscard]] bool campaign_module_fallback_used() const noexcept {
        return campaign_module_fallback_used_;
    }

private:
    [[nodiscard]] void* Environment(std::string* error) noexcept;
    [[nodiscard]] bool EnsureVm(std::string* error) noexcept;
    [[nodiscard]] bool EnsureSession(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureCampaignAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] void* ReadCampaignBeing(void* env, std::string* error) noexcept;
    [[nodiscard]] bool TryResolveCampaignBeing(void* env, std::string* error) noexcept;
    [[nodiscard]] bool ResolveBeingMethods(
        void* env, void* local_being, std::string* error) noexcept;
    [[nodiscard]] bool EnsureBodyRotationAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureBoneReadAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureElementWorldReadAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureElementWorldBasisAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureElementRotationAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureBoneRotationAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureElementVisibilityAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureAimAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureGameplayInputAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureMovementObservationAccess(
        void* env, std::string* error) noexcept;
    [[nodiscard]] bool EnsureVectorAccess(void* env, std::string* error) noexcept;
    [[nodiscard]] CoJCurrentUiResolution TryResolveCurrentGameUi(
        void* env,
        void*& ui,
        CoJUiDispatchRoute& route,
        std::string* error,
        bool load_if_missing = true) noexcept;
    [[nodiscard]] bool TryResolveMenuForUiRoute(
        void* env,
        CoJUiDispatchRoute route,
        void*& menu,
        std::string* error,
        CoJCurrentUiResolution* resolution = nullptr) noexcept;
    // On success the caller owns the returned JNI local reference.
    [[nodiscard]] bool TryResolveUiCursor(
        void* env, void*& cursor, std::string* error,
        bool fail_on_menu_error = false,
        std::int32_t* ui_index = nullptr) noexcept;
    [[nodiscard]] bool TryDispatchIntroSkip(
        void* env,
        std::string* error) noexcept;
    [[nodiscard]] bool TryDismissPausedHint(
        void* env, bool& dismissed, std::string* error) noexcept;
    [[nodiscard]] bool TryDispatchMissionEndKey(
        void* env, bool back, bool& handled, std::string* error) noexcept;
    [[nodiscard]] bool ReadVector(
        void* env, void* vector, JavaPlayerPosition& value, std::string* error) noexcept;
    [[nodiscard]] bool WriteVector(
        void* env, void* vector, const JavaPlayerPosition& value, std::string* error) noexcept;
    [[nodiscard]] bool ClearException(void* env, std::string* error, const char* stage) noexcept;
    void ClearBeing(void* env) noexcept;
    void ClearDynamiteMotionOwner(void* env) noexcept;
    [[nodiscard]] bool DynamiteMotionTargetMatches(void* env, void* targets) noexcept;
    [[nodiscard]] bool ClearSingleRoundReloadField(void* env, std::string* error) noexcept;
    bool single_round_reload_pending_ = false;
    bool manual_reload_owned_ = false;
    bool manual_reload_request_pending_ = false;
    // The retained player's Java class is immutable for that object's lifetime.
    // ClearBeing retires this proof before its global handle can be reused.
    struct {
        void* vm=nullptr;
        void* player=nullptr;
        std::uint64_t generation=0;
        bool checked=false, available=false, schofield_motion=false;
    } manual_reload_capability_;
    bool manual_reload_retirement_pending_ = false;
    [[nodiscard]] bool CallManualReloadBoolean(const char* name,bool& result,std::string* error,
        int selected_index=-1) noexcept;
    [[nodiscard]] bool CallManualReloadHelper(const char* name,std::int32_t& result,std::string* error,
        int selected_index,bool returns_int) noexcept;

    [[nodiscard]] bool ReadObjectElementFrame(
        void* object, int element, JavaPlayerPosition& position,
        JavaPlayerPosition& up, JavaPlayerPosition& forward, std::string* error,
        bool require_rigid_source = false) noexcept;
    [[nodiscard]] bool WriteObjectElementFrame(
        void* object, int element, const JavaPlayerPosition& up,
        const JavaPlayerPosition& forward, const JavaPlayerPosition& position,
        std::string* error) noexcept;
    struct WeaponOverlay {
        void* weapon = nullptr;
        std::vector<ElementWorldBasisTarget> natural;
        std::vector<ElementWorldBasisTarget> targets;
        TrackedWeaponFramePlan plan{};
        bool flourish_applied = false;
        std::vector<ElementWorldBasisTarget> flourish_preimage;
        JavaPlayerPosition actor_at_capture{};
        int barrel_element = -1;
        // Nonnegative only for the qualified exact-bow root fallback. Retain
        // its authored holder identity alongside the captured Java object.
        int bow_holder_element = -1;
        int bible_holder_element = -1;
        CoJLongGunSupportSnapshot long_gun_owner{};
        ElementWorldBasisTarget long_gun_support{};
        std::uint64_t long_gun_generation=0;
        bool active = false;
        bool applied = false;
    };
    bool ValidateTrackedBowOwner(int hand, std::string* error) noexcept;
    bool WriteRevolverFlourishFrames(int hand, const RevolverFlourishVisualMap* map) noexcept;
    bool VerifyRevolverFlourishFrames(int hand, const RevolverFlourishVisualMap* map) noexcept;
    int ReadHeldBibleMount(int hand,void* expected) noexcept;
    bool ValidateTrackedLongGunOwner(int hand,bool mapped_support,std::string* error) noexcept;
    bool CaptureTrackedWeapon(int hand, cojvr::runtime::Vec3 wrist, cojvr::runtime::Vec3 grip,
        cojvr::runtime::Vec3 direction, cojvr::runtime::Vec3 up, std::string* error,
        const ElementWorldBasisTarget* natural_hand, ElementWorldBasisTarget* tracked_hand,
        bool* unarmed_hand = nullptr) noexcept;
    std::array<WeaponOverlay, 2> weapon_overlays_{};
    void* long_gun_grip_owner_=nullptr;
    std::uint64_t long_gun_grip_generation_=0,long_gun_grip_epoch_=0,long_gun_grip_serial_=0;
    std::array<void*, 8> weapon_ray_fields_{};
    void* bow_draw_hold_field_=nullptr;
    bool bow_draw_hold_published_=false;
    void* tracked_whip_ = nullptr;
    std::array<void*,3> whip_fields_{};
    std::array<void*,3> whip_vectors_{};
    ElementWorldBasisTarget whip_frame_{};
    [[nodiscard]] bool ReadOwnedWhip(void* env, int hand, void*& whip, std::string* error) noexcept;
    bool weapon_overlay_faulted_ = false;
    [[nodiscard]] bool TryCanAnimateLongGunSupportHand(int hand) noexcept;
    struct HandOverlay {
        void* object = nullptr;
        CoJHandOverlay frames{};
    };
    struct HandIoContext { JavaPlayerBridge* bridge; void* object; std::string* error; };
    static bool ReadHandFrame(void*, int, ElementWorldBasisTarget&) noexcept;
    [[nodiscard]] bool ReadIndependentHandFrames(int hand,CoJHandFrames& frames,
        std::string* error,bool require_rigid=false) noexcept;
    static bool WriteHandFrame(void*, int, const ElementWorldBasisTarget&) noexcept;
    std::array<HandOverlay, 2> hand_overlays_{};
    std::array<FingerMapResult, 2> finger_map_results_{};
    std::array<std::array<int,20>,2> independent_hand_elements_{};
    std::uint64_t independent_hand_generation_ = 0;
    std::uint64_t fist_skin_generation_ = 0;
    int fist_skin_model_ = -1;
    void* independent_arms_object_ = nullptr;
    int independent_arms_element_ = -1;
    bool independent_arms_were_hidden_ = false;
    bool independent_hand_faulted_ = false;

    void* vm_ = nullptr;
    void* session_class_ = nullptr;
    void* session_local_player_field_ = nullptr;
    void* session_players_field_ = nullptr;
    void* vector_size_method_ = nullptr;
    void* vector_get_method_ = nullptr;
    void* net_player_being_field_ = nullptr;
    void* lawman_game_class_ = nullptr;
    void* lawman_module_single_class_ = nullptr;
    void* active_game_module_field_ = nullptr;
    void* is_timer_freezed_method_ = nullptr;
    void* being_ = nullptr;
    CoJMovieInputOwnerEpoch movie_input_owner_;
    void* movie_input_field_=nullptr;
    unsigned body_restore_owner_count_ = 0; // pelvis and the two diagnostic arms
    std::array<void*,2> interaction_ray_fields_{};
    void* get_mesh_element_method_ = nullptr;
    void* get_element_id_method_ = nullptr;
    void* hide_element_method_ = nullptr;
    void* unhide_element_method_ = nullptr;
    void* is_element_hidden_method_ = nullptr;
    void* get_bone_joint_method_ = nullptr;
    void* get_bone_direction_method_ = nullptr;
    void* get_bone_perpendicular_method_ = nullptr;
    void* get_element_position_method_ = nullptr;
    void* get_element_left_method_ = nullptr;
    void* get_element_up_method_ = nullptr;
    void* set_element_world_basis_method_ = nullptr;
    void* rotate_element_with_children_method_ = nullptr;
    void* bone_rotate_method_ = nullptr;
    void* get_position_vector_method_ = nullptr;
    void* set_position_method_ = nullptr;
    void* rotate_horizontally_method_ = nullptr;
    void* get_time_method_ = nullptr;
    void* get_time_delta_method_ = nullptr;
    void* get_forward_speed_method_ = nullptr;
    void* get_side_speed_method_ = nullptr;
    void* get_current_vertical_speed_method_ = nullptr;
    void* get_wanted_local_speed_method_ = nullptr;
    void* get_run_method_ = nullptr;
    void* can_run_method_ = nullptr;
    void* get_speed_state_method_ = nullptr;
    void* can_jump_method_ = nullptr;
    void* is_jumping_method_ = nullptr;
    void* get_jump_height_method_ = nullptr;
    void* get_stair_height_method_ = nullptr;
    void* get_ode_walk_state_method_ = nullptr;
    void* update_body_rotation_method_ = nullptr;
    void* current_head_vertical_field_ = nullptr;
    void* current_head_horizontal_field_ = nullptr;
    void* current_spine_vertical_field_ = nullptr;
    void* current_spine_horizontal_field_ = nullptr;
    void* vector_x_field_ = nullptr;
    void* vector_y_field_ = nullptr;
    void* vector_z_field_ = nullptr;
    void* vector_class_ = nullptr;
    void* vector_constructor_ = nullptr;
    void* input_controller_field_ = nullptr;
    void* controller_actions_field_ = nullptr;
    void* controller_targets_field_ = nullptr;
    void* controller_lock_apply_method_ = nullptr;
    void* controller_unlock_apply_method_ = nullptr;
    void* controller_apply_method_ = nullptr;
    void* input_settings_class_ = nullptr;
    void* input_target_type_method_ = nullptr;
    void* input_digital_class_ = nullptr;
    void* input_analog_class_ = nullptr;
    void* digital_device_field_ = nullptr;
    void* digital_button_field_ = nullptr;
    void* digital_translate_method_ = nullptr;
    void* analog_device_field_ = nullptr;
    void* analog_axis_field_ = nullptr;
    void* analog_axis_sign_field_ = nullptr;
    void* analog_translate_method_ = nullptr;
    void* input_target_item_target_field_ = nullptr;
    void* input_target_item_next_field_ = nullptr;
    void* input_target_can_execute_method_ = nullptr;
    void* game_object_class_ = nullptr;
    void* game_object_controller_input_method_ = nullptr;
    void* look_dir_for_hand_field_ = nullptr;
    void* aim_from_point_field_ = nullptr;
    void* is_weapon_reloading_method_ = nullptr;
    bool bone_read_lookup_attempted_ = false;
    bool element_world_read_lookup_attempted_ = false;
    bool element_world_basis_lookup_attempted_ = false;
    bool element_rotation_lookup_attempted_ = false;
    bool bone_rotation_lookup_attempted_ = false;
    bool element_visibility_lookup_attempted_ = false;
    bool aim_lookup_attempted_ = false;
    bool weapon_reload_lookup_attempted_ = false;
    bool body_rotation_lookup_attempted_ = false;
    bool movement_observation_lookup_attempted_ = false;
    bool single_player_fallback_used_ = false;
    bool campaign_module_fallback_used_ = false;
    bool jni_environment_observed_ = false;
    bool detailed_exception_diagnostics_ = false;
    std::uint64_t being_generation_ = 0;
    CoJUiLanguage ui_language_=CoJUiLanguage::english;
    runtime::HudTextSnapshot hud_text_cache_{};
    std::uint64_t hud_text_player_generation_ = 0;
    std::uint64_t hud_text_sample_tick_ = 0;
    bool hud_text_sample_valid_ = false;
    CoJGameplayUiSnapshot gameplay_ui_cache_{};
    std::uint64_t gameplay_ui_player_generation_ = 0;
    std::uint64_t gameplay_ui_sample_tick_ = 0;
    bool gameplay_ui_sample_valid_ = false;
    cojvr::runtime::GameplayInputState last_gameplay_input_{};
    std::array<float,33> last_gameplay_action_values_{};
    void* dynamite_motion_weapon_ = nullptr; // Weak JNI reference.
    std::uint64_t dynamite_motion_serial_ = 0, dynamite_motion_player_ = 0;
    std::uint32_t dynamite_motion_native_weapon_id_ = 0;
    std::uint64_t dynamite_motion_release_player_ = 0;
    bool gameplay_input_applied_ = false;
    bool gameplay_analog_state_uncertain_ = false;
    runtime::GameplayTurnState turn_state_{};
    CoJTurnDispatchObserver turn_dispatch_observer_{};
    std::uint64_t input_trace_previous_us_ = 0;
    std::uint32_t input_trace_records_ = 0;
    bool input_trace_enabled_ = false, input_trace_have_time_ = false, input_trace_emitting_ = false;
    NativeSettingsBridge native_settings_bridge_{};
    float last_turn_degrees_ = 0.0F;
    bool last_analog_transaction_applied_ = false;
    CoJDuelInputState duel_input_state_{};
};

} // namespace cojvr::games::call_of_juarez
