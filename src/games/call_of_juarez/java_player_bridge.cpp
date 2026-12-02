#include "games/call_of_juarez/java_player_bridge.hpp"
#include "games/call_of_juarez/reload_cartridge_appearance.hpp"
#include "games/call_of_juarez/long_gun_fire.hpp"
#include "games/call_of_juarez/revolver_profile.hpp"
#include "games/call_of_juarez/hud_text_reader.hpp"
#include "games/call_of_juarez/presentation_owner.hpp"
#include "games/call_of_juarez/movie_skip.hpp"
#include "games/call_of_juarez/reload_pinch_pose.hpp"
#include "games/call_of_juarez/winchester_loading_probe.hpp"
#include "games/call_of_juarez/remington_loading_probe.hpp"
#include "games/call_of_juarez/reload_mouth_preview.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <chrono>
#include <optional>
#include <string_view>
#include <type_traits>

namespace cojvr::games::call_of_juarez {
namespace {

constexpr std::int32_t kJniOk = 0;
constexpr std::int32_t kJniDetached = -2;
constexpr std::int32_t kJniVersion14 = 0x00010004;

// JNI 1.4 function-table indices. The shipped JRE is Java 1.4.2_10, and these
// entries are part of the stable JNI ABI. Keeping the small subset here avoids
// taking a build-time dependency on a system JDK that the game never required.
constexpr std::size_t kFindClass = 6;
constexpr std::size_t kExceptionOccurred = 15;
constexpr std::size_t kExceptionClear = 17;
constexpr std::size_t kNewGlobalRef = 21;
constexpr std::size_t kDeleteGlobalRef = 22;
constexpr std::size_t kDeleteLocalRef = 23;
constexpr std::size_t kIsSameObject = 24;
constexpr std::size_t kNewObjectA = 30;
constexpr std::size_t kGetObjectClass = 31;
constexpr std::size_t kIsInstanceOf = 32;
constexpr std::size_t kGetMethodId = 33;
constexpr std::size_t kCallObjectMethodA = 36;
constexpr std::size_t kCallBooleanMethodA = 39;
constexpr std::size_t kCallIntMethodA = 51;
constexpr std::size_t kCallFloatMethodA = 57;
constexpr std::size_t kCallVoidMethodA = 63;
constexpr std::size_t kGetFieldId = 94;
constexpr std::size_t kGetObjectField = 95;
constexpr std::size_t kGetBooleanField = 96;
constexpr std::size_t kGetIntField = 100;
constexpr std::size_t kGetFloatField = 102;
constexpr std::size_t kSetFloatField = 111;
constexpr std::size_t kSetObjectField = 104;
constexpr std::size_t kGetStaticMethodId = 113;
constexpr std::size_t kCallStaticIntMethodA = 131;
constexpr std::size_t kGetStaticFieldId = 144;
constexpr std::size_t kGetStaticObjectField = 145;
constexpr std::size_t kGetStaticIntField = 150;
constexpr std::size_t kNewStringUtf = 167;
constexpr std::size_t kGetStringUtfChars = 169;
constexpr std::size_t kReleaseStringUtfChars = 170;
constexpr std::size_t kGetArrayLength = 171;
constexpr std::size_t kGetObjectArrayElement = 173;
constexpr std::size_t kNewWeakGlobalRef = 226;
constexpr std::size_t kDeleteWeakGlobalRef = 227;

constexpr std::size_t kVmAttachCurrentThreadAsDaemon = 7;
constexpr std::size_t kVmGetEnv = 6;
constexpr std::size_t kVmDetachCurrentThread = 5;

#if defined(_WIN32)
#define COJVR_JNICALL __stdcall
#else
#define COJVR_JNICALL
#endif

// Thread-local flag to track if this thread was attached by the bridge.
static thread_local bool g_jni_thread_attached = false;

union JValue {
    std::uint8_t z;
    std::int8_t b;
    std::uint16_t c;
    std::int16_t s;
    std::int32_t i;
    std::int64_t j;
    float f;
    double d;
    void* l;
};

static_assert(sizeof(JValue) == 8);

template <typename Function>
Function EnvFunction(void* env, const std::size_t index) noexcept {
    if (!env) return nullptr;
    auto*** holder = reinterpret_cast<void***>(env);
    if (!holder || !*holder) return nullptr;
    return reinterpret_cast<Function>((*holder)[index]);
}

template <typename Function>
Function VmFunction(void* vm, const std::size_t index) noexcept {
    if (!vm) return nullptr;
    auto*** holder = reinterpret_cast<void***>(vm);
    if (!holder || !*holder) return nullptr;
    return reinterpret_cast<Function>((*holder)[index]);
}

using GetCreatedJavaVmsFn = std::int32_t(COJVR_JNICALL*)(void**, std::int32_t, std::int32_t*);
using GetEnvFn = std::int32_t(COJVR_JNICALL*)(void*, void**, std::int32_t);
using AttachCurrentThreadFn = std::int32_t(COJVR_JNICALL*)(void*, void**, void*);
using DetachCurrentThreadFn = std::int32_t(COJVR_JNICALL*)(void*);
using FindClassFn = void*(COJVR_JNICALL*)(void*, const char*);
using ExceptionOccurredFn = void*(COJVR_JNICALL*)(void*);
using ExceptionClearFn = void(COJVR_JNICALL*)(void*);
using NewGlobalRefFn = void*(COJVR_JNICALL*)(void*, void*);
using DeleteGlobalRefFn = void(COJVR_JNICALL*)(void*, void*);
using DeleteLocalRefFn = void(COJVR_JNICALL*)(void*, void*);
using IsSameObjectFn = std::uint8_t(COJVR_JNICALL*)(void*, void*, void*);
using NewObjectAFn = void*(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using NewObjectArrayFn = void*(COJVR_JNICALL*)(void*,std::int32_t,void*,void*);
using SetObjectArrayElementFn = void(COJVR_JNICALL*)(void*,void*,std::int32_t,void*);
using GetObjectClassFn = void*(COJVR_JNICALL*)(void*, void*);
using IsInstanceOfFn = std::uint8_t(COJVR_JNICALL*)(void*, void*, void*);
using GetMethodIdFn = void*(COJVR_JNICALL*)(void*, void*, const char*, const char*);
using CallObjectMethodAFn = void*(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using CallBooleanMethodAFn = std::uint8_t(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using CallIntMethodAFn = std::int32_t(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using CallFloatMethodAFn = float(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using CallVoidMethodAFn = void(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using GetFieldIdFn = void*(COJVR_JNICALL*)(void*, void*, const char*, const char*);
using GetObjectFieldFn = void*(COJVR_JNICALL*)(void*, void*, void*);
using GetBooleanFieldFn = std::uint8_t(COJVR_JNICALL*)(void*, void*, void*);
using GetIntFieldFn = std::int32_t(COJVR_JNICALL*)(void*, void*, void*);
using GetFloatFieldFn = float(COJVR_JNICALL*)(void*, void*, void*);
using SetFloatFieldFn = void(COJVR_JNICALL*)(void*, void*, void*, float);
using SetObjectFieldFn = void(COJVR_JNICALL*)(void*, void*, void*, void*);
using GetStaticMethodIdFn = void*(COJVR_JNICALL*)(void*, void*, const char*, const char*);
using CallStaticIntMethodAFn =
    std::int32_t(COJVR_JNICALL*)(void*, void*, void*, const JValue*);
using GetStaticFieldIdFn = void*(COJVR_JNICALL*)(void*, void*, const char*, const char*);
using GetStaticObjectFieldFn = void*(COJVR_JNICALL*)(void*, void*, void*);
using GetStaticIntFieldFn = std::int32_t(COJVR_JNICALL*)(void*, void*, void*);
using NewStringUtfFn = void*(COJVR_JNICALL*)(void*, const char*);
using GetStringUtfCharsFn = const char*(COJVR_JNICALL*)(void*, void*, std::uint8_t*);
using ReleaseStringUtfCharsFn = void(COJVR_JNICALL*)(void*, void*, const char*);
using GetArrayLengthFn = std::int32_t(COJVR_JNICALL*)(void*, void*);
using GetObjectArrayElementFn = void*(COJVR_JNICALL*)(void*, void*, std::int32_t);

void SetError(std::string* error, const char* value) noexcept {
    if (!error) return;
    try {
        *error = value ? value : "";
    } catch (...) {
    }
}

void DeleteLocal(void* env, void* value) noexcept {
    if (!env || !value) return;
    if (const auto fn = EnvFunction<DeleteLocalRefFn>(env, kDeleteLocalRef)) fn(env, value);
}

std::string DescribeClearedJavaException(void* env, void* exception) noexcept {
    if (!env || !exception) return {};
    try {
        const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
        const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
        const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
        const auto get_chars = EnvFunction<GetStringUtfCharsFn>(env, kGetStringUtfChars);
        const auto release_chars =
            EnvFunction<ReleaseStringUtfCharsFn>(env, kReleaseStringUtfChars);
        const auto occurred = EnvFunction<ExceptionOccurredFn>(env, kExceptionOccurred);
        const auto clear = EnvFunction<ExceptionClearFn>(env, kExceptionClear);
        if (!get_class || !get_method || !call_object || !get_chars || !release_chars ||
            !occurred || !clear) {
            return {};
        }

        void* exception_class = get_class(env, exception);
        if (!exception_class || occurred(env)) {
            clear(env);
            DeleteLocal(env, exception_class);
            return {};
        }
        void* to_string = get_method(env, exception_class, "toString", "()Ljava/lang/String;");
        if (!to_string || occurred(env)) {
            clear(env);
            DeleteLocal(env, exception_class);
            return {};
        }
        void* text = call_object(env, exception, to_string, nullptr);
        if (!text || occurred(env)) {
            clear(env);
            DeleteLocal(env, text);
            DeleteLocal(env, exception_class);
            return {};
        }
        const char* chars = get_chars(env, text, nullptr);
        if (!chars || occurred(env)) {
            clear(env);
            if (chars) release_chars(env, text, chars);
            DeleteLocal(env, text);
            DeleteLocal(env, exception_class);
            return {};
        }
        std::string description(chars);
        release_chars(env, text, chars);
        DeleteLocal(env, text);
        DeleteLocal(env, exception_class);
        return description;
    } catch (...) {
        return {};
    }
}

} // namespace

const char* CoJMovementSpeedStateName(const int speed_state) noexcept {
    // EBeingSpeedStates uses bit 7 for the moving family and the low nibble
    // for Walk/Trot/Run/Sprint. Keep the raw value in telemetry as well.
    if ((speed_state & 0x80) == 0) return "other";
    switch (speed_state & 0x0F) {
    case 0: return "walk";
    case 1: return "trot";
    case 2: return "run";
    case 3: return "sprint";
    default: return "other";
    }
}

bool CoJOdeWalkStateGrounded(const int ode_walk_state) noexcept {
    // Creature.CanSetJumpState and UpdateMoveState use bit 1 for the native
    // flying interval. Report its inverse as the exact-build grounded state;
    // the raw ODE state remains in every sample for auditability.
    return (ode_walk_state & 0x02) == 0;
}

const char* CoJUiDispatchRouteName(const CoJUiDispatchRoute route) noexcept {
    switch (route) {
    case CoJUiDispatchRoute::paused_hint:
        return "LawmanModule.m_GameMode.GetHintManager.DisableCurrentHint";
    case CoJUiDispatchRoute::global_menu:
        return "GameWithMenu.sm_cMenuModule.GetCurrentUI.Enter";
    case CoJUiDispatchRoute::active_game_menu:
        return "LawmanGame.sm_cActiveGameModule.cMenu.GetCurrentUI.Enter";
    case CoJUiDispatchRoute::active_game_module:
        return "LawmanGame.sm_cActiveGameModule.OnInputKey";
    case CoJUiDispatchRoute::loading_ui:
        return "GameUILoading.OnInputKey";
    case CoJUiDispatchRoute::intro_skip:
        return "GameWithMenu.sm_cIntroModule.OnInputKey";
    default: return "none";
    }
}

const char* CoJUiBackDispatchRouteName(const CoJUiDispatchRoute route) noexcept {
    switch (route) {
    case CoJUiDispatchRoute::global_menu:
        return "GameWithMenu.sm_cMenuModule.GetCurrentUI.CallOnInputKeyGlobal(Escape)";
    case CoJUiDispatchRoute::active_game_menu:
        return "LawmanGame.sm_cActiveGameModule.cMenu.GetCurrentUI.CallOnInputKeyGlobal(Escape)";
    case CoJUiDispatchRoute::active_game_module:
        return "LawmanGame.sm_cActiveGameModule.OnInputKey(Escape)";
    default: return "none";
    }
}

bool ShouldDispatchCoJNativeUiNavigation(
    const bool pause_pressed, const bool back_pressed,
    const bool game_timer_valid, const bool game_timer_frozen) noexcept {
    return pause_pressed || (back_pressed && game_timer_valid && game_timer_frozen);
}

CoJUiBackDispatchPolicy BuildCoJUiBackDispatchPolicy(
    const bool current_ui_available) noexcept {
    (void)current_ui_available;
    return {
        .dispatch = true,
        .key_code = 1,
        .press = true,
        .release = true,
    };
}

bool ShouldFallbackCoJUiBack(const CoJCurrentUiResolution resolution) noexcept {
    return resolution == CoJCurrentUiResolution::unavailable;
}

CoJUiPointerDispatchPolicy BuildCoJUiPointerDispatchPolicy(
    const bool menu_available,
    const bool current_ui_available) noexcept {
    return {
        .dispatch_cursor = menu_available,
        .dispatch_process_mouse = menu_available && current_ui_available,
    };
}

std::array<CoJGameplayActionValue, 33> BuildCoJGameplayActionValues(
    const cojvr::runtime::GameplayInputState& state,
    const float head_relative_move_yaw_degrees) noexcept {
    const auto positive = [](const float value) noexcept {
        return std::max(value, 0.0F);
    };
    const auto constrain_axis = [](const float value) noexcept {
        constexpr float kDeadZone = 0.04F;
        constexpr float kSaturation = 1.0F;
        const float clamped = std::clamp(value, -kSaturation, kSaturation);
        if (std::fabs(clamped) < kDeadZone) return 0.0F;
        const float denominator = kSaturation - kDeadZone;
        return clamped > 0.0F
            ? (clamped - kDeadZone) / denominator
            : (clamped + kDeadZone) / denominator;
    };
    float move_x = 0.0F;
    float move_y = 0.0F;
    if (state.active && std::isfinite(state.move.x) && std::isfinite(state.move.y)) {
        // Shipped InputAnalog.ApplyConstraints uses one independent 0.04
        // deadzone per axis and a 1.0 saturation, then linearly remaps the
        // surviving range. Reproduce that exact shaping before dispatching the
        // directional action magnitude through CallOnInputGameController.
        move_x = constrain_axis(state.move.x);
        move_y = constrain_axis(state.move.y);
    }
    // Shape the controller axes in their own frame. Shaping after gaze rotation
    // drops small lateral components and introduces an angular deadzone during
    // careful movement. Rotating the shaped vector preserves its magnitude.
    const auto directed_move = RotateCoJMoveForHeadRelativeYaw(
        {move_x, move_y}, head_relative_move_yaw_degrees);
    const float axis_limit = std::max({1.0F, std::fabs(directed_move.x), std::fabs(directed_move.y)});
    move_x = directed_move.x / axis_limit;
    move_y = directed_move.y / axis_limit;
    return {{
        // Horizontal turn is consumed by the time-based native yaw path below.
        // Keep both native analog actions neutral so mouse sensitivity cannot
        // apply a second rotation on top of the owned smooth turn.
        {2, 0.0F},
        {3, 0.0F},
        {4, positive(move_y)},
        {5, positive(-move_y)},
        {6, positive(move_x)},
        {7, positive(-move_x)},
        // PlayerController.ExecuteInput converts action 9 to Attack(1/left)
        // and action 10 to Attack(0/right). Action IDs are not hand indices.
        {9, state.active && state.fire_left ? 1.0F : 0.0F},
        {10, state.active && state.fire_right ? 1.0F : 0.0F},
        {11, state.active && state.jump ? 1.0F : 0.0F},
        {12, state.active && state.lean_left ? 1.0F : 0.0F},
        {13, state.active && state.lean_right ? 1.0F : 0.0F},
        {14, state.active && state.walk ? 1.0F : 0.0F},
        {16, state.active && state.crouch ? 1.0F : 0.0F},
        {18, state.active && state.run ? 1.0F : 0.0F},
        {20, state.active && state.alternate_fire ? 1.0F : 0.0F},
        {21, state.active && state.equipment_select[2] ? 1.0F : 0.0F},
        {22, state.active && state.equipment_select[1] ? 1.0F : 0.0F},
        {23, state.active && state.equipment_select[0] ? 1.0F : 0.0F},
        {24, state.active && state.equipment_select[3] ? 1.0F : 0.0F},
        {25, state.active && state.equipment_select[4] ? 1.0F : 0.0F},
        {26, state.active && state.equipment_select[5] ? 1.0F : 0.0F},
        {27, state.active && state.discard_weapon ? 1.0F : 0.0F},
        {29, state.active && state.hands ? 1.0F : 0.0F},
        {30, state.active && state.interact ? 1.0F : 0.0F},
        {31, state.active && state.reload ? 1.0F : 0.0F},
        {32, state.active && state.objectives ? 1.0F : 0.0F},
        {33, state.active && state.logs ? 1.0F : 0.0F},
        {34, state.active && state.quick_load ? 1.0F : 0.0F},
        {35, state.active && state.quick_save ? 1.0F : 0.0F},
        {39, state.active && state.kick ? 1.0F : 0.0F},
        {40, state.active && state.focus ? 1.0F : 0.0F},
        {46, state.active && state.weapon_next ? 1.0F : 0.0F},
        {47, state.active && state.weapon_previous ? 1.0F : 0.0F},
    }};
}

bool UseDirectAnalogCoJLocomotion(const int action) noexcept {
    return action >= 4 && action <= 7;
}

bool ShouldDispatchCoJGameplayAction(const CoJInputDispatchPhase phase, const int action) noexcept {
    const bool fire=action==9 || action==10;
    const bool shoulder=action==18 || action==39;
    switch (phase) {
    case CoJInputDispatchPhase::all: return true;
    case CoJInputDispatchPhase::fire: return fire;
    case CoJInputDispatchPhase::non_fire: return !fire;
    case CoJInputDispatchPhase::pre_shoulder: return !fire && !shoulder;
    case CoJInputDispatchPhase::shoulder: return shoulder;
    }
    return false;
}

cojvr::runtime::GameplayInputState MergeCoJGameplayInputPhase(
    const cojvr::runtime::GameplayInputState& previous,
    const cojvr::runtime::GameplayInputState& current, const CoJInputDispatchPhase phase) noexcept {
    auto result=current.active ? current : runtime::GameplayInputState{};
    if (phase==CoJInputDispatchPhase::non_fire || phase==CoJInputDispatchPhase::pre_shoulder) {
        result.fire_left=previous.fire_left; result.fire_right=previous.fire_right;
        if (phase==CoJInputDispatchPhase::pre_shoulder) {
            result.run=previous.run; result.kick=previous.kick;
        }
    } else if (phase==CoJInputDispatchPhase::fire || phase==CoJInputDispatchPhase::shoulder) {
        const auto selected=result; result=previous;
        if (phase==CoJInputDispatchPhase::fire) {
            result.fire_left=selected.fire_left; result.fire_right=selected.fire_right;
        } else { result.run=selected.run; result.kick=selected.kick; }
    }
    result.active=current.active;
    // Preserve ownership of held values outside a partial release phase.
    for (const auto& value : BuildCoJGameplayActionValues(previous)) {
        if (!ShouldDispatchCoJGameplayAction(phase,value.action) && value.value!=0.0F) {
            result.active=true; break;
        }
    }
    return result;
}

bool CoJGameplayOwnerState::Update(const bool available, const bool mounted,
    const std::uint64_t generation) noexcept {
    if (!available || generation==0) {
        const bool changed=known_; known_=false; generation_=0; return changed;
    }
    const bool changed=!known_ || mounted_!=mounted || generation_!=generation;
    known_=true; mounted_=mounted; generation_=generation; return changed;
}

void CoJGameplayCommandQueue::CaptureAndMerge(runtime::GameplayInputState& input) noexcept {
    if (context_generation_!=input.input_context_generation) {
        pending_={}; objectives_pressed_=false; context_generation_=input.input_context_generation;
    }
    if (!input.active || input.weapon_radial) { pending_={}; objectives_pressed_=false; return; }
    if (!input.radial_available) {
        pending_.equipment_select={}; pending_.hands=pending_.discard_weapon=false;
        pending_.radial_confirmed=false; pending_.radial_highlight=-1;
    }
    if (input.radial_available && input.radial_confirmed) {
        pending_.radial_confirmed=true; pending_.radial_highlight=input.radial_highlight;
        for (std::size_t i=0;i<input.equipment_select.size();++i)
            pending_.equipment_select[i]|=input.equipment_select[i];
        pending_.hands|=input.hands; pending_.discard_weapon|=input.discard_weapon;
    }
    if (!input.objectives_event_available) pending_.objectives=false;
    pending_.objectives|=input.objectives_event_available && input.objectives && !objectives_pressed_;
    objectives_pressed_=input.objectives;
    for (std::size_t i=0;i<input.equipment_select.size();++i)
        input.equipment_select[i]|=pending_.equipment_select[i];
    input.hands|=pending_.hands; input.discard_weapon|=pending_.discard_weapon;
    input.objectives|=pending_.objectives;
    if (pending_.radial_confirmed) {
        input.radial_confirmed=true; input.radial_highlight=pending_.radial_highlight;
    }
}

void CoJGameplayCommandQueue::CaptureShoulder(runtime::GameplayInputState& input) noexcept {
    if (!input.active || input.weapon_radial || (input.digital_available & (1U<<9))==0) {
        pending_.kick=false; return;
    }
    pending_.kick|=input.kick; input.kick|=pending_.kick;
}

void CoJGameplayCommandQueue::PrepareDispatch(runtime::GameplayInputState& input,
    const runtime::GameplayInputState& applied, const bool shoulder_phase) noexcept {
    // A prior pulse may still be held after a failed release. Deliver neutral
    // first, then the queued new pulse; old held history is not its acknowledgement.
    if (shoulder_phase) {
        releasing_.kick=pending_.kick && input.kick && applied.kick;
        if (releasing_.kick) input.kick=false;
        return;
    }
    for (std::size_t i=0;i<input.equipment_select.size();++i) {
        releasing_.equipment_select[i]=pending_.equipment_select[i] &&
            input.equipment_select[i] && applied.equipment_select[i];
        if (releasing_.equipment_select[i]) input.equipment_select[i]=false;
    }
    releasing_.hands=pending_.hands && input.hands && applied.hands;
    releasing_.discard_weapon=pending_.discard_weapon && input.discard_weapon && applied.discard_weapon;
    releasing_.objectives=pending_.objectives && input.objectives && applied.objectives;
    if (releasing_.hands) input.hands=false;
    if (releasing_.discard_weapon) input.discard_weapon=false;
    if (releasing_.objectives) input.objectives=false;
}

void CoJGameplayCommandQueue::Acknowledge(const runtime::GameplayInputState& attempted,
    const runtime::GameplayInputState& delivered, const bool shoulder_phase) noexcept {
    if (!attempted.active || attempted.weapon_radial) { pending_={}; return; }
    if (shoulder_phase) {
        if (!releasing_.kick && (!attempted.kick || delivered.kick)) pending_.kick=false;
        return;
    }
    for (std::size_t i=0;i<attempted.equipment_select.size();++i)
        if (!releasing_.equipment_select[i] && (!attempted.equipment_select[i] || delivered.equipment_select[i]))
            pending_.equipment_select[i]=false;
    if (!releasing_.hands && (!attempted.hands || delivered.hands)) pending_.hands=false;
    if (!releasing_.discard_weapon && (!attempted.discard_weapon || delivered.discard_weapon)) pending_.discard_weapon=false;
    if (!releasing_.objectives && (!attempted.objectives || delivered.objectives)) pending_.objectives=false;
    bool equipment=pending_.hands || pending_.discard_weapon;
    for (const auto held:pending_.equipment_select) equipment|=held;
    if (!equipment) { pending_.radial_confirmed=false; pending_.radial_highlight=-1; }
}

runtime::GameplayInputState JavaPlayerBridge::AppliedGameplayCommands() const noexcept {
    const auto values=BuildCoJGameplayActionValues({});
    const auto pressed=[&](const int id) noexcept {
        for (std::size_t i=0;i<values.size();++i)
            if (values[i].action==id) return last_gameplay_action_values_[i]>.35F;
        return false;
    };
    runtime::GameplayInputState result{};
    constexpr int ids[]{23,22,21,24,25,26};
    for (std::size_t i=0;i<result.equipment_select.size();++i) result.equipment_select[i]=pressed(ids[i]);
    result.hands=pressed(29); result.discard_weapon=pressed(27);
    result.reload=pressed(31);
    result.objectives=pressed(32); result.kick=pressed(39); return result;
}

CoJGameplayTargetSelection BuildCoJGameplayTargetSelection(
    const int action,
    const int target_type,
    const int target_count) noexcept {
    return {
        .action = action,
        .index = target_type,
        .valid = action >= 0 && target_type >= 0 && target_type < target_count,
    };
}

bool ShouldYieldCoJArmIkForNativeReload(
    const bool observation_available,
    const bool reloading) noexcept {
    return observation_available && reloading;
}

float CoJSnapTurnState::Update(
    const cojvr::runtime::GameplayInputState& state) noexcept {
    constexpr float kEngageThreshold = 0.70F;
    constexpr float kReleaseThreshold = 0.35F;
    constexpr float kSnapDegrees = 45.0F;

    if (!state.active || !std::isfinite(state.turn.x)) {
        latched = false;
        return 0.0F;
    }
    const float turn_x = std::clamp(state.turn.x, -1.0F, 1.0F);
    if (std::fabs(turn_x) <= kReleaseThreshold) {
        latched = false;
        return 0.0F;
    }
    if (latched || std::fabs(turn_x) < kEngageThreshold) return 0.0F;
    latched = true;
    // CoJ's RotateHorizontally uses positive yaw for left. OpenVR stick X is
    // positive to the right; convert here, leaving neutral input/wheel axes alone.
    return turn_x > 0.0F ? -kSnapDegrees : kSnapDegrees;
}

CoJLoadingUiInputResult CoJLoadingUiInputGate::Update(
    const bool timer_state_valid,
    const bool timer_frozen,
    const bool ui_select_pressed,
    const bool fire_left,
    const bool fire_right) noexcept {
    CoJLoadingUiInputResult result{};
    const bool blocking_ui = timer_state_valid && timer_frozen;
    result.dispatch_select = blocking_ui && ui_select_pressed;
    result.suppress_fire = blocking_ui;
    result.suppress_gameplay = blocking_ui;
    if (result.dispatch_select) fire_release_required_ = true;
    if (fire_release_required_) {
        if (!fire_left && !fire_right) {
            fire_release_required_ = false;
        } else {
            result.suppress_fire = true;
        }
    }
    return result;
}

void CoJLoadingUiInputGate::Reset() noexcept { fire_release_required_ = false; }

bool JavaPlayerBridge::TryObservePhysicalBoxing(bool& selected,std::uint32_t& owner,std::string* error) noexcept {
    selected=false;owner=0;
    if(!being_)return false;
    void* env=Environment(error);
    if(!env||ClearException(env,error,"boxing observation entry exception"))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto boolean=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    if(!cls_fn||!method||!boolean||!integer)return false;
    void* cls=cls_fn(env,being_);
    if(ClearException(env,error,"boxing class unavailable")||!cls){DeleteLocal(env,cls);return false;}
    void* selected_method=method(env,cls,"IsBoxing","()Z");
    bool ok=!ClearException(env,error,"boxing selection method unavailable")&&selected_method;
    if(ok){selected=boolean(env,being_,selected_method,nullptr)!=0;
        ok=!ClearException(env,error,"boxing selection read failed");}
    // Unselected firearms keep their existing input route and need no helper.
    if(ok&&selected){
        void* ready=method(env,cls,"cojvrBoxingOwner","()I");
        ok=!ClearException(env,error,"physical boxing helper unavailable")&&ready;
        if(ok){const auto id=integer(env,being_,ready,nullptr);
            ok=!ClearException(env,error,"physical boxing owner read failed");
            if(ok&&IsCoJNativeObjectIdentity(static_cast<std::uint32_t>(id)))
                owner=static_cast<std::uint32_t>(id);}
    }
    DeleteLocal(env,cls);return ok;
}
bool JavaPlayerBridge::TryResolvePhysicalPunchNativeHand(const std::uint32_t owner,
    int& native_hand,std::string* error) noexcept {
    native_hand=-1;
    if(!being_||!IsCoJNativeObjectIdentity(owner))return false;
    void* const player=being_;
    const auto generation=being_generation_;
    void* env=Environment(error);
    if(!env||ClearException(env,error,"punch identity entry exception"))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    if(!cls_fn||!method||!integer)return false;
    void* cls=cls_fn(env,player);
    if(ClearException(env,error,"punch identity class unavailable")||!cls){DeleteLocal(env,cls);return false;}
    void* resolve=method(env,cls,"cojvrPhysicalPunchNativeHand","(I)I");
    bool ok=!ClearException(env,error,"punch identity helper unavailable")&&resolve;
    int observed=-1;
    if(ok){const JValue args[]{{.i=static_cast<std::int32_t>(owner)}};
        observed=integer(env,player,resolve,args);
        ok=!ClearException(env,error,"punch identity read failed")&&observed>=0&&observed<=1;}
    DeleteLocal(env,cls);
    ok=ok&&being_==player&&being_generation_==generation;
    if(ok)native_hand=observed;
    return ok;
}

bool JavaPlayerBridge::TryObservePhysicalPunchDiagnostics(CoJPhysicalPunchDiagnostics& state,
    std::string* error) noexcept {
    state={};
    void* const player=being_;
    const auto generation=being_generation_;
    bool selected=false;std::uint32_t owner=0;int hand=-1;
    if(!player||!TryObservePhysicalBoxing(selected,owner,error)||!selected||!owner||
        !TryResolvePhysicalPunchNativeHand(owner,hand,error)||being_!=player||being_generation_!=generation)return false;
    state.owner_id=owner;state.native_hand=hand;state.being_generation=generation;
    void* env=Environment(error);
    if(!env||ClearException(env,error,"punch diagnostic entry exception")){state={};return false;}
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto read=EnvFunction<GetIntFieldFn>(env,kGetIntField);
    if(!cls_fn||!method||!object||!integer){state={};return false;}
    void* cls=cls_fn(env,player);
    bool ok=!ClearException(env,error,"punch diagnostic player class unavailable")&&cls;
    void* actual=nullptr;
    if(ok){actual=method(env,cls,"GetActualWeapon","(I)LWeapon;");
        ok=!ClearException(env,error,"punch diagnostic actual weapon lookup failed")&&actual;}
    DeleteLocal(env,cls);cls=nullptr;
    void* weapon=nullptr;
    if(ok){const JValue args[]{{.i=hand}};weapon=object(env,player,actual,args);
        ok=!ClearException(env,error,"punch diagnostic actual weapon read failed")&&weapon;}
    if(ok){cls=cls_fn(env,weapon);ok=!ClearException(env,error,"punch diagnostic weapon class failed")&&cls;}
    if(ok){void* id=method(env,cls,"GetThisID","()I");
        ok=!ClearException(env,error,"punch diagnostic weapon identity lookup failed")&&id;
        if(ok){const int observed=integer(env,weapon,id,nullptr);
            ok=!ClearException(env,error,"punch diagnostic weapon identity read failed")&&
                IsCoJNativeObjectIdentity(static_cast<std::uint32_t>(observed))&&
                static_cast<std::uint32_t>(observed)==owner;}}
    const bool identity_verified=ok;
    int values[2]{};
    constexpr const char* names[]{"cojvrPhysicalMeleeEntries","cojvrPhysicalNativeHitCalls"};
    ok=ok&&field&&read;
    for(int i=0;ok&&i<2;++i){
        void* counter=field(env,cls,names[i],"I");
        ok=!ClearException(env,error,"punch diagnostic counter unavailable")&&counter;
        if(ok){values[i]=read(env,weapon,counter);
            ok=!ClearException(env,error,"punch diagnostic counter read failed");}
    }
    DeleteLocal(env,cls);DeleteLocal(env,weapon);
    int confirmed=-1;
    if(!identity_verified||!TryResolvePhysicalPunchNativeHand(owner,confirmed,error)||confirmed!=hand||
        being_!=player||being_generation_!=generation){state={};return false;}
    if(ok){state.melee_entries=values[0];state.hit_calls=values[1];state.valid=true;}
    return ok;
}

bool JavaPlayerBridge::TryPhysicalPunch(const int hand,const std::uint32_t owner,
    const JavaPlayerPosition& start,const JavaPlayerPosition& end,std::string* error) noexcept {
    const std::array<JavaPlayerPosition,2> points{start,end};
    return TryPhysicalPunchPath(hand,owner,points,error);
}
bool JavaPlayerBridge::TryPhysicalPunchPath(const int hand,const std::uint32_t owner,
    const std::span<const JavaPlayerPosition> points,std::string* error) noexcept {
    if(!being_||hand<0||hand>1||!IsCoJNativeObjectIdentity(owner)||points.size()<2||points.size()>64)return false;
    float length=0;
    for(std::size_t i=0;i<points.size();++i){
        const auto p=points[i];
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;
        if(i){const auto prev=points[i-1];const float dx=p.x-prev.x,dy=p.y-prev.y,dz=p.z-prev.z;
            const float d2=dx*dx+dy*dy+dz*dz;
            if(!std::isfinite(d2)||d2<.0001F||d2>625.F)return false;
            length+=std::sqrt(d2);if(length>80.F)return false;}
    }
    if(length<8.F)return false;
    void* env=Environment(error);
    if(!env||ClearException(env,error,"physical punch entry exception")||!EnsureVectorAccess(env,error))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto boolean=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto construct=EnvFunction<NewObjectAFn>(env,kNewObjectA);
    const auto array=EnvFunction<NewObjectArrayFn>(env,172);
    const auto element=EnvFunction<SetObjectArrayElementFn>(env,174);
    if(!cls_fn||!method||!boolean||!construct||!array||!element)return false;
    void* cls=cls_fn(env,being_);
    if(ClearException(env,error,"physical punch class unavailable")||!cls){DeleteLocal(env,cls);return false;}
    void* punch=method(env,cls,"cojvrPhysicalPunch","(II[[LVector;)Z");
    bool ok=!ClearException(env,error,"physical punch helper unavailable")&&punch;
    void* prototype=nullptr;void* row_class=nullptr;void* traces=nullptr;
    // Derive the component class from an array of the actual admitted Vector
    // class. FindClass("[LVector;") could resolve through another class loader.
    if(ok){prototype=array(env,2,vector_class_,nullptr);
        ok=!ClearException(env,error,"punch row prototype unavailable")&&prototype;}
    if(ok){row_class=cls_fn(env,prototype);
        ok=!ClearException(env,error,"punch row type unavailable")&&row_class;}
    if(ok){traces=array(env,static_cast<std::int32_t>(points.size()-1),row_class,nullptr);
        ok=!ClearException(env,error,"punch segment array unavailable")&&traces;}
    for(std::size_t i=1;ok&&i<points.size();++i){
        void* row=nullptr;
        if(i==1){row=prototype;prototype=nullptr;}else row=array(env,2,vector_class_,nullptr);
        ok=!ClearException(env,error,"punch row allocation failed")&&row;
        for(int slot=0;ok&&slot<2;++slot){
            void* v=construct(env,vector_class_,vector_constructor_,nullptr);
            ok=!ClearException(env,error,"punch point allocation failed")&&v;
            if(ok)ok=WriteVector(env,v,points[i-1+static_cast<std::size_t>(slot)],error);
            if(ok){element(env,row,slot,v);ok=!ClearException(env,error,"punch row publication failed");}
            DeleteLocal(env,v);
        }
        if(ok){element(env,traces,static_cast<std::int32_t>(i-1),row);
            ok=!ClearException(env,error,"punch segment publication failed");}
        DeleteLocal(env,row);
    }
    if(ok){const JValue args[]{{.i=hand},{.i=static_cast<std::int32_t>(owner)},{.l=traces}};
        const bool attempted=boolean(env,being_,punch,args)!=0;
        ok=!ClearException(env,error,"native physical punch failed")&&attempted;}
    DeleteLocal(env,traces);DeleteLocal(env,row_class);DeleteLocal(env,prototype);DeleteLocal(env,cls);
    return ok;
}

CoJPunchContactResult JavaPlayerBridge::TryPhysicalPunchContact(const int hand,
    const std::uint32_t owner,const bool allow_attack,
    const std::span<const std::array<JavaPlayerPosition,2>> segments,std::string* error) noexcept {
    constexpr auto unavailable=CoJPunchContactResult::unavailable;
    if(!being_||hand<0||hand>1||!IsCoJNativeObjectIdentity(owner)||segments.empty()||segments.size()>63)return unavailable;
    for(const auto& pair:segments){
        for(const auto& point:pair)if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z))return unavailable;
        const float dx=pair[1].x-pair[0].x,dy=pair[1].y-pair[0].y,dz=pair[1].z-pair[0].z;
        const float d2=dx*dx+dy*dy+dz*dz;
        if(!std::isfinite(d2)||d2>625.F)return unavailable;
    }
    void* const player=being_;const auto generation=being_generation_;
    void* env=Environment(error);
    if(!env||ClearException(env,error,"punch contact entry exception")||!EnsureVectorAccess(env,error))return unavailable;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto construct=EnvFunction<NewObjectAFn>(env,kNewObjectA);
    const auto array=EnvFunction<NewObjectArrayFn>(env,172);
    const auto element=EnvFunction<SetObjectArrayElementFn>(env,174);
    if(!cls_fn||!method||!integer||!construct||!array||!element)return unavailable;
    void* cls=cls_fn(env,player);
    if(ClearException(env,error,"punch contact class unavailable")||!cls){DeleteLocal(env,cls);return unavailable;}
    void* contact=method(env,cls,"cojvrPhysicalPunchContact","(IIZ[[LVector;)I");
    bool ok=!ClearException(env,error,"punch contact helper unavailable")&&contact;
    void* prototype=nullptr;void* row_class=nullptr;void* traces=nullptr;
    if(ok){prototype=array(env,2,vector_class_,nullptr);
        ok=!ClearException(env,error,"contact row prototype unavailable")&&prototype;}
    if(ok){row_class=cls_fn(env,prototype);
        ok=!ClearException(env,error,"contact row type unavailable")&&row_class;}
    if(ok){traces=array(env,static_cast<std::int32_t>(segments.size()),row_class,nullptr);
        ok=!ClearException(env,error,"contact segment array unavailable")&&traces;}
    for(std::size_t i=0;ok&&i<segments.size();++i){
        void* row=nullptr;
        if(i==0){row=prototype;prototype=nullptr;}else row=array(env,2,vector_class_,nullptr);
        ok=!ClearException(env,error,"contact row allocation failed")&&row;
        for(int slot=0;ok&&slot<2;++slot){
            void* vector=construct(env,vector_class_,vector_constructor_,nullptr);
            ok=!ClearException(env,error,"contact point allocation failed")&&vector;
            if(ok)ok=WriteVector(env,vector,segments[i][static_cast<std::size_t>(slot)],error);
            if(ok){element(env,row,slot,vector);ok=!ClearException(env,error,"contact row publication failed");}
            DeleteLocal(env,vector);
        }
        if(ok){element(env,traces,static_cast<std::int32_t>(i),row);
            ok=!ClearException(env,error,"contact segment publication failed");}
        DeleteLocal(env,row);
    }
    int result=-1;
    if(ok){const JValue args[]{{.i=hand},{.i=static_cast<std::int32_t>(owner)},
            {.z=static_cast<std::uint8_t>(allow_attack)},{.l=traces}};
        result=integer(env,player,contact,args);
        ok=!ClearException(env,error,"native punch contact failed")&&result>=-1&&result<=2;}
    DeleteLocal(env,traces);DeleteLocal(env,row_class);DeleteLocal(env,prototype);DeleteLocal(env,cls);
    if(!ok||being_!=player||being_generation_!=generation)return unavailable;
    return static_cast<CoJPunchContactResult>(result);
}

void CoJUiSelectRetryState::Observe(
    const bool pressed_edge,
    const bool select_held) noexcept {
    held_ = select_held;
    if (pressed_edge) pending_ = true;
    if (!held_) pending_ = false;
}

bool CoJUiSelectRetryState::ShouldDispatch(
    const bool pointer_active,
    const bool timer_frozen) const noexcept {
    return pending_ && held_ && (pointer_active || timer_frozen);
}

void CoJUiSelectRetryState::Complete(const bool dispatched) noexcept {
    if (dispatched) pending_ = false;
}

bool JavaPlayerBridge::EnsureVm(std::string* error) noexcept {
    if (vm_) return true;

    const HMODULE jvm = GetModuleHandleW(L"jvm.dll");
    if (!jvm) {
        SetError(error, "jvm.dll is not loaded");
        return false;
    }
    const auto get_created = reinterpret_cast<GetCreatedJavaVmsFn>(
        GetProcAddress(jvm, "JNI_GetCreatedJavaVMs"));
    if (!get_created) {
        SetError(error, "JNI_GetCreatedJavaVMs is unavailable");
        return false;
    }

    void* vm = nullptr;
    std::int32_t count = 0;
    if (get_created(&vm, 1, &count) != kJniOk || count != 1 || !vm) {
        SetError(error, "the game JVM is not available");
        return false;
    }
    vm_ = vm;
    return true;
}

bool JavaPlayerBridge::RetainBodyRestoreOwner(const std::uint64_t generation) noexcept {
    // Pelvis, lower-body pose and two independent arm transactions.
    if (!being_ || !generation || generation != being_generation_ || body_restore_owner_count_ >= 4)
        return false;
    ++body_restore_owner_count_;
    return true;
}

bool JavaPlayerBridge::ReleaseBodyRestoreOwner(const std::uint64_t generation) noexcept {
    if (!being_ || !generation || generation != being_generation_ || !body_restore_owner_count_)
        return false;
    --body_restore_owner_count_;
    return true;
}

void JavaPlayerBridge::Reset() noexcept {
    if (dynamite_motion_weapon_) ClearDynamiteMotionOwner(Environment(nullptr));
    if (dynamite_motion_weapon_) return;
    dynamite_motion_release_player_ = 0;
    if (!ClearLongGunGripOwner()) return;
    if (body_restore_owner_count_) return;
    fist_skin_generation_=0;fist_skin_model_=-1;
    if (!TryPublishBowDrawHold(false)) return;
    if (!CancelManualReload()) return;
    if (single_round_reload_pending_ && !ClearSingleRoundReload()) return;
    // A pending failed transaction still owns JNI references and restore data.
    // Do not erase its bindings even if the JVM cannot be reached right now.
    if (!RestoreTrackedHands() || !RestoreTrackedWeapons() || !ClearTrackedWhip(true)) return;
    std::string ignored;
    void* env = vm_ ? Environment(&ignored) : nullptr;
    if(!movie_input_owner_.Clear(env))return; // Retain references for an owner-thread retry.
    if (env) {
        ClearBeing(env);
        if(being_)return;
        if (vector_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, vector_class_);
            }
        }
        if (session_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, session_class_);
            }
        }
        if (lawman_module_single_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, lawman_module_single_class_);
            }
        }
        if (lawman_game_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, lawman_game_class_);
            }
        }
        if (input_digital_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, input_digital_class_);
            }
        }
        if (input_analog_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, input_analog_class_);
            }
        }
        if (input_settings_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, input_settings_class_);
            }
        }
        if (game_object_class_) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
                delete_global(env, game_object_class_);
            }
        }
    } else {
        being_ = nullptr;
    }
    session_class_ = nullptr;
    session_local_player_field_ = nullptr;
    session_players_field_ = nullptr;
    vector_size_method_ = nullptr;
    vector_get_method_ = nullptr;
    net_player_being_field_ = nullptr;
    lawman_game_class_ = nullptr;
    lawman_module_single_class_ = nullptr;
    active_game_module_field_ = nullptr;
    movie_input_field_=nullptr;
    is_timer_freezed_method_ = nullptr;
    get_mesh_element_method_ = nullptr;
    get_element_id_method_ = nullptr;
    hide_element_method_ = nullptr;
    unhide_element_method_ = nullptr;
    is_element_hidden_method_ = nullptr;
    get_bone_joint_method_ = nullptr;
    get_bone_direction_method_ = nullptr;
    get_bone_perpendicular_method_ = nullptr;
    get_element_position_method_ = nullptr;
    get_element_left_method_ = nullptr;
    get_element_up_method_ = nullptr;
    set_element_world_basis_method_ = nullptr;
    rotate_element_with_children_method_ = nullptr;
    bone_rotate_method_ = nullptr;
    get_position_vector_method_ = nullptr;
    set_position_method_ = nullptr;
    update_body_rotation_method_ = nullptr;
    current_head_vertical_field_ = nullptr;
    current_head_horizontal_field_ = nullptr;
    current_spine_vertical_field_ = nullptr;
    current_spine_horizontal_field_ = nullptr;
    body_rotation_lookup_attempted_ = false;
    vector_x_field_ = nullptr;
    vector_y_field_ = nullptr;
    vector_z_field_ = nullptr;
    vector_class_ = nullptr;
    vector_constructor_ = nullptr;
    input_controller_field_ = nullptr;
    controller_actions_field_ = nullptr;
    controller_targets_field_ = nullptr;
    controller_lock_apply_method_ = nullptr;
    controller_unlock_apply_method_ = nullptr;
    controller_apply_method_ = nullptr;
    input_settings_class_ = nullptr;
    input_target_type_method_ = nullptr;
    input_digital_class_ = nullptr;
    input_analog_class_ = nullptr;
    digital_device_field_ = nullptr;
    digital_button_field_ = nullptr;
    digital_translate_method_ = nullptr;
    analog_device_field_ = nullptr;
    analog_axis_field_ = nullptr;
    analog_axis_sign_field_ = nullptr;
    analog_translate_method_ = nullptr;
    input_target_item_target_field_ = nullptr;
    input_target_item_next_field_ = nullptr;
    input_target_can_execute_method_ = nullptr;
    game_object_class_ = nullptr;
    game_object_controller_input_method_ = nullptr;
    look_dir_for_hand_field_ = nullptr;
    aim_from_point_field_ = nullptr;
    is_weapon_reloading_method_ = nullptr;
    bone_read_lookup_attempted_ = false;
    element_world_read_lookup_attempted_ = false;
    element_world_basis_lookup_attempted_ = false;
    element_rotation_lookup_attempted_ = false;
    bone_rotation_lookup_attempted_ = false;
    element_visibility_lookup_attempted_ = false;
    aim_lookup_attempted_ = false;
    weapon_reload_lookup_attempted_ = false;
    single_player_fallback_used_ = false;
    campaign_module_fallback_used_ = false;
    being_generation_ = 0;
    hud_text_cache_ = {};
    hud_text_player_generation_ = 0;
    hud_text_sample_tick_ = 0;
    hud_text_sample_valid_ = false;
    hand_overlays_ = {};
    gameplay_ui_cache_ = {};
    gameplay_ui_player_generation_ = 0;
    gameplay_ui_sample_tick_ = 0;
    gameplay_ui_sample_valid_ = false;
    independent_hand_elements_ = {};
    independent_hand_generation_ = 0;
    independent_arms_object_ = nullptr;
    independent_arms_element_ = -1;
    independent_arms_were_hidden_ = false;
    independent_hand_faulted_ = false;
    last_gameplay_input_ = {};
    last_gameplay_action_values_ = {};
    gameplay_input_applied_ = false;
    gameplay_analog_state_uncertain_ = false;
    turn_state_ = {};
    turn_dispatch_observer_ = {};
    input_trace_records_ = 0;
    input_trace_enabled_ = input_trace_have_time_ = false;
    native_settings_bridge_.Invalidate();
    duel_input_state_ = {};
    last_turn_degrees_ = 0.0F;
    last_analog_transaction_applied_ = false;
    // Preserve the VM until detach completes. Clearing vm_ first made this a
    // no-op and left bridge-owned daemon threads attached to the game JVM.
    DetachCurrentThread();
    vm_ = nullptr;
    jni_environment_observed_ = false;
}

void* JavaPlayerBridge::Environment(std::string* error) noexcept {
    if (!EnsureVm(error)) return nullptr;

    const auto get_env = VmFunction<GetEnvFn>(vm_, kVmGetEnv);
    if (!get_env) {
        SetError(error, "JavaVM GetEnv is unavailable");
        return nullptr;
    }

    void* env = nullptr;
    const std::int32_t result = get_env(vm_, &env, kJniVersion14);
    if (result == kJniOk && env) {
        jni_environment_observed_ = true;
        return env;
    }
    if (result != kJniDetached) {
        SetError(error, "JavaVM GetEnv failed");
        return nullptr;
    }

    const auto attach = VmFunction<AttachCurrentThreadFn>(vm_, kVmAttachCurrentThreadAsDaemon);
    if (!attach || attach(vm_, &env, nullptr) != kJniOk || !env) {
        SetError(error, "AttachCurrentThreadAsDaemon failed");
        return nullptr;
    }
    g_jni_thread_attached = true;
    jni_environment_observed_ = true;
    return env;
}

void JavaPlayerBridge::DetachCurrentThread() noexcept {
    if (!vm_ || !g_jni_thread_attached) return;
    const auto detach = VmFunction<DetachCurrentThreadFn>(vm_, kVmDetachCurrentThread);
    if (detach) {
        detach(vm_);
        g_jni_thread_attached = false;
    }
}

CoJJniDiagnosticState JavaPlayerBridge::jni_diagnostic_state() const noexcept {
    return {
        vm_ != nullptr,
        jni_environment_observed_,
        g_jni_thread_attached,
        being_generation_,
    };
}

bool JavaPlayerBridge::ClearException(
    void* env, std::string* error, const char* stage) noexcept {
    const auto occurred = EnvFunction<ExceptionOccurredFn>(env, kExceptionOccurred);
    if (!occurred) return false;
    void* exception = occurred(env);
    if (!exception) return false;
    if (const auto clear = EnvFunction<ExceptionClearFn>(env, kExceptionClear)) clear(env);
    const std::string description = detailed_exception_diagnostics_
        ? DescribeClearedJavaException(env, exception)
        : std::string{};
    DeleteLocal(env, exception);
    if (error) {
        try {
            *error = stage ? stage : "JNI exception";
            if (!description.empty()) {
                *error += ": ";
                *error += description;
            }
        } catch (...) {
        }
    }
    return true;
}

bool JavaPlayerBridge::EnsureSession(void* env, std::string* error) noexcept {
    if (session_class_ && session_local_player_field_ && session_players_field_ &&
        vector_size_method_ && vector_get_method_) {
        return true;
    }

    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto new_global = EnvFunction<NewGlobalRefFn>(env, kNewGlobalRef);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!find_class || !new_global || !get_static_field || !get_method) {
        SetError(error, "required JNI class lookup functions are unavailable");
        return false;
    }

    void* local_class = find_class(env, "Session");
    if (!local_class || ClearException(env, error, "FindClass(Session) failed")) {
        DeleteLocal(env, local_class);
        return false;
    }
    void* global_class = new_global(env, local_class);
    DeleteLocal(env, local_class);
    if (!global_class || ClearException(env, error, "NewGlobalRef(Session) failed")) return false;

    void* local_player_field =
        get_static_field(env, global_class, "sm_LocalPlayer", "LNetPlayer;");
    void* players_field =
        get_static_field(env, global_class, "sm_Players", "Ljava/util/Vector;");
    if (!local_player_field || !players_field ||
        ClearException(env, error, "Session player-field lookup failed")) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, global_class);
        }
        return false;
    }

    void* vector_class = find_class(env, "java/util/Vector");
    if (!vector_class || ClearException(env, error, "FindClass(java/util/Vector) failed")) {
        DeleteLocal(env, vector_class);
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, global_class);
        }
        return false;
    }
    void* vector_size = get_method(env, vector_class, "size", "()I");
    void* vector_get = get_method(env, vector_class, "get", "(I)Ljava/lang/Object;");
    const bool vector_lookup_failed =
        ClearException(env, error, "java/util/Vector method lookup failed");
    DeleteLocal(env, vector_class);
    if (vector_lookup_failed || !vector_size || !vector_get) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, global_class);
        }
        return false;
    }

    session_class_ = global_class;
    session_local_player_field_ = local_player_field;
    session_players_field_ = players_field;
    vector_size_method_ = vector_size;
    vector_get_method_ = vector_get;
    return true;
}

bool JavaPlayerBridge::EnsureCampaignAccess(void* env, std::string* error) noexcept {
    if (lawman_game_class_ && lawman_module_single_class_ && active_game_module_field_) {
        return true;
    }

    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto new_global = EnvFunction<NewGlobalRefFn>(env, kNewGlobalRef);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    if (!find_class || !new_global || !get_static_field) {
        SetError(error, "required JNI campaign lookup functions are unavailable");
        return false;
    }

    void* local_game_class = find_class(env, "LawmanGame");
    if (ClearException(env, error, "FindClass(LawmanGame) failed") || !local_game_class) {
        DeleteLocal(env, local_game_class);
        return false;
    }
    void* global_game_class = new_global(env, local_game_class);
    DeleteLocal(env, local_game_class);
    if (ClearException(env, error, "NewGlobalRef(LawmanGame) failed") || !global_game_class) {
        if (global_game_class) {
            if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef))
                delete_global(env, global_game_class);
        }
        return false;
    }

    void* active_module_field = get_static_field(
        env, global_game_class, "sm_cActiveGameModule", "LLawmanModule;");
    if (ClearException(env, error, "LawmanGame.sm_cActiveGameModule lookup failed") ||
        !active_module_field) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, global_game_class);
        }
        return false;
    }

    void* local_single_class = find_class(env, "LawmanModuleSingle");
    if (ClearException(env, error, "FindClass(LawmanModuleSingle) failed") ||
        !local_single_class) {
        DeleteLocal(env, local_single_class);
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, global_game_class);
        }
        return false;
    }
    void* global_single_class = new_global(env, local_single_class);
    DeleteLocal(env, local_single_class);
    if (ClearException(env, error, "NewGlobalRef(LawmanModuleSingle) failed") ||
        !global_single_class) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            if(global_single_class)delete_global(env,global_single_class);
            delete_global(env, global_game_class);
        }
        return false;
    }

    lawman_game_class_ = global_game_class;
    lawman_module_single_class_ = global_single_class;
    active_game_module_field_ = active_module_field;
    return true;
}

bool JavaPlayerBridge::EnsureGameplayInputAccess(void* env, std::string* error) noexcept {
    if (input_controller_field_ && controller_actions_field_ && controller_targets_field_ &&
        controller_lock_apply_method_ && controller_unlock_apply_method_ &&
        controller_apply_method_ &&
        input_settings_class_ && input_target_type_method_ &&
        input_digital_class_ && input_analog_class_ && digital_device_field_ &&
        digital_button_field_ && digital_translate_method_ && analog_device_field_ &&
        analog_axis_field_ && analog_axis_sign_field_ && analog_translate_method_ &&
        input_target_item_target_field_ && input_target_item_next_field_ &&
        input_target_can_execute_method_ && game_object_class_ &&
        game_object_controller_input_method_) {
        return true;
    }
    if (!EnsureCampaignAccess(env, error)) return false;

    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto new_global = EnvFunction<NewGlobalRefFn>(env, kNewGlobalRef);
    const auto get_static_method = EnvFunction<GetStaticMethodIdFn>(env, kGetStaticMethodId);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!find_class || !new_global || !get_static_method || !get_static_field || !get_static_object ||
        !get_class || !get_field || !get_method) {
        SetError(error, "required JNI gameplay-input lookup functions are unavailable");
        return false;
    }

    input_controller_field_ = get_static_field(
        env, lawman_game_class_, "sm_cInputController", "LGameInputController;");
    if (!input_controller_field_ ||
        ClearException(env, error, "LawmanGame.sm_cInputController lookup failed")) {
        input_controller_field_ = nullptr;
        return false;
    }
    void* controller = get_static_object(env, lawman_game_class_, input_controller_field_);
    if (!controller ||
        ClearException(env, error, "LawmanGame.sm_cInputController read failed")) {
        DeleteLocal(env, controller);
        SetError(error, "game input controller is unavailable");
        return false;
    }
    void* controller_class = get_class(env, controller);
    if (!controller_class || ClearException(env, error, "GameInputController class read failed")) {
        DeleteLocal(env, controller_class);
        DeleteLocal(env, controller);
        return false;
    }
    controller_actions_field_ = get_field(
        env, controller_class, "m_Actions", "[LInputAction;");
    controller_targets_field_ = get_field(
        env, controller_class, "m_Targets", "[LEInputTargetItem;");
    controller_lock_apply_method_ = get_method(
        env, controller_class, "LockApplyControllerState", "([LEInputTargetItem;)V");
    controller_unlock_apply_method_ = get_method(
        env, controller_class, "UnlockApplyControllerState", "([LEInputTargetItem;)V");
    controller_apply_method_ = get_method(
        env, controller_class, "ApplyControllerState", "([LEInputTargetItem;)V");
    DeleteLocal(env, controller_class);
    DeleteLocal(env, controller);
    if (!controller_actions_field_ || !controller_targets_field_ ||
        !controller_lock_apply_method_ || !controller_unlock_apply_method_ ||
        !controller_apply_method_ ||
        ClearException(env, error, "GameInputController action/target lookup failed")) {
        controller_actions_field_ = nullptr;
        controller_targets_field_ = nullptr;
        controller_lock_apply_method_ = nullptr;
        controller_unlock_apply_method_ = nullptr;
        controller_apply_method_ = nullptr;
        return false;
    }

    void* settings_local = find_class(env, "InputSettings");
    void* digital_local = find_class(env, "InputDigital");
    void* analog_local = find_class(env, "InputAnalog");
    if (!settings_local || !digital_local || !analog_local ||
        ClearException(env, error, "InputSettings/InputDigital/InputAnalog class lookup failed")) {
        DeleteLocal(env, settings_local);
        DeleteLocal(env, digital_local);
        DeleteLocal(env, analog_local);
        return false;
    }
    input_settings_class_ = new_global(env, settings_local);
    input_digital_class_ = new_global(env, digital_local);
    input_analog_class_ = new_global(env, analog_local);
    DeleteLocal(env, settings_local);
    DeleteLocal(env, digital_local);
    DeleteLocal(env, analog_local);
    if (!input_settings_class_ || !input_digital_class_ || !input_analog_class_ ||
        ClearException(env, error, "gameplay input class global-ref creation failed")) {
        return false;
    }

    input_target_type_method_ = get_static_method(
        env, input_settings_class_, "GetTargetTypeForAction", "(I)I");
    if (!input_target_type_method_ ||
        ClearException(env, error, "InputSettings.GetTargetTypeForAction lookup failed")) {
        input_target_type_method_ = nullptr;
        return false;
    }

    digital_device_field_ = get_field(env, input_digital_class_, "m_iDevice", "I");
    digital_button_field_ = get_field(env, input_digital_class_, "m_iButtonID", "I");
    digital_translate_method_ = get_method(
        env, input_digital_class_, "Translate", "(LEInputTargetItem;IIZ)Z");
    analog_device_field_ = get_field(env, input_analog_class_, "m_iDevice", "I");
    analog_axis_field_ = get_field(env, input_analog_class_, "m_iAxis", "I");
    analog_axis_sign_field_ = get_field(env, input_analog_class_, "m_iAxisSign", "I");
    analog_translate_method_ = get_method(
        env, input_analog_class_, "Translate", "(LEInputTargetItem;IIF)Z");
    if (!digital_device_field_ || !digital_button_field_ || !digital_translate_method_ ||
        !analog_device_field_ || !analog_axis_field_ || !analog_axis_sign_field_ ||
        !analog_translate_method_ ||
        ClearException(env, error, "InputAction translation member lookup failed")) {
        return false;
    }

    void* target_item_local = find_class(env, "EInputTargetItem");
    void* input_target_local = find_class(env, "EInputTarget");
    void* game_object_local = find_class(env, "GameObject");
    if (!target_item_local || !input_target_local || !game_object_local ||
        ClearException(env, error, "gameplay target class lookup failed")) {
        DeleteLocal(env, target_item_local);
        DeleteLocal(env, input_target_local);
        DeleteLocal(env, game_object_local);
        return false;
    }
    input_target_item_target_field_ = get_field(
        env, target_item_local, "m_cTarget", "LEInputTarget;");
    input_target_item_next_field_ = get_field(
        env, target_item_local, "m_cNext", "LEInputTargetItem;");
    input_target_can_execute_method_ = get_method(
        env, input_target_local, "CanExecuteInput", "()Z");
    game_object_controller_input_method_ = get_method(
        env, game_object_local, "CallOnInputGameController", "(IFLjava/lang/Object;)V");
    game_object_class_ = new_global(env, game_object_local);
    DeleteLocal(env, target_item_local);
    DeleteLocal(env, input_target_local);
    DeleteLocal(env, game_object_local);
    if (!input_target_item_target_field_ || !input_target_item_next_field_ ||
        !input_target_can_execute_method_ || !game_object_controller_input_method_ ||
        !game_object_class_ ||
        ClearException(env, error, "gameplay target member lookup failed")) {
        return false;
    }
    return true;
}

void* JavaPlayerBridge::ReadCampaignBeing(void* env, std::string* error) noexcept {
    if (!EnsureCampaignAccess(env, error)) return nullptr;

    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    if (!get_static_object || !is_instance || !get_class || !get_method || !call_object) {
        SetError(error, "required JNI campaign player discovery functions are unavailable");
        return nullptr;
    }

    void* module = get_static_object(env, lawman_game_class_, active_game_module_field_);
    if (ClearException(env, error, "LawmanGame.sm_cActiveGameModule read failed") || !module) {
        DeleteLocal(env, module);
        SetError(error, "single-player active game module is unavailable");
        return nullptr;
    }
    const bool single = is_instance(env, module, lawman_module_single_class_) != 0;
    if (ClearException(env, error, "LawmanModuleSingle type check failed") || !single) {
        DeleteLocal(env, module);
        SetError(error, "active game module is not LawmanModuleSingle");
        return nullptr;
    }

    void* module_class = get_class(env, module);
    if (ClearException(env, error, "GetObjectClass(active game module) failed") || !module_class) {
        DeleteLocal(env, module_class);
        DeleteLocal(env, module);
        return nullptr;
    }
    void* get_main_player = get_method(env, module_class, "GetMainPlayer", "()LBeing;");
    const bool method_failed =
        ClearException(env, error, "LawmanModuleSingle.GetMainPlayer lookup failed");
    DeleteLocal(env, module_class);
    if (method_failed || !get_main_player) {
        DeleteLocal(env, module);
        return nullptr;
    }

    void* local_being = call_object(env, module, get_main_player, nullptr);
    DeleteLocal(env, module);
    if (ClearException(env, error, "LawmanModuleSingle.GetMainPlayer call failed") ||
        !local_being) {
        DeleteLocal(env, local_being);
        SetError(error, "single-player main player is unavailable");
        return nullptr;
    }
    return local_being;
}

bool JavaPlayerBridge::TryResolveCampaignBeing(void* env, std::string* error) noexcept {
    const auto is_same = EnvFunction<IsSameObjectFn>(env, kIsSameObject);
    if (!is_same) {
        SetError(error, "JNI campaign player identity check is unavailable");
        return false;
    }
    void* local_being = ReadCampaignBeing(env, error);
    if (!local_being) return false;
    const bool same = being_ && is_same(env, being_, local_being) != 0;
    if (ClearException(env, error, "campaign player identity check failed") ||
        (!same && !ResolveBeingMethods(env, local_being, error))) {
        DeleteLocal(env, local_being);
        return false;
    }
    DeleteLocal(env, local_being);
    campaign_module_fallback_used_ = true;
    single_player_fallback_used_ = false;
    return being_ != nullptr;
}

bool JavaPlayerBridge::MatchesActiveCampaignBeing(const std::uint64_t generation) noexcept {
    void* const cached = being_;
    if (!cached || !generation || generation != being_generation_) return false;
    void* env = Environment(nullptr);
    if (!env) return false;
    const auto is_same = EnvFunction<IsSameObjectFn>(env, kIsSameObject);
    if (!is_same) return false;
    void* current = ReadCampaignBeing(env, nullptr);
    if (!current) return false;
    if (being_ != cached || being_generation_ != generation) {
        DeleteLocal(env, current);
        return false;
    }
    const bool same = is_same(env, cached, current) != 0;
    const bool faulted = ClearException(env, nullptr, "campaign player identity check failed");
    DeleteLocal(env, current);
    return !faulted && same && being_ == cached && being_generation_ == generation;
}

bool JavaPlayerBridge::TryGetActiveGameTimerFrozen(
    bool& frozen, std::string* error) noexcept {
    frozen = false;
    void* env = Environment(error);
    if (!env || !EnsureCampaignAccess(env, error)) return false;

    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!get_static_object || !is_instance || !get_method || !call_boolean) {
        SetError(error, "required JNI game-timer observation functions are unavailable");
        return false;
    }

    if (!is_timer_freezed_method_) {
        is_timer_freezed_method_ =
            get_method(env, lawman_module_single_class_, "IsTimerFreezed", "()Z");
        if (!is_timer_freezed_method_ ||
            ClearException(env, error, "Module.IsTimerFreezed lookup failed")) {
            is_timer_freezed_method_ = nullptr;
            return false;
        }
    }

    void* module = get_static_object(env, lawman_game_class_, active_game_module_field_);
    if (ClearException(env, error, "LawmanGame.sm_cActiveGameModule timer read failed") ||
        !module) {
        DeleteLocal(env, module);
        SetError(error, "active game module is unavailable for timer observation");
        return false;
    }
    if (is_instance(env, module, lawman_module_single_class_) == 0 ||
        ClearException(env, error, "LawmanModuleSingle timer type check failed")) {
        DeleteLocal(env, module);
        SetError(error, "active game module is not LawmanModuleSingle for timer observation");
        return false;
    }

    const std::uint8_t value = call_boolean(env, module, is_timer_freezed_method_, nullptr);
    DeleteLocal(env, module);
    if (ClearException(env, error, "Module.IsTimerFreezed call failed")) return false;
    frozen = value != 0;
    return true;
}

bool JavaPlayerBridge::TryGetActiveGamePresentationBlocked(
    bool& blocked,std::string* error) noexcept {
    blocked=true;
    CoJPresentationOwner owner{};
    if(!TryGetActiveGamePresentationOwner(owner,error))return false;
    blocked=owner.blocked();return true;
}

bool JavaPlayerBridge::TryGetActiveGamePresentationOwner(
    CoJPresentationOwner& state,std::string* error) noexcept {
    state={};
    void* env=Environment(error);
    if(!env || !EnsureCampaignAccess(env,error))return false;
    const auto get_static=EnvFunction<GetStaticObjectFieldFn>(env,kGetStaticObjectField);
    const auto is_instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    if(!get_static || !is_instance)return false;
    void* module=get_static(env,lawman_game_class_,active_game_module_field_);
    if(ClearException(env,error,"blocking presentation module read failed") || !module){DeleteLocal(env,module);return false;}
    const bool owned=is_instance(env,module,lawman_module_single_class_)!=0;
    if(ClearException(env,error,"blocking presentation module type failed") || !owned){DeleteLocal(env,module);return false;}
    bool observed=ReadCoJPresentationOwner(env,module,state);
    if(observed&&state.movie_playing){
        const auto field_id=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
        const auto get_object=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
        if(!field_id||!get_object){state={};observed=false;}
        else {
            if(!movie_input_field_){
                movie_input_field_=field_id(env,lawman_module_single_class_,"m_cMoviePlaying","LMovie;");
                if(ClearException(env,error,"movie input owner field lookup failed"))movie_input_field_=nullptr;
            }
            if(!movie_input_field_){state={};observed=false;}
            else {
                void* movie=get_object(env,module,movie_input_field_);
                bool failed=ClearException(env,error,"movie input owner read failed");
                if(!failed&&!movie){
                    // IsAnyMoviePlaying includes visible black belts. The
                    // native skip action can belong to a scripted sequence
                    // even when m_cMoviePlaying is null (CanSkipMovie reads
                    // m_CurrentSkipableMovieStart through its native getter).
                    void* sequence_field=field_id(env,lawman_module_single_class_,
                        "m_CurrentSkipableMovieStart","LInstantSkipableMovieStart;");
                    failed=ClearException(env,error,"movie sequence owner field lookup failed")||!sequence_field;
                    if(!failed){
                        movie=get_object(env,module,sequence_field);
                        failed=ClearException(env,error,"movie sequence owner read failed");
                    }
                }
                std::uint64_t epoch=0;
                bool input_owner_ok=false;
                if(!failed){
                    if(movie){
                        epoch=movie_input_owner_.Update(env,module,movie);
                        input_owner_ok=epoch!=0;
                    }else{
                        // IsAnyMoviePlaying also admits the module's visible
                        // black belts with no Movie or skippable sequence.
                        // Presentation remains native-owned; only the separate
                        // skip lease is absent.
                        // Clear an earlier movie before publishing epoch zero.
                        input_owner_ok=movie_input_owner_.Clear(env);
                        state.movie_target_missing=true;
                    }
                }
                DeleteLocal(env,movie);
                if(!input_owner_ok){state={};observed=false;}else state.movie_input_epoch=epoch;
            }
        }
    }else if(observed&&!movie_input_owner_.Clear(env)){state={};observed=false;}
    DeleteLocal(env,module);
    if(!observed){SetError(error,"native blocking presentation observation unavailable");return false;}
    return true;
}

bool JavaPlayerBridge::TryObserveHudText(runtime::HudTextSnapshot& text) noexcept {
    text = {};
    if (!being_) {
        hud_text_cache_ = {};
        hud_text_sample_valid_ = false;
        hud_text_sample_tick_ = 0;
        return false;
    }
    const auto tick = GetTickCount64();
    if (hud_text_player_generation_ != being_generation_ ||
        !hud_text_sample_tick_ || tick - hud_text_sample_tick_ >= 100) {
        hud_text_cache_ = {};
        hud_text_player_generation_ = being_generation_;
        hud_text_sample_tick_ = tick;
        hud_text_sample_valid_ = ReadCoJHudText(Environment(nullptr), being_, hud_text_cache_,ui_language_);
    }
    text = hud_text_cache_;
    return hud_text_sample_valid_;
}

bool JavaPlayerBridge::TryObserveNoShoot(int hand, CoJNoShootSnapshot& ui) noexcept {
    ui={};return being_&&ReadCoJNoShoot(Environment(nullptr),being_,hand,ui);
}

bool JavaPlayerBridge::TryObserveWhip(CoJWhipSnapshot& observation) noexcept {
    observation={};
    void* env=Environment(nullptr),*whip=nullptr;
    const bool owned=ReadOwnedWhip(env,0,whip,nullptr);
    const bool observed=owned&&whip&&ReadCoJWhip(env,being_,whip,0,observation);
    DeleteLocal(env,whip);
    if(!observed)observation={};
    return observed;
}

bool JavaPlayerBridge::TryObserveMovieSubtitle(runtime::HudText& text) noexcept {
    text={};
    void* env=Environment(nullptr);
    if(!env || !EnsureCampaignAccess(env,nullptr))return false;
    const auto get_static=EnvFunction<GetStaticObjectFieldFn>(env,kGetStaticObjectField);
    if(!get_static)return false;
    void* module=get_static(env,lawman_game_class_,active_game_module_field_);
    if(ClearException(env,nullptr,"movie subtitle module read failed") || !module) {
        DeleteLocal(env,module);return false;
    }
    CoJPresentationOwner owner{};
    const bool observed=ReadCoJPresentationOwner(env,module,owner) &&
        owner.immersive_movie_allowed() && ReadCoJMovieSubtitle(env,module,text);
    DeleteLocal(env,module);
    return observed;
}

bool JavaPlayerBridge::TryObserveFocusZoom(CoJFocusZoom& zoom) noexcept {
    zoom={};return being_&&ReadCoJFocusZoom(Environment(nullptr),being_,zoom);
}

bool JavaPlayerBridge::ClearLongGunGripOwner(std::string* error) noexcept {
    long_gun_grip_epoch_=0;long_gun_grip_generation_=0;
    if(!long_gun_grip_owner_)return true;
    void* env=Environment(error);
    const auto del=env?EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef):nullptr;
    if(!del)return false;
    del(env,long_gun_grip_owner_);
    // DeleteGlobalRef does not throw. Keep no stale handle after deletion.
    long_gun_grip_owner_=nullptr;return true;
}

bool JavaPlayerBridge::TryObserveLongGunFireOwnership(CoJLongGunFireRouting& routing) noexcept {
    routing={};
    if(!being_)return false;
    // Fault flags permanently quarantine tracked writes, including after a
    // successful restore retry. Read-only ordinary fire can recover once all
    // retained preimages have retired; unresolved restoration still rejects.
    if(independent_hand_faulted_||weapon_overlay_faulted_){
        if(independent_arms_object_)return false;
        for(const auto& hand:hand_overlays_)if(hand.object)return false;
        for(const auto& weapon:weapon_overlays_)if(weapon.weapon||weapon.active||weapon.applied)return false;
    }
    const auto generation=being_generation_;void* const player=being_;
    CoJLongGunFireRouting observed{};
    if(!ReadCoJLongGunFireOwnership(Environment(nullptr),player,observed)||
        being_!=player||being_generation_!=generation)return false;
    routing=observed;return true;
}

bool JavaPlayerBridge::IsLongGunGripGuideOwnerCurrent(const CoJLongGunSupportSnapshot& expected) noexcept {
    // Presentation must never retire/reseed the policy's retained owner. A
    // failed optional observation hides this marker without changing rearming.
    if(!expected.valid||!expected.object_epoch||expected.object_epoch!=long_gun_grip_epoch_||
        !being_||!long_gun_grip_owner_||long_gun_grip_generation_!=being_generation_||
        independent_hand_faulted_||weapon_overlay_faulted_)return false;
    for(const auto& hand:hand_overlays_)if(hand.object)return false;
    for(const auto& weapon:weapon_overlays_)if(weapon.weapon||weapon.active||weapon.applied)return false;
    const auto generation=being_generation_;void* const player=being_;
    const auto frame=[](void* context,void* object,int element,ElementWorldBasisTarget& target) noexcept {
        auto& bridge=*static_cast<JavaPlayerBridge*>(context);JavaPlayerPosition p{},u{},f{};target={};
        if(!bridge.ReadObjectElementFrame(object,element,p,u,f,nullptr,true))return false;
        target={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};return true;
    };
    CoJLongGunSupportSnapshot now{};
    return ReadCoJLongGunSupport(Environment(nullptr),player,now,frame,this,long_gun_grip_owner_)&&
        being_==player&&being_generation_==generation&&!now.firing&&
        now.player_id==expected.player_id&&now.weapon_id==expected.weapon_id&&
        now.holder_element==expected.holder_element&&now.support_element==expected.support_element&&
        now.contact_element==expected.contact_element&&
        expected.weapon_class&&!std::strcmp(now.weapon_class,expected.weapon_class);
}

bool JavaPlayerBridge::TryObserveLongGunSupport(CoJLongGunSupportSnapshot& out) noexcept {
    out={};
    const auto lost=[&]() noexcept {out={};(void)ClearLongGunGripOwner();return false;};
    if(!being_ || independent_hand_faulted_ || weapon_overlay_faulted_)return lost();
    // The observer must see naturally animated source frames, including after
    // a restoration fault. Never mix a retained tracked weapon/hand map here.
    for(const auto& hand:hand_overlays_)if(hand.object)return false;
    for(const auto& weapon:weapon_overlays_)if(weapon.weapon || weapon.active || weapon.applied)return false;
    const auto generation=being_generation_;void* player=being_;
    void* env=Environment(nullptr);if(!env)return lost();
    const auto cls=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto global=EnvFunction<NewGlobalRefFn>(env,kNewGlobalRef);
    const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef);
    if(!cls||!method||!object||!same||!global||!del)return lost();
    void* type=cls(env,player);
    bool ok=!ClearException(env,nullptr,"rifle identity player class failed")&&type;
    void* active=ok?method(env,type,"GetActiveWeapon","(I)LWeapon;"):nullptr;
    ok=!ClearException(env,nullptr,"rifle identity active lookup failed")&&ok&&active;
    DeleteLocal(env,type);
    JValue args[1]{};args[0].i=0;
    void* weapon=ok?object(env,player,active,args):nullptr;
    ok=!ClearException(env,nullptr,"rifle identity active read failed")&&ok&&weapon;
    const auto frame=[](void* context,void* object,int element,ElementWorldBasisTarget& target) noexcept {
        auto& bridge=*static_cast<JavaPlayerBridge*>(context);
        JavaPlayerPosition p{},u{},f{};target={};
        if(!bridge.ReadObjectElementFrame(object,element,p,u,f,nullptr,true))return false;
        target={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};return true;
    };
    const bool read=ok&&ReadCoJLongGunSupport(env,player,out,frame,this,weapon);
    if(!read || being_!=player || being_generation_!=generation){DeleteLocal(env,weapon);return lost();}
    bool retained=long_gun_grip_owner_&&long_gun_grip_epoch_&&long_gun_grip_generation_==generation&&
        same(env,weapon,long_gun_grip_owner_)!=0;
    if(ClearException(env,nullptr,"rifle retained identity comparison failed")){
        DeleteLocal(env,weapon);return lost();
    }
    if(!retained){
        if(!ClearLongGunGripOwner()){DeleteLocal(env,weapon);return lost();}
        long_gun_grip_owner_=global(env,weapon);
        if(ClearException(env,nullptr,"rifle identity retain failed")||!long_gun_grip_owner_){
            DeleteLocal(env,weapon);return lost();
        }
        ++long_gun_grip_serial_;if(!long_gun_grip_serial_)++long_gun_grip_serial_;
        long_gun_grip_epoch_=long_gun_grip_serial_;long_gun_grip_generation_=generation;
    }
    DeleteLocal(env,weapon);out.object_epoch=long_gun_grip_epoch_;
    return true;
}

bool JavaPlayerBridge::TryObserveWinchesterReload(CoJWinchesterReloadSnapshot& out) noexcept {
    out={};
    if(!being_ || independent_hand_faulted_ || weapon_overlay_faulted_)return false;
    const auto generation=being_generation_;
    void* const player=being_;
    void* env=Environment(nullptr);if(!env)return false;
    bool natural=true;
    for(const auto& hand:hand_overlays_)if(hand.object)natural=false;
    for(const auto& weapon:weapon_overlays_)
        if(weapon.weapon||weapon.active||weapon.applied)natural=false;
    const auto frame=[](void* context,void* object,int element,ElementWorldBasisTarget& target) noexcept {
        auto& bridge=*static_cast<JavaPlayerBridge*>(context);
        JavaPlayerPosition p{},u{},f{};target={};
        if(!bridge.ReadObjectElementFrame(object,element,p,u,f,nullptr,true))return false;
        target={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};return true;
    };
    const bool read=ReadCoJWinchesterReload(env,player,out,natural?frame:nullptr,this);
    if(!read||being_!=player||being_generation_!=generation){out={};return false;}
    return true;
}

bool JavaPlayerBridge::TryObserveIndexedReload(std::uint64_t native_context,
    CoJIndexedReloadSnapshot& out) noexcept {
    out={};
    if(!being_||!native_context||independent_hand_faulted_||weapon_overlay_faulted_)return false;
    for(const auto& hand:hand_overlays_)if(hand.object)return false;
    for(const auto& weapon:weapon_overlays_)if(weapon.weapon||weapon.active||weapon.applied)return false;
    void* env=Environment(nullptr);if(!CoJIndexedReloadApiAvailable(env))return false;
    void* const player=being_;const auto generation=being_generation_;
    // One-poll local reference only: no identity/transaction lease crosses
    // polls, so object_epoch and synchronous_scope explicitly remain zero.
    using namespace long_gun_observer_detail;
    Reader r{env};if(!r.Check())return false;
    auto cls=r.Class(player);if(!r.ok)return false;
    constexpr const char* names[]{"GetActiveWeapon","GetActualWeaponNotEmpty","GetDesiredWeapon"};
    for(int hand=0;hand<2;++hand)for(const char* name:names){
        auto method=r.Method(cls,name,"(I)LWeapon;");if(!r.ok)return false;
        auto weapon=r.Get(player,method,hand);if(!r.ok)return false;
        if(!weapon.value)continue;
        const CoJIndexedReloadContext context{generation,native_context,0,0};
        const bool read=ReadCoJIndexedReload(env,player,weapon,hand,context,out);
        if(!read||being_!=player||being_generation_!=generation){out={};return false;}
        return true;
    }
    return false;
}

bool JavaPlayerBridge::TryObserveMotionReloadOwner(CoJMotionReloadOwner& owner,
    CoJMotionReloadDiagnostic* diagnostic) noexcept {
    owner={};
    if (diagnostic) *diagnostic = {};
    if (!being_) {
        if (diagnostic) diagnostic->reason = CoJMotionReloadRejectReason::invalid_context;
        return false;
    }
    return ReadCoJMotionReloadOwner(Environment(nullptr),being_,owner,diagnostic);
}

bool JavaPlayerBridge::TryObserveReloadTrace(CoJReloadTraceSnapshot& trace,
    const bool include_wait_probe, const int selected_index, int paired_hand,
    bool read_schofield_cases) noexcept {
    trace={};
    if (!being_) return false;
    const auto player=being_;
    const auto generation=being_generation_;
    const bool observed=ReadCoJReloadTrace(Environment(nullptr),player,trace,include_wait_probe,
        selected_index,nullptr,paired_hand,read_schofield_cases);
    if (player!=being_ || generation!=being_generation_) { trace={}; return false; }
    return observed;
}
bool JavaPlayerBridge::TryObserveDualSchofieldReloadOwner(int hand,bool recovery,
    CoJMotionReloadOwner& owner) noexcept {
    owner={};
    void* const player=being_;
    const auto generation=being_generation_;
    const bool observed=player&&ReadCoJDualSchofieldReloadOwner(Environment(nullptr),player,hand,recovery,owner);
    if(player!=being_||generation!=being_generation_){owner={};return false;}
    return observed;
}

bool JavaPlayerBridge::TryObserveNativeReloadFallback(CoJMotionReloadOwner* after_shot) noexcept {
    if (after_shot) *after_shot={};
    if (!being_ || independent_hand_faulted_ || weapon_overlay_faulted_ || body_restore_owner_count_)
        return false;
    for (const auto& hand:hand_overlays_) if (hand.object) return false;
    for (const auto& weapon:weapon_overlays_)
        if (weapon.weapon || weapon.active || weapon.applied) return false;
    void* const player=being_;
    const auto generation=being_generation_;
    CoJMotionReloadOwner deferred{};
    const bool observed=ReadCoJNativeReloadFallback(Environment(nullptr),player,&deferred);
    if (player!=being_ || generation!=being_generation_) return false;
    if (after_shot) *after_shot=deferred;
    return observed;
}

bool JavaPlayerBridge::HasLoadedManualReloadCapability(std::string* error) noexcept {
    const auto revoke=[&]() noexcept { manual_reload_capability_={}; return false; };
    if(!vm_||!being_||!being_generation_)return revoke();
    void* const vm=vm_;void* const player=being_;const auto generation=being_generation_;
    const auto current=[&]() noexcept {
        return vm_==vm&&being_==player&&being_generation_==generation;
    };
    void* env=Environment(error);
    constexpr std::size_t required[]{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,
        kGetObjectClass,kGetMethodId};
    for(auto slot:required)if(!EnvFunction<void*>(env,slot))return revoke();
    if(ClearException(env,error,"manual capability entry")||!current())return revoke();
    const auto& cached=manual_reload_capability_;
    if(cached.checked&&cached.vm==vm&&cached.player==player&&cached.generation==generation)
        return cached.available;
    manual_reload_capability_={};
    void* cls=EnvFunction<GetObjectClassFn>(env,kGetObjectClass)(env,player);
    if(ClearException(env,error,"manual capability class")||!cls||!current()){
        DeleteLocal(env,cls);return revoke();
    }
    const auto lookup=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    struct Method { const char* name; const char* signature; };
    constexpr Method methods[]{
        {"cojvrKeepManualReloadAlive","()Z"},
        {"cojvrInsertManualRound","()Z"},
        {"cojvrInsertManualIndexedRound","(I)Z"},
        {"cojvrCancelReloadProbe","()V"}
    };
    bool available=true;
    for(const auto& method:methods){
        void* id=lookup(env,cls,method.name,method.signature);
        const bool exception=ClearException(env,error,"manual capability method unavailable");
        if(exception||!id||!current()){available=false;break;}
    }
    constexpr Method schofield_methods[]{
        {"cojvrOpenSchofield","(I)Z"},
        {"cojvrInsertSchofieldBundle","()Z"},
        {"cojvrUnloadSchofield","()I"}
    };
    bool schofield_motion=available;
    if(schofield_motion)for(const auto& method:schofield_methods){
        void* id=lookup(env,cls,method.name,method.signature);
        if(ClearException(env,nullptr,"Schofield motion capability unavailable")||!id||!current()){
            schofield_motion=false;break;
        }
    }
    DeleteLocal(env,cls);
    if(!current())return revoke();
    manual_reload_capability_={vm,player,generation,true,available,schofield_motion};
    return available;
}

bool JavaPlayerBridge::HasLoadedSchofieldMotionCapability() const noexcept {
    const auto& cached=manual_reload_capability_;
    return cached.checked&&cached.available&&cached.schofield_motion&&
        cached.vm==vm_&&cached.player==being_&&cached.generation==being_generation_;
}

bool JavaPlayerBridge::CallManualReloadBoolean(const char* name,bool& result,std::string* error,
    const int selected_index) noexcept {
    result=false;
    std::int32_t value=0;
    if(!CallManualReloadHelper(name,value,error,selected_index,false))return false;
    result=value!=0;return true;
}

bool JavaPlayerBridge::CallManualReloadHelper(const char* name,std::int32_t& result,std::string* error,
    const int selected_index,const bool returns_int) noexcept {
    if(!being_)return false;
    void* const player=being_;
    const auto generation=being_generation_;
    const auto same_owner=[&]() noexcept {
        if(being_==player&&being_generation_==generation)return true;
        SetError(error,"manual reload player changed during native helper");return false;
    };
    void* env=Environment(error);
    const std::size_t required[]{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,
        kGetObjectClass,kGetMethodId,returns_int?kCallIntMethodA:kCallBooleanMethodA};
    for(auto slot:required)if(!EnvFunction<void*>(env,slot)){
        SetError(error,"required manual reload JNI functions are unavailable");return false;
    }
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto lookup=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    if(ClearException(env,error,"manual reload entry")||!same_owner())return false;
    void* cls=cls_fn(env,player);
    if(ClearException(env,error,"manual reload class")||!cls){DeleteLocal(env,cls);return false;}
    void* method=lookup(env,cls,name,returns_int?"()I":selected_index>=0?"(I)Z":"()Z");
    const bool failed=ClearException(env,error,"manual reload helper unavailable")||!method;
    DeleteLocal(env,cls);if(failed||!same_owner())return false;
    JValue index{};index.i=selected_index;
    const std::int32_t value=returns_int?EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA)(env,player,method,nullptr):
        EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA)(env,player,method,selected_index>=0?&index:nullptr);
    if(ClearException(env,error,"manual reload helper failed")||!same_owner())return false;
    result=value;return true;
}

bool JavaPlayerBridge::TryKeepManualReloadAlive(std::string* error) noexcept {
    bool valid=false;
    const bool read=CallManualReloadBoolean("cojvrKeepManualReloadAlive",valid,error);
    if(read&&valid){manual_reload_owned_=true;manual_reload_request_pending_=false;}
    return read&&valid;
}

bool JavaPlayerBridge::TryInsertManualRound(bool& accepted,std::string* error,const int selected_index) noexcept {
    accepted=false;
    if(selected_index < -1 || selected_index > 1)return false;
    return manual_reload_owned_&&CallManualReloadBoolean(selected_index>=0?
        "cojvrInsertManualIndexedRound":"cojvrInsertManualRound",accepted,error,selected_index);
}

bool JavaPlayerBridge::TryOpenSchofield(int hand,bool& accepted,std::string* error) noexcept {
    accepted=false;
    return single_round_reload_pending_&&manual_reload_request_pending_&&(hand==0||hand==1)&&
        CallManualReloadBoolean("cojvrOpenSchofield",accepted,error,hand);
}
bool JavaPlayerBridge::TryOpenDualSchofield(int hand,bool& accepted,std::string* error) noexcept {
    accepted=false;
    return single_round_reload_pending_&&manual_reload_request_pending_&&(hand==0||hand==1)&&
        CallManualReloadBoolean("cojvrOpenDualSchofield",accepted,error,hand);
}
bool JavaPlayerBridge::TryPlayManualDryFire(int hand,bool& accepted,std::string* error) noexcept {
    accepted=false;
    return (hand==0||hand==1)&&CallManualReloadBoolean("cojvrPlayManualDryFire",accepted,error,hand);
}

bool JavaPlayerBridge::TryUnloadSchofield(CoJSchofieldUnloadResult& result,std::string* error) noexcept {
    result=CoJSchofieldUnloadResult::fault;
    std::int32_t value=0;
    if(!manual_reload_owned_||!CallManualReloadHelper("cojvrUnloadSchofield",value,error,-1,true))return false;
    if(value < -1 || value > 2){SetError(error,"unknown Schofield unload result");return false;}
    result=static_cast<CoJSchofieldUnloadResult>(value);return true;
}

bool JavaPlayerBridge::TryInsertSchofieldBundle(bool& accepted,std::string* error) noexcept {
    accepted=false;
    return manual_reload_owned_&&CallManualReloadBoolean("cojvrInsertSchofieldBundle",accepted,error);
}

bool JavaPlayerBridge::CancelManualReload(std::string* error,bool wait_for_retirement) noexcept {
    if(!manual_reload_owned_)return true;
    manual_reload_retirement_pending_|=wait_for_retirement;
    if(!being_)return false;
    // Closing runs native Set/Clear callbacks and may replace the skin/attachment.
    // Never restore an old VR capture over that new native state. A failed
    // restore retains its owner; stop supervision and leave the native watchdog.
    if(!RestoreTrackedHands(error)||!RestoreTrackedWeapons(error))return false;
    void* const player=being_;
    void* const vm=vm_;
    const auto generation=being_generation_;
    const auto current=[&]() noexcept {
        return being_==player&&vm_==vm&&being_generation_==generation;
    };
    void* env=Environment(error);
    constexpr std::size_t required[]{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,
        kGetObjectClass,kGetMethodId,kCallVoidMethodA};
    for(auto slot:required)if(!EnvFunction<void*>(env,slot)){
        SetError(error,"required manual cancel JNI functions are unavailable");return false;
    }
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto lookup=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto call=EnvFunction<CallVoidMethodAFn>(env,kCallVoidMethodA);
    if(!env||!cls_fn||!lookup||!call||ClearException(env,error,"manual cancel entry")||!current())return false;
    void* cls=cls_fn(env,player);
    if(ClearException(env,error,"manual cancel class")||!cls){DeleteLocal(env,cls);return false;}
    void* method=lookup(env,cls,"cojvrCancelReloadProbe","()V");
    const bool failed=ClearException(env,error,"manual cancel helper unavailable")||!method;
    DeleteLocal(env,cls);if(failed||!current())return false;
    call(env,player,method,nullptr);
    if(ClearException(env,error,"manual cancel failed")||!current())return false;
    if(manual_reload_retirement_pending_){
        // A void cancel request may fail to find ReloadEnd or be vetoed by
        // native callbacks. Keep ownership and retry until its probe is cleared.
        constexpr std::size_t proof_slots[]{kGetFieldId,kGetIntField,kGetObjectField,kCallBooleanMethodA};
        for(auto slot:proof_slots)if(!EnvFunction<void*>(env,slot))return false;
        using namespace long_gun_observer_detail;
        Reader reader{env};
        auto type=reader.Class(player);
        auto status=reader.Field(type,"cojvrReloadProbeStatus","I");
        auto weapon=reader.Field(type,"cojvrReloadProbeWeapon","LWeapon;");
        auto machine=reader.Field(type,"cojvrReloadProbeMachine","LPlayerStateMashine;");
        auto reloading=reader.Method(type,"IsWeaponReloading","()Z");
        if(!reader.ok||!current())return false;
        const int observed_status=reader.IntField(player,status);
        if(!reader.ok||!current())return false;
        const bool never_admitted=manual_reload_request_pending_&&observed_status==0;
        if(observed_status>0)manual_reload_request_pending_=false;
        if(observed_status!=4&&!never_admitted)return false;
        for(unsigned repeat=0;repeat<2;++repeat){
            if(reader.IntField(player,status)!=observed_status||!reader.ok||!current())return false;
            auto retained_weapon=reader.ObjectField(player,weapon);
            if(!reader.ok||retained_weapon.value||!current())return false;
            auto retained_machine=reader.ObjectField(player,machine);
            if(!reader.ok||retained_machine.value||!current())return false;
            if(reader.Bool(player,reloading)||!reader.ok||!current())return false;
        }
        manual_reload_retirement_pending_=false;
    }
    manual_reload_request_pending_=false;
    manual_reload_owned_=false;return true;
}

bool JavaPlayerBridge::TryObserveNativeReloadRecoveryOwner(CoJMotionReloadOwner& owner,
    CoJMotionReloadDiagnostic* diagnostic) noexcept {
    owner={};
    if(diagnostic)*diagnostic={};
    if(!being_)return false;
    const auto player=being_;
    const auto generation=being_generation_;
    const bool observed=ReadCoJNativeReloadRecoveryOwner(Environment(nullptr),player,owner,diagnostic);
    if(player!=being_ || generation!=being_generation_) {
        owner={};
        if(diagnostic){*diagnostic={};diagnostic->reason=CoJMotionReloadRejectReason::invalid_context;}
        return false;
    }
    return observed;
}

bool JavaPlayerBridge::TryObserveInteractionSelection(CoJInteractionSelection& selection) noexcept {
    selection={};
    if(!being_)return false;
    const auto player=being_;
    const auto generation=being_generation_;
    const bool observed=ReadCoJInteractionSelection(Environment(nullptr),player,selection);
    if(player!=being_ || generation!=being_generation_){selection={};return false;}
    return observed;
}

bool JavaPlayerBridge::TryObserveMotionReloadWeaponClassName(int hand,
    const char*& class_name) noexcept {
    class_name = nullptr;
    return being_ && ReadCoJMotionReloadWeaponClassName(
        Environment(nullptr), being_, hand, class_name);
}

bool JavaPlayerBridge::ClearSingleRoundReloadField(void* env, std::string* error) noexcept {
    if (!being_) {
        SetError(error, "pending reload owner unavailable for cancellation");
        return false;
    }
    constexpr std::size_t required[]{kGetObjectClass, kGetFieldId, kSetObjectField,
        kDeleteLocalRef, kExceptionOccurred, kExceptionClear};
    for (auto slot : required) if (!EnvFunction<void*>(env, slot)) {
        SetError(error, "pending reload ticket JNI functions unavailable");
        return false;
    }
    if (ClearException(env, error, "pending reload ticket clear entry")) return false;
    void* cls = EnvFunction<GetObjectClassFn>(env, kGetObjectClass)(env, being_);
    bool failed = ClearException(env, error, "pending reload player class lookup") || !cls;
    void* field = nullptr;
    if (!failed) {
        field = EnvFunction<GetFieldIdFn>(env, kGetFieldId)(
            env, cls, "cojvrManualReloadWeapon", "LWeapon;");
        failed = ClearException(env, error, "pending reload field unavailable") || !field;
    }
    DeleteLocal(env, cls);
    if (failed) {
        SetError(error, "pending reload field unavailable; no ticket action");
        return false;
    }
    EnvFunction<SetObjectFieldFn>(env, kSetObjectField)(env, being_, field, nullptr);
    if (ClearException(env, error, "pending reload ticket clear failed")) return false;
    single_round_reload_pending_ = false;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::ClearSingleRoundReload(std::string* error) noexcept {
    // Per-frame cancellation must not attach to the VM or look up optional
    // patch fields unless this bridge owns a publication (even a failed one).
    if (!single_round_reload_pending_) { SetError(error, ""); return true; }
    if (!being_) {
        SetError(error, "pending reload owner unavailable for cancellation");
        return false;
    }
    return ClearSingleRoundReloadField(Environment(error), error);
}

bool JavaPlayerBridge::TryArmSingleRoundReload(CoJMotionReloadOwner owner,
    std::string* error) noexcept {
    // Never touch the native-owned cojvrSingleRoundWeapon. The pending field
    // is consumed by accepted ReloadWeapon(I); the parent clears pending after
    // immediate action31 dispatch (including failure), Square or cancellation.
    if (single_round_reload_pending_ && !ClearSingleRoundReload(error)) return false;
    if (!being_ || !owner.valid || !owner.SupportsManual() ||
        owner.armed_hand < 0 || owner.armed_hand > 1 ||
        owner.weapon_id == 0) {
        SetError(error, "invalid pending reload owner"); return false;
    }
    void* const player=being_;
    const auto generation=being_generation_;
    const auto same_player=[&]() noexcept {return being_==player&&being_generation_==generation;};
    void* env = Environment(error);
    constexpr std::size_t required[]{kFindClass, kGetObjectClass, kGetMethodId,
        kCallObjectMethodA, kCallIntMethodA, kIsSameObject, kGetFieldId,
        kSetObjectField, kDeleteLocalRef, kExceptionOccurred, kExceptionClear};
    for (auto slot : required) if (!EnvFunction<void*>(env, slot)) {
        SetError(error, "pending reload ticket JNI functions unavailable"); return false;
    }
    CoJMotionReloadOwner fresh{};
    const auto reverify=[&]() noexcept {
        if(!same_player())return false;
        const bool observed=owner.support_weapon_id?
            ReadCoJDualSchofieldReloadOwner(env,player,owner.armed_hand,false,fresh):
            ReadCoJMotionReloadOwner(env,player,fresh);
        return observed&&same_player()&&fresh.valid&&fresh.SupportsManual()&&fresh.kind==owner.kind&&
            fresh.armed_hand==owner.armed_hand&&fresh.weapon_id==owner.weapon_id&&
            fresh.support_weapon_id==owner.support_weapon_id;
    };
    if (!reverify()) {
        SetError(error, "pending reload owner changed or ineligible"); return false;
    }
    struct Locals {
        void* env;
        std::array<void*, 8> refs{};
        std::size_t count = 0;
        void* Keep(void* ref) noexcept { if (ref) refs[count++] = ref; return ref; }
        ~Locals() { while (count) DeleteLocal(env, refs[--count]); }
    } locals{env};
    const auto clean = [&]() noexcept {
        const bool operation_clean=!ClearException(env, error, "pending reload ticket JNI operation failed");
        if(!same_player()){SetError(error,"pending reload player changed during publication");return false;}
        return operation_clean;
    };
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto same = EnvFunction<IsSameObjectFn>(env, kIsSameObject);
    void* cls = locals.Keep(get_class(env, player));
    if (!clean() || !cls) return false;
    void* field = EnvFunction<GetFieldIdFn>(env, kGetFieldId)(
        env, cls, "cojvrManualReloadWeapon", "LWeapon;");
    if (!clean() || !field) { SetError(error, "pending reload field unavailable; no ticket action"); return false; }
    JValue hand{}; hand.i = owner.armed_hand;
    std::array<void*, 3> weapons{};
    constexpr const char* getters[]{"GetActualWeaponNotEmpty", "GetActiveWeapon", "GetDesiredWeapon"};
    for (std::size_t i = 0; i < weapons.size(); ++i) {
        void* method = get_method(env, cls, getters[i], "(I)LWeapon;");
        if (!clean() || !method) return false;
        weapons[i] = locals.Keep(call_object(env, player, method, &hand));
        if (!clean() || !weapons[i]) return false;
    }
    for (std::size_t i = 1; i < weapons.size(); ++i) {
        const bool equal = same(env, weapons[0], weapons[i]) != 0;
        if (!clean() || !equal) { SetError(error, "pending reload weapon identity changed"); return false; }
    }
    void* weapon_class = locals.Keep(get_class(env, weapons[0]));
    if (!clean() || !weapon_class) return false;
    bool allowed = false;
    for (const auto& profile : kCoJRevolvers) {
        if(!profile.single_round&&!profile.manual_supported)continue;
        void* candidate = EnvFunction<FindClassFn>(env, kFindClass)(env, profile.class_name);
        if (!clean() || !candidate) { DeleteLocal(env,candidate);return false; }
        const bool equal = same(env, weapon_class, candidate) != 0;
        // Each candidate is needed only for this comparison. Retaining the
        // growing profile list would exhaust the bounded eight-reference scope.
        DeleteLocal(env,candidate);
        if (!clean()) return false;
        allowed = allowed || (equal && profile.kind==owner.kind);
    }
    if (!allowed) { SetError(error, "weapon does not support this manual reload ticket kind"); return false; }
    void* id_method = get_method(env, weapon_class, "GetThisID", "()I");
    if (!clean() || !id_method) return false;
    const auto id = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA)(env, weapons[0], id_method, nullptr);
    if (!clean() || !IsCoJNativeObjectIdentity(owner.weapon_id) ||
        static_cast<std::uint32_t>(id) != owner.weapon_id) {
        SetError(error, "pending reload weapon ID changed"); return false;
    }
    // Recheck state after the acquisition and class/ID reads, then verify that
    // the acquired actual reference still denotes the freshly read actual.
    if (!reverify()) {
        SetError(error, "pending reload owner changed before publication"); return false;
    }
    void* actual_method = get_method(env, cls, getters[0], "(I)LWeapon;");
    if (!clean() || !actual_method) return false;
    void* actual = locals.Keep(call_object(env, player, actual_method, &hand));
    if (!clean() || !actual) return false;
    const bool equal = same(env, weapons[0], actual) != 0;
    if (!clean() || !equal) { SetError(error, "pending reload actual weapon replaced"); return false; }
    // Even an exceptional write may need cancellation; retain the owner until
    // a null write succeeds. Java's field owns its reference, no native global.
    single_round_reload_pending_ = true;
    EnvFunction<SetObjectFieldFn>(env, kSetObjectField)(env, player, field, weapons[0]);
    if (!clean()) { if(same_player())(void)ClearSingleRoundReloadField(env, nullptr); return false; }
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TryObserveStationaryWeapon(CoJStationaryWeaponOwner& owner) noexcept {
    owner={};
    if(!being_)return false;
    const auto generation=being_generation_;void* const player=being_;
    CoJStationaryWeaponOwner observed{};
    if(!ReadCoJStationaryWeaponOwner(Environment(nullptr),player,observed)||
        being_!=player||being_generation_!=generation)return false;
    owner=observed;return true;
}

bool JavaPlayerBridge::TryObserveStationaryAim(CoJStationaryAimRay& ray,std::string* error) noexcept {
    ray={};if(!being_)return false;
    SetError(error,"");
    const auto generation=being_generation_;void* const player=being_;
    struct FrameContext{JavaPlayerBridge* bridge;std::string* error;} context{this,error};
    const auto frame=[](void* context,void* object,int element,ElementWorldBasisTarget& out) noexcept {
        const auto& source=*static_cast<FrameContext*>(context);JavaPlayerPosition p{},u{},f{};out={};
        if(!source.bridge->ReadObjectElementFrame(object,element,p,u,f,source.error,true))return false;
        out={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};return true;
    };
    CoJStationaryAimRay observed;
    if(!ReadCoJStationaryAim(Environment(error),player,frame,&context,observed)||
        being_!=player||being_generation_!=generation){
        if(error&&error->empty())SetError(error,"stationary owner/mesh/barrel source unavailable or changed");
        return false;
    }
    ray=observed;return true;
}

bool JavaPlayerBridge::TryDispatchStationaryAim(CoJStationaryWeaponOwner owner,runtime::Vec2 degrees,
    bool& dispatched,std::string* error) noexcept {
    dispatched=false;
    if(!being_||!owner.active){SetError(error,"stationary aim owner unavailable");return false;}
    const auto generation=being_generation_;void* const player=being_;
    void* env=Environment(error);
    if(!env||!EnsureGameplayInputAccess(env,error))return false;
    const auto get=EnvFunction<GetStaticObjectFieldFn>(env,kGetStaticObjectField);
    if(!get)return false;
    void* controller=get(env,lawman_game_class_,input_controller_field_);
    if(ClearException(env,error,"stationary input controller read failed")||!controller){DeleteLocal(env,controller);return false;}
    const bool ok=DispatchCoJStationaryAim(env,player,controller,input_settings_class_,owner,degrees,dispatched);
    DeleteLocal(env,controller);
    if(!ok||being_!=player||being_generation_!=generation){
        dispatched=false;SetError(error,"stationary aim native boundary rejected");return false;
    }
    SetError(error,"");return true;
}

bool JavaPlayerBridge::TryObserveMounted(bool& mounted) noexcept {
    mounted=false;
    if (!being_) return false;
    void* env=Environment(nullptr);
    const auto get_class=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto get_method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto call=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    if (!get_class || !get_method || !call ||
        !EnvFunction<ExceptionOccurredFn>(env,kExceptionOccurred) ||
        !EnvFunction<ExceptionClearFn>(env,kExceptionClear) ||
        !EnvFunction<DeleteLocalRefFn>(env,kDeleteLocalRef)) return false;
    if (ClearException(env,nullptr,"mounted observation entry")) return false;
    void* cls=get_class(env,being_);
    if (ClearException(env,nullptr,"mounted class lookup") || !cls) {
        DeleteLocal(env,cls);return false;
    }
    // The shipped HumanBeing predicate only reads m_cHorse != null. Resolve on
    // the current verified player; do not retain a stale owner or infer HUD state.
    void* method=get_method(env,cls,"IsRidingHorse","()Z");
    if (ClearException(env,nullptr,"IsRidingHorse lookup") || !method) {
        DeleteLocal(env,cls);return false;
    }
    const bool value=call(env,being_,method,nullptr)!=0;
    DeleteLocal(env,cls);
    if (ClearException(env,nullptr,"IsRidingHorse observation")) return false;
    mounted=value;return true;
}

bool JavaPlayerBridge::TryObserveMountedMotion(CoJMountedMotionSnapshot& observation) noexcept {
    observation={};
    void* player=being_;
    const auto generation=being_generation_;
    if(!player||!generation)return false;
    CoJMountedMotionSnapshot sample{};
    if(!ReadCoJMountedMotion(Environment(nullptr),player,sample)||
        player!=being_||generation!=being_generation_)return false;
    sample.player_generation=generation;observation=sample;return true;
}

void CoJContextualShoulderState::Update(runtime::GameplayInputState& input,
    const bool observation_available, const bool mounted, const std::uint64_t generation) noexcept {
    const bool held=input.kick;
    input.kick=false;
    if (!input.active || !observation_available || generation==0 ||
        (input.digital_available&(1U<<9))==0) {
        input.run=false;known_=false;release_required_=true;pressed_=false;return;
    }
    if (!known_ || generation_!=generation || mounted_!=mounted) {
        release_required_=true;pressed_=false;
    }
    known_=true;generation_=generation;mounted_=mounted;
    if (!held) release_required_=false;
    if (!release_required_) {
        if (mounted) input.run|=held;
        else input.kick=held&&!pressed_;
    }
    pressed_=held;
}

bool JavaPlayerBridge::TryObserveGameplayUi(CoJGameplayUiSnapshot& ui) noexcept {
    ui = {};
    if (!being_) {
        gameplay_ui_cache_ = {};
        gameplay_ui_sample_tick_ = 0;
        gameplay_ui_sample_valid_ = false;
        return false;
    }
    const auto tick = GetTickCount64();
    if (gameplay_ui_player_generation_ != being_generation_ ||
        !gameplay_ui_sample_tick_ || tick - gameplay_ui_sample_tick_ >= 100) {
        gameplay_ui_cache_ = {};
        gameplay_ui_player_generation_ = being_generation_;
        gameplay_ui_sample_tick_ = tick;
        gameplay_ui_sample_valid_ = ReadCoJGameplayUi(Environment(nullptr), being_, gameplay_ui_cache_,ui_language_);
    }
    ui = gameplay_ui_cache_;
    return gameplay_ui_sample_valid_;
}

bool JavaPlayerBridge::TryObserveSubtitleState(
    CoJSubtitleRuntimeState& state,
    std::string* error) noexcept {
    state = {};
    void* env = Environment(error);
    if (!env) return false;

    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_object_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_boolean = EnvFunction<GetBooleanFieldFn>(env, kGetBooleanField);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!find_class || !get_static_field || !get_static_object || !get_object_class ||
        !get_field || !get_boolean || !get_method || !call_boolean) {
        SetError(error, "required JNI subtitle observation functions are unavailable");
        return false;
    }

    void* lawman_game = find_class(env, "LawmanGame");
    if (!lawman_game || ClearException(env, error, "FindClass(LawmanGame) for subtitles failed")) {
        DeleteLocal(env, lawman_game);
        return false;
    }
    void* settings_field = get_static_field(env, lawman_game, "sm_cSettings", "LSettings;");
    if (!settings_field || ClearException(env, error, "LawmanGame.sm_cSettings lookup failed")) {
        DeleteLocal(env, lawman_game);
        return false;
    }
    void* settings = get_static_object(env, lawman_game, settings_field);
    DeleteLocal(env, lawman_game);
    if (!settings || ClearException(env, error, "LawmanGame.sm_cSettings read failed")) {
        DeleteLocal(env, settings);
        return false;
    }
    void* settings_class = get_object_class(env, settings);
    void* subtitles_field = settings_class
        ? get_field(env, settings_class, "bSubtitles", "Z")
        : nullptr;
    if (!settings_class || !subtitles_field ||
        ClearException(env, error, "Settings.bSubtitles lookup failed")) {
        DeleteLocal(env, settings_class);
        DeleteLocal(env, settings);
        return false;
    }
    state.subtitles_enabled = get_boolean(env, settings, subtitles_field) != 0;
    const bool settings_read_failed =
        ClearException(env, error, "Settings.bSubtitles read failed");
    DeleteLocal(env, settings_class);
    DeleteLocal(env, settings);
    if (settings_read_failed) return false;

    void* dialog_class = find_class(env, "Dialog");
    if (!dialog_class || ClearException(env, error, "FindClass(Dialog) failed")) {
        DeleteLocal(env, dialog_class);
        return false;
    }
    void* playing_dialog_field =
        get_static_field(env, dialog_class, "cPlayingDialog", "LDialog;");
    if (!playing_dialog_field ||
        ClearException(env, error, "Dialog.cPlayingDialog lookup failed")) {
        DeleteLocal(env, dialog_class);
        return false;
    }
    void* dialog = get_static_object(env, dialog_class, playing_dialog_field);
    if (ClearException(env, error, "Dialog.cPlayingDialog read failed")) {
        DeleteLocal(env, dialog);
        DeleteLocal(env, dialog_class);
        return false;
    }
    state.dialog_playing = dialog != nullptr;
    if (!dialog) {
        DeleteLocal(env, dialog_class);
        return true;
    }

    void* current_line_field = get_field(env, dialog_class, "m_bCurrentLineVisible", "Z");
    void* subtitles_visible_method = get_method(env, dialog_class, "AreSubtitlesVisible", "()Z");
    if (!current_line_field || !subtitles_visible_method ||
        ClearException(env, error, "Dialog subtitle-state lookup failed")) {
        DeleteLocal(env, dialog);
        DeleteLocal(env, dialog_class);
        return false;
    }
    state.current_line_visible = get_boolean(env, dialog, current_line_field) != 0;
    state.dialog_subtitle_visible =
        call_boolean(env, dialog, subtitles_visible_method, nullptr) != 0;
    const bool dialog_read_failed =
        ClearException(env, error, "Dialog subtitle-state read failed");
    DeleteLocal(env, dialog);
    DeleteLocal(env, dialog_class);
    return !dialog_read_failed;
}

void JavaPlayerBridge::ClearDynamiteMotionOwner(void* env) noexcept {
    dynamite_motion_player_=0;
    dynamite_motion_native_weapon_id_=0;
    if (!dynamite_motion_weapon_) return;
    const auto release=EnvFunction<DeleteGlobalRefFn>(env,kDeleteWeakGlobalRef);
    if (!release) return;
    release(env,dynamite_motion_weapon_);
    dynamite_motion_weapon_=nullptr;
}

bool JavaPlayerBridge::TryObserveDynamiteMotionOwner(std::uint64_t& owner,
    std::uint32_t* native_weapon_id) noexcept {
    owner=0;
    if (native_weapon_id) *native_weapon_id=0;
    void* const player=being_;
    const auto generation=being_generation_;
    if (!player || !generation) return false;
    void* const env=Environment(nullptr);
    const auto cls=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto weak=EnvFunction<NewGlobalRefFn>(env,kNewWeakGlobalRef);
    if (!cls || !method || !object || !integer || !same || !weak ||
        !EnvFunction<DeleteGlobalRefFn>(env,kDeleteWeakGlobalRef) ||
        !EnvFunction<DeleteLocalRefFn>(env,kDeleteLocalRef) ||
        !EnvFunction<ExceptionOccurredFn>(env,kExceptionOccurred) ||
        !EnvFunction<ExceptionClearFn>(env,kExceptionClear)) return false;

    void* const type=cls(env,player);
    bool ok=!ClearException(env,nullptr,"dynamite motion player class") && type;
    void* const get_owner=ok?method(env,type,"cojvrGetDynamiteMotionOwner","()LWeapon;"):nullptr;
    ok=!ClearException(env,nullptr,"dynamite motion capability") && ok && get_owner;
    DeleteLocal(env,type);
    void* const weapon=ok?object(env,player,get_owner,nullptr):nullptr;
    ok=!ClearException(env,nullptr,"dynamite motion owner") && ok && weapon;
    void* const weapon_type=ok?cls(env,weapon):nullptr;
    ok=!ClearException(env,nullptr,"dynamite motion weapon class") && ok && weapon_type;
    void* const get_id=ok?method(env,weapon_type,"GetThisID","()I"):nullptr;
    ok=!ClearException(env,nullptr,"dynamite motion weapon ID method") && ok && get_id;
    std::uint32_t weapon_id=0;
    if (ok) {
        weapon_id=static_cast<std::uint32_t>(integer(env,weapon,get_id,nullptr));
        ok=!ClearException(env,nullptr,"dynamite motion weapon ID") &&
            IsCoJNativeObjectIdentity(weapon_id);
    }
    DeleteLocal(env,weapon_type);
    if (ok && being_==player && being_generation_==generation) {
        const bool retained=dynamite_motion_weapon_ && dynamite_motion_player_==generation &&
            dynamite_motion_native_weapon_id_==weapon_id &&
            same(env,weapon,dynamite_motion_weapon_)!=0;
        ok=!ClearException(env,nullptr,"dynamite motion identity");
        if (ok && !retained) {
            ClearDynamiteMotionOwner(env);
            dynamite_motion_weapon_=weak(env,weapon);
            ok=!ClearException(env,nullptr,"dynamite motion weak reference") && dynamite_motion_weapon_;
            if (ok) {
                if (++dynamite_motion_serial_==0) ++dynamite_motion_serial_;
                dynamite_motion_player_=generation;
                dynamite_motion_native_weapon_id_=weapon_id;
            }
        }
        if (ok) {
            owner=dynamite_motion_serial_;
            if (native_weapon_id) *native_weapon_id=weapon_id;
        }
    }
    DeleteLocal(env,weapon);
    if (!owner) ClearDynamiteMotionOwner(env);
    return owner!=0;
}

bool JavaPlayerBridge::DynamiteMotionTargetMatches(void* env, void* targets) noexcept {
    void* const player=being_;
    const auto generation=being_generation_;
    const auto find=EnvFunction<FindClassFn>(env,kFindClass);
    const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto get=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    const auto instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto eligible=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    if (!player || !generation || !find || !field || !get || !instance || !same || !eligible)
        return false;
    void* const controller=find(env,"PlayerController");
    bool ok=!ClearException(env,nullptr,"dynamite motion controller class") && controller;
    void* const controlled=ok?field(env,controller,"m_cControlledPlayer","LIControlledPlayer;"):nullptr;
    ok=!ClearException(env,nullptr,"dynamite motion controller player field") && ok && controlled;
    bool matched=false;
    void* node=targets;
    for (unsigned count=0;ok && node && count<64;++count) {
        void* const target=get(env,node,input_target_item_target_field_);
        ok=!ClearException(env,nullptr,"dynamite motion input target");
        const bool executable=ok && target && eligible(env,target,input_target_can_execute_method_,nullptr);
        ok=!ClearException(env,nullptr,"dynamite motion input eligibility") && ok;
        const bool dispatchable=ok && executable && instance(env,target,game_object_class_);
        ok=!ClearException(env,nullptr,"dynamite motion target type") && ok;
        if (ok && dispatchable) {
            const bool controller_matches=!matched && instance(env,target,controller);
            if (ClearException(env,nullptr,"dynamite motion input controller") || !controller_matches) ok=false;
            void* const controlled_player=ok?get(env,target,controlled):nullptr;
            ok=!ClearException(env,nullptr,"dynamite motion controlled player") && ok;
            matched=ok && controlled_player && same(env,player,controlled_player);
            ok=!ClearException(env,nullptr,"dynamite motion controlled identity") && matched;
            DeleteLocal(env,controlled_player);
        }
        DeleteLocal(env,target);
        void* const next=ok?get(env,node,input_target_item_next_field_):nullptr;
        ok=!ClearException(env,nullptr,"dynamite motion next input target") && ok;
        if (count!=0) DeleteLocal(env,node);
        node=next;
    }
    const bool exhausted=node!=nullptr;
    if (node!=targets) DeleteLocal(env,node);
    DeleteLocal(env,controller);
    return ok && !exhausted && matched && being_==player && being_generation_==generation;
}

bool JavaPlayerBridge::TryObserveDynamiteTrace(CoJDynamiteTrace& trace) noexcept {
    void* const player = being_;
    const auto generation = being_generation_;
    if (!player || !generation) return false;
    void* const env = Environment(nullptr);
    if (!env) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_int = EnvFunction<GetIntFieldFn>(env, kGetIntField);
    const auto get_float = EnvFunction<GetFloatFieldFn>(env, kGetFloatField);
    if (!get_class || !get_field || !get_int || !get_float ||
        !EnvFunction<ExceptionOccurredFn>(env, kExceptionOccurred) ||
        !EnvFunction<ExceptionClearFn>(env, kExceptionClear) ||
        !EnvFunction<DeleteLocalRefFn>(env, kDeleteLocalRef)) return false;
    void* const cls = get_class(env, player);
    bool ok = !ClearException(env, nullptr, "dynamite trace player class") && cls;
    const auto field = [&](const char* name, const char* type) noexcept -> void* {
        if (!ok) return nullptr;
        void* const id = get_field(env, cls, name, type);
        ok = !ClearException(env, nullptr, "dynamite trace field lookup") && id;
        return ok ? id : nullptr;
    };
    const auto integer = [&](const char* name) noexcept {
        void* const id = field(name, "I");
        if (!id) return 0;
        const auto value = get_int(env, player, id);
        ok = !ClearException(env, nullptr, "dynamite trace integer read");
        return value;
    };
    const auto real = [&](const char* name) noexcept {
        void* const id = field(name, "F");
        if (!id) return 0.0F;
        const auto value = get_float(env, player, id);
        ok = !ClearException(env, nullptr, "dynamite trace float read") && std::isfinite(value);
        return value;
    };
    auto latest = trace.player_generation == generation ? trace : CoJDynamiteTrace{};
    latest.player_generation = generation;
    const auto begin = static_cast<std::uint32_t>(integer("cojvrDynamiteBeginSerial"));
    const auto release = static_cast<std::uint32_t>(integer("cojvrDynamiteReleaseSerial"));
    if (ok && begin != latest.begin_serial) {
        latest.begin_serial = begin;
        latest.begin_weapon = static_cast<std::uint32_t>(integer("cojvrDynamiteBeginId"));
        latest.fuse_seconds = real("cojvrDynamiteFuseSeconds");
        latest.spark_handle = integer("cojvrDynamiteSpark");
        latest.smoke_handle = integer("cojvrDynamiteSmoke");
        ok = ok && latest.begin_weapon != 0;
    }
    if (ok && release != latest.release_serial) {
        latest.release_serial = release;
        latest.released_weapon = static_cast<std::uint32_t>(integer("cojvrDynamiteReleaseId"));
        latest.origin_cm = {real("cojvrDynamiteOriginX"), real("cojvrDynamiteOriginY"),
                            real("cojvrDynamiteOriginZ")};
        latest.velocity_cm_s = {real("cojvrDynamiteVelocityX"), real("cojvrDynamiteVelocityY"),
                                real("cojvrDynamiteVelocityZ")};
        ok = ok && latest.released_weapon != 0;
    }
    DeleteLocal(env, cls);
    if (!ok || player != being_ || generation != being_generation_) return false;
    trace = latest;
    return true;
}

bool JavaPlayerBridge::TryObserveWeaponShotDiagnostics(
    const int hand, CoJWeaponShotDiagnostics& state, std::string* error) noexcept {
    state = {};
    if (hand < 0 || hand > 1 || (!being_ && !Refresh(error))) return false;
    void* env = Environment(error);
    if (!env || !being_) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_int = EnvFunction<GetIntFieldFn>(env, kGetIntField);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    if (!get_class || !get_method || !call_object || !get_field || !get_int || !call_int) return false;
    void* cls = get_class(env, being_);
    if (ClearException(env, error, "shot observer player class failed") || !cls) {
        DeleteLocal(env, cls); return false;
    }
    void* method = get_method(env, cls, "GetActiveWeapon", "(I)LWeapon;");
    const bool lookup_failed = ClearException(env, error, "shot observer weapon lookup failed");
    DeleteLocal(env, cls);
    if (lookup_failed || !method) return false;
    JValue args[1]{}; args[0].i = hand;
    void* weapon = call_object(env, being_, method, args);
    if (ClearException(env, error, "shot observer weapon read failed") || !weapon) {
        DeleteLocal(env, weapon); return false;
    }
    cls = get_class(env, weapon);
    bool ok = !ClearException(env, error, "shot observer weapon class failed") && cls;
    constexpr const char* names[]{"cojvrShotSerial", "cojvrHitSerial", "cojvrFxSerial",
        "cojvrFxStatus", "cojvrShotSuppressEffects", "cojvrCombHandle", "cojvrSmokeHandle"};
    CoJWeaponShotDiagnostics observed{};
    for (std::size_t i = 0; ok && i < std::size(names); ++i) {
        void* field = get_field(env, cls, names[i], "I");
        ok = !ClearException(env, error, "shot observer exact field unavailable") && field;
        if (ok) {
            const int value = get_int(env, weapon, field);
            if (i < observed.values.size()) observed.values[i] = value;
            else observed.fx_handles[i - observed.values.size()] = value;
            ok = !ClearException(env, error, "shot observer counter read failed");
        }
    }
    if (ok) {
        void* owner_method=get_method(env,cls,"GetThisID","()I");
        ok=!ClearException(env,error,"shot observer owner lookup failed") && owner_method;
        if (ok) {
            observed.owner_id=static_cast<std::uint32_t>(call_int(env,weapon,owner_method,nullptr));
            ok=!ClearException(env,error,"shot observer owner read failed") && observed.owner_id;
        }
    }
    DeleteLocal(env, cls);
    DeleteLocal(env, weapon);
    if (ok) { observed.valid = true; state = observed; }
    return ok;
}

bool JavaPlayerBridge::TryObserveVirtualHolsterReady() noexcept {
    if(!being_)return false;
    void* env=Environment(nullptr);
    constexpr std::size_t required[]{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,
        kGetObjectClass,kGetMethodId,kCallBooleanMethodA,kCallIntMethodA,kCallObjectMethodA};
    for(auto slot:required)if(!EnvFunction<void*>(env,slot))return false;
    if(ClearException(env,nullptr,"holster observation entry"))return false;
    const auto player=being_;const auto generation=being_generation_;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto lookup=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto boolean=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto object=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    void* cls=cls_fn(env,player);
    if(ClearException(env,nullptr,"holster player class")||!cls){DeleteLocal(env,cls);return false;}
    constexpr const char* names[]{"IsNotAlive","IsCarrying","IsWeaponReloading",
        "GetHandStateMashineState","GetHandStateMashineDestinyState","GetActualWeaponState","GetDesiredWeaponState",
        "GetWeaponNearby"};
    std::array<void*,8> methods{};
    bool valid=true;
    for(int i=0;i<8;++i){
        methods[i]=lookup(env,cls,names[i],i<3?"()Z":i==7?"()LWeapon;":"(I)I");
        if(ClearException(env,nullptr,"holster method lookup")||!methods[i]){valid=false;break;}
    }
    DeleteLocal(env,cls);if(!valid)return false;
    std::array<std::array<int,4>,2> states{};
    for(int pass=0;pass<2;++pass){
        // Native equipment buttons try ReplaceWeapons before WeaponToggle.
        // Reject that contextual path rather than swapping a world pickup.
        void* nearby=object(env,player,methods[7],nullptr);
        const bool nearby_failed=ClearException(env,nullptr,"holster nearby weapon");
        const bool has_nearby=nearby!=nullptr;DeleteLocal(env,nearby);
        if(nearby_failed||has_nearby)return false;
        for(int i=0;i<3;++i){
            const bool blocked=boolean(env,player,methods[i],nullptr)!=0;
            if(ClearException(env,nullptr,"holster native gate")||blocked)return false;
        }
        for(int h=0;h<2;++h){
            JValue arg{};arg.i=h;
            for(int i=0;i<4;++i){
                const int state=integer(env,player,methods[3+i],&arg);
                if(ClearException(env,nullptr,"holster hand state")||(state!=0&&state!=1)||
                    (i>0&&state!=states[h][0])||(pass>0&&state!=states[h][i]))return false;
                states[h][i]=state;
            }
        }
    }
    return player==being_&&generation==being_generation_;
}

bool JavaPlayerBridge::TryGetWeaponReloading(
    bool& reloading,
    std::string* error) noexcept {
    reloading = false;
    if (!being_ && !Refresh(error)) return false;

    void* env = Environment(error);
    if (!env || !being_) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!get_class || !get_method || !call_boolean) {
        SetError(error, "required JNI weapon-reload observation functions are unavailable");
        return false;
    }

    if (!weapon_reload_lookup_attempted_) {
        weapon_reload_lookup_attempted_ = true;
        void* player_class = get_class(env, being_);
        if (!player_class ||
            ClearException(env, error, "GetObjectClass(player weapon reload) failed")) {
            DeleteLocal(env, player_class);
            return false;
        }
        is_weapon_reloading_method_ =
            get_method(env, player_class, "IsWeaponReloading", "()Z");
        DeleteLocal(env, player_class);
        if (!is_weapon_reloading_method_ ||
            ClearException(env, error, "ArmedPlayerBeing.IsWeaponReloading lookup failed")) {
            is_weapon_reloading_method_ = nullptr;
            return false;
        }
    }
    if (!is_weapon_reloading_method_) {
        SetError(error, "player weapon-reload observation route is unavailable");
        return false;
    }

    const std::uint8_t value =
        call_boolean(env, being_, is_weapon_reloading_method_, nullptr);
    if (ClearException(env, error, "ArmedPlayerBeing.IsWeaponReloading call failed")) {
        return false;
    }
    reloading = value != 0;
    return true;
}

bool JavaPlayerBridge::TryPublishWeaponRay(
    const int hand, const JavaPlayerPosition& origin, const JavaPlayerPosition& direction,
    const bool valid, std::string* error) noexcept {
    if (hand < 0 || hand > 1 || !being_) return false;
    if(valid&&TrackedWeaponVisualOnly(hand))return false;
    if(valid&&!ValidateTrackedLongGunOwner(hand,true,error)){
        (void)TryPublishWeaponRay(hand,{}, {},false,error);return false;
    }
    const bool whip_cleared = valid || hand != 0 || ClearTrackedWhip(false, error);
    if (valid && (!std::isfinite(origin.x) || !std::isfinite(origin.y) || !std::isfinite(origin.z) ||
        !std::isfinite(direction.x) || !std::isfinite(direction.y) || !std::isfinite(direction.z))) return false;
    void* env = Environment(error);
    if (!env || !EnsureVectorAccess(env, error)) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    const auto set_object = EnvFunction<SetObjectFieldFn>(env, kSetObjectField);
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    if (!get_class || !get_field || !get_object || !set_object || !new_object) return false;
    ElementWorldBasisTarget barrel_frame{};
    if (valid) {
        JavaPlayerPosition measured_origin{}, measured_direction{};
        bool tracked_whip = false;
        if (hand == 0 && whip_frame_.valid && tracked_whip_) {
            void* active_whip = nullptr;
            const auto same = EnvFunction<IsSameObjectFn>(env, kIsSameObject);
            tracked_whip = ReadOwnedWhip(env, hand, active_whip, error) && active_whip && same &&
                same(env, active_whip, tracked_whip_);
            DeleteLocal(env, active_whip);
            if (!tracked_whip) {
                (void)TryPublishWeaponRay(hand, {}, {}, false);
                return false;
            }
            barrel_frame = whip_frame_;
        }
        if (!tracked_whip && !TryGetWeaponBarrel(hand, measured_origin, measured_direction, error, nullptr, &barrel_frame)) {
            (void)TryPublishWeaponRay(hand, {}, {}, false);
            return false;
        }
    }
    const char* names[] = {"cojvrRightOrigin", "cojvrLeftOrigin", "cojvrRightDirection", "cojvrLeftDirection",
        "cojvrRightFxUp", "cojvrLeftFxUp", "cojvrRightFxForward", "cojvrLeftFxForward"};
    void* cls = get_class(env, being_);
    if (!cls || ClearException(env, error, "weapon ray class unavailable")) { DeleteLocal(env, cls); return false; }
    const auto publish = [&](int index, const JavaPlayerPosition& value) noexcept {
        auto& field = weapon_ray_fields_[static_cast<std::size_t>(index)];
        if (!field) field = get_field(env, cls, names[index], "LVector;");
        if (ClearException(env, error, "exact shot-consumer fields unavailable") || !field) return false;
        if (!valid) {
            set_object(env, being_, field, nullptr);
            return !ClearException(env, error, "weapon ray clear failed");
        }
        void* vector = get_object(env, being_, field);
        if (ClearException(env, error, "weapon ray read failed")) { DeleteLocal(env, vector); return false; }
        const bool fresh = vector == nullptr;
        if (fresh) vector = new_object(env, vector_class_, vector_constructor_, nullptr);
        if (ClearException(env, error, "weapon ray construction failed") || !vector) { DeleteLocal(env, vector); return false; }
        bool ok = WriteVector(env, vector, value, error);
        if (ok && fresh) {
            set_object(env, being_, field, vector);
            ok = !ClearException(env, error, "weapon ray publication failed");
        }
        DeleteLocal(env, vector);
        return ok;
    };
    const bool origin_ok = publish(hand, origin);
    const bool direction_ok = publish(hand + 2, direction);
    const bool up_ok = publish(hand + 4, {barrel_frame.up.x, barrel_frame.up.y, barrel_frame.up.z});
    const bool forward_ok = publish(hand + 6, {barrel_frame.forward.x, barrel_frame.forward.y, barrel_frame.forward.z});
    if ((!origin_ok || !direction_ok || !up_ok || !forward_ok) && valid) {
        for (const int index : {hand, hand + 2, hand + 4, hand + 6}) {
            if (weapon_ray_fields_[index]) set_object(env, being_, weapon_ray_fields_[index], nullptr);
        }
        (void)ClearException(env, nullptr, "weapon ray publication rollback");
    }
    DeleteLocal(env, cls);
    return origin_ok && direction_ok && up_ok && forward_ok && whip_cleared;
}

bool JavaPlayerBridge::TryPublishInteractionRay(const JavaPlayerPosition& origin,
    const JavaPlayerPosition& direction, const bool valid, std::string* error) noexcept {
    if (!being_) return !valid;
    if (valid && (!std::isfinite(origin.x) || !std::isfinite(origin.y) || !std::isfinite(origin.z) ||
        !std::isfinite(direction.x) || !std::isfinite(direction.y) || !std::isfinite(direction.z) ||
        std::fabs(direction.x*direction.x + direction.y*direction.y + direction.z*direction.z - 1.0F) > .01F)) {
        (void)TryPublishInteractionRay({}, {}, false);
        SetError(error,"invalid interaction gaze ray");
        return false;
    }
    void* env = Environment(error);
    if (!env || (valid && !EnsureVectorAccess(env,error))) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto get_object = EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    const auto set_object = EnvFunction<SetObjectFieldFn>(env,kSetObjectField);
    const auto new_object = EnvFunction<NewObjectAFn>(env,kNewObjectA);
    if (!get_class || !get_field || !get_object || !set_object || !new_object) return false;
    void* cls = get_class(env,being_);
    if (ClearException(env,error,"interaction class read failed") || !cls) {
        DeleteLocal(env,cls); return false;
    }
    const char* names[]{"cojvrInteractionOrigin","cojvrInteractionDirection"};
    bool ok = true;
    for (std::size_t i=0;i<2;++i) {
        if (!interaction_ray_fields_[i]) interaction_ray_fields_[i]=get_field(env,cls,names[i],"LVector;");
        if (ClearException(env,error,"exact interaction field unavailable") || !interaction_ray_fields_[i]) ok=false;
    }
    const auto clear = [&]() noexcept {
        bool cleared=true;
        for (auto field : interaction_ray_fields_) {
            if (!field) continue;
            set_object(env,being_,field,nullptr);
            if (ClearException(env,error,"interaction clear failed")) cleared=false;
        }
        return cleared;
    };
    if (!ok || !valid) {
        const bool cleared=clear();
        DeleteLocal(env,cls);
        return ok && cleared;
    }
    const JavaPlayerPosition values[]{origin,direction};
    for (std::size_t i=0;i<2 && ok;++i) {
        void* vector=get_object(env,being_,interaction_ray_fields_[i]);
        ok=!ClearException(env,error,"interaction vector read failed");
        const bool fresh=vector==nullptr;
        if (ok && fresh) {
            vector=new_object(env,vector_class_,vector_constructor_,nullptr);
            ok=!ClearException(env,error,"interaction vector creation failed") && vector;
        }
        if (ok) ok=WriteVector(env,vector,values[i],error);
        if (ok && fresh) {
            set_object(env,being_,interaction_ray_fields_[i],vector);
            ok=!ClearException(env,error,"interaction publication failed");
        }
        DeleteLocal(env,vector);
    }
    if (!ok) (void)clear();
    DeleteLocal(env,cls);
    return ok;
}

bool JavaPlayerBridge::RestoreTrackedWeapons(std::string* error, const int only_hand) noexcept {
    bool ok = true;
    void* env = nullptr;
    for (std::size_t hand = 0; hand < weapon_overlays_.size(); ++hand) {
        if (only_hand >= 0 && hand != static_cast<std::size_t>(only_hand)) continue;
        auto& overlay = weapon_overlays_[hand];
        if (!overlay.weapon) continue;
        if (!env) env = Environment(error);
        bool restored = env != nullptr;
        if (restored && overlay.active) {
            JavaPlayerPosition actor{};
            restored = TryGetPosition(actor, error);
            const cojvr::runtime::Vec3 delta{actor.x-overlay.actor_at_capture.x,
                actor.y-overlay.actor_at_capture.y, actor.z-overlay.actor_at_capture.z};
            if (restored) {
                for (auto& frame : overlay.natural) {
                    frame.position = {frame.position.x+delta.x, frame.position.y+delta.y, frame.position.z+delta.z};
                }
                overlay.actor_at_capture = actor;
            }
            const bool actor_read = restored;
            for (std::size_t i = 0; i < overlay.natural.size(); ++i) {
                if (!actor_read) break;
                auto& frame = overlay.natural[i];
                const auto j = [](cojvr::runtime::Vec3 v) { return JavaPlayerPosition{v.x, v.y, v.z}; };
                if (!WriteObjectElementFrame(overlay.weapon, static_cast<int>(i), j(frame.up), j(frame.forward), j(frame.position), error)) restored = false;
            }
            for (std::size_t i = 0; restored && i < overlay.natural.size(); ++i) {
                JavaPlayerPosition p{}, u{}, f{};
                const auto& n = overlay.natural[i];
                restored = ReadObjectElementFrame(overlay.weapon, static_cast<int>(i), p, u, f, error) &&
                    std::fabs(p.x-n.position.x) < 0.1F && std::fabs(p.y-n.position.y) < 0.1F && std::fabs(p.z-n.position.z) < 0.1F &&
                    std::fabs(u.x-n.up.x) < 0.02F && std::fabs(u.y-n.up.y) < 0.02F && std::fabs(u.z-n.up.z) < 0.02F &&
                    std::fabs(f.x-n.forward.x) < 0.02F && std::fabs(f.y-n.forward.y) < 0.02F && std::fabs(f.z-n.forward.z) < 0.02F;
            }
        }
        if (!restored) { weapon_overlay_faulted_ = true; ok = false; continue; }
        if (const auto del = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) del(env, overlay.weapon);
        overlay = {};
    }
    return ok;
}

bool JavaPlayerBridge::ReadOwnedWhip(void* env, const int hand, void*& whip, std::string* error) noexcept {
    whip=nullptr;
    if (!env || !being_ || hand<0 || hand>1) return false;
    const auto cls=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto call=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto find=EnvFunction<FindClassFn>(env,kFindClass);
    const auto instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto object=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    const auto boolean=EnvFunction<GetBooleanFieldFn>(env,kGetBooleanField);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    if (!cls || !method || !call || !find || !instance || !field || !object || !boolean || !same) return false;
    void* player_class=cls(env,being_);
    void* active=player_class ? method(env,player_class,"GetActiveWeapon","(I)LWeapon;") : nullptr;
    const bool failed=ClearException(env,error,"whip active weapon lookup failed") || !active;
    DeleteLocal(env,player_class);
    if (failed) return false;
    JValue args[1]{};args[0].i=hand;
    void* weapon=call(env,being_,active,args);
    if (ClearException(env,error,"whip active weapon read failed")) { DeleteLocal(env,weapon);return false; }
    if (!weapon) return true;
    void* whip_class=find(env,"WeaponWhip");
    if (ClearException(env,error,"exact whip class unavailable") || !whip_class) { DeleteLocal(env,weapon);DeleteLocal(env,whip_class);return false; }
    const bool is_whip=instance(env,weapon,whip_class)!=0;
    if (ClearException(env,error,"whip instance check failed")) { DeleteLocal(env,weapon);DeleteLocal(env,whip_class);return false; }
    if (!is_whip) { DeleteLocal(env,weapon);DeleteLocal(env,whip_class);return true; }
    void* owner_id=field(env,whip_class,"cOwnerAPB","LArmedPlayerBeing;");
    void* hands_id=field(env,whip_class,"m_bInHands","Z");
    bool valid=!ClearException(env,error,"whip ownership fields unavailable") && owner_id && hands_id;
    void* owner=valid ? object(env,weapon,owner_id) : nullptr;
    valid=valid && !ClearException(env,error,"whip owner read failed") && owner && same(env,owner,being_);
    if (valid) {
        const bool in_hands=boolean(env,weapon,hands_id)!=0;
        valid=!ClearException(env,error,"whip inventory state read failed") && in_hands;
    }
    DeleteLocal(env,owner);DeleteLocal(env,whip_class);
    if (!valid) { DeleteLocal(env,weapon);SetError(error,"whip is not owned/in hands of current player");return false; }
    whip=weapon;return true;
}

bool JavaPlayerBridge::TryGetActiveWhip(const int hand, bool& active, std::string* error) noexcept {
    active=false;
    void* env=Environment(error);void* whip=nullptr;
    const bool ok=ReadOwnedWhip(env,hand,whip,error);
    active=ok && whip;DeleteLocal(env,whip);return ok;
}

bool JavaPlayerBridge::ClearTrackedWhip(const bool release, std::string* error) noexcept {
    whip_frame_={};
    if (!tracked_whip_) return true;
    void* env=Environment(error);
    const auto get=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    const auto set=EnvFunction<SetObjectFieldFn>(env,kSetObjectField);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef);
    if (!env || !get || !set || !same || !del) return false;
    // Preflight every field before clearing any; retain references on ambiguity.
    for (std::size_t i=0;i<whip_fields_.size();++i) {
        if (!whip_fields_[i]) continue;
        void* value=get(env,tracked_whip_,whip_fields_[i]);
        const bool valid=!ClearException(env,error,"whip pose clear read failed") &&
            (!value || (whip_vectors_[i] && same(env,value,whip_vectors_[i])));
        DeleteLocal(env,value);
        if (!valid) { SetError(error,"whip pose field ownership changed");return false; }
    }
    for (void* id:whip_fields_) if (id) {
        set(env,tracked_whip_,id,nullptr);
        if (ClearException(env,error,"whip pose clear failed")) return false;
        void* actual = get(env, tracked_whip_, id);
        const bool cleared = !ClearException(env, error, "whip clear verification failed") && !actual;
        DeleteLocal(env, actual);
        if (!cleared) return false;
    }
    if (release) {
        for (void* vector:whip_vectors_) if (vector) del(env,vector);
        del(env,tracked_whip_);tracked_whip_=nullptr;whip_fields_={};whip_vectors_={};
    }
    return true;
}

bool JavaPlayerBridge::TryPublishTrackedWhip(const int hand, const ElementWorldBasisTarget& socket,
    std::string* error) noexcept {
    if (!ClearTrackedWhip(false,error) || hand!=0) return false;
    void* env=Environment(error);void* whip=nullptr;
    if (!ReadOwnedWhip(env,hand,whip,error) || !whip) return false;
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto global=EnvFunction<NewGlobalRefFn>(env,kNewGlobalRef);
    const auto cls=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto floating=EnvFunction<GetFloatFieldFn>(env,kGetFloatField);
    const auto get=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    const auto set=EnvFunction<SetObjectFieldFn>(env,kSetObjectField);
    const auto create=EnvFunction<NewObjectAFn>(env,kNewObjectA);
    if (!same || !global || !cls || !field || !floating || !get || !set || !create || !EnsureVectorAccess(env,error)) {
        DeleteLocal(env,whip);return false;
    }
    if (tracked_whip_ && !same(env,tracked_whip_,whip) && !ClearTrackedWhip(true,error)) { DeleteLocal(env,whip);return false; }
    void* type=cls(env,whip);
    if (ClearException(env,error,"whip pose class unavailable") || !type) { DeleteLocal(env,type);DeleteLocal(env,whip);return false; }
    cojvr::runtime::Vec3 offsets{};
    const char* offset_names[]={"m_fPositionLeft","m_fPositionUp","m_fPositionForward"};
    float* components[]={&offsets.x,&offsets.y,&offsets.z};
    bool ok=true;
    for (std::size_t i=0;i<3 && ok;++i) {
        void* id=field(env,type,offset_names[i],"F");
        ok=!ClearException(env,error,"whip attachment offset unavailable") && id;
        if (ok) { *components[i]=floating(env,whip,id);ok=!ClearException(env,error,"whip attachment offset failed"); }
    }
    const auto frame=ok ? BuildCoJWhipFrame(socket,offsets) : ElementWorldBasisTarget{};
    ok=ok && frame.valid;
    const char* names[]={"cojvrTrackedPosition","cojvrTrackedUp","cojvrTrackedForward"};
    const cojvr::runtime::Vec3 values[]={frame.position,frame.up,frame.forward};
    // On first use, never overwrite another writer's cache. Check the complete
    // inventory before publishing even the first component.
    for (std::size_t i=0;i<3 && ok;++i) {
        if (!whip_fields_[i]) whip_fields_[i]=field(env,type,names[i],"LVector;");
        ok=!ClearException(env,error,"exact whip pose cache unavailable") && whip_fields_[i];
        void* value=ok ? get(env,whip,whip_fields_[i]) : nullptr;
        ok=ok && !ClearException(env,error,"whip cache ownership read failed") &&
            (!value || (whip_vectors_[i] && same(env,value,whip_vectors_[i])));
        DeleteLocal(env,value);
    }
    if (!ok) { DeleteLocal(env,type);DeleteLocal(env,whip);return false; }
    if (!tracked_whip_) {
        tracked_whip_=global(env,whip);ok=!ClearException(env,error,"whip owner retain failed") && tracked_whip_;
    }
    for (std::size_t i=0;i<3 && ok;++i) {
        if (!whip_fields_[i]) whip_fields_[i]=field(env,type,names[i],"LVector;");
        ok=!ClearException(env,error,"exact whip pose cache unavailable") && whip_fields_[i];
        if (ok && !whip_vectors_[i]) {
            void* vector=create(env,vector_class_,vector_constructor_,nullptr);
            ok=!ClearException(env,error,"whip vector construction failed") && vector;
            if (ok) { whip_vectors_[i]=global(env,vector);ok=!ClearException(env,error,"whip vector retain failed") && whip_vectors_[i]; }
            DeleteLocal(env,vector);
        }
        const auto v=values[i];
        if (ok) ok=WriteVector(env,whip_vectors_[i],{v.x,v.y,v.z},error);
        if (ok) {
            set(env,tracked_whip_,whip_fields_[i],whip_vectors_[i]);
            ok=!ClearException(env,error,"whip pose publication failed");
            void* actual=ok ? get(env,tracked_whip_,whip_fields_[i]) : nullptr;
            ok=ok && !ClearException(env,error,"whip pose readback failed") && actual && same(env,actual,whip_vectors_[i]);
            JavaPlayerPosition read{};
            ok=ok && ReadVector(env,actual,read,error) && read.x==v.x && read.y==v.y && read.z==v.z;
            DeleteLocal(env,actual);
        }
    }
    DeleteLocal(env,type);DeleteLocal(env,whip);
    if (!ok) { (void)ClearTrackedWhip(false,error);return false; }
    whip_frame_=frame;return true;
}

bool JavaPlayerBridge::VerifyTrackedWhip(bool& active, std::string* error) noexcept {
    active=tracked_whip_ && whip_frame_.valid;
    if (!active) return true;
    void* env=Environment(error);void* current=nullptr;
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto get=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    bool ok=same && get && ReadOwnedWhip(env,0,current,error) && current && same(env,current,tracked_whip_);
    DeleteLocal(env,current);
    const cojvr::runtime::Vec3 values[]={whip_frame_.position,whip_frame_.up,whip_frame_.forward};
    for (std::size_t i=0;i<3 && ok;++i) {
        void* value=whip_fields_[i] ? get(env,tracked_whip_,whip_fields_[i]) : nullptr;
        ok=!ClearException(env,error,"whip verification read failed") && value && same(env,value,whip_vectors_[i]);
        JavaPlayerPosition read{};
        ok=ok && ReadVector(env,value,read,error) &&
            read.x==values[i].x && read.y==values[i].y && read.z==values[i].z;
        DeleteLocal(env,value);
    }
    if (!ok) SetError(error,"tracked whip cache/owner changed");
    return ok;
}

bool JavaPlayerBridge::TryApplyTrackedWeapon(
    const int hand, const cojvr::runtime::Vec3 wrist, const cojvr::runtime::Vec3 grip,
    const cojvr::runtime::Vec3 direction, const cojvr::runtime::Vec3 up,
    JavaPlayerPosition& muzzle, std::string* error,
    const ElementWorldBasisTarget* natural_hand, ElementWorldBasisTarget* tracked_hand) noexcept {
    muzzle = {};
    if (!CaptureTrackedWeapon(hand,wrist,grip,direction,up,error,natural_hand,tracked_hand)) return false;
    if (ApplyPreparedTrackedWeapon(hand,muzzle,error)) return true;
    (void)RestoreTrackedWeapons(error,hand);
    if (tracked_hand) *tracked_hand = {};
    return false;
}

bool JavaPlayerBridge::TryPrepareTrackedWeapon(
    const int hand, const cojvr::runtime::Vec3 socket, const cojvr::runtime::Vec3 grip,
    const cojvr::runtime::Vec3 direction, const cojvr::runtime::Vec3 up,
    const ElementWorldBasisTarget& natural_hand, ElementWorldBasisTarget& tracked_hand,
    bool& unarmed_hand,
    std::string* error) noexcept {
    return CaptureTrackedWeapon(hand,socket,grip,direction,up,error,&natural_hand,&tracked_hand,&unarmed_hand);
}

bool JavaPlayerBridge::TryObserveReloadGeometry(const int hand,
    CoJReloadGeometrySnapshot& geometry, const CoJReloadGeometrySource source,
    std::string* error) noexcept {
    geometry={};
    if(hand<0 || hand>1 || !being_)return false;
    const auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];
    if(!overlay.weapon || !overlay.active ||
        (source==CoJReloadGeometrySource::pre_native && overlay.applied) ||
        (source==CoJReloadGeometrySource::post_overlay && !overlay.applied) ||
        source==CoJReloadGeometrySource::unknown)return false;
    const auto& frames=source==CoJReloadGeometrySource::pre_native?overlay.natural:overlay.targets;
    if(frames.empty() || overlay.barrel_element<0 ||
        static_cast<std::size_t>(overlay.barrel_element)>=frames.size())return false;
    void* const player=being_;
    void* const weapon=overlay.weapon;
    const auto generation=being_generation_;
    void* env=Environment(error);
    if(!env)return false;
    const char* class_name=nullptr;
    if(!ReadCoJMotionReloadWeaponClassName(env,being_,hand,class_name) || !class_name)return false;
    const std::string_view name{class_name};
    const auto model=name=="WeaponPistolPeacemaker"?CoJReloadModel::peacemaker:
        name=="WeaponPistolFrontier1878_Regular"?CoJReloadModel::frontier:
        IsCoJSchofield(name)?CoJReloadModel::schofield:CoJReloadModel::unknown;
    if(model==CoJReloadModel::unknown)return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method_fn=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto int_fn=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto object_fn=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto string_fn=EnvFunction<NewStringUtfFn>(env,kNewStringUtf);
    const auto same_fn=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto field_fn=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto float_fn=EnvFunction<GetFloatFieldFn>(env,kGetFloatField);
    if(!cls_fn || !method_fn || !int_fn || !object_fn || !string_fn || !same_fn || !field_fn || !float_fn)return false;
    void* cls=cls_fn(env,being_);
    if(ClearException(env,error,"reload geometry player class") || !cls){DeleteLocal(env,cls);return false;}
    void* actual_method=method_fn(env,cls,"GetActualWeaponNotEmpty","(I)LWeapon;");
    const bool lookup_failed=ClearException(env,error,"reload geometry actual lookup") || !actual_method;
    DeleteLocal(env,cls);if(lookup_failed)return false;
    JValue hand_arg[1]{};hand_arg[0].i=hand;
    void* actual=object_fn(env,being_,actual_method,hand_arg);
    bool failed=ClearException(env,error,"reload geometry actual read");
    bool same=false;
    if(!failed && actual){same=same_fn(env,actual,overlay.weapon)!=0;failed=ClearException(env,error,"reload geometry identity");}
    DeleteLocal(env,actual);if(failed || !same)return false;
    cls=cls_fn(env,overlay.weapon);
    if(ClearException(env,error,"reload geometry weapon class") || !cls){DeleteLocal(env,cls);return false;}
    void* phase_field=field_fn(env,cls,"m_fRotate","F");
    failed=ClearException(env,error,"reload geometry native phase lookup") || !phase_field;
    if(failed){DeleteLocal(env,cls);return false;}
    const float phase=float_fn(env,overlay.weapon,phase_field);
    failed=ClearException(env,error,"reload geometry native phase read") || !std::isfinite(phase);
    if(failed){DeleteLocal(env,cls);return false;}
    void* id_method=method_fn(env,cls,"GetElementID","(Ljava/lang/String;)I");
    failed=ClearException(env,error,"reload geometry element lookup") || !id_method;
    DeleteLocal(env,cls);if(failed)return false;
    const auto read_frame=[&](const int index,ElementWorldBasisTarget& frame) noexcept {
        if(index<0 || static_cast<std::size_t>(index)>=frames.size())return false;
        const auto& target=frames[static_cast<std::size_t>(index)];
        if(!target.valid)return false;
        if(source==CoJReloadGeometrySource::pre_native){frame=target;return true;}
        JavaPlayerPosition p{},u{},f{};
        if(!ReadObjectElementFrame(overlay.weapon,index,p,u,f,error))return false;
        frame={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};
        const auto close=[](runtime::Vec3 a,runtime::Vec3 b,float epsilon){return
            std::abs(a.x-b.x)<=epsilon && std::abs(a.y-b.y)<=epsilon && std::abs(a.z-b.z)<=epsilon;};
        return close(frame.position,target.position,.1F) &&
            close(frame.up,target.up,.001F) && close(frame.forward,target.forward,.001F);
    };
    const auto read=[&](const char* element_name,ElementWorldBasisTarget& frame) noexcept {
        void* text=string_fn(env,element_name);
        if(ClearException(env,error,"reload geometry element name") || !text){DeleteLocal(env,text);return false;}
        JValue args[1]{};args[0].l=text;
        const int index=int_fn(env,overlay.weapon,id_method,args);
        const bool bad=ClearException(env,error,"reload geometry element id");
        DeleteLocal(env,text);
        return !bad && read_frame(index,frame);
    };
    CoJReloadGeometrySnapshot observed{};observed.model=model;observed.source=source;
    const char* gate_name=model==CoJReloadModel::peacemaker?"ColtLock":
        model==CoJReloadModel::schofield?"GunReleaser":"GunLoader";
    const auto schofield_count=[&]() noexcept {
        if(model!=CoJReloadModel::schofield || source!=CoJReloadGeometrySource::post_overlay ||
            being_!=player || being_generation_!=generation || overlay.weapon!=weapon)return -1;
        const auto get_cancelled=EnvFunction<GetBooleanFieldFn>(env,kGetBooleanField);
        if(!get_cancelled || !EnvFunction<void*>(env,kGetIntField) ||
            !EnvFunction<void*>(env,kGetObjectField))return -1;
        long_gun_observer_detail::Reader reader{env};
        auto player_class=reader.Class(player);
        auto weapon_class=reader.Class(weapon);
        const auto ticket_field=reader.Field(player_class,"cojvrReloadProbeWeapon","LWeapon;");
        const auto status_field=reader.Field(player_class,"cojvrReloadProbeStatus","I");
        const auto hand_field=reader.Field(player_class,"cojvrReloadProbeHand","I");
        const auto cancelled_field=reader.Field(player_class,"cojvrReloadProbeCancelled","Z");
        const auto owner_field=reader.Field(weapon_class,"cOwner","LPawnInventory;");
        const auto loaded_field=reader.Field(weapon_class,"m_iAmmo0Count","I");
        if(!reader.ok || reader.IntField(player,status_field)!=2 ||
            reader.IntField(player,hand_field)!=hand || !reader.ok)return -1;
        const bool cancelled=get_cancelled(env,player,cancelled_field)!=0;
        if(!reader.Check() || cancelled)return -1;
        auto ticket=reader.ObjectField(player,ticket_field);
        auto owner=reader.ObjectField(weapon,owner_field);
        if(!reader.Equal(ticket,weapon) || !reader.Equal(owner,player))return -1;
        const int loaded=reader.IntField(weapon,loaded_field);
        return reader.ok && loaded>=0 && loaded<=6 ? loaded : -1;
    };
    const int loaded_before=schofield_count();
    if(!read_frame(0,observed.root) ||
        !read_frame(overlay.barrel_element,observed.barrel) ||
        !read(model==CoJReloadModel::peacemaker?"ColtDrum":"GunDrum",observed.drum) ||
        !read(gate_name,observed.gate) ||
        !BuildCoJReloadMouthFrames(model,observed.drum,observed.mouths) ||
        !BuildCoJReloadLocalFrame(observed.root,observed.gate,observed.gate_root) ||
        !BuildCoJReloadLocalFrame(observed.root,observed.drum,observed.drum_root) ||
        !BuildCoJReloadLocalFrame(observed.barrel,observed.gate,observed.gate_barrel) ||
        !BuildCoJReloadLocalFrame(observed.barrel,observed.drum,observed.drum_barrel))return false;
    // Named-element reads must not publish a snapshot belonging to a weapon
    // replaced during JNI observation. This remains observation, not admission.
    actual=object_fn(env,being_,actual_method,hand_arg);
    failed=ClearException(env,error,"reload geometry final actual read");
    same=false;
    if(!failed && actual){same=same_fn(env,actual,overlay.weapon)!=0;failed=ClearException(env,error,"reload geometry final identity");}
    DeleteLocal(env,actual);if(failed || !same)return false;
    const float phase_after=float_fn(env,overlay.weapon,phase_field);
    if(ClearException(env,error,"reload geometry final phase read") ||
        !std::isfinite(phase_after) || phase_after!=phase)return false;
    if(loaded_before>=0 && loaded_before==schofield_count())observed.schofield_loaded=loaded_before;
    if(being_!=player || being_generation_!=generation || overlay.weapon!=weapon)return false;
    observed.native_drum_phase_degrees=phase;
    observed.valid=true;geometry=observed;return true;
}

bool JavaPlayerBridge::TryPreviewManualReloadMouths(const CoJReloadTraceSnapshot& native,
    runtime::Vec3 grip,runtime::Vec3 direction,runtime::Vec3 up,
    const ElementWorldBasisTarget& support_socket,CoJReloadMouthPreview& out) noexcept {
    out={};
    const char* element_name=CoJReloadMouthElement(native);
    if(!element_name||!native.valid||!native.probe_valid||native.probe_status!=2||
        native.reserve_readback<=0||!IsCoJNativeObjectIdentity(native.weapon_id))return false;
    void* const player=being_;
    void* const vm=vm_;
    const auto generation=being_generation_;
    const auto current=[&]() noexcept {
        if(!player||!vm||!generation||being_!=player||vm_!=vm||being_generation_!=generation||
            independent_arms_object_||independent_hand_faulted_||weapon_overlay_faulted_)return false;
        // Borrow the readers already resolved by ordinary hand rendering.
        if(!element_world_read_lookup_attempted_||!get_element_position_method_||!get_element_left_method_||
            !get_element_up_method_||!vector_class_||!vector_constructor_||!vector_x_field_||
            !vector_y_field_||!vector_z_field_)return false;
        for(const auto& hand:hand_overlays_)if(hand.object)return false;
        for(const auto& weapon:weapon_overlays_)if(weapon.weapon||weapon.active||weapon.applied)return false;
        return true;
    };
    if(!current())return false;
    void* env=Environment(nullptr);
    if(!env||!current())return false;
    for(const auto slot:{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,kIsSameObject,
        kGetObjectClass,kGetMethodId,kCallObjectMethodA,kCallIntMethodA,kNewStringUtf})
        if(!EnvFunction<void*>(env,slot))return false;
    using namespace long_gun_observer_detail;
    Reader r{env};
    if(!r.Check())return false;
    auto player_class=r.Class(player);
    auto active=r.Method(player_class,"GetActiveWeapon","(I)LWeapon;");
    auto actual=r.Method(player_class,"GetActualWeaponNotEmpty","(I)LWeapon;");
    auto desired=r.Method(player_class,"GetDesiredWeapon","(I)LWeapon;");
    const int hand=native.armed_hand;
    auto weapon=r.Get(player,actual,hand);
    const auto same_owner=[&](void* getter) noexcept {
        if(!current())return false;
        auto now=r.Get(player,getter,hand);
        return r.ok&&now.value&&r.Equal(now,weapon)&&current();
    };
    if(!r.ok||!weapon.value||!same_owner(active)||!same_owner(desired))return false;
    CoJReloadTraceSnapshot before{},after{};
    if(!ReadCoJReloadTrace(env,player,before,true,native.selected_index,weapon)||!current()||
        !SameCoJReloadMouthPhase(native,before))return false;
    auto weapon_class=r.Class(weapon);
    auto mouth_method=r.Method(weapon_class,"GetElementID","(Ljava/lang/String;)I");
    auto socket_method=r.Method(player_class,"GetElementID","(Ljava/lang/String;)I");
    auto mouth_name=r.Text(element_name);
    auto socket_name=r.Text(hand==0?"right_hand":"left_hand");
    Value mouth_arg{.object=mouth_name},socket_arg{.object=socket_name};
    const int mouth_id=r.Int(weapon,mouth_method,&mouth_arg);
    const int socket_id=r.Int(player,socket_method,&socket_arg);
    if(!r.ok||mouth_id<=0||socket_id<0||!current())return false;
    const auto read=[&](void* object,int element,ElementWorldBasisTarget& f) noexcept {
        JavaPlayerPosition p{},u{},d{};
        if(!current()||!ReadObjectElementFrame(object,element,p,u,d,nullptr,true)||!current())return false;
        f={{p.x,p.y,p.z},{u.x,u.y,u.z},{d.x,d.y,d.z},true};
        return true;
    };
    ElementWorldBasisTarget root{},mouth{},socket{};
    JavaPlayerPosition muzzle{},barrel{};
    if(!read(weapon,0,root)||!read(weapon,mouth_id,mouth)||!read(player,socket_id,socket)||
        !TryGetWeaponBarrel(hand,muzzle,barrel,nullptr,nullptr,nullptr,weapon)||!current())return false;
    const auto plan=BuildTrackedWeaponFrame(root,socket.position,{muzzle.x,muzzle.y,muzzle.z},
        {barrel.x,barrel.y,barrel.z},grip,direction,up);
    auto preview=BuildCoJReloadMouthPreview(before,root,mouth,plan);
    if(!preview.count)return false;
    const auto appearance=CoJHeldReloadCartridgeAppearance(before,
        before.kind==CoJManualReloadKind::indexed?before.selected_index:-1);
    if(support_socket.valid&&appearance){
        const int support=1-hand;
        auto support_weapon=r.Get(player,active,support);
        CoJHandFrames natural{},rigid{},curled{};
        if(r.ok&&!support_weapon.value&&current()&&TryCanAnimateEmptyHand(support)&&current()&&
            ReadIndependentHandFrames(support,natural,nullptr,true)&&current()){
            for(std::size_t i=0;i<natural.size();++i){
                rigid[i]={natural[i].element,TransformWeaponElementFrame(
                    natural.back().frame,support_socket,natural[i].frame)};
            }
            ElementWorldBasisTarget pinch{};
            if(BuildCoJFingerTargets(support,natural,rigid,CoJCartridgePinchFingers(),curled)&&
                BuildCoJReloadPinchFrame(curled,support,pinch))
                preview.tip_cm=BuildCoJTexturedReloadNoseFrame(pinch,*appearance);
        }
        auto support_after=r.Get(player,active,support);
        if(!r.ok||!current()||((support_weapon.value==nullptr)!=(support_after.value==nullptr))||
            (support_weapon.value&&!r.Equal(support_weapon,support_after)))return false;
    }
    if(!current()||!ReadCoJReloadTrace(env,player,after,true,native.selected_index,weapon)||
        !SameCoJReloadMouthPhase(before,after)||!same_owner(actual)||!same_owner(active)||!same_owner(desired))return false;
    out=preview;
    return true;
}

bool JavaPlayerBridge::TryObserveWinchesterLoadingGeometry(const int hand,
    CoJWinchesterLoadingGeometry& geometry,const CoJReloadGeometrySource source,
    std::string* error) noexcept {
    geometry={};SetError(error,"");
    const auto reject=[&](const char* reason) noexcept {SetError(error,reason);return false;};
    // Both exact rifle profiles are right-owned. No mirrored loading geometry
    // or native phase/socket/clearance contract is inferred by this observer.
    if(hand!=0 || !being_ || !vm_)return reject("Winchester geometry requires right-hand player ownership");
    if(source!=CoJReloadGeometrySource::pre_native && source!=CoJReloadGeometrySource::post_overlay)
        return reject("Winchester geometry source is invalid");
    const bool applied=source==CoJReloadGeometrySource::post_overlay;
    const auto& overlay=weapon_overlays_[0];
    void* const player=being_;void* const vm=vm_;void* const retained=overlay.weapon;
    const auto generation=being_generation_;
    const int barrel=overlay.barrel_element;
    const auto& frames=applied?overlay.targets:overlay.natural;
    const auto frame_count=frames.size();
    const auto current=[&]() noexcept {return being_==player && vm_==vm && being_generation_==generation &&
        overlay.weapon==retained && overlay.active && overlay.applied==applied &&
        overlay.barrel_element==barrel && frames.size()==frame_count &&
        !weapon_overlay_faulted_ && !independent_hand_faulted_;};
    if(!retained || !current() || !frame_count || barrel<0 || static_cast<std::size_t>(barrel)>=frame_count)
        return reject("Winchester geometry retained overlay is unavailable or in the wrong phase");
    // Capture already resolved these readers. Observation must not lazily create
    // cached global Vector references or initialize a new native transaction.
    if(!element_world_read_lookup_attempted_ || !get_element_position_method_ ||
        !get_element_left_method_ || !get_element_up_method_ || !vector_class_ ||
        !vector_constructor_ || !vector_x_field_ || !vector_y_field_ || !vector_z_field_)
        return reject("Winchester geometry frame readers are not captured");
    void* env=Environment(error);
    if(!env || !current())return reject("Winchester geometry player changed while obtaining JNI");
    constexpr std::size_t required[]{kFindClass,kExceptionOccurred,kExceptionClear,kDeleteLocalRef,
        kIsSameObject,kGetObjectClass,kGetMethodId,kCallObjectMethodA,kCallIntMethodA,
        kNewStringUtf,kNewObjectA,kCallBooleanMethodA,kGetFloatField};
    for(const auto slot:required)if(!EnvFunction<void*>(env,slot))
        return reject("Winchester geometry required JNI function is unavailable");
    if(ClearException(env,error,"Winchester geometry entered with a JNI exception"))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto find_fn=EnvFunction<FindClassFn>(env,kFindClass);
    const auto method_fn=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object_fn=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto int_fn=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto same_fn=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto string_fn=EnvFunction<NewStringUtfFn>(env,kNewStringUtf);
    const auto new_fn=EnvFunction<NewObjectAFn>(env,kNewObjectA);
    const auto boolean_fn=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto float_fn=EnvFunction<GetFloatFieldFn>(env,kGetFloatField);
    // The actual weapon remains a local JNI lease through all callbacks. The
    // overlay's existing retained handle is never released or replaced here.
    struct Locals {
        void* env;std::array<void*,4> values{};
        ~Locals(){for(auto value:values)DeleteLocal(env,value);}
    } locals{env};
    const auto clean=[&](const char* operation) noexcept {
        if(ClearException(env,error,operation))return false;
        return current() || reject("Winchester geometry player/generation or retained overlay changed during JNI");
    };
    locals.values[0]=cls_fn(env,player);
    if(!clean("Winchester geometry player class failed"))return false;
    if(!locals.values[0])return reject("Winchester geometry player class is null");
    void* actual_method=method_fn(env,locals.values[0],"GetActualWeaponNotEmpty","(I)LWeapon;");
    if(!clean("Winchester geometry actual lookup failed"))return false;
    if(!actual_method)return reject("Winchester geometry actual method is null");
    void* active_method=method_fn(env,locals.values[0],"GetActiveWeapon","(I)LWeapon;");
    if(!clean("Winchester geometry active lookup failed"))return false;
    if(!active_method)return reject("Winchester geometry active method is null");
    JValue hand_arg[1]{};hand_arg[0].i=0;
    locals.values[1]=object_fn(env,player,actual_method,hand_arg);
    if(!clean("Winchester geometry actual read failed"))return false;
    if(!locals.values[1])return reject("Winchester geometry actual weapon is null");
    void* const weapon=locals.values[1];
    const bool retained_same=same_fn(env,weapon,retained)!=0;
    if(!clean("Winchester geometry retained identity failed"))return false;
    if(!retained_same)return reject("Winchester geometry actual weapon differs from retained overlay");
    const auto check_owner=[&](void* method) noexcept {
        void* now=object_fn(env,player,method,hand_arg);
        bool ok=clean("Winchester geometry current weapon read failed");
        bool same=false;
        if(ok && now){same=same_fn(env,now,weapon)!=0;ok=clean("Winchester geometry current identity failed");}
        DeleteLocal(env,now);
        if(!ok)return false;
        return same || reject("Winchester geometry current actual/active weapon changed");
    };
    if(!check_owner(active_method))return false;
    locals.values[2]=cls_fn(env,weapon);
    if(!clean("Winchester geometry weapon class failed"))return false;
    if(!locals.values[2])return reject("Winchester geometry weapon class is null");
    CoJWinchesterLoadingModel model=CoJWinchesterLoadingModel::unknown;
    constexpr const char* names[]{"WeaponRifleWinchester","WeaponRifleWinchesterScope"};
    for(std::size_t i=0;i<std::size(names);++i){
        void* candidate=find_fn(env,names[i]);
        bool ok=clean("Winchester geometry exact class lookup failed");
        bool same=false;
        if(ok && candidate){same=same_fn(env,locals.values[2],candidate)!=0;ok=clean("Winchester geometry exact class identity failed");}
        DeleteLocal(env,candidate);
        if(!ok)return false;
        if(!candidate)return reject("Winchester geometry exact class is unavailable");
        if(same)model=i==0?CoJWinchesterLoadingModel::ordinary:CoJWinchesterLoadingModel::scoped;
    }
    if(model==CoJWinchesterLoadingModel::unknown)return reject("Winchester geometry requires an exact admitted rifle class");
    void* id_method=method_fn(env,locals.values[2],"GetElementID","(Ljava/lang/String;)I");
    if(!clean("Winchester geometry element lookup failed"))return false;
    if(!id_method)return reject("Winchester geometry element method is null");
    const auto close=[](runtime::Vec3 a,runtime::Vec3 b,float e) noexcept {return
        std::abs(a.x-b.x)<=e && std::abs(a.y-b.y)<=e && std::abs(a.z-b.z)<=e;};
    const auto read_frame=[&](int index,ElementWorldBasisTarget& frame) noexcept {
        if(!current() || index<0 || static_cast<std::size_t>(index)>=frame_count)
            return reject("Winchester geometry element index or retained source changed");
        const auto target=frames[static_cast<std::size_t>(index)];
        CoJReloadLocalFrame rigid{};
        if(!BuildCoJReloadLocalFrame(target,target,rigid))return reject("Winchester geometry captured frame is not rigid");
        // CaptureTrackedWeapon normalizes its cache. Both sources must prove
        // the current native +X/up rows are rigid before normalization; the
        // pre-native caller brackets this read before tracked hand writes.
        // Read through the already captured accessors, checking ownership after
        // every JNI callback. Calling the general lazy reader here could create
        // a global Vector reference after a callback cleared the bridge cache.
        void* vector=new_fn(env,vector_class_,vector_constructor_,nullptr);
        bool ok=clean("Winchester geometry Vector construction failed");
        if(!ok || !vector){DeleteLocal(env,vector);return ok?reject("Winchester geometry Vector is null"):false;}
        const auto read_vector=[&](void* method,runtime::Vec3& value) noexcept {
            JValue args[2]{};args[0].i=index;args[1].l=vector;
            const bool available=boolean_fn(env,weapon,method,args)!=0;
            if(!clean("Winchester geometry element vector read failed"))return false;
            if(!available)return reject("Winchester geometry element vector is unavailable");
            value.x=float_fn(env,vector,vector_x_field_);
            if(!clean("Winchester geometry Vector X read failed"))return false;
            value.y=float_fn(env,vector,vector_y_field_);
            if(!clean("Winchester geometry Vector Y read failed"))return false;
            value.z=float_fn(env,vector,vector_z_field_);
            if(!clean("Winchester geometry Vector Z read failed"))return false;
            return true;
        };
        runtime::Vec3 p{},x{},u{};
        ok=read_vector(get_element_position_method_,p) && read_vector(get_element_left_method_,x) &&
            read_vector(get_element_up_method_,u);
        DeleteLocal(env,vector);if(!ok)return false;
        if(!IsCoJLongGunSourceFrameRigid(p,x,u))return reject("Winchester geometry actual source is not rigid");
        // Same exact element convention as ReadObjectElementFrame: +X/up are
        // the native rows; its shipped forward getter has a broken Boolean.
        const float u_scale=1.F/std::sqrt(u.x*u.x+u.y*u.y+u.z*u.z);
        u={u.x*u_scale,u.y*u_scale,u.z*u_scale};
        const float dot=x.x*u.x+x.y*u.y+x.z*u.z;
        x={x.x-u.x*dot,x.y-u.y*dot,x.z-u.z*dot};
        const float x_scale=1.F/std::sqrt(x.x*x.x+x.y*x.y+x.z*x.z);
        x={x.x*x_scale,x.y*x_scale,x.z*x_scale};
        const runtime::Vec3 f{x.y*u.z-x.z*u.y,x.z*u.x-x.x*u.z,x.x*u.y-x.y*u.x};
        frame={p,u,f,true};
        if(!BuildCoJReloadLocalFrame(frame,frame,rigid) || !close(frame.position,target.position,.1F) ||
            !close(frame.up,target.up,.001F) || !close(frame.forward,target.forward,.001F))
            return reject("Winchester geometry actual frame differs from captured source");
        return true;
    };
    const auto read=[&](const char* name,ElementWorldBasisTarget& frame) noexcept {
        void* text=string_fn(env,name);
        bool ok=clean("Winchester geometry element name failed");
        if(!ok || !text){DeleteLocal(env,text);return ok?reject("Winchester geometry element name is null"):false;}
        JValue args[1]{};args[0].l=text;
        const int index=int_fn(env,weapon,id_method,args);
        ok=clean("Winchester geometry element ID failed");DeleteLocal(env,text);
        return ok && read_frame(index,frame);
    };
    CoJWinchesterLoadingGeometry observed{};observed.model=model;observed.source=source;
    if(!read_frame(0,observed.root) || !read_frame(barrel,observed.barrel) ||
        !read("GunBody",observed.body) || !read("GunLoader",observed.loader) ||
        !read("Holder",observed.holder))return false;
    if(!BuildCoJWinchesterLoadingLip(model,observed.body,observed.lip))
        return reject("Winchester geometry measured lip could not be transformed");
    if(!check_owner(actual_method) || !check_owner(active_method) || !current())return false;
    observed.valid=true;geometry=observed;SetError(error,"");return true;
}

bool JavaPlayerBridge::TryObserveWinchesterLoadingSample(const CoJReloadGeometrySource source,
    const std::uint64_t frame,const std::uint64_t context,const bool physical_cartridge,
    CoJWinchesterLoadingSample& out,std::string* error) noexcept {
    out={};SetError(error,"");
    const auto reject=[&](const char* reason) noexcept {SetError(error,reason);return false;};
    if(!frame || !(context&1U) || !being_ || !vm_ || !being_generation_ ||
        (source!=CoJReloadGeometrySource::pre_native && source!=CoJReloadGeometrySource::post_overlay))
        return reject("Winchester sample frame/context/player/source is unavailable");
    void* const player=being_;void* const vm=vm_;const auto generation=being_generation_;
    const auto& overlay=weapon_overlays_[0];void* const retained=overlay.weapon;
    const bool applied=source==CoJReloadGeometrySource::post_overlay;
    const auto natural_count=overlay.natural.size(),target_count=overlay.targets.size();
    const int barrel=overlay.barrel_element;
    const auto current=[&]() noexcept {return being_==player && vm_==vm && being_generation_==generation &&
        overlay.weapon==retained && overlay.active && overlay.applied==applied &&
        overlay.barrel_element==barrel && overlay.natural.size()==natural_count && overlay.targets.size()==target_count &&
        !weapon_overlay_faulted_ && !independent_hand_faulted_;};
    if(!retained || !current())return reject("Winchester sample retained overlay is unavailable");
    void* env=Environment(error);
    if(!env || !current())return reject("Winchester sample player changed while obtaining JNI");
    constexpr std::size_t required[]{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,kIsSameObject,
        kGetObjectClass,kGetMethodId,kCallObjectMethodA};
    for(auto slot:required)if(!EnvFunction<void*>(env,slot))return reject("Winchester sample required JNI function is unavailable");
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method_fn=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object_fn=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto same_fn=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto clean=[&]() noexcept {
        if(ClearException(env,error,"Winchester sample JNI observation failed"))return false;
        return current() || reject("Winchester sample player/generation or retained overlay changed");
    };
    if(!clean())return false;
    struct Locals {
        void* env;void* cls=nullptr;void* weapon=nullptr;
        ~Locals(){DeleteLocal(env,weapon);DeleteLocal(env,cls);}
    } locals{env};
    locals.cls=cls_fn(env,player);
    if(!clean())return false;
    if(!locals.cls)return reject("Winchester sample player class is null");
    constexpr const char* names[]{"GetActualWeaponNotEmpty","GetActiveWeapon","GetDesiredWeapon"};
    std::array<void*,3> methods{};
    for(std::size_t i=0;i<methods.size();++i){
        methods[i]=method_fn(env,locals.cls,names[i],"(I)LWeapon;");
        if(!clean())return false;
        if(!methods[i])return reject("Winchester sample weapon getter is unavailable");
    }
    JValue args[1]{};args[0].i=0;
    // Keep the real actual weapon's local reference through geometry, the
    // displayed pinch and both native trace reads. Numeric IDs are not leases.
    locals.weapon=object_fn(env,player,methods[0],args);
    if(!clean())return false;
    if(!locals.weapon)return reject("Winchester sample actual weapon is null");
    const bool same=same_fn(env,locals.weapon,retained)!=0;
    if(!clean())return false;
    if(!same)return reject("Winchester sample actual weapon differs from retained overlay");
    CoJReloadTraceSnapshot before{},after{};CoJWinchesterLoadingGeometry geometry{};
    ElementWorldBasisTarget pinch{};
    if(!ReadCoJReloadTrace(env,player,before,true,-1,locals.weapon) || !current())
        return reject("Winchester sample initial native trace or owner is unavailable");
    if(!TryObserveWinchesterLoadingGeometry(0,geometry,source,error))return false;
    if(!current())return reject("Winchester sample owner changed after geometry");
    if(physical_cartridge && applied){
        if(!TryReadReloadPinchFrame(1,pinch) || !current())
            return reject("Winchester sample displayed pinch or owner is unavailable");
    }
    if(!ReadCoJReloadTrace(env,player,after,true,-1,locals.weapon) || !current())
        return reject("Winchester sample final native trace or owner is unavailable");
    // Catch a replacement in a trace's final count/owner callback as well.
    for(auto method:methods){
        void* actual=object_fn(env,player,method,args);
        bool ok=clean(),equal=false;
        if(ok && actual){equal=same_fn(env,actual,locals.weapon)!=0;ok=clean();}
        DeleteLocal(env,actual);
        if(!ok)return false;
        if(!equal)return reject("Winchester sample final actual/active/desired weapon changed");
    }
    CoJWinchesterLoadingSample sample{};
    if(!current() || !BuildCoJWinchesterLoadingSample(geometry,before,after,frame,generation,context,pinch,sample))
        return reject("Winchester sample geometry/native brackets are incoherent");
    out=sample;return true;
}

bool JavaPlayerBridge::TryObserveRemingtonLoadingGeometry(const int hand,
    CoJRemingtonLoadingGeometry& geometry,const CoJReloadGeometrySource source,
    std::string* error) noexcept {
    geometry={};SetError(error,"");
    const auto reject=[&](const char* reason) noexcept {SetError(error,reason);return false;};
    // Full Remington is right-owned; SawOff may be owned by either hand.
    // Exact class admission below does not infer a chamber-to-ammo-slot mapping.
    if(hand<0 || hand>1 || !being_ || !vm_)return reject("Remington geometry requires valid player/hand ownership");
    if(source!=CoJReloadGeometrySource::pre_native && source!=CoJReloadGeometrySource::post_overlay)
        return reject("Remington geometry source is invalid");
    const bool applied=source==CoJReloadGeometrySource::post_overlay;
    const auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];
    void* const player=being_;void* const vm=vm_;void* const retained=overlay.weapon;
    const auto generation=being_generation_;
    const int barrel=overlay.barrel_element;
    const auto& frames=applied?overlay.targets:overlay.natural;
    const auto frame_count=frames.size();
    const auto current=[&]() noexcept {return being_==player && vm_==vm && being_generation_==generation &&
        overlay.weapon==retained && overlay.active && overlay.applied==applied &&
        overlay.barrel_element==barrel && frames.size()==frame_count &&
        !weapon_overlay_faulted_ && !independent_hand_faulted_;};
    if(!retained || !current() || !frame_count || barrel<0 || static_cast<std::size_t>(barrel)>=frame_count)
        return reject("Remington geometry retained overlay is unavailable or in the wrong phase");
    // Capture already resolved these readers. Observation must not lazily create
    // cached global Vector references or initialize a new native transaction.
    if(!element_world_read_lookup_attempted_ || !get_element_position_method_ ||
        !get_element_left_method_ || !get_element_up_method_ || !vector_class_ ||
        !vector_constructor_ || !vector_x_field_ || !vector_y_field_ || !vector_z_field_)
        return reject("Remington geometry frame readers are not captured");
    void* env=Environment(error);
    if(!env || !current())return reject("Remington geometry player changed while obtaining JNI");
    constexpr std::size_t required[]{kFindClass,kExceptionOccurred,kExceptionClear,kDeleteLocalRef,
        kIsSameObject,kGetObjectClass,kGetMethodId,kCallObjectMethodA,kCallIntMethodA,
        kNewStringUtf,kNewObjectA,kCallBooleanMethodA,kGetFloatField};
    for(const auto slot:required)if(!EnvFunction<void*>(env,slot))
        return reject("Remington geometry required JNI function is unavailable");
    if(ClearException(env,error,"Remington geometry entered with a JNI exception"))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto find_fn=EnvFunction<FindClassFn>(env,kFindClass);
    const auto method_fn=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object_fn=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto int_fn=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto same_fn=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto string_fn=EnvFunction<NewStringUtfFn>(env,kNewStringUtf);
    const auto new_fn=EnvFunction<NewObjectAFn>(env,kNewObjectA);
    const auto boolean_fn=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto float_fn=EnvFunction<GetFloatFieldFn>(env,kGetFloatField);
    // The actual weapon remains a local JNI lease through all callbacks. The
    // overlay's existing retained handle is never released or replaced here.
    struct Locals {
        void* env;std::array<void*,4> values{};
        ~Locals(){for(auto value:values)DeleteLocal(env,value);}
    } locals{env};
    const auto clean=[&](const char* operation) noexcept {
        if(ClearException(env,error,operation))return false;
        return current() || reject("Remington geometry player/generation or retained overlay changed during JNI");
    };
    locals.values[0]=cls_fn(env,player);
    if(!clean("Remington geometry player class failed"))return false;
    if(!locals.values[0])return reject("Remington geometry player class is null");
    void* actual_method=method_fn(env,locals.values[0],"GetActualWeaponNotEmpty","(I)LWeapon;");
    if(!clean("Remington geometry actual lookup failed"))return false;
    if(!actual_method)return reject("Remington geometry actual method is null");
    void* active_method=method_fn(env,locals.values[0],"GetActiveWeapon","(I)LWeapon;");
    if(!clean("Remington geometry active lookup failed"))return false;
    if(!active_method)return reject("Remington geometry active method is null");
    JValue hand_arg[1]{};hand_arg[0].i=hand;
    locals.values[1]=object_fn(env,player,actual_method,hand_arg);
    if(!clean("Remington geometry actual read failed"))return false;
    if(!locals.values[1])return reject("Remington geometry actual weapon is null");
    void* const weapon=locals.values[1];
    const bool retained_same=same_fn(env,weapon,retained)!=0;
    if(!clean("Remington geometry retained identity failed"))return false;
    if(!retained_same)return reject("Remington geometry actual weapon differs from retained overlay");
    const auto check_owner=[&](void* method) noexcept {
        void* now=object_fn(env,player,method,hand_arg);
        bool ok=clean("Remington geometry current weapon read failed");
        bool same=false;
        if(ok && now){same=same_fn(env,now,weapon)!=0;ok=clean("Remington geometry current identity failed");}
        DeleteLocal(env,now);
        if(!ok)return false;
        return same || reject("Remington geometry current actual/active weapon changed");
    };
    if(!check_owner(active_method))return false;
    locals.values[2]=cls_fn(env,weapon);
    if(!clean("Remington geometry weapon class failed"))return false;
    if(!locals.values[2])return reject("Remington geometry weapon class is null");
    CoJRemingtonLoadingModel model=CoJRemingtonLoadingModel::unknown;
    constexpr const char* names[]{"WeaponRifleRemington","WeaponRifleRemingtonSawOff"};
    for(std::size_t i=0;i<std::size(names);++i){
        void* candidate=find_fn(env,names[i]);
        bool ok=clean("Remington geometry exact class lookup failed");
        bool same=false;
        if(ok && candidate){same=same_fn(env,locals.values[2],candidate)!=0;ok=clean("Remington geometry exact class identity failed");}
        DeleteLocal(env,candidate);
        if(!ok)return false;
        if(!candidate)return reject("Remington geometry exact class is unavailable");
        if(same)model=i==0?CoJRemingtonLoadingModel::ordinary:CoJRemingtonLoadingModel::sawed_off;
    }
    if(model==CoJRemingtonLoadingModel::unknown || (model==CoJRemingtonLoadingModel::ordinary&&hand!=0))return reject("Remington geometry requires an exact admitted rifle class");
    void* id_method=method_fn(env,locals.values[2],"GetElementID","(Ljava/lang/String;)I");
    if(!clean("Remington geometry element lookup failed"))return false;
    if(!id_method)return reject("Remington geometry element method is null");
    const auto close=[](runtime::Vec3 a,runtime::Vec3 b,float e) noexcept {return
        std::abs(a.x-b.x)<=e && std::abs(a.y-b.y)<=e && std::abs(a.z-b.z)<=e;};
    const auto read_frame=[&](int index,ElementWorldBasisTarget& frame) noexcept {
        if(!current() || index<0 || static_cast<std::size_t>(index)>=frame_count)
            return reject("Remington geometry element index or retained source changed");
        const auto target=frames[static_cast<std::size_t>(index)];
        CoJReloadLocalFrame rigid{};
        if(!BuildCoJReloadLocalFrame(target,target,rigid))return reject("Remington geometry captured frame is not rigid");
        // CaptureTrackedWeapon normalizes its cache. Both sources must prove
        // the current native +X/up rows are rigid before normalization; the
        // pre-native caller brackets this read before tracked hand writes.
        // Read through the already captured accessors, checking ownership after
        // every JNI callback. Calling the general lazy reader here could create
        // a global Vector reference after a callback cleared the bridge cache.
        void* vector=new_fn(env,vector_class_,vector_constructor_,nullptr);
        bool ok=clean("Remington geometry Vector construction failed");
        if(!ok || !vector){DeleteLocal(env,vector);return ok?reject("Remington geometry Vector is null"):false;}
        const auto read_vector=[&](void* method,runtime::Vec3& value) noexcept {
            JValue args[2]{};args[0].i=index;args[1].l=vector;
            const bool available=boolean_fn(env,weapon,method,args)!=0;
            if(!clean("Remington geometry element vector read failed"))return false;
            if(!available)return reject("Remington geometry element vector is unavailable");
            value.x=float_fn(env,vector,vector_x_field_);
            if(!clean("Remington geometry Vector X read failed"))return false;
            value.y=float_fn(env,vector,vector_y_field_);
            if(!clean("Remington geometry Vector Y read failed"))return false;
            value.z=float_fn(env,vector,vector_z_field_);
            if(!clean("Remington geometry Vector Z read failed"))return false;
            return true;
        };
        runtime::Vec3 p{},x{},u{};
        ok=read_vector(get_element_position_method_,p) && read_vector(get_element_left_method_,x) &&
            read_vector(get_element_up_method_,u);
        DeleteLocal(env,vector);if(!ok)return false;
        if(!IsCoJLongGunSourceFrameRigid(p,x,u))return reject("Remington geometry actual source is not rigid");
        // Same exact element convention as ReadObjectElementFrame: +X/up are
        // the native rows; its shipped forward getter has a broken Boolean.
        const float u_scale=1.F/std::sqrt(u.x*u.x+u.y*u.y+u.z*u.z);
        u={u.x*u_scale,u.y*u_scale,u.z*u_scale};
        const float dot=x.x*u.x+x.y*u.y+x.z*u.z;
        x={x.x-u.x*dot,x.y-u.y*dot,x.z-u.z*dot};
        const float x_scale=1.F/std::sqrt(x.x*x.x+x.y*x.y+x.z*x.z);
        x={x.x*x_scale,x.y*x_scale,x.z*x_scale};
        const runtime::Vec3 f{x.y*u.z-x.z*u.y,x.z*u.x-x.x*u.z,x.x*u.y-x.y*u.x};
        frame={p,u,f,true};
        if(!BuildCoJReloadLocalFrame(frame,frame,rigid) || !close(frame.position,target.position,.1F) ||
            !close(frame.up,target.up,.001F) || !close(frame.forward,target.forward,.001F))
            return reject("Remington geometry actual frame differs from captured source");
        return true;
    };
    const auto read=[&](const char* name,ElementWorldBasisTarget& frame) noexcept {
        void* text=string_fn(env,name);
        bool ok=clean("Remington geometry element name failed");
        if(!ok || !text){DeleteLocal(env,text);return ok?reject("Remington geometry element name is null"):false;}
        JValue args[1]{};args[0].l=text;
        const int index=int_fn(env,weapon,id_method,args);
        ok=clean("Remington geometry element ID failed");DeleteLocal(env,text);
        return ok && read_frame(index,frame);
    };
    CoJRemingtonLoadingGeometry observed{};observed.model=model;observed.source=source;
    if(!read_frame(0,observed.root) || !read_frame(barrel,observed.barrel) ||
        !read("GunBody",observed.body) || !read("GunLock",observed.lock) ||
        !read("Holder",observed.holder))return false;
    if(!BuildCoJRemingtonLoadingMouths(model,observed.barrel,observed.mouths))
        return reject("Remington geometry measured lip could not be transformed");
    if(!check_owner(actual_method) || !check_owner(active_method) || !current())return false;
    observed.valid=true;geometry=observed;SetError(error,"");return true;
}

bool JavaPlayerBridge::TryObserveRemingtonLoadingSample(const int hand,const CoJReloadGeometrySource source,
    const std::uint64_t frame,const std::uint64_t context,const int retained_cartridge_index,
    bool physical_cartridge,CoJRemingtonLoadingSample& out,std::string* error) noexcept {
    out={};SetError(error,"");
    const auto reject=[&](const char* reason) noexcept {SetError(error,reason);return false;};
    if(hand<0 || hand>1 || !frame || !(context&1U) || !being_ || !vm_ || !being_generation_ ||
        (source!=CoJReloadGeometrySource::pre_native && source!=CoJReloadGeometrySource::post_overlay))
        return reject("Remington sample frame/context/player/source is unavailable");
    void* const player=being_;void* const vm=vm_;const auto generation=being_generation_;
    const auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];void* const retained=overlay.weapon;
    const bool applied=source==CoJReloadGeometrySource::post_overlay;
    const auto natural_count=overlay.natural.size(),target_count=overlay.targets.size();
    const int barrel=overlay.barrel_element;
    const auto current=[&]() noexcept {return being_==player && vm_==vm && being_generation_==generation &&
        overlay.weapon==retained && overlay.active && overlay.applied==applied &&
        overlay.barrel_element==barrel && overlay.natural.size()==natural_count && overlay.targets.size()==target_count &&
        !weapon_overlay_faulted_ && !independent_hand_faulted_;};
    if(!retained || !current())return reject("Remington sample retained overlay is unavailable");
    void* env=Environment(error);
    if(!env || !current())return reject("Remington sample player changed while obtaining JNI");
    constexpr std::size_t required[]{kExceptionOccurred,kExceptionClear,kDeleteLocalRef,kIsSameObject,
        kGetObjectClass,kGetMethodId,kCallObjectMethodA};
    for(auto slot:required)if(!EnvFunction<void*>(env,slot))return reject("Remington sample required JNI function is unavailable");
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method_fn=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object_fn=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto same_fn=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto clean=[&]() noexcept {
        if(ClearException(env,error,"Remington sample JNI observation failed"))return false;
        return current() || reject("Remington sample player/generation or retained overlay changed");
    };
    if(!clean())return false;
    struct Locals {
        void* env;void* cls=nullptr;void* weapon=nullptr;
        ~Locals(){DeleteLocal(env,weapon);DeleteLocal(env,cls);}
    } locals{env};
    locals.cls=cls_fn(env,player);
    if(!clean())return false;
    if(!locals.cls)return reject("Remington sample player class is null");
    constexpr const char* names[]{"GetActualWeaponNotEmpty","GetActiveWeapon","GetDesiredWeapon"};
    std::array<void*,3> methods{};
    for(std::size_t i=0;i<methods.size();++i){
        methods[i]=method_fn(env,locals.cls,names[i],"(I)LWeapon;");
        if(!clean())return false;
        if(!methods[i])return reject("Remington sample weapon getter is unavailable");
    }
    JValue args[1]{};args[0].i=hand;
    // Keep the real actual weapon's local reference through geometry, the
    // displayed pinch and both native trace reads. Numeric IDs are not leases.
    locals.weapon=object_fn(env,player,methods[0],args);
    if(!clean())return false;
    if(!locals.weapon)return reject("Remington sample actual weapon is null");
    const bool same=same_fn(env,locals.weapon,retained)!=0;
    if(!clean())return false;
    if(!same)return reject("Remington sample actual weapon differs from retained overlay");
    CoJReloadTraceSnapshot before{},after{};CoJRemingtonLoadingGeometry geometry{};
    ElementWorldBasisTarget pinch{};
    if(!ReadCoJReloadTrace(env,player,before,true,retained_cartridge_index,locals.weapon) || !current())
        return reject("Remington sample initial native trace or owner is unavailable");
    if(!TryObserveRemingtonLoadingGeometry(hand,geometry,source,error))return false;
    if(!current())return reject("Remington sample owner changed after geometry");
    // A missed release retains its diagnostic index after the pinch ends.
    if(physical_cartridge && applied){
        if(CoJHeldReloadCartridgeAppearance(before,retained_cartridge_index)!=runtime::ReloadCartridgeAppearance::shotgun ||
            !TryReadReloadPinchFrame(1-hand,pinch) || !current())
            return reject("Remington sample displayed pinch or owner is unavailable");
    }
    if(!ReadCoJReloadTrace(env,player,after,true,retained_cartridge_index,locals.weapon) || !current())
        return reject("Remington sample final native trace or owner is unavailable");
    // Catch a replacement in a trace's final count/owner callback as well.
    for(auto method:methods){
        void* actual=object_fn(env,player,method,args);
        bool ok=clean(),equal=false;
        if(ok && actual){equal=same_fn(env,actual,locals.weapon)!=0;ok=clean();}
        DeleteLocal(env,actual);
        if(!ok)return false;
        if(!equal)return reject("Remington sample final actual/active/desired weapon changed");
    }
    CoJRemingtonLoadingSample sample{};
    if(!current() || !BuildCoJRemingtonLoadingSample(geometry,before,after,frame,generation,context,pinch,sample))
        return reject("Remington sample geometry/native brackets are incoherent");
    out=sample;return true;
}

bool JavaPlayerBridge::ValidateTrackedBowOwner(const int hand,std::string* error) noexcept {
    if(hand<0||hand>1)return false;
    const auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];
    if(overlay.bow_holder_element<0)return true;
    CoJBowAimOwner bow{};
    if(overlay.weapon && ReadCoJBowAimOwner(Environment(error),being_,bow,overlay.weapon) &&
        bow.hand==hand && bow.holder_element==overlay.bow_holder_element)return true;
    SetError(error,"tracked bow owner changed since capture");
    return false;
}

int JavaPlayerBridge::ReadHeldBibleMount(int hand,void* expected) noexcept {
    if(hand<0||hand>1||!being_||!expected)return -1;
    void* const player=being_;
    const auto generation=being_generation_;
    void* env=Environment(nullptr);
    for(int slot:{6,15,17,23,24,31,33,36,51,94,96,167})
        if(!EnvFunction<void*>(env,slot))return -1;
    using namespace long_gun_observer_detail;
    Reader r{env};
    auto actual=r.Class(expected);
    auto bible=r.FindClass("WeaponBible");
    if(!r.Equal(actual,bible))return -1;
    auto player_type=r.Class(player);
    for(const char* getter:{"GetActualWeapon","GetActiveWeapon","GetDesiredWeapon"}){
        auto slot=r.Get(player,r.Method(player_type,getter,"(I)LWeapon;"),hand);
        if(!r.Equal(slot,expected))return -1;
    }
    const auto get_parent=r.Method(actual,"GetParent","()LControlObject;");
    Reader::Local parent{r,r.ok?r.Fn<Object>(36)(env,expected,get_parent,nullptr):nullptr};
    if(!r.Check()||!r.Equal(parent,player))return -1;
    const auto in_hands=r.Field(actual,"m_bInHands","Z");
    if(!r.ok||!EnvFunction<GetBooleanFieldFn>(env,kGetBooleanField)(env,expected,in_hands)||!r.Check())return -1;
    const Value hand_arg{.integer=hand};
    const int native=r.Int(expected,r.Method(actual,"GetElementID","(I)I"),&hand_arg);
    auto name=r.Text(hand==0?"HolderR":"HolderL");
    const Value name_arg{.object=name.value};
    const int authored=r.Int(expected,r.Method(actual,"GetElementID","(Ljava/lang/String;)I"),&name_arg);
    return r.ok&&native>=0&&native==authored&&being_==player&&being_generation_==generation?native:-1;
}

bool JavaPlayerBridge::TrackedWeaponVisualOnly(int hand) const noexcept {
    return hand>=0&&hand<2&&weapon_overlays_[hand].bible_holder_element>=0;
}

bool JavaPlayerBridge::BindPreparedLongGunSupport(const CoJLongGunSupportSnapshot& natural,
    const ElementWorldBasisTarget& mapped_support,std::string* error) noexcept {
    auto& overlay=weapon_overlays_[0];
    if(!natural.valid||!natural.object_epoch||natural.object_epoch!=long_gun_grip_epoch_||
        !mapped_support.valid||!overlay.weapon||!overlay.active||overlay.applied||
        !overlay.plan.valid||weapon_overlays_[1].weapon||overlay.natural.empty())return false;
    CoJReloadLocalFrame checked{};
    if(!BuildCoJReloadLocalFrame(natural.root,mapped_support,checked))return false;
    const auto close=[](runtime::Vec3 a,runtime::Vec3 b,float e){return std::abs(a.x-b.x)<e&&
        std::abs(a.y-b.y)<e&&std::abs(a.z-b.z)<e;};
    if(!close(overlay.natural[0].position,natural.root.position,.1F)||
        !close(overlay.natural[0].up,natural.root.up,.02F)||!close(overlay.natural[0].forward,natural.root.forward,.02F))return false;
    overlay.long_gun_owner=natural;overlay.long_gun_support=mapped_support;
    overlay.long_gun_generation=being_generation_;
    return ValidateTrackedLongGunOwner(0,false,error);
}

bool JavaPlayerBridge::ValidateTrackedLongGunOwner(const int hand,const bool mapped_support,std::string* error) noexcept {
    const auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];
    if(!overlay.long_gun_owner.valid)return true;
    const auto reject=[&](const char* reason) noexcept {SetError(error,reason);return false;};
    if(hand!=0||overlay.long_gun_generation!=being_generation_||weapon_overlay_faulted_||
        independent_hand_faulted_||weapon_overlays_[1].weapon)return reject("rifle pose owner/generation or hand availability changed");
    void* env=Environment(error);
    const auto same=env?EnvFunction<IsSameObjectFn>(env,kIsSameObject):nullptr;
    if(!same||!long_gun_grip_owner_||long_gun_grip_generation_!=being_generation_||
        !long_gun_grip_epoch_||overlay.long_gun_owner.object_epoch!=long_gun_grip_epoch_)return reject("rifle retained grip lease changed");
    const bool retained=same(env,overlay.weapon,long_gun_grip_owner_)!=0;
    if(ClearException(env,error,"rifle transaction identity comparison failed"))return false;
    if(!retained)return reject("rifle retained weapon object changed");
    const auto frame=[](void* context,void* object,int element,ElementWorldBasisTarget& out) noexcept {
        auto& bridge=*static_cast<JavaPlayerBridge*>(context);JavaPlayerPosition p{},u{},f{};out={};
        if(!bridge.ReadObjectElementFrame(object,element,p,u,f,nullptr,true))return false;
        out={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};return true;
    };
    CoJLongGunSupportSnapshot now{};
    if(!ReadCoJLongGunSupport(Environment(error),being_,now,frame,this,overlay.weapon))return reject("rifle native support snapshot no longer admits retained pose");
    const auto& expected=overlay.long_gun_owner;
    if(now.player_id!=expected.player_id||now.weapon_id!=expected.weapon_id||
        now.holder_element!=expected.holder_element||now.support_element!=expected.support_element||
        now.contact_element!=expected.contact_element||
        std::strcmp(now.weapon_class,expected.weapon_class))return reject("rifle native object/class or attachment elements changed");
    if(mapped_support){
        const auto close=[](runtime::Vec3 a,runtime::Vec3 b,float e){return std::abs(a.x-b.x)<=e&&
            std::abs(a.y-b.y)<=e&&std::abs(a.z-b.z)<=e;};
        if(!close(now.support.position,overlay.long_gun_support.position,.1F)||
            !close(now.support.up,overlay.long_gun_support.up,.02F)||
            !close(now.support.forward,overlay.long_gun_support.forward,.02F))return reject("rifle support frame changed after tracked hand/socket pose");
    }
    return true;
}

bool JavaPlayerBridge::VerifyTrackedWeapon(const int hand, bool& active, std::string* error) noexcept {
    active=false;
    if (hand<0 || hand>1) return false;
    const auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];
    active=overlay.applied;
    if (!active) return true;
    if(TrackedWeaponVisualOnly(hand)){
        const int holder=overlay.bible_holder_element;
        JavaPlayerPosition p{},u{},f{};
        const auto close=[](JavaPlayerPosition a,runtime::Vec3 b,float t){
            return std::abs(a.x-b.x)<=t&&std::abs(a.y-b.y)<=t&&std::abs(a.z-b.z)<=t;
        };
        const auto& target=overlay.targets[holder];
        return ReadHeldBibleMount(hand,overlay.weapon)==holder&&
            ReadObjectElementFrame(overlay.weapon,holder,p,u,f,error,true)&&
            close(p,target.position,.1F)&&close(u,target.up,.02F)&&close(f,target.forward,.02F);
    }
    if (!ValidateTrackedBowOwner(hand,error)) return false;
    if (!ValidateTrackedLongGunOwner(hand,true,error)) return false;
    if(TrackedWeaponVisualOnly(hand)&&ReadHeldBibleMount(hand,overlay.weapon)!=overlay.bible_holder_element)return false;
    JavaPlayerPosition actual{},direction{};
    const auto close=[](JavaPlayerPosition a, cojvr::runtime::Vec3 b, float tolerance) {
        return std::fabs(a.x-b.x)<=tolerance && std::fabs(a.y-b.y)<=tolerance && std::fabs(a.z-b.z)<=tolerance;
    };
    ElementWorldBasisTarget frame{};
    const bool matched=overlay.barrel_element>=0 &&
        static_cast<std::size_t>(overlay.barrel_element)<overlay.targets.size() &&
        TryGetWeaponBarrel(hand,actual,direction,error,nullptr,&frame) &&
        close(actual,overlay.plan.muzzle_origin,0.1F) && close(direction,overlay.plan.muzzle_direction,0.02F) &&
        close({frame.up.x,frame.up.y,frame.up.z},overlay.targets[overlay.barrel_element].up,0.02F) &&
        close({frame.forward.x,frame.forward.y,frame.forward.z},overlay.targets[overlay.barrel_element].forward,0.02F);
    bool root_matched=true;
    if(matched&&overlay.long_gun_owner.valid){
        JavaPlayerPosition p{},u{},f{};
        root_matched=ReadObjectElementFrame(overlay.weapon,0,p,u,f,error,true)&&
            close(p,overlay.plan.root.position,.1F)&&close(u,overlay.plan.root.up,.02F)&&
            close(f,overlay.plan.root.forward,.02F);
    }
    if (!matched||!root_matched) SetError(error,"weapon root/barrel changed after parent/socket pose");
    return matched&&root_matched;
}

bool JavaPlayerBridge::ApplyPreparedTrackedWeapon(const int hand, JavaPlayerPosition& muzzle,
    std::string* error) noexcept {
    muzzle={};
    if (hand<0 || hand>1) return false;
    auto& overlay=weapon_overlays_[static_cast<std::size_t>(hand)];
    if (!overlay.weapon || !overlay.active || overlay.applied || !overlay.plan.valid) return false;
    // A coherent replacement can have the same class, hand and root pose.
    // Revalidate against the retained object before the first target write;
    // keep its preimage/reference owned even when admission has been lost.
    if (!ValidateTrackedBowOwner(hand,error)) return false;
    if (!ValidateTrackedLongGunOwner(hand,true,error)) return false;
    if(TrackedWeaponVisualOnly(hand)&&ReadHeldBibleMount(hand,overlay.weapon)!=overlay.bible_holder_element)return false;
    const auto j=[](cojvr::runtime::Vec3 v) { return JavaPlayerPosition{v.x,v.y,v.z}; };
    for (std::size_t i=0;i<overlay.targets.size();++i) {
        const auto& target=overlay.targets[i];
        if (!WriteObjectElementFrame(overlay.weapon,static_cast<int>(i),j(target.up),j(target.forward),j(target.position),error)) return false;
    }
    overlay.applied=true;
    bool active=false;
    if (!VerifyTrackedWeapon(hand,active,error)) return false;
    if(TrackedWeaponVisualOnly(hand))return active;
    JavaPlayerPosition direction{};
    return TryGetWeaponBarrel(hand,muzzle,direction,error);
}

std::uint32_t JavaPlayerBridge::ObserveRevolverFlourishOwner(const int hand,
    const std::uint64_t player) noexcept {
    if (hand < 0 || hand > 1) return 0;
    const auto& overlay = weapon_overlays_[hand];
    if (!being_ || !overlay.weapon || !overlay.applied || weapon_overlay_faulted_ ||
        !hand_overlays_[hand].frames.active() || !MatchesActiveCampaignBeing(player)) return 0;
    void* env = Environment(nullptr);
    if (!env) return 0;
    const auto get_class = EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto method = EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto call_bool = EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto same = EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto find = EnvFunction<FindClassFn>(env,kFindClass);
    if (!get_class || !method || !call_object || !call_int || !call_bool || !same || !find) return 0;
    struct Locals {
        void* env;
        std::array<void*,5> refs{};
        std::size_t count = 0;
        void* Keep(void* ref) noexcept { refs[count++] = ref; return ref; }
        ~Locals() { for (std::size_t i=0; i<count; ++i) DeleteLocal(env,refs[i]); }
    } locals{env};
    const auto clean = [&] { return !ClearException(env,nullptr,"revolver flourish owner"); };
    void* cls = locals.Keep(get_class(env,being_));
    if (!clean() || !cls) return 0;
    JValue index{};
    index.i = hand;
    for (const char* name : {"IsNotAlive", "IsWeaponReloading"}) {
        void* getter = method(env,cls,name,"()Z");
        if (!clean() || !getter) return 0;
        const auto blocked = call_bool(env,being_,getter,nullptr);
        if (!clean() || blocked) return 0;
    }
    void* attack = method(env,cls,"GetAttackState","(I)Z");
    if (!clean() || !attack) return 0;
    const auto attacking = call_bool(env,being_,attack,&index);
    if (!clean() || attacking) return 0;
    for (const char* name : {"GetHandStateMashineState", "GetHandStateMashineDestinyState",
                             "GetDesiredWeaponState", "GetActualWeaponState"}) {
        void* getter = method(env,cls,name,"(I)I");
        if (!clean() || !getter) return 0;
        const int state = call_int(env,being_,getter,&index);
        if (!clean() || state != 1) return 0;
    }
    for (const char* name : {"GetActualWeaponNotEmpty", "GetActiveWeapon", "GetDesiredWeapon"}) {
        void* getter = method(env,cls,name,"(I)LWeapon;");
        if (!clean() || !getter) return 0;
        void* weapon = locals.Keep(call_object(env,being_,getter,&index));
        if (!clean() || !weapon) return 0;
        const bool matches = same(env,weapon,overlay.weapon) != 0;
        if (!clean() || !matches) return 0;
    }
    void* weapon_type = locals.Keep(get_class(env,overlay.weapon));
    if (!clean() || !weapon_type) return 0;
    constexpr const char* classes[]{"WeaponPistolSchofield", "WeaponPistolSchofield_A",
        "WeaponPistolSchofield_B", "WeaponPistolPeacemaker", "WeaponPistolWalker",
        "WeaponPistolFrontier", "WeaponPistolFrontier1878_Regular"};
    bool admitted = false;
    for (const char* name : classes) {
        void* type = find(env,name);
        const bool available = clean() && type;
        const bool matches = available && same(env,weapon_type,type);
        const bool matched = clean() && matches;
        DeleteLocal(env,type);
        if (matched) { admitted = true; break; }
    }
    if (!admitted) return 0;
    void* id = method(env,weapon_type,"GetThisID","()I");
    if (!clean() || !id) return 0;
    const auto value = static_cast<std::uint32_t>(call_int(env,overlay.weapon,id,nullptr));
    return clean() && IsCoJNativeObjectIdentity(value) && MatchesActiveCampaignBeing(player) ? value : 0;
}

std::optional<RevolverFlourishVisualMap> JavaPlayerBridge::PrepareRevolverFlourish(
    const int hand, const RevolverFlourishPose pose) noexcept {
    if (hand < 0 || hand > 1 || weapon_overlays_[hand].targets.empty()) return {};
    const auto& hand_overlay = hand_overlays_[hand];
    if (!hand_overlay.object || independent_hand_generation_ != being_generation_) return {};
    ElementWorldBasisTarget pivot{};
    // Finger11 is the middle joint of the visible index finger. Use the
    // verified muzzle ray so pitch direction does not depend on mesh axes.
    const int element = independent_hand_elements_[hand][8];
    HandIoContext io{this,hand_overlay.object,nullptr};
    if (element < 0 || !ReadHandFrame(&io,element,pivot)) return {};
    return BuildRevolverFlourishVisualMap(
        pose,pivot.position,{0.F,1.F,0.F},weapon_overlays_[hand].plan.muzzle_direction);
}

bool JavaPlayerBridge::WriteRevolverFlourishFrames(const int hand,
    const RevolverFlourishVisualMap* map) noexcept {
    auto& overlay = weapon_overlays_[hand];
    HandIoContext io{this,overlay.weapon,nullptr};
    bool wrote = true;
    const auto& frames = map?overlay.targets:overlay.flourish_preimage;
    for (std::size_t i=0; i<frames.size(); ++i) {
        auto target = frames[i];
        if (map) target = {map->position(target.position),map->direction(target.up),
                           map->direction(target.forward),true};
        if (!WriteHandFrame(&io,static_cast<int>(i),target)) {
            if (map) return false;
            wrote = false;
        }
    }
    return wrote;
}

static bool MatchesRevolverFlourishFrame(const ElementWorldBasisTarget& actual,
    const ElementWorldBasisTarget& expected) noexcept {
    const auto close = [](runtime::Vec3 a, runtime::Vec3 b, float tolerance) {
        return std::abs(a.x-b.x)<=tolerance && std::abs(a.y-b.y)<=tolerance &&
            std::abs(a.z-b.z)<=tolerance;
    };
    return close(actual.position,expected.position,.1F) && close(actual.up,expected.up,.02F) &&
        close(actual.forward,expected.forward,.02F);
}

bool JavaPlayerBridge::VerifyRevolverFlourishFrames(const int hand,
    const RevolverFlourishVisualMap* map) noexcept {
    const auto& overlay = weapon_overlays_[hand];
    HandIoContext io{this,overlay.weapon,nullptr};
    const auto& frames = map?overlay.targets:overlay.flourish_preimage;
    for (std::size_t i=0; i<frames.size(); ++i) {
        auto expected = frames[i];
        if (map) expected = {map->position(expected.position),map->direction(expected.up),
                             map->direction(expected.forward),true};
        ElementWorldBasisTarget actual{};
        if (!ReadHandFrame(&io,static_cast<int>(i),actual) ||
            !MatchesRevolverFlourishFrame(actual,expected)) return false;
    }
    return true;
}

bool JavaPlayerBridge::ApplyRevolverFlourish(const int hand,
    const RevolverFlourishVisualMap& map) noexcept {
    auto& overlay = weapon_overlays_[hand];
    bool active = false;
    if (overlay.flourish_applied || !VerifyTrackedWeapon(hand,active) || !active) return false;
    JavaPlayerPosition muzzle{}, direction{};
    if (!TryGetWeaponBarrel(hand,muzzle,direction,nullptr,nullptr,nullptr,overlay.weapon)) return false;
    if (map.identity) return true;
    try { overlay.flourish_preimage.resize(overlay.targets.size()); }
    catch (...) { return false; }
    HandIoContext io{this,overlay.weapon,nullptr};
    for (std::size_t i=0; i<overlay.targets.size(); ++i) {
        auto& actual = overlay.flourish_preimage[i];
        if (!ReadHandFrame(&io,static_cast<int>(i),actual) ||
            !MatchesRevolverFlourishFrame(actual,overlay.targets[i])) return false;
    }
    // Keep the live pre-eye frames owned before the first attempted cosmetic write.
    // The outer transaction still retains the original native preimage.
    overlay.flourish_applied = true;
    return WriteRevolverFlourishFrames(hand,&map) && VerifyRevolverFlourishFrames(hand,&map);
}

bool JavaPlayerBridge::VerifyRevolverFlourish(const int hand,
    const RevolverFlourishVisualMap& map) noexcept {
    if (map.identity) return true;
    const auto& overlay = weapon_overlays_[hand];
    JavaPlayerPosition muzzle{}, direction{};
    return overlay.flourish_applied &&
        TryGetWeaponBarrel(hand,muzzle,direction,nullptr,nullptr,nullptr,overlay.weapon) &&
        VerifyRevolverFlourishFrames(hand,&map);
}

bool JavaPlayerBridge::RestoreRevolverFlourishes() noexcept {
    bool restored = true;
    for (int hand=0; hand<2; ++hand) {
        auto& overlay = weapon_overlays_[hand];
        if (!overlay.flourish_applied) continue;
        if (WriteRevolverFlourishFrames(hand,nullptr) && VerifyRevolverFlourishFrames(hand,nullptr))
            overlay.flourish_applied = false;
        else restored = false;
    }
    return restored;
}

bool JavaPlayerBridge::CaptureTrackedWeapon(
    const int hand, const cojvr::runtime::Vec3 wrist, const cojvr::runtime::Vec3 grip,
    const cojvr::runtime::Vec3 direction, const cojvr::runtime::Vec3 up,
    std::string* error,
    const ElementWorldBasisTarget* natural_hand, ElementWorldBasisTarget* tracked_hand,
    bool* unarmed_hand) noexcept {
    if (unarmed_hand) *unarmed_hand = false;
    if (tracked_hand) *tracked_hand = {};
    if (hand < 0 || hand > 1 || !being_ || weapon_overlay_faulted_) return false;
    auto& overlay = weapon_overlays_[static_cast<std::size_t>(hand)];
    if (overlay.weapon) { SetError(error, "unrestored weapon transaction"); return false; }
    if (unarmed_hand) {
        bool whip=false;
        if (!TryGetActiveWhip(hand,whip,error)) return false;
        if (whip) {
            *unarmed_hand=true;
            SetError(error,"procedural whip uses native cloth anchor");
            return false;
        }
    }
    void* env = Environment(error);
    if (!env || !EnsureElementWorldReadAccess(env, error) || !EnsureElementWorldBasisAccess(env, error)) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    const auto new_global = EnvFunction<NewGlobalRefFn>(env, kNewGlobalRef);
    const auto same = EnvFunction<IsSameObjectFn>(env, kIsSameObject);
    if (!get_class || !get_method || !call_object || !call_int || !new_global || !same) return false;
    void* cls = get_class(env, being_);
    void* active = cls ? get_method(env, cls, "GetActiveWeapon", "(I)LWeapon;") : nullptr;
    bool failed = ClearException(env, error, "active weapon lookup failed") || !active;
    DeleteLocal(env, cls);
    if (failed) return false;
    JValue args[1]{}; args[0].i = hand;
    void* weapon = call_object(env, being_, active, args);
    failed = ClearException(env, error, "active weapon read failed");
    if (!failed && !weapon) {
        if (unarmed_hand) *unarmed_hand = true;
        SetError(error, "");
        return false;
    }
    if (failed) { DeleteLocal(env, weapon); return false; }
    for (const auto& other : weapon_overlays_) {
        if (other.weapon && same(env, weapon, other.weapon)) {
            if (unarmed_hand) *unarmed_hand = true;
            DeleteLocal(env, weapon); SetError(error, "two hands share one weapon; primary hand owns its visual pose"); return false;
        }
    }
    cls = get_class(env, weapon);
    void* count_method = cls ? get_method(env, cls, "GetElementsNumber", "()I") : nullptr;
    failed = ClearException(env, error, "weapon elements lookup failed") || !count_method;
    void* barrel_method = !failed ? get_method(env, cls, "GetBarrelElement", "()I") : nullptr;
    failed = ClearException(env, error, "weapon barrel lookup failed") || failed || !barrel_method;
    DeleteLocal(env, cls);
    int count = failed ? 0 : call_int(env, weapon, count_method, nullptr);
    failed = ClearException(env, error, "weapon element count failed") || count < 1 || count > 256;
    int barrel_element = failed ? -1 : call_int(env, weapon, barrel_method, nullptr);
    failed = ClearException(env, error, "weapon barrel index failed") || failed;
    CoJBowAimOwner qualified_bow{};
    int bible_holder=-1;
    if (!failed && barrel_element < 0) {
        if (ReadCoJBowAimOwner(env,being_,qualified_bow,weapon)) {
            if (qualified_bow.hand != hand) {
                // ActiveWeapon aliases the left bow in the right slot. Its
                // native holder/shot owner, not loop order, owns the only map.
                if (unarmed_hand) *unarmed_hand=true;
                DeleteLocal(env,weapon);
                SetError(error,"bow visual pose belongs to its native hand");
                return false;
            }
            barrel_element=0;
        }else bible_holder=ReadHeldBibleMount(hand,weapon);
    }
    failed = failed || (bible_holder<0?(barrel_element<0||barrel_element>=count):bible_holder>=count);
    JavaPlayerPosition barrel{}, barrel_direction{};
    if (failed || (bible_holder<0&&!TryGetWeaponBarrel(hand, barrel, barrel_direction, error))) { DeleteLocal(env, weapon); return false; }
    try {
        if (!TryGetPosition(overlay.actor_at_capture, error)) { DeleteLocal(env, weapon); return false; }
        overlay.natural.resize(static_cast<std::size_t>(count));
        const auto v = [](JavaPlayerPosition p) { return cojvr::runtime::Vec3{p.x, p.y, p.z}; };
        const auto j = [](cojvr::runtime::Vec3 p) { return JavaPlayerPosition{p.x, p.y, p.z}; };
        for (int i = 0; i < count; ++i) {
            JavaPlayerPosition p{}, u{}, f{};
            if (!ReadObjectElementFrame(weapon, i, p, u, f, error)) { overlay = {}; DeleteLocal(env, weapon); return false; }
            overlay.natural[static_cast<std::size_t>(i)] = {v(p), v(u), v(f), true};
        }
        auto plan = bible_holder<0?BuildTrackedWeaponFrame(overlay.natural[0], wrist, v(barrel), v(barrel_direction), grip, direction, up):TrackedWeaponFramePlan{};
        if(bible_holder>=0){
            plan.root=TransformWeaponElementFrame(overlay.natural[bible_holder],{grip,up,direction,true},overlay.natural[0]);
            plan.valid=plan.root.valid;
        }
        if (!plan.valid) { overlay = {}; DeleteLocal(env, weapon); SetError(error, "weapon rigid mapping invalid"); return false; }
        const auto hand_target = natural_hand
            ? TransformWeaponElementFrame(overlay.natural[0],plan.root,*natural_hand)
            : ElementWorldBasisTarget{};
        if (natural_hand && !hand_target.valid) {
            overlay={};DeleteLocal(env,weapon);SetError(error,"paired hand mapping invalid");return false;
        }
        std::vector<ElementWorldBasisTarget> targets;
        targets.reserve(overlay.natural.size());
        for (const auto& n : overlay.natural) {
            targets.push_back(TransformWeaponElementFrame(overlay.natural[0], plan.root, n));
            if (!targets.back().valid) { overlay = {}; DeleteLocal(env, weapon); return false; }
        }
        overlay.weapon = new_global(env, weapon);
        failed = ClearException(env, error, "weapon transaction reference failed") || !overlay.weapon;
        DeleteLocal(env, weapon); weapon = nullptr;
        if (failed) { overlay = {}; return false; }
        overlay.targets = std::move(targets);
        overlay.plan = plan;
        overlay.barrel_element = barrel_element;
        overlay.bow_holder_element=qualified_bow.valid?qualified_bow.holder_element:-1;
        overlay.bible_holder_element=bible_holder;
        // Parent hand writes may move the child before its explicit pose commit.
        overlay.active = true;
        if (tracked_hand) *tracked_hand = hand_target;
        return true;
    } catch (...) {
        DeleteLocal(env, weapon);
        if (overlay.active) (void)RestoreTrackedWeapons(error, hand); else overlay = {};
        SetError(error, "weapon transaction allocation failed"); return false;
    }
}

bool JavaPlayerBridge::ReadHandFrame(void* context, const int element, ElementWorldBasisTarget& frame) noexcept {
    const auto& io=*static_cast<HandIoContext*>(context);
    JavaPlayerPosition p{},u{},f{};
    frame={};
    if (!io.bridge->ReadObjectElementFrame(io.object,element,p,u,f,io.error)) return false;
    frame={{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true};return true;
}
bool JavaPlayerBridge::WriteHandFrame(void* context, const int element, const ElementWorldBasisTarget& frame) noexcept {
    const auto& io=*static_cast<HandIoContext*>(context);
    const auto j=[](cojvr::runtime::Vec3 v) { return JavaPlayerPosition{v.x,v.y,v.z}; };
    return io.bridge->WriteObjectElementFrame(io.object,element,j(frame.up),j(frame.forward),j(frame.position),io.error);
}

bool JavaPlayerBridge::TryReadHandAttachment(const int hand,
    ElementWorldBasisTarget& frame, std::string* error) noexcept {
    frame={};
    if (hand<0 || hand>1 || !being_) return false;
    if (independent_hand_generation_!=being_generation_) {
        for (auto& ids : independent_hand_elements_) ids.fill(-1);
        independent_hand_generation_=being_generation_;
    }
    auto& element=independent_hand_elements_[static_cast<std::size_t>(hand)].back();
    if (element<0 && !TryGetMeshElementByName(hand==1 ? "left_hand" : "right_hand",element,error)) return false;
    HandIoContext io{this,being_,error};
    return ReadHandFrame(&io,element,frame);
}

bool JavaPlayerBridge::ReadIndependentHandFrames(const int hand,CoJHandFrames& frames,
    std::string* error,const bool require_rigid) noexcept {
    frames={};
    if(hand<0||hand>1||!being_)return false;
    void* const player=being_;
    const auto generation=being_generation_;
    if(independent_hand_generation_!=generation){
        if(require_rigid)return false; // A preview borrows only captured hand element IDs.
        for(auto& ids:independent_hand_elements_)ids.fill(-1);
        independent_hand_generation_=generation;
    }
    auto& ids=independent_hand_elements_[static_cast<std::size_t>(hand)];
    constexpr const char* suffixes[]={"Forearm","ForeTwist","ForeTwist1","Hand",
        "Finger0","Finger01","Finger02","Finger1","Finger11","Finger12",
        "Finger2","Finger21","Finger22","Finger3","Finger31","Finger32",
        "Finger4","Finger41","Finger42"};
    try{
        for(std::size_t i=0;i<frames.size();++i){
            if(ids[i]<0){
                if(require_rigid)return false;
                const auto name=i==frames.size()-1?std::string(hand==1?"left_hand":"right_hand"):
                    std::string(hand==1?"Bip01 L ":"Bip01 R ")+suffixes[i];
                int element=-1;
                if(!TryGetMeshElementByName(name.c_str(),element,error)||
                    being_!=player||being_generation_!=generation)return false;
                ids[i]=element;
            }
            JavaPlayerPosition p{},u{},f{};
            if(!ReadObjectElementFrame(player,ids[i],p,u,f,error,require_rigid)||
                being_!=player||being_generation_!=generation)return false;
            frames[i]={ids[i],{{p.x,p.y,p.z},{u.x,u.y,u.z},{f.x,f.y,f.z},true}};
        }
        return true;
    }catch(...){SetError(error,"independent hand frame lookup failed");return false;}
}

bool JavaPlayerBridge::TryReadFistContactGeometry(const int hand,
    CoJFistContactGeometry& geometry,std::string* error) noexcept {
    geometry={};
    if(hand<0||hand>1||!being_||independent_hand_faulted_||
        independent_hand_generation_!=being_generation_)return false;
    const auto generation=being_generation_;
    void* const player=being_;
    const auto& overlay=hand_overlays_[static_cast<std::size_t>(hand)];
    if(!overlay.object||!overlay.frames.active()||overlay.frames.faulted())return false;
    void* env=Environment(error);
    const auto same=env?EnvFunction<IsSameObjectFn>(env,kIsSameObject):nullptr;
    if(!same)return false;
    const bool same_owner=same(env,overlay.object,player)!=0;
    if(ClearException(env,error,"fist owner identity read failed")||!same_owner)return false;
    bool active=false;
    if(!VerifyTrackedHand(hand,active,error)||!active)return false;
    if(fist_skin_generation_!=generation){fist_skin_generation_=generation;fist_skin_model_=-1;}
    if(fist_skin_model_<0){
        int ray=-1,billy=-1;
        const bool has_ray=TryGetMeshElementByName("RayBody",ray)&&ray>=0;
        const bool has_billy=TryGetMeshElementByName("BillyBody",billy)&&billy>=0;
        if(has_ray==has_billy){SetError(error,"fist skin model unavailable or ambiguous");return false;}
        fist_skin_model_=has_ray?0:1;
    }
    CoJHandFrames frames{};
    HandIoContext io{this,player,error};
    const auto& ids=independent_hand_elements_[static_cast<std::size_t>(hand)];
    for(std::size_t i=0;i<frames.size();++i){
        frames[i].element=ids[i];
        if(ids[i]<0||!ReadHandFrame(&io,ids[i],frames[i].frame))return false;
    }
    if(being_!=player||being_generation_!=generation)return false;
    geometry=BuildCoJFistContactGeometry(static_cast<CoJFistSkinModel>(fist_skin_model_),hand,frames);
    return geometry.valid;
}

bool JavaPlayerBridge::TryCanAnimateLongGunSupportHand(const int hand) noexcept {
    // Presentation only: WpnLogicRifle defaults to the right hand. Do not
    // reinterpret shared active aliases, alternate states or native reload.
    if(hand!=1 || !being_ || independent_hand_faulted_ ||
        weapon_overlay_faulted_ || weapon_overlays_[1].weapon)return false;
    const bool manual_cleanup=manual_reload_owned_;
    const auto& visual=weapon_overlays_[0];
    if(!visual.weapon || !visual.active || !visual.plan.valid)return false;
    // The bimanual grip maps its parent hands before committing the child
    // rifle. Admit that short prepared phase only with the mesh-contact claim
    // bound by BindPreparedLongGunSupport, never with an arbitrary pending map.
    const bool prepared=!visual.applied;
    if(prepared && (!visual.long_gun_owner.valid || !visual.long_gun_support.valid ||
        visual.long_gun_generation!=being_generation_ ||
        visual.long_gun_owner.object_epoch!=long_gun_grip_epoch_ ||
        !long_gun_grip_epoch_ || !long_gun_grip_owner_ ||
        long_gun_grip_generation_!=being_generation_))return false;
    void* const player=being_;
    void* const weapon=visual.weapon;
    const auto generation=being_generation_;
    void* env=Environment(nullptr);
    if(!env || ClearException(env,nullptr,"support finger entry exception"))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto lookup=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto find=EnvFunction<FindClassFn>(env,kFindClass);
    const auto instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto object=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    const auto boolean=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    if(!cls_fn || !lookup || !find || !instance || !same || !object || !integer || !boolean)return false;
    void* cls=cls_fn(env,player);
    bool failed=ClearException(env,nullptr,"support finger player class") || !cls;
    // This flag retains a cancellation/cleanup obligation after normal native
    // completion. It is not proof that the reload still owns the fingers.
    // Only a positively cleared probe may proceed to the full idle rifle proof;
    // opening, waiting, closing and unavailable observations remain native.
    void* probe_status=nullptr;
    const auto get_int=EnvFunction<GetIntFieldFn>(env,kGetIntField);
    if(!failed && manual_cleanup){
        const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
        if(!field || !get_int)failed=true;
        else {
            probe_status=field(env,cls,"cojvrReloadProbeStatus","I");
            failed=ClearException(env,nullptr,"support finger retirement lookup") || !probe_status;
            if(!failed){
                const int status=get_int(env,player,probe_status);
                failed=ClearException(env,nullptr,"support finger retirement read") || status!=4;
            }
        }
    }
    constexpr const char* names[]{"GetActiveWeapon","GetActualWeaponNotEmpty","GetDesiredWeapon",
        "GetHandStateMashineState","GetHandStateMashineDestinyState","GetActualWeaponState",
        "GetDesiredWeaponState","IsActualWeaponOperatedTwoHand","IsDesiredWeaponOperatedTwoHand",
        "IsHandStateMashineOperatedTwoHand","IsCarrying","IsWeaponReloading","IsNotAlive"};
    constexpr const char* signatures[]{"(I)LWeapon;","(I)LWeapon;","(I)LWeapon;",
        "(I)I","(I)I","(I)I","(I)I","(I)Z","(I)Z","(I)Z","()Z","()Z","()Z"};
    void* methods[std::size(names)]{};
    for(std::size_t i=0;!failed && i<std::size(names);++i){
        methods[i]=lookup(env,cls,names[i],signatures[i]);
        failed=ClearException(env,nullptr,"support finger getter lookup") || !methods[i];
    }
    DeleteLocal(env,cls);if(failed)return false;
    cls=find(env,"WeaponRifle");
    failed=ClearException(env,nullptr,"support finger rifle class") || !cls;
    bool rifle=false;
    if(!failed){
        rifle=instance(env,weapon,cls)!=0;
        failed=ClearException(env,nullptr,"support finger rifle identity");
    }
    DeleteLocal(env,cls);if(failed || !rifle)return false;
    const auto retired=[&]() noexcept {
        if(manual_reload_owned_!=manual_cleanup)return false;
        if(!manual_cleanup)return true;
        const int status=get_int(env,player,probe_status);
        return !ClearException(env,nullptr,"support finger retirement changed") && status==4;
    };
    const auto coherent=[&]() noexcept {
        if(!retired())return false;
        if(prepared){
            if(visual.applied || !visual.long_gun_owner.valid || !visual.long_gun_support.valid ||
                visual.long_gun_generation!=generation ||
                visual.long_gun_owner.object_epoch!=long_gun_grip_epoch_ ||
                !long_gun_grip_epoch_ || !long_gun_grip_owner_ ||
                long_gun_grip_generation_!=generation)return false;
            const bool retained=same(env,weapon,long_gun_grip_owner_)!=0;
            const bool identity_failed=ClearException(env,nullptr,"prepared rifle finger lease changed");
            if(identity_failed || !retained)return false;
        }
        for(int i=10;i<13;++i){
            const bool blocked=boolean(env,player,methods[i],nullptr)!=0;
            if(ClearException(env,nullptr,"support finger context read") || blocked)return false;
        }
        for(int h=0;h<2;++h){
            JValue args[1]{};args[0].i=h;
            for(int i=0;i<3;++i){
                void* observed=object(env,player,methods[i],args);
                bool ok=!ClearException(env,nullptr,"support finger weapon read");
                if(ok && h==0){
                    ok=observed && same(env,observed,weapon)!=0;
                    if(ClearException(env,nullptr,"support finger weapon identity"))ok=false;
                }else if(ok && i!=2)ok=observed==nullptr;
                DeleteLocal(env,observed);if(!ok)return false;
            }
            // Original CheckDesiredWeaponState clears the opposite hand's
            // desired state/two-hand flag, not its stored weapon pointer.
            // That inactive desired pointer owns no fingers only while all
            // four left states below are zero; active/actual aliases reject.
            // All four states must agree: normal idle 1 for the rifle,
            // empty 0 for its logical support. No animation-time writers.
            for(int i=3;i<7;++i){
                const int state=integer(env,player,methods[i],args);
                if(ClearException(env,nullptr,"support finger state read") || state!=(h==0?1:0))return false;
            }
            for(int i=7;i<10;++i){
                const bool two=boolean(env,player,methods[i],args)!=0;
                if(ClearException(env,nullptr,"support finger two-hand read") || two!=(h==0))return false;
            }
        }
        return being_==player && being_generation_==generation && visual.weapon==weapon &&
            visual.active && (visual.applied==!prepared) && visual.plan.valid && !weapon_overlay_faulted_ &&
            !weapon_overlays_[1].weapon && retired();
    };
    // Recheck native identities/states before granting the scoped finger map.
    // IsCarrying proves absence of an object independently of the shipped
    // HasSomethingInHand fallback for the opposite two-hand state machine.
    return coherent() && coherent();
}

bool JavaPlayerBridge::TryCanAnimateEmptyHand(const int hand) noexcept {
    if(hand<0||hand>1||!being_||independent_hand_faulted_)return false;
    if(manual_reload_owned_){
        // Native completion can leave only cleanup ownership behind. Recover
        // the empty rifle support through positive retirement plus repeated
        // retained idle ownership, never by falling through a failed reload read.
        if(TryCanAnimateLongGunSupportHand(hand))return true;
        CoJMotionReloadOwner recovery{};
        CoJReloadTraceSnapshot native{};
        if(TryObserveNativeReloadRecoveryOwner(recovery)&&TryObserveReloadTrace(native,true)&&
            CoJManualSupportFingersAllowed(true,hand,recovery,native))return true;
        // Failed manual ownership observation must not fall through to idle.
        return false;
    }
    void* env=Environment(nullptr);
    if(!env||ClearException(env,nullptr,"finger eligibility entry exception"))return false;
    const auto cls_fn=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto lookup=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto object=EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA);
    const auto boolean=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    if(!cls_fn||!lookup||!object||!boolean||!integer)return false;
    void* cls=cls_fn(env,being_);
    if(ClearException(env,nullptr,"finger player class failure")||!cls){DeleteLocal(env,cls);return false;}
    void* methods[8]{};
    constexpr const char* names[]{"GetActiveWeapon","GetHandStateMashineState","HasSomethingInHand","IsNotAlive",
        "GetHandStateMashineDestinyState","GetDesiredWeaponState","GetDesiredWeapon","IsDesiredWeaponOperatedTwoHand"};
    constexpr const char* signatures[]{"(I)LWeapon;","(I)I","(I)Z","()Z","(I)I","(I)I","(I)LWeapon;","(I)Z"};
    bool ok=true;
    for(int i=0;i<8;++i){methods[i]=lookup(env,cls,names[i],signatures[i]);
        if(ClearException(env,nullptr,"finger eligibility method failure")||!methods[i]){ok=false;break;}}
    DeleteLocal(env,cls);if(!ok)return false;
    JValue args[1]{};args[0].i=hand;
    void* weapon=object(env,being_,methods[0],args);
    const bool has_active=weapon!=nullptr;
    ok=!ClearException(env,nullptr,"finger active weapon failure");DeleteLocal(env,weapon);
    if(!ok||has_active)return false;
    const int state=integer(env,being_,methods[1],args);
    if(ClearException(env,nullptr,"finger native state failure")||state!=0)return false;
    // SetDesiredWeapon can queue an equip before the current state changes.
    const int destiny=integer(env,being_,methods[4],args);
    if(ClearException(env,nullptr,"finger destination state failure")||destiny!=0)return false;
    const int desired_state=integer(env,being_,methods[5],args);
    if(ClearException(env,nullptr,"finger desired state failure")||desired_state!=0)return false;
    weapon=object(env,being_,methods[6],args);
    const bool has_desired=weapon!=nullptr;
    ok=!ClearException(env,nullptr,"finger desired weapon failure");DeleteLocal(env,weapon);
    if(!ok)return false;
    // An inactive desired slot can retain prior equipment. Only the bounded
    // rifle proof may admit it; ordinary empty-hand eligibility stays strict.
    if(has_desired)return TryCanAnimateLongGunSupportHand(hand);
    JValue other[1]{};other[0].i=1-hand;
    const bool pending_shared=boolean(env,being_,methods[7],other)!=0;
    if(ClearException(env,nullptr,"finger pending shared weapon failure"))return false;
    // This includes carried objects and the other hand's two-handed weapon.
    const bool occupied=boolean(env,being_,methods[2],args)!=0;
    if(ClearException(env,nullptr,"finger occupied hand failure"))return false;
    if(pending_shared)return occupied && TryCanAnimateLongGunSupportHand(hand);
    if(occupied)return false;
    const bool dead=boolean(env,being_,methods[3],nullptr)!=0;
    return !ClearException(env,nullptr,"finger native life state failure")&&!dead;
}

bool JavaPlayerBridge::TryApplyIndependentHand(const int hand,
    const ElementWorldBasisTarget& natural_hand, const ElementWorldBasisTarget& tracked_hand,
    std::string* error, const runtime::FingerTrackingState* fingers) noexcept {
    if(hand>=0&&hand<2)finger_map_results_[hand]=FingerMapResult::transaction_failed;
    if (hand<0 || hand>1 || !being_ || independent_hand_faulted_) return false;
    void* env=Environment(error);
    if (!env || !EnsureElementWorldReadAccess(env,error) || !EnsureElementWorldBasisAccess(env,error) ||
        !EnsureElementVisibilityAccess(env,error)) return false;
    auto& overlay=hand_overlays_[static_cast<std::size_t>(hand)];
    if (overlay.object) { SetError(error,"unrestored hand transaction");return false; }
    const auto global=EnvFunction<NewGlobalRefFn>(env,kNewGlobalRef);
    const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef);
    if (!global || !del) return false;
    try {
        CoJHandFrames frames{};
        if(!ReadIndependentHandFrames(hand,frames,error))return false;
        HandIoContext io{this,being_,error};
        JavaPlayerPosition actor{};
        if (!TryGetPosition(actor,error)) return false;
        if (!independent_arms_object_) {
            int arms=-1;bool hidden=false;
            if (!TryGetMeshElementByName("CoJVRHiddenArms",arms,error) ||
                !TryGetMeshElementHidden(arms,hidden,error)) return false;
            independent_arms_object_=global(env,being_);
            if (!independent_arms_object_ || ClearException(env,error,"arm visibility reference failed")) return false;
            independent_arms_element_=arms;independent_arms_were_hidden_=hidden;
            // Retain ownership before the mutation, including failure rollback.
            bool now_hidden=false;
            if ((!hidden && !TrySetMeshElementHidden(arms,true,error)) ||
                !TryGetMeshElementHidden(arms,now_hidden,error) || !now_hidden) {
                (void)RestoreTrackedHands(error);return false;
            }
        }
        overlay.object=global(env,being_);
        if (!overlay.object || ClearException(env,error,"hand transaction reference failed")) return false;
        io.object=overlay.object;
        const auto* accepted_fingers=fingers&&fingers->available&&TryCanAnimateEmptyHand(hand)?fingers:nullptr;
        finger_map_results_[hand]=!fingers?FingerMapResult::not_requested:
            !fingers->available?FingerMapResult::unavailable:
            !accepted_fingers?FingerMapResult::native_rejected:FingerMapResult::pose_rejected;
        const bool ok=overlay.frames.Apply(frames,natural_hand,tracked_hand,
            {actor.x,actor.y,actor.z},&io,ReadHandFrame,WriteHandFrame,accepted_fingers,hand);
        if(!ok)finger_map_results_[hand]=FingerMapResult::transaction_failed;
        else if(overlay.frames.fingers_active())finger_map_results_[hand]=FingerMapResult::applied;
        if (!ok && !overlay.frames.active()) { del(env,overlay.object);overlay.object=nullptr; }
        if (overlay.frames.faulted()) independent_hand_faulted_=true;
        return ok;
    } catch (...) { SetError(error,"independent hand capture failed");return false; }
}

bool JavaPlayerBridge::TryReadReloadPinchAnchor(int hand,runtime::Vec3& world) noexcept {
    world={};
    ElementWorldBasisTarget frame{};
    if(!TryReadReloadPinchFrame(hand,frame))return false;
    world=frame.position;return true;
}

bool JavaPlayerBridge::TryReadReloadPinchFrame(int hand,ElementWorldBasisTarget& world,
    float* skin_gap_cm,CoJReloadSkinMeshProximity* proximity) noexcept {
    world={};
    if(skin_gap_cm)*skin_gap_cm=0.F;
    if(proximity)*proximity={};
    if(hand<0||hand>1||!being_||independent_hand_faulted_)return false;
    auto& overlay=hand_overlays_[hand];
    if(!overlay.object||!TryCanAnimateEmptyHand(hand))return false;
    HandIoContext io{this,overlay.object,nullptr};
    return overlay.frames.ReadPinchFrame(world,&io,ReadHandFrame,skin_gap_cm,proximity);
}

bool JavaPlayerBridge::TryReadReloadFingerObservation(int hand,CoJReloadFingerObservation& out) noexcept {
    out={};
    if(hand<0||hand>1||!being_||independent_hand_faulted_)return false;
    auto& overlay=hand_overlays_[hand];
    if(!overlay.object||!TryCanAnimateEmptyHand(hand))return false;
    HandIoContext io{this,overlay.object,nullptr};
    return overlay.frames.ReadReloadFingerObservation(out,&io,ReadHandFrame);
}

bool JavaPlayerBridge::RestoreTrackedHands(std::string* error) noexcept {
    if (!independent_arms_object_ && !hand_overlays_[0].object && !hand_overlays_[1].object) return true;
    void* env=Environment(error);
    bool ok=true;
    for (auto& overlay : hand_overlays_) {
        if (!overlay.object) continue;
        JavaPlayerPosition actor{};
        const auto call=env ? EnvFunction<CallObjectMethodAFn>(env,kCallObjectMethodA) : nullptr;
        void* vector=call && get_position_vector_method_
            ? call(env,overlay.object,get_position_vector_method_,nullptr) : nullptr;
        bool restored=vector && !ClearException(env,error,"captured hand actor read failed") &&
            ReadVector(env,vector,actor,error);
        DeleteLocal(env,vector);
        HandIoContext io{this,overlay.object,error};
        restored=restored && overlay.frames.Restore({actor.x,actor.y,actor.z},&io,ReadHandFrame,WriteHandFrame);
        if (!restored) { independent_hand_faulted_=true;ok=false;continue; }
        if (const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef)) del(env,overlay.object);
        overlay.object=nullptr;
    }
    if (ok && independent_arms_object_) {
        const auto call=env ? EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA) : nullptr;
        JValue args[1]{};args[0].i=independent_arms_element_;
        bool restored=call!=nullptr;
        if (restored && !independent_arms_were_hidden_) {
            (void)call(env,independent_arms_object_,unhide_element_method_,args);
            restored=!ClearException(env,error,"arm visibility restore failed");
        }
        if (restored) {
            const bool hidden=call(env,independent_arms_object_,is_element_hidden_method_,args)!=0;
            restored=!ClearException(env,error,"arm visibility restore readback failed") &&
                hidden==independent_arms_were_hidden_;
        }
        if (restored) {
            if (const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef)) del(env,independent_arms_object_);
            independent_arms_object_=nullptr;independent_arms_element_=-1;
        } else { independent_hand_faulted_=true;ok=false; }
    }
    return ok;
}

bool JavaPlayerBridge::VerifyTrackedHand(const int hand, bool& active, std::string* error) noexcept {
    active=false;
    if (hand<0 || hand>1) return false;
    auto& overlay=hand_overlays_[static_cast<std::size_t>(hand)];
    active=overlay.frames.active();
    if (!active) return true;
    HandIoContext io{this,overlay.object,error};
    void* env=Environment(error);
    const auto call=env ? EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA) : nullptr;
    if (!call || !independent_arms_object_ || !overlay.frames.Verify(&io,ReadHandFrame)) return false;
    JValue args[1]{};args[0].i=independent_arms_element_;
    const bool hidden=call(env,independent_arms_object_,is_element_hidden_method_,args)!=0;
    return !ClearException(env,error,"independent arm visibility probe failed") && hidden;
}

void JavaPlayerBridge::OnVisualBodyOffsetRestored(const cojvr::runtime::Vec3 offset) noexcept {
    for (auto& overlay : hand_overlays_) overlay.frames.RemoveCapturedBodyOffset(offset);
    // A child restore is deferred while its parent restore remains pending.
    // Its captured world frames also included the now-removed pelvis offset.
    for (auto& overlay : weapon_overlays_) {
        if (!overlay.active) continue;
        for (auto& frame : overlay.natural) {
            frame.position = {frame.position.x-offset.x,frame.position.y-offset.y,frame.position.z-offset.z};
        }
    }
}

bool JavaPlayerBridge::TryPublishBowDrawHold(bool held,std::string* error) noexcept {
    if(!being_)return !held&&!bow_draw_hold_published_;
    if(!held&&!bow_draw_hold_published_)return true;
    void* env=Environment(error);if(!env)return false;
    const auto get_class=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto get_field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto set_object=EnvFunction<SetObjectFieldFn>(env,kSetObjectField);
    if(!get_class||!get_field||!set_object)return false;
    if(!bow_draw_hold_field_){
        void* cls=get_class(env,being_);
        const bool class_ok=!ClearException(env,error,"bow hold player class unavailable")&&cls;
        if(class_ok)bow_draw_hold_field_=get_field(env,cls,"cojvrPhysicalBowDrawWeapon","LWeapon;");
        const bool field_ok=!ClearException(env,error,"exact bow hold field unavailable")&&bow_draw_hold_field_;
        DeleteLocal(env,cls);if(!class_ok||!field_ok)return false;
    }
    const auto clear=[&]() noexcept {
        set_object(env,being_,bow_draw_hold_field_,nullptr);
        const bool ok=!ClearException(env,error,"bow hold clear failed");
        if(ok)bow_draw_hold_published_=false;
        return ok;
    };
    // Revoke the previous admission before reading this frame's native owner.
    if(!clear())return false;
    if(!held)return true;
    bool active=false;
    if(independent_hand_faulted_||weapon_overlay_faulted_||
        weapon_overlays_[1].bow_holder_element<0||!weapon_overlays_[1].applied||
        !VerifyTrackedWeapon(1,active,error)||!active||!ValidateTrackedBowOwner(1,error))return false;
    bow_draw_hold_published_=true; // Retain cleanup responsibility even if the setter throws.
    set_object(env,being_,bow_draw_hold_field_,weapon_overlays_[1].weapon);
    const bool committed=!ClearException(env,error,"bow hold publication failed");
    if(!committed||!ValidateTrackedBowOwner(1,error)){(void)clear();return false;}
    return true;
}

bool JavaPlayerBridge::TryObserveBowDraw(bool mounted,CoJBowDrawNativeObservation& out) noexcept {
    out={};
    if(!being_||independent_hand_faulted_||weapon_overlay_faulted_||
        !weapon_overlays_[1].applied||weapon_overlays_[1].bow_holder_element<0||
        !ValidateTrackedBowOwner(1,nullptr))return false;
    const auto generation=being_generation_;void* player=being_;
    void* env=Environment(nullptr);if(!env)return false;
    const auto frame=[](void* context,void*,void* object,int element,CoJBowDrawFrame& target) noexcept {
        auto& bridge=*static_cast<JavaPlayerBridge*>(context);
        JavaPlayerPosition p{},u{},f{};target={};
        if(!bridge.ReadObjectElementFrame(object,element,p,u,f,nullptr,true))return false;
        target.position={p.x,p.y,p.z};target.up={u.x,u.y,u.z};target.forward={f.x,f.y,f.z};
        target.right={u.y*f.z-u.z*f.y,u.z*f.x-u.x*f.z,u.x*f.y-u.y*f.x};target.valid=true;
        return true;
    };
    if(!ReadCoJBowDrawNative(env,player,out,frame,this,mounted)||player!=being_||generation!=being_generation_||
        !ValidateTrackedBowOwner(1,nullptr)){out={};return false;}
    return true;
}

bool JavaPlayerBridge::TryObserveBowAimOwner(int& hand,std::string* error) noexcept {
    hand=-1;
    if(!being_)return false;
    void* env=Environment(error);CoJBowAimOwner bow{};
    if(!ReadCoJBowAimOwner(env,being_,bow))return false;
    hand=bow.hand;return true;
}

bool JavaPlayerBridge::TryGetWeaponBarrel(
    const int hand, JavaPlayerPosition& origin, JavaPlayerPosition& direction,
    std::string* error, CoJWeaponAttackOrigins* attack_origins,
    ElementWorldBasisTarget* barrel_frame, void* expected_weapon) noexcept {
    origin = {};
    direction = {};
    if (attack_origins) *attack_origins = {};
    if (barrel_frame) *barrel_frame = {};
    if (hand < 0 || hand > 1) {
        SetError(error, "weapon barrel hand is invalid");
        return false;
    }
    if (!being_ && !Refresh(error)) return false;
    void* env = Environment(error);
    if (!env || !being_ || !EnsureVectorAccess(env, error)) return false;
    if (!ValidateTrackedBowOwner(hand,error)||!ValidateTrackedLongGunOwner(hand,true,error)) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    const auto call_bool = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    if (!get_class || !get_method || !call_object || !call_int || !call_bool || !new_object) {
        SetError(error, "required JNI weapon barrel functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (ClearException(env, error, "weapon barrel player class failed") || !player_class) {
        DeleteLocal(env, player_class);
        return false;
    }
    void* active_method = get_method(env, player_class, "GetActiveWeapon", "(I)LWeapon;");
    const bool lookup_failed = ClearException(env, error, "GetActiveWeapon lookup failed");
    DeleteLocal(env, player_class);
    if (lookup_failed || !active_method) return false;
    JValue hand_args[1]{};
    hand_args[0].i = hand;
    void* weapon = call_object(env, being_, active_method, hand_args);
    if (ClearException(env, error, "GetActiveWeapon call failed") || !weapon) {
        DeleteLocal(env, weapon);
        return false;
    }
    if (expected_weapon) {
        const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
        const bool matches=same&&same(env,weapon,expected_weapon)!=0;
        if (ClearException(env,error,"weapon barrel object comparison failed")||!matches) {
            DeleteLocal(env,weapon);
            return false;
        }
    }
    void* weapon_class = get_class(env, weapon);
    if (ClearException(env, error, "weapon barrel class failed") || !weapon_class) {
        DeleteLocal(env, weapon_class);
        DeleteLocal(env, weapon);
        return false;
    }
    const auto lookup = [&](const char* name, const char* signature) noexcept -> void* {
        void* method = get_method(env, weapon_class, name, signature);
        return ClearException(env, error, name) ? nullptr : method;
    };
    void* barrel_method = lookup("GetBarrelElement", "()I");
    void* origin_method = lookup("GetBarrelOrigin", "(LVector;)Z");
    void* direction_method = lookup("GetBarrelDir", "(LVector;)Z");
    // These shipped getters only read origins. Do not call GetOwnerAttackDir
    // for diagnostics: its native spread path can consume random accuracy.
    void* ballistic_method = attack_origins
        ? lookup("GetOwnerAttackOrigin", "(LVector;)Z") : nullptr;
    void* visual_method = attack_origins
        ? lookup("GetOwnerAttackOriginVisualization", "(LVector;)Z") : nullptr;
    DeleteLocal(env, weapon_class);
    if (!barrel_method || !origin_method || !direction_method) {
        DeleteLocal(env, weapon);
        return false;
    }
    const int barrel = call_int(env, weapon, barrel_method, nullptr);
    bool bow_root=false;
    CoJBowAimOwner bow{};
    if (!ClearException(env, error, "GetBarrelElement call failed")) {
        bow_root=barrel<0 && ReadCoJBowAimOwner(env,being_,bow,weapon) && bow.hand==hand;
    } else {
        DeleteLocal(env,weapon);
        return false;
    }
    if (barrel < 0 && !bow_root) {
        DeleteLocal(env, weapon);
        SetError(error, "active weapon has no measured barrel element");
        return false;
    }
    void* vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (ClearException(env, error, "weapon barrel Vector construction failed") || !vector) {
        DeleteLocal(env, vector);
        DeleteLocal(env, weapon);
        return false;
    }
    const auto read = [&](void* method, JavaPlayerPosition& value) noexcept {
        JValue args[1]{};
        args[0].l = vector;
        const bool available = call_bool(env, weapon, method, args) != 0;
        return !ClearException(env, error, "weapon barrel observation failed") &&
            available && ReadVector(env, vector, value, error);
    };
    bool ok=false;
    if(bow_root){
        // Weapon.GetBarrelDir's missing-element fallback is root +Z. The
        // paired native +X/up readers avoid GetElementForwardVector's false
        // return-value bug and retain all controller pitch/roll components.
        JavaPlayerPosition up{};
        ok=ReadObjectElementFrame(weapon,0,origin,up,direction,error,true);
        CoJBowAimOwner after{};
        ok=ok && ReadCoJBowAimOwner(env,being_,after,weapon) && after.hand==hand &&
            after.holder_element==bow.holder_element && ValidateTrackedBowOwner(hand,error);
        if(ok && barrel_frame)*barrel_frame={{origin.x,origin.y,origin.z},
            {up.x,up.y,up.z},{direction.x,direction.y,direction.z},true};
    }else ok=read(origin_method, origin) && read(direction_method, direction);
    if (ok && barrel_frame && !bow_root) {
        JavaPlayerPosition position{}, up{}, forward{};
        ok = ReadObjectElementFrame(weapon, barrel, position, up, forward, error);
        if (ok) *barrel_frame = {{position.x,position.y,position.z},
            {up.x,up.y,up.z},{forward.x,forward.y,forward.z},true};
    }
    if (ok && attack_origins) {
        attack_origins->ballistic_valid = ballistic_method &&
            read(ballistic_method, attack_origins->ballistic_origin);
        attack_origins->visual_valid = visual_method &&
            read(visual_method, attack_origins->visual_origin);
    }
    DeleteLocal(env, vector);
    DeleteLocal(env, weapon);
    const float length_squared = direction.x * direction.x + direction.y * direction.y +
        direction.z * direction.z;
    if (!ok || !std::isfinite(length_squared) || length_squared < 1.0e-8F ||
        !ValidateTrackedLongGunOwner(hand,true,error)) {
        origin = {};
        direction = {};
        if(attack_origins)*attack_origins={};
        if(barrel_frame)*barrel_frame={};
        return false;
    }
    return true;
}

bool JavaPlayerBridge::TryApplyGameplayInput(
    const cojvr::runtime::GameplayInputState& state,
    std::string* error, const CoJInputDispatchPhase phase,
    const float head_relative_move_yaw_degrees,
    const std::uint64_t monotonic_us,
    const CoJInputDispatchTraceContext* trace, CoJFirePresses* fire_presses,
    const std::uint64_t dynamite_motion_owner) noexcept {
    if (fire_presses) *fire_presses={};
    // This scope observes this invocation only. Its sink runs once, after JNI
    // cleanup, including early failures. No extra native input call is made.
    std::optional<CoJInputDispatchDiagnostic> diagnostic;
    const auto trace_clock = []() noexcept {
        return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    };
    if (!input_trace_emitting_) {
        const bool enabled = trace && trace->movement_trace_enabled && trace->sink;
        if (!enabled || !input_trace_enabled_) {
            input_trace_records_ = 0;
            input_trace_have_time_ = false;
        }
        input_trace_enabled_ = enabled;
        const auto limit = enabled ? std::min(trace->max_records, 4096U) : 0U;
        if (enabled && input_trace_records_ < limit) {
            auto& row = diagnostic.emplace();
            row.identity = *trace;
            row.phase = phase; row.input = state;
            row.turn_time_us = monotonic_us;
            row.head_relative_move_yaw_degrees = head_relative_move_yaw_degrees;
            row.player_generation_before = being_generation_;
            row.player_reference_before = reinterpret_cast<std::uintptr_t>(being_);
            row.dispatch_monotonic_us = trace_clock();
            row.dispatch_delta_valid = input_trace_have_time_ && row.dispatch_monotonic_us >= input_trace_previous_us_;
            if (row.dispatch_delta_valid) row.dispatch_delta_us = row.dispatch_monotonic_us - input_trace_previous_us_;
            input_trace_previous_us_ = row.dispatch_monotonic_us; input_trace_have_time_ = true;
            row.record_index = ++input_trace_records_; row.record_limit = limit;
            row.budget_exhausted = row.record_index == limit;
        }
    }
    const auto finish_trace = [&]() noexcept {
        if (!diagnostic) return; // No clock, formatting or sink work when off/capped.
        auto& row = *diagnostic;
        row.duration_us = trace_clock() - row.dispatch_monotonic_us;
        row.player_generation_after = being_generation_;
        row.player_reference_after = reinterpret_cast<std::uintptr_t>(being_);
        row.analog_uncertain = gameplay_analog_state_uncertain_;
        // BuildCoJGameplayActionValues puts actions 4..7 at indices 2..5.
        for (std::size_t i = 0; i < 4; ++i) row.acknowledged_move[i] = last_gameplay_action_values_[i + 2];
        input_trace_emitting_ = true;
        row.identity.sink(row.identity.sink_context, row);
        input_trace_emitting_ = false;
    };
    struct TraceExit {
        const decltype(finish_trace)& finish;
        ~TraceExit() { finish(); }
    } trace_exit{finish_trace};
    if (diagnostic) diagnostic->stage = "cancel_manual_reload";
    if (!state.active && !CancelManualReload(error)) return false;
    if (diagnostic) diagnostic->stage = "clear_single_round_reload";
    if (!state.active && single_round_reload_pending_ && !ClearSingleRoundReload(error)) return false;
    float turn_degrees=0.0F;
    if (phase!=CoJInputDispatchPhase::fire && phase!=CoJInputDispatchPhase::shoulder) {
        last_turn_degrees_ = 0.0F;
        last_analog_transaction_applied_ = false;
        const auto turn_mode = runtime::CurrentTurnMode();
        turn_degrees = -turn_state_.Update(state, monotonic_us, turn_mode);
        const auto turn_observation = turn_dispatch_observer_.Observe(state, monotonic_us, turn_mode, turn_degrees);
        if (diagnostic) {
            diagnostic->turn_updated = true;
            diagnostic->turn = turn_observation;
            diagnostic->turn_requested_degrees = turn_degrees;
        }
    }
    if (dynamite_motion_release_player_!=being_generation_) dynamite_motion_release_player_=0;
    if (!state.active && !gameplay_input_applied_ && !gameplay_analog_state_uncertain_ &&
        !dynamite_motion_release_player_) {
        if (diagnostic) { diagnostic->stage = "inactive_no_work"; diagnostic->success = true; }
        return true;
    }

    if (turn_degrees != 0.0F) {
        if (diagnostic) diagnostic->stage = "rotate_horizontally";
        if (!TryRotateHorizontally(turn_degrees, error, diagnostic ? &*diagnostic : nullptr)) return false;
        last_turn_degrees_ = turn_degrees;
    }

    if (diagnostic) diagnostic->stage = "gameplay_input_access";
    void* env = Environment(error);
    if (!env || !EnsureGameplayInputAccess(env, error)) return false;

    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_object_field = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    const auto get_length = EnvFunction<GetArrayLengthFn>(env, kGetArrayLength);
    const auto get_element = EnvFunction<GetObjectArrayElementFn>(env, kGetObjectArrayElement);
    const auto get_int = EnvFunction<GetIntFieldFn>(env, kGetIntField);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    const auto call_static_int = EnvFunction<CallStaticIntMethodAFn>(env, kCallStaticIntMethodA);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!get_static_object || !get_object_field || !get_length || !get_element || !get_int ||
        !is_instance || !call_static_int || !call_boolean || !call_void) {
        SetError(error, "required JNI gameplay-input functions are unavailable");
        return false;
    }

    if (diagnostic) diagnostic->stage = "controller_lookup";
    void* controller = get_static_object(env, lawman_game_class_, input_controller_field_);
    if (!controller ||
        ClearException(env, error, "LawmanGame.sm_cInputController gameplay read failed")) {
        DeleteLocal(env, controller);
        SetError(error, "game input controller is unavailable");
        return false;
    }
    if (diagnostic) diagnostic->stage = "action_target_arrays";
    void* actions = get_object_field(env, controller, controller_actions_field_);
    void* targets = get_object_field(env, controller, controller_targets_field_);
    if (!actions || !targets ||
        ClearException(env, error, "GameInputController action/target array read failed")) {
        DeleteLocal(env, actions);
        DeleteLocal(env, targets);
        DeleteLocal(env, controller);
        return false;
    }
    const std::int32_t action_count = get_length(env, actions);
    const std::int32_t target_count = get_length(env, targets);
    if (action_count <= 47 || target_count <= 0 ||
        ClearException(env, error, "GameInputController array length read failed")) {
        DeleteLocal(env, actions);
        DeleteLocal(env, targets);
        DeleteLocal(env, controller);
        SetError(error, "game input action/target arrays are incomplete");
        return false;
    }

    const auto values = BuildCoJGameplayActionValues(state, head_relative_move_yaw_degrees);
    if (diagnostic) {
        diagnostic->move_values_built = true;
        for (const auto& item : values)
            if (UseDirectAnalogCoJLocomotion(item.action)) diagnostic->requested_move[item.action - 4] = item.value;
    }
    // A 0.005 action tolerance hid several degrees of gaze changes during a
    // careful step. Suppress numerical noise without quantizing that direction.
    constexpr float kAnalogDispatchEpsilon = 0.00001F;
    const bool force_analog_update = !gameplay_input_applied_ || gameplay_analog_state_uncertain_;
    const auto analog_update_needed = [&](const float current, const float previous) noexcept {
        // Horse reins use the sign, not the magnitude. Never suppress entering
        // or leaving zero, even when the shaped value is below the tolerance.
        return force_analog_update || (current == 0.0F) != (previous == 0.0F) ||
            std::fabs(current - previous) > kAnalogDispatchEpsilon;
    };
    auto previous_values = BuildCoJGameplayActionValues({});
    for (std::size_t i=0;i<previous_values.size();++i)
        previous_values[i].value=last_gameplay_action_values_[i];
    bool analog_transaction_needed = false;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (ShouldDispatchCoJGameplayAction(phase,values[index].action) &&
            UseDirectAnalogCoJLocomotion(values[index].action) &&
            analog_update_needed(values[index].value, previous_values[index].value)) {
            analog_transaction_needed = true;
            break;
        }
    }

    JValue controller_state_args[1]{};
    controller_state_args[0].l = targets;
    bool analog_transaction_locked = false;
    if (analog_transaction_needed) {
        // A JNI callback may mutate controller state before throwing. Until a
        // complete batch succeeds, retry every axis rather than trusting the
        // last acknowledged cache to describe that partial native state.
        gameplay_analog_state_uncertain_ = true;
        if (diagnostic) { diagnostic->stage = "analog_lock"; diagnostic->analog_lock_attempted = true; }
        call_void(env, controller, controller_lock_apply_method_, controller_state_args);
        if (ClearException(
                env, error,
                "GameInputController.LockApplyControllerState VR locomotion failed")) {
            DeleteLocal(env, actions);
            DeleteLocal(env, targets);
            DeleteLocal(env, controller);
            return false;
        }
        analog_transaction_locked = true;
        if (diagnostic) diagnostic->analog_lock_completed = true;
    }

    const auto apply_value = [&](const CoJGameplayActionValue& item,
                                 const CoJGameplayActionValue& previous_item) noexcept {
        if (diagnostic) diagnostic->stage = "action_lookup";
        void* action = get_element(env, actions, item.action);
        if (!action || ClearException(env, error, "InputAction array access failed")) {
            DeleteLocal(env, action);
            return false;
        }
        const bool digital = is_instance(env, action, input_digital_class_) != 0;
        const bool analog = !digital && is_instance(env, action, input_analog_class_) != 0;
        if (ClearException(env, error, "InputAction type check failed")) {
            DeleteLocal(env, action);
            return false;
        }

        constexpr float kDigitalThreshold = 0.35F;
        const bool current_pressed = item.value > kDigitalThreshold;
        const bool previous_pressed = previous_item.value > kDigitalThreshold;
        const bool needs_digital_update = !gameplay_input_applied_ ||
            current_pressed != previous_pressed;
        const bool motion_release=item.action==10 && dynamite_motion_release_player_!=0;
        const bool motion_press=item.action==10 && phase==CoJInputDispatchPhase::fire &&
            dynamite_motion_owner && state.active && !state.fire_right && !state.fire_left &&
            !previous_pressed && !motion_release;
        const bool needs_analog_update = analog_update_needed(item.value, previous_item.value);
        const auto resolve_target_item = [&](void*& target_item) noexcept {
            target_item = nullptr;
            JValue target_type_args[1]{};
            target_type_args[0].i = item.action;
            const std::int32_t target_type = call_static_int(
                env, input_settings_class_, input_target_type_method_, target_type_args);
            if (ClearException(env, error, "InputSettings.GetTargetTypeForAction call failed")) {
                return false;
            }
            const auto selection = BuildCoJGameplayTargetSelection(
                item.action, target_type, target_count);
            if (!selection.valid) {
                SetError(error, "InputSettings returned an invalid gameplay target category");
                return false;
            }
            target_item = get_element(env, targets, selection.index);
            if (ClearException(env, error, "selected gameplay target access failed")) {
                DeleteLocal(env, target_item);
                target_item = nullptr;
                return false;
            }
            return true;
        };
        if (UseDirectAnalogCoJLocomotion(item.action)) {
            if (!needs_analog_update) {
                DeleteLocal(env, action);
                return true;
            }

            void* target_item = nullptr;
            if (!resolve_target_item(target_item)) {
                DeleteLocal(env, action);
                return false;
            }
            bool invoked = false;
            unsigned int depth = 0;
            while (target_item && depth++ < 256U) {
                void* target = get_object_field(
                    env, target_item, input_target_item_target_field_);
                void* next = get_object_field(
                    env, target_item, input_target_item_next_field_);
                if (ClearException(env, error, "VR locomotion target traversal failed")) {
                    DeleteLocal(env, target);
                    DeleteLocal(env, next);
                    DeleteLocal(env, target_item);
                    DeleteLocal(env, action);
                    return false;
                }
                if (target) {
                    const bool executable =
                        call_boolean(env, target, input_target_can_execute_method_, nullptr) != 0;
                    const bool game_object =
                        is_instance(env, target, game_object_class_) != 0;
                    if (ClearException(env, error, "VR locomotion target eligibility failed")) {
                        DeleteLocal(env, target);
                        DeleteLocal(env, next);
                        DeleteLocal(env, target_item);
                        DeleteLocal(env, action);
                        return false;
                    }
                    if (executable && game_object) {
                        JValue direct_args[3]{};
                        direct_args[0].i = item.action;
                        direct_args[1].f = item.value;
                        direct_args[2].l = action;
                        if (diagnostic) {
                            diagnostic->stage = "move_callback";
                            ++diagnostic->move_callbacks_attempted[item.action - 4];
                        }
                        call_void(
                            env, target, game_object_controller_input_method_, direct_args);
                        if (ClearException(
                                env, error,
                                "GameObject.CallOnInputGameController VR locomotion failed")) {
                            DeleteLocal(env, target);
                            DeleteLocal(env, next);
                            DeleteLocal(env, target_item);
                            DeleteLocal(env, action);
                            return false;
                        }
                        if (diagnostic) ++diagnostic->move_callbacks_completed[item.action - 4];
                        invoked = true;
                    }
                }
                DeleteLocal(env, target);
                DeleteLocal(env, target_item);
                target_item = next;
            }
            if (target_item) {
                DeleteLocal(env, target_item);
                DeleteLocal(env, action);
                SetError(error, "VR locomotion target list exceeded safety bound");
                return false;
            }
            DeleteLocal(env, action);
            return invoked;
        }
        if (digital && !needs_digital_update && !motion_press && !motion_release) {
            DeleteLocal(env, action);
            return true;
        }
        if (analog && !needs_analog_update) {
            DeleteLocal(env, action);
            return true;
        }
        if (!digital && !analog) {
            DeleteLocal(env, action);
            if (item.value == 0.0F && previous_item.value == 0.0F) return true;
            SetError(error, "configured CoJ action uses an unsupported POV input binding");
            return false;
        }

        const std::int32_t device = get_int(
            env, action, digital ? digital_device_field_ : analog_device_field_);
        const std::int32_t code = get_int(
            env, action, digital ? digital_button_field_ : analog_axis_field_);
        const std::int32_t axis_sign = analog
            ? get_int(env, action, analog_axis_sign_field_)
            : 1;
        if (ClearException(env, error, "configured CoJ action binding read failed")) {
            DeleteLocal(env, action);
            return false;
        }

        void* target = nullptr;
        if (!resolve_target_item(target)) {
            DeleteLocal(env, action);
            return false;
        }
        if (!target) {
            DeleteLocal(env, action);
            SetError(error, "selected gameplay target category is empty");
            return false;
        }
        if (digital) {
                if (diagnostic) diagnostic->stage = "digital_translate";
                // Translate forwards the configured action ID; the shipped
                // PlayerController then converts it to an attack hand index.
                const JValue args[3]{
                    {.l = target},
                    {.i = device},
                    {.i = code},
                };
                JValue digital_args[4]{};
                digital_args[0] = args[0];
                digital_args[1] = args[1];
                digital_args[2] = args[2];
                bool sent=false;
                const auto translate=[&](const bool down) noexcept {
                    digital_args[3].z=down?1U:0U;
                    sent=call_boolean(env,action,digital_translate_method_,digital_args)!=0;
                    return !ClearException(env,error,"InputAction.Translate failed");
                };
                if (motion_release) {
                    if (!DynamiteMotionTargetMatches(env,target) || !translate(false) || !sent) {
                        DeleteLocal(env,target); DeleteLocal(env,action);
                        return false;
                    }
                    dynamite_motion_release_player_=0;
                }
                std::uint64_t current_owner=0;
                if (motion_press && DynamiteMotionTargetMatches(env,target) &&
                    TryObserveDynamiteMotionOwner(current_owner) && current_owner==dynamite_motion_owner) {
                    const auto player_generation=being_generation_;
                    const bool press_ok=translate(true);
                    const bool press_sent=sent;
                    const bool release_ok=translate(false);
                    if ((!release_ok || !sent) && (press_sent || !press_ok))
                        dynamite_motion_release_player_=player_generation;
                    if (fire_presses && press_ok && press_sent)
                        fire_presses->dynamite_motion=true;
                    DeleteLocal(env,target); DeleteLocal(env,action);
                    return press_ok && press_sent && release_ok && sent &&
                        !dynamite_motion_release_player_;
                }
                if (needs_digital_update && !translate(current_pressed)) {
                    DeleteLocal(env, target);
                    DeleteLocal(env, action);
                    return false;
                }
                if (fire_presses && needs_digital_update && current_pressed) {
                    // Logical hands of actions 9/10 match BuildCoJGameplayActionValues.
                    if (item.action==9) fire_presses->left=true;
                    if (item.action==10) fire_presses->right=true;
                }
        } else {
            if (diagnostic) diagnostic->stage = "analog_translate";
            JValue analog_args[4]{};
            analog_args[0].l = target;
            analog_args[1].i = device;
            analog_args[2].i = code;
            analog_args[3].f = item.value * (axis_sign < 0 ? -1.0F : 1.0F);
            (void)call_boolean(
                env, action, analog_translate_method_, analog_args);
        }
        DeleteLocal(env, target);
        if (!digital && ClearException(env, error, "InputAction.Translate failed")) {
            DeleteLocal(env, action);
            return false;
        }
        DeleteLocal(env, action);
        return true;
    };

    bool ok = true;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (!ShouldDispatchCoJGameplayAction(phase,values[index].action)) continue;
        if (!UseDirectAnalogCoJLocomotion(values[index].action)) continue;
        if (values[index].action != previous_values[index].action ||
            !apply_value(values[index], previous_values[index])) {
            if (diagnostic) diagnostic->failed_action = values[index].action;
            ok = false;
            break;
        }
    }

    if (analog_transaction_locked) {
        std::string transaction_error;
        const char* prior_stage = diagnostic ? diagnostic->stage : nullptr;
        if (diagnostic) { diagnostic->stage = "analog_unlock"; diagnostic->analog_unlock_attempted = true; }
        call_void(env, controller, controller_unlock_apply_method_, controller_state_args);
        const bool unlock_failed = ClearException(
            env, &transaction_error,
            "GameInputController.UnlockApplyControllerState VR locomotion failed");
        bool apply_failed = false;
        if (diagnostic) diagnostic->analog_unlock_completed = !unlock_failed;
        if (!unlock_failed) {
            if (diagnostic) { diagnostic->stage = "analog_apply"; diagnostic->analog_apply_attempted = true; }
            call_void(env, controller, controller_apply_method_, controller_state_args);
            apply_failed = ClearException(
                env, &transaction_error,
                "GameInputController.ApplyControllerState VR locomotion failed");
            if (diagnostic) diagnostic->analog_apply_completed = !apply_failed;
        }
        if (diagnostic && !ok) diagnostic->stage = prior_stage;
        if (unlock_failed || apply_failed) {
            if (ok) SetError(error, transaction_error.c_str());
            ok = false;
        } else if (ok) {
            last_analog_transaction_applied_ = true;
            // A batch can deliver forward without delivering a tiny side delta.
            // Keep skipped axes at their last delivered values, otherwise each
            // forward update hides that delta and can even swallow its release.
            for (std::size_t i=0;i<values.size();++i)
                if (ShouldDispatchCoJGameplayAction(phase,values[i].action) &&
                    UseDirectAnalogCoJLocomotion(values[i].action) &&
                    analog_update_needed(values[i].value, previous_values[i].value))
                    last_gameplay_action_values_[i]=values[i].value;
            gameplay_analog_state_uncertain_ = false;
            for (const auto value:last_gameplay_action_values_) gameplay_input_applied_|=value!=0.0F;
        }
    }

    // Native PlayerController one-shots reject calls while locomotion holds
    // LockApplyControllerState. ApplyState does not replay these transitions.
    // Preserve the analog batch, then deliver one-shots after its commit.
    if (ok) {
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (!ShouldDispatchCoJGameplayAction(phase,values[index].action) ||
                UseDirectAnalogCoJLocomotion(values[index].action)) continue;
            if (values[index].action != previous_values[index].action ||
                !apply_value(values[index], previous_values[index])) {
                if (diagnostic) diagnostic->failed_action = values[index].action;
                ok = false;
                break;
            }
            // A later action can fail: never replay a transition already delivered.
            last_gameplay_action_values_[index]=values[index].value;
            if (diagnostic) diagnostic->actions_acknowledged_mask |= std::uint64_t{1} << values[index].action;
            if (values[index].value!=0.0F) gameplay_input_applied_=true;
        }
    }
    DeleteLocal(env, actions);
    DeleteLocal(env, targets);
    DeleteLocal(env, controller);
    if (!ok) return false;
    last_gameplay_input_ = MergeCoJGameplayInputPhase(last_gameplay_input_,state,phase);
    gameplay_input_applied_ = state.active;
    for (const auto value:last_gameplay_action_values_) gameplay_input_applied_|=value!=0.0F;
    if (gameplay_analog_state_uncertain_) {
        if (diagnostic) diagnostic->stage = "analog_recovery_required";
        SetError(error, "native locomotion requires a complete analog recovery batch");
        return false;
    }
    if (diagnostic) { diagnostic->stage = "complete"; diagnostic->success = true; }
    return true;
}

bool JavaPlayerBridge::TryRotateHorizontally(
    const float degrees,
    std::string* error,
    CoJInputDispatchDiagnostic* diagnostic) noexcept {
    if (!std::isfinite(degrees)) {
        SetError(error, "player horizontal rotation is not finite");
        return false;
    }
    if (std::fabs(degrees) <= 1.0e-5F) {
        if (diagnostic) diagnostic->turn_native_epsilon_suppressed = true;
        return true;
    }
    if ((!being_ || !rotate_horizontally_method_) && !Refresh(error)) return false;

    void* env = Environment(error);
    if (!env || !being_ || !rotate_horizontally_method_) {
        SetError(error, "player horizontal-rotation route is unavailable");
        return false;
    }
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!call_void) {
        SetError(error, "JNI CallVoidMethodA is unavailable for player horizontal rotation");
        return false;
    }
    JValue args[1]{};
    args[0].f = degrees;
    if (diagnostic) { diagnostic->stage = "rotate_callback"; diagnostic->turn_attempted = true; }
    call_void(env, being_, rotate_horizontally_method_, args);
    const bool completed = !ClearException(env, error, "PlayerBeing.RotateHorizontally VR rotation failed");
    if (diagnostic) {
        diagnostic->turn_completed = completed;
        if (completed) diagnostic->turn_delivered_degrees = degrees;
    }
    return completed;
}

CoJCurrentUiResolution JavaPlayerBridge::TryResolveCurrentGameUi(
    void* env,
    void*& ui,
    CoJUiDispatchRoute& route,
    std::string* error,
    const bool load_if_missing) noexcept {
    ui = nullptr;
    route = CoJUiDispatchRoute::none;
    if (!env) {
        SetError(error, "JNI environment is unavailable for game UI lookup");
        return CoJCurrentUiResolution::error;
    }
    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!find_class || !get_static_field || !get_static_object || !get_class ||
        !get_method || !call_object || !get_field || !get_object || !call_boolean) {
        SetError(error, "required JNI current-game-UI lookup functions are unavailable");
        return CoJCurrentUiResolution::error;
    }

    const auto resolve_menu_ui = [&](void* menu,
                                     const CoJUiDispatchRoute candidate_route) noexcept {
        if (!menu) return CoJCurrentUiResolution::unavailable;
        void* menu_class = get_class(env, menu);
        if (!menu_class || ClearException(env, error, "MainMenuModule class lookup failed")) {
            DeleteLocal(env, menu_class);
            return CoJCurrentUiResolution::error;
        }

        // The shipped MainMenuModule exposes m_cYesNoDlg but not the
        // m_bYesNoDlgVisible field used by an earlier probe. Treat the dialog
        // object as optional modal metadata. OnCreate allocates it once and
        // reuses it while hidden, so only IsActuallyVisible makes it the input
        // root. Failed optional observation must not poison the current UI.
        std::string ignored_modal_error;
        void* yes_no_dialog_field =
            get_field(env, menu_class, "m_cYesNoDlg", "LMenuYesNoDialog;");
        if (!yes_no_dialog_field) {
            (void)ClearException(
                env, &ignored_modal_error, "MainMenuModule.m_cYesNoDlg lookup failed");
        } else {
            void* yes_no_dialog = get_object(env, menu, yes_no_dialog_field);
            if (ClearException(env, &ignored_modal_error, "MainMenuModule.m_cYesNoDlg read failed")) {
                DeleteLocal(env, yes_no_dialog);
                yes_no_dialog = nullptr;
            }
            if (yes_no_dialog) {
                void* dialog_class = get_class(env, yes_no_dialog);
                bool visible = false;
                if (!ClearException(env, &ignored_modal_error, "Yes/No class lookup failed") && dialog_class) {
                    void* is_visible = get_method(env, dialog_class, "IsActuallyVisible", "()Z");
                    if (!ClearException(env, &ignored_modal_error, "Yes/No visibility lookup failed") && is_visible) {
                        visible = call_boolean(env, yes_no_dialog, is_visible, nullptr) != 0;
                        if (ClearException(env, &ignored_modal_error, "Yes/No visibility read failed")) visible = false;
                    }
                }
                DeleteLocal(env, dialog_class);
                if (visible) {
                    DeleteLocal(env, menu_class);
                    ui = yes_no_dialog;
                    route = candidate_route;
                    SetError(error, "");
                    return CoJCurrentUiResolution::resolved;
                }
                DeleteLocal(env, yes_no_dialog);
            }
        }

        SetError(error, "");

        JValue lookup_args[1]{};
        if (!load_if_missing) {
            const auto get_static_int = EnvFunction<GetStaticIntFieldFn>(env, kGetStaticIntField);
            if (!get_static_int) {
                DeleteLocal(env, menu_class);
                SetError(error, "JNI static menu-index observation is unavailable");
                return CoJCurrentUiResolution::error;
            }
            void* index = get_static_field(env, menu_class, "m_nCurUI", "I");
            if (ClearException(env, error, "MainMenuModule.m_nCurUI lookup failed") || !index) {
                DeleteLocal(env, menu_class);
                return CoJCurrentUiResolution::error;
            }
            lookup_args[0].i = get_static_int(env, menu_class, index);
            if (ClearException(env, error, "MainMenuModule.m_nCurUI read failed")) {
                DeleteLocal(env, menu_class);
                return CoJCurrentUiResolution::error;
            }
        }
        // GetCurrentUI -> GetUI may call LoadUI. Pointer observation/delivery
        // must only inspect an existing UI; it is not navigation authorization.
        void* get_current_ui = get_method(env, menu_class,
            load_if_missing ? "GetCurrentUI" : "FindUI",
            load_if_missing ? "()LGameUserInterface;" : "(I)LGameUserInterface;");
        DeleteLocal(env, menu_class);
        if (!get_current_ui || ClearException(
                env, error, "MainMenuModule.GetCurrentUI lookup failed")) {
            return CoJCurrentUiResolution::error;
        }
        ui = call_object(env, menu, get_current_ui, load_if_missing ? nullptr : lookup_args);
        if (ClearException(env, error, "MainMenuModule.GetCurrentUI call failed")) {
            DeleteLocal(env, ui);
            ui = nullptr;
            return CoJCurrentUiResolution::error;
        }
        if (!ui) return CoJCurrentUiResolution::unavailable;
        route = candidate_route;
        return CoJCurrentUiResolution::resolved;
    };

    void* game_with_menu_class = find_class(env, "GameWithMenu");
    if (!game_with_menu_class ||
        ClearException(env, error, "FindClass(GameWithMenu) failed")) {
        DeleteLocal(env, game_with_menu_class);
        return CoJCurrentUiResolution::error;
    }
    void* menu_field = get_static_field(
        env, game_with_menu_class, "sm_cMenuModule", "LMainMenuModule;");
    if (!menu_field ||
        ClearException(env, error, "GameWithMenu.sm_cMenuModule lookup failed")) {
        DeleteLocal(env, game_with_menu_class);
        return CoJCurrentUiResolution::error;
    }
    void* menu = get_static_object(env, game_with_menu_class, menu_field);
    DeleteLocal(env, game_with_menu_class);
    if (ClearException(env, error, "GameWithMenu.sm_cMenuModule read failed")) {
        DeleteLocal(env, menu);
        return CoJCurrentUiResolution::error;
    }
    const CoJCurrentUiResolution global_result =
        resolve_menu_ui(menu, CoJUiDispatchRoute::global_menu);
    DeleteLocal(env, menu);
    if (global_result == CoJCurrentUiResolution::resolved) {
        SetError(error, "");
        return CoJCurrentUiResolution::resolved;
    }
    if (global_result == CoJCurrentUiResolution::error) {
        return CoJCurrentUiResolution::error;
    }

    // Escape/loading screens may be owned by the active campaign module while
    // the global menu pointer is null.
    if (!EnsureCampaignAccess(env, error)) return CoJCurrentUiResolution::error;
    void* module = get_static_object(env, lawman_game_class_, active_game_module_field_);
    if (ClearException(env, error, "LawmanGame.sm_cActiveGameModule menu read failed")) {
        DeleteLocal(env, module);
        return CoJCurrentUiResolution::error;
    }
    if (module) {
        void* module_class = get_class(env, module);
        if (!module_class || ClearException(
                env, error, "active LawmanModule class lookup failed")) {
            DeleteLocal(env, module_class);
            DeleteLocal(env, module);
            return CoJCurrentUiResolution::error;
        }
        void* active_menu_field = get_field(
            env, module_class, "cMenu", "LMainMenuModule;");
        DeleteLocal(env, module_class);
        if (!active_menu_field || ClearException(env, error, "LawmanModule.cMenu lookup failed")) {
            DeleteLocal(env, module);
            return CoJCurrentUiResolution::error;
        }
        menu = get_object(env, module, active_menu_field);
        DeleteLocal(env, module);
        if (ClearException(env, error, "LawmanModule.cMenu read failed")) {
            DeleteLocal(env, menu);
            return CoJCurrentUiResolution::error;
        }
        const CoJCurrentUiResolution active_result = resolve_menu_ui(
            menu, CoJUiDispatchRoute::active_game_menu);
        DeleteLocal(env, menu);
        if (active_result == CoJCurrentUiResolution::resolved) {
            SetError(error, "");
            return CoJCurrentUiResolution::resolved;
        }
        if (active_result == CoJCurrentUiResolution::error) {
            return CoJCurrentUiResolution::error;
        }
    } else {
        DeleteLocal(env, module);
    }

    SetError(error, "current global/active game UI is unavailable");
    return CoJCurrentUiResolution::unavailable;
}

bool JavaPlayerBridge::TryResolveMenuForUiRoute(
    void* env,
    const CoJUiDispatchRoute route,
    void*& menu,
    std::string* error,
    CoJCurrentUiResolution* resolution) noexcept {
    menu = nullptr;
    if (resolution) *resolution = CoJCurrentUiResolution::error;
    if (!env) {
        SetError(error, "JNI environment is unavailable for menu lookup");
        return false;
    }
    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    if (!find_class || !get_static_field || !get_static_object || !get_class ||
        !get_field || !get_object) {
        SetError(error, "required JNI menu lookup functions are unavailable");
        return false;
    }

    if (route == CoJUiDispatchRoute::global_menu) {
        void* game_with_menu_class = find_class(env, "GameWithMenu");
        if (ClearException(env, error, "FindClass(GameWithMenu) failed for menu route") ||
            !game_with_menu_class) {
            DeleteLocal(env, game_with_menu_class);
            return false;
        }
        void* menu_field = get_static_field(
            env, game_with_menu_class, "sm_cMenuModule", "LMainMenuModule;");
        if (ClearException(env, error, "GameWithMenu.sm_cMenuModule lookup failed for menu route") ||
            !menu_field) {
            DeleteLocal(env, game_with_menu_class);
            return false;
        }
        menu = get_static_object(env, game_with_menu_class, menu_field);
        DeleteLocal(env, game_with_menu_class);
        const bool failed = ClearException(
            env, error, "GameWithMenu.sm_cMenuModule read failed for menu route");
        if (failed || !menu) {
            if (!failed && resolution) *resolution = CoJCurrentUiResolution::unavailable;
            DeleteLocal(env, menu);
            menu = nullptr;
            SetError(error, "global MainMenuModule is unavailable");
            return false;
        }
        if (resolution) *resolution = CoJCurrentUiResolution::resolved;
        return true;
    }

    if (route == CoJUiDispatchRoute::active_game_menu) {
        if (!EnsureCampaignAccess(env, error)) return false;
        void* module = get_static_object(env, lawman_game_class_, active_game_module_field_);
        const bool module_failed = ClearException(
            env, error, "LawmanGame.sm_cActiveGameModule menu route read failed");
        if (module_failed || !module) {
            if (!module_failed && resolution) *resolution = CoJCurrentUiResolution::unavailable;
            DeleteLocal(env, module);
            SetError(error, "active LawmanModule is unavailable for menu route");
            return false;
        }
        void* module_class = get_class(env, module);
        if (ClearException(env, error, "active LawmanModule class lookup failed for menu route") ||
            !module_class) {
            DeleteLocal(env, module_class);
            DeleteLocal(env, module);
            return false;
        }
        void* menu_field = get_field(env, module_class, "cMenu", "LMainMenuModule;");
        DeleteLocal(env, module_class);
        if (ClearException(env, error, "LawmanModule.cMenu lookup failed for menu route") || !menu_field) {
            DeleteLocal(env, module);
            return false;
        }
        menu = get_object(env, module, menu_field);
        DeleteLocal(env, module);
        const bool menu_failed = ClearException(env, error, "LawmanModule.cMenu read failed for menu route");
        if (menu_failed || !menu) {
            if (!menu_failed && resolution) *resolution = CoJCurrentUiResolution::unavailable;
            DeleteLocal(env, menu);
            menu = nullptr;
            SetError(error, "active MainMenuModule is unavailable");
            return false;
        }
        if (resolution) *resolution = CoJCurrentUiResolution::resolved;
        return true;
    }

    SetError(error, "UI route has no MainMenuModule owner");
    return false;
}

bool JavaPlayerBridge::TryDispatchIntroSkip(
    void* env,
    std::string* error) noexcept {
    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!find_class || !get_static_field || !get_static_object || !get_class ||
        !get_method || !call_void) {
        SetError(error, "required JNI intro-skip functions are unavailable");
        return false;
    }

    void* game_with_menu_class = find_class(env, "GameWithMenu");
    if (!game_with_menu_class || ClearException(env, error, "FindClass(GameWithMenu) failed")) {
        DeleteLocal(env, game_with_menu_class);
        return false;
    }
    void* intro_field = get_static_field(
        env, game_with_menu_class, "sm_cIntroModule", "LIntroModule;");
    if (!intro_field || ClearException(
            env, error, "GameWithMenu.sm_cIntroModule lookup failed")) {
        DeleteLocal(env, game_with_menu_class);
        return false;
    }
    void* intro = get_static_object(env, game_with_menu_class, intro_field);
    DeleteLocal(env, game_with_menu_class);
    if (ClearException(env, error, "GameWithMenu.sm_cIntroModule read failed") || !intro) {
        DeleteLocal(env, intro);
        SetError(error, "intro module is unavailable");
        return false;
    }
    void* intro_class = get_class(env, intro);
    if (!intro_class || ClearException(env, error, "IntroModule class lookup failed")) {
        DeleteLocal(env, intro_class);
        DeleteLocal(env, intro);
        return false;
    }
    void* on_input_key = get_method(env, intro_class, "OnInputKey", "(IZC)V");
    DeleteLocal(env, intro_class);
    if (!on_input_key || ClearException(env, error, "IntroModule.OnInputKey lookup failed")) {
        DeleteLocal(env, intro);
        return false;
    }
    JValue args[3]{};
    args[0].i = 1;
    args[1].z = 0;
    args[2].c = 0;
    call_void(env, intro, on_input_key, args);
    DeleteLocal(env, intro);
    if (ClearException(env, error, "IntroModule.OnInputKey call failed")) return false;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TryDismissPausedHint(
    void* env,
    bool& dismissed,
    std::string* error) noexcept {
    dismissed = false;
    if (!env || !EnsureCampaignAccess(env, error)) return false;

    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!get_static_object || !get_class || !get_method || !call_object ||
        !call_boolean || !call_void) {
        SetError(error, "required JNI paused-hint functions are unavailable");
        return false;
    }

    void* module = get_static_object(env, lawman_game_class_, active_game_module_field_);
    if (ClearException(env, error, "LawmanGame.sm_cActiveGameModule hint read failed")) {
        DeleteLocal(env, module);
        return false;
    }
    if (!module) return true;

    // LawmanModule extends Module, not GameMode. HintManager belongs to its
    // m_GameMode object. Resolve the field on its declaring shipped class,
    // rather than looking for a nonexistent getter on the active module.
    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    if (!find_class || !get_field || !get_object) {
        DeleteLocal(env, module);
        SetError(error, "required JNI game-mode hint lookup functions are unavailable");
        return false;
    }
    void* module_class = find_class(env, "LawmanModule");
    if (ClearException(env, error, "FindClass(LawmanModule) failed for hints") || !module_class) {
        DeleteLocal(env, module_class);
        DeleteLocal(env, module);
        return false;
    }
    void* game_mode_field = get_field(env, module_class, "m_GameMode", "LGameMode;");
    DeleteLocal(env, module_class);
    if (ClearException(env, error, "LawmanModule.m_GameMode lookup failed") || !game_mode_field) {
        DeleteLocal(env, module);
        return false;
    }
    void* game_mode = get_object(env, module, game_mode_field);
    DeleteLocal(env, module);
    if (ClearException(env, error, "LawmanModule.m_GameMode read failed")) {
        DeleteLocal(env, game_mode);
        return false;
    }
    if (!game_mode) return true;
    void* game_mode_class = find_class(env, "GameMode");
    if (ClearException(env, error, "FindClass(GameMode) failed for hints") || !game_mode_class) {
        DeleteLocal(env, game_mode_class);
        DeleteLocal(env, game_mode);
        return false;
    }
    void* get_hint_manager = get_method(env, game_mode_class, "GetHintManager", "()LHintManager;");
    DeleteLocal(env, game_mode_class);
    if (ClearException(env, error, "GameMode.GetHintManager lookup failed") || !get_hint_manager) {
        DeleteLocal(env, game_mode);
        return false;
    }
    void* manager = call_object(env, game_mode, get_hint_manager, nullptr);
    DeleteLocal(env, game_mode);
    if (ClearException(env, error, "GameMode.GetHintManager call failed")) {
        DeleteLocal(env, manager);
        return false;
    }
    if (!manager) return true;

    void* manager_class = get_class(env, manager);
    if (!manager_class || ClearException(env, error, "HintManager class lookup failed")) {
        DeleteLocal(env, manager_class);
        DeleteLocal(env, manager);
        return false;
    }
    void* get_active_hint = get_method(env, manager_class, "GetActiveHint", "()LHint;");
    void* disable_current_hint = get_method(env, manager_class, "DisableCurrentHint", "()V");
    DeleteLocal(env, manager_class);
    if (!get_active_hint || !disable_current_hint ||
        ClearException(env, error, "HintManager active-hint methods lookup failed")) {
        DeleteLocal(env, manager);
        return false;
    }

    void* hint = call_object(env, manager, get_active_hint, nullptr);
    if (ClearException(env, error, "HintManager.GetActiveHint call failed")) {
        DeleteLocal(env, hint);
        DeleteLocal(env, manager);
        return false;
    }
    if (!hint) {
        DeleteLocal(env, manager);
        return true;
    }

    void* hint_class = get_class(env, hint);
    if (!hint_class || ClearException(env, error, "Hint class lookup failed")) {
        DeleteLocal(env, hint_class);
        DeleteLocal(env, hint);
        DeleteLocal(env, manager);
        return false;
    }
    void* is_pause_game = get_method(env, hint_class, "IsPauseGame", "()Z");
    DeleteLocal(env, hint_class);
    if (!is_pause_game || ClearException(env, error, "Hint.IsPauseGame lookup failed")) {
        DeleteLocal(env, hint);
        DeleteLocal(env, manager);
        return false;
    }
    const bool pauses_game = call_boolean(env, hint, is_pause_game, nullptr) != 0;
    DeleteLocal(env, hint);
    if (ClearException(env, error, "Hint.IsPauseGame call failed")) {
        DeleteLocal(env, manager);
        return false;
    }
    if (!pauses_game) {
        DeleteLocal(env, manager);
        return true;
    }

    call_void(env, manager, disable_current_hint, nullptr);
    DeleteLocal(env, manager);
    if (ClearException(env, error, "HintManager.DisableCurrentHint call failed")) return false;
    dismissed = true;
    return true;
}

bool JavaPlayerBridge::TryResolveUiCursor(
    void* env, void*& cursor, std::string* error, const bool fail_on_menu_error,
    std::int32_t* ui_index) noexcept {
    cursor = nullptr;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    if (!get_class || !get_method || !call_object) {
        SetError(error, "required JNI UI cursor lookup functions are unavailable");
        return false;
    }

    // The main-menu cursor can exist while GetCurrentUI() is null. Resolve its
    // owning menu directly so pointer motion is not gated on an unrelated UI
    // object. This is the state observed in the 20260920 headset run.
    void* menu = nullptr;
    CoJUiDispatchRoute menu_route = CoJUiDispatchRoute::global_menu;
    std::string menu_error;
    CoJCurrentUiResolution menu_resolution = CoJCurrentUiResolution::error;
    if (!TryResolveMenuForUiRoute(env, menu_route, menu, &menu_error, &menu_resolution)) {
        // Observation must not turn a JNI lookup error into a valid reading
        // from a different owner. Keep the writer's existing fallback policy.
        if (fail_on_menu_error && menu_resolution == CoJCurrentUiResolution::error) {
            SetError(error, menu_error.c_str());
            return false;
        }
        menu_route = CoJUiDispatchRoute::active_game_menu;
        if (!TryResolveMenuForUiRoute(env, menu_route, menu, &menu_error)) {
            SetError(error, menu_error.c_str());
            return false;
        }
    }
    const auto pointer_policy = BuildCoJUiPointerDispatchPolicy(menu != nullptr, false);
    if (!pointer_policy.dispatch_cursor) {
        DeleteLocal(env, menu);
        SetError(error, "MainMenuModule is unavailable for cursor dispatch");
        return false;
    }
    void* menu_class = get_class(env, menu);
    if (ClearException(env, error, "MainMenuModule class lookup failed for cursor") || !menu_class) {
        DeleteLocal(env, menu_class);
        DeleteLocal(env, menu);
        return false;
    }
    if (ui_index) {
        const auto get_static_field = EnvFunction<GetStaticFieldIdFn>(env, kGetStaticFieldId);
        const auto get_static_int = EnvFunction<GetStaticIntFieldFn>(env, kGetStaticIntField);
        if (!get_static_field || !get_static_int) {
            DeleteLocal(env, menu_class);
            DeleteLocal(env, menu);
            SetError(error, "required JNI menu-index observation functions are unavailable");
            return false;
        }
        // Shipped MainMenuModule changes this index for main/submenu transitions,
        // including states where GetCurrentUI() has no concrete object yet.
        void* current_index = get_static_field(env, menu_class, "m_nCurUI", "I");
        if (ClearException(env, error, "MainMenuModule.m_nCurUI lookup failed") || !current_index) {
            DeleteLocal(env, menu_class);
            DeleteLocal(env, menu);
            return false;
        }
        const auto observed_index = get_static_int(env, menu_class, current_index);
        if (ClearException(env, error, "MainMenuModule.m_nCurUI observation failed")) {
            DeleteLocal(env, menu_class);
            DeleteLocal(env, menu);
            return false;
        }
        *ui_index = observed_index;
    }
    if (fail_on_menu_error) {
        // GetGlobalCursor creates a cursor when missing. Observations may only
        // read the existing menu-owned cursor, including during mouse priority.
        const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
        const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
        if (!get_field || !get_object) {
            DeleteLocal(env, menu_class);
            DeleteLocal(env, menu);
            SetError(error, "JNI existing cursor observation is unavailable");
            return false;
        }
        void* cursor_field = get_field(env, menu_class, "m_cCursor", "LUICursorGame;");
        DeleteLocal(env, menu_class);
        if (ClearException(env, error, "MainMenuModule.m_cCursor lookup failed") || !cursor_field) {
            DeleteLocal(env, menu);
            return false;
        }
        cursor = get_object(env, menu, cursor_field);
        DeleteLocal(env, menu);
        if (ClearException(env, error, "MainMenuModule.m_cCursor read failed") || !cursor) {
            DeleteLocal(env, cursor);
            cursor = nullptr;
            SetError(error, "existing UI cursor is unavailable");
            return false;
        }
        return true;
    }
    void* get_cursor = get_method(env, menu_class, "GetGlobalCursor", "()LUICursorGame;");
    DeleteLocal(env, menu_class);
    if (ClearException(env, error, "MainMenuModule.GetGlobalCursor lookup failed") || !get_cursor) {
        DeleteLocal(env, menu);
        return false;
    }
    void* resolved_cursor = call_object(env, menu, get_cursor, nullptr);
    DeleteLocal(env, menu);
    if (ClearException(env, error, "MainMenuModule.GetGlobalCursor call failed") || !resolved_cursor) {
        DeleteLocal(env, resolved_cursor);
        SetError(error, "global UICursorGame is unavailable");
        return false;
    }
    cursor = resolved_cursor;
    return true;
}

bool JavaPlayerBridge::TryProcessNativeSettings(bool input_allowed,std::string* error) noexcept {
    if(!input_allowed||runtime::SettingsInputCaptured()){
        native_settings_bridge_.Invalidate();return true;
    }
    void* env=Environment(error);
    if(!env){native_settings_bridge_.Invalidate();return false;}
    void* ui=nullptr;CoJUiDispatchRoute route=CoJUiDispatchRoute::none;
    const auto resolved=TryResolveCurrentGameUi(env,ui,route,error,false);
    if(resolved!=CoJCurrentUiResolution::resolved){
        DeleteLocal(env,ui);native_settings_bridge_.Invalidate();
        return resolved!=CoJCurrentUiResolution::error;
    }
    auto& preferences=runtime::SharedVrPreferences();
    (void)preferences.Initialize(runtime::DefaultVrSettingsPath());
    const auto language=ui_language_==CoJUiLanguage::spanish?
        runtime::SettingsLanguage::spanish:runtime::SettingsLanguage::english;
    auto& graphics=runtime::SharedGraphicsPreferences();
    (void)graphics.Initialize(runtime::DefaultGraphicsSettingsPath());
    const bool result=native_settings_bridge_.Update(env,ui,language,preferences,graphics,error);
    DeleteLocal(env,ui);return result;
}

bool JavaPlayerBridge::TryObserveMainMenu(bool& active, std::string* error, std::uint32_t* owner) noexcept {
    active = false;
    if (owner) *owner = 0;
    void* env = Environment(error);
    if (!env) return false;
    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    if (!find_class || !is_instance || !get_class || !get_method || !call_boolean || !call_int ||
        !EnvFunction<ExceptionOccurredFn>(env, kExceptionOccurred) ||
        !EnvFunction<ExceptionClearFn>(env, kExceptionClear) ||
        !EnvFunction<DeleteLocalRefFn>(env, kDeleteLocalRef)) return false;
    if (ClearException(env, error, "pending JNI exception before main-menu observation")) return false;
    void* ui = nullptr;
    CoJUiDispatchRoute route = CoJUiDispatchRoute::none;
    const auto resolution = TryResolveCurrentGameUi(env, ui, route, error, false);
    if (resolution != CoJCurrentUiResolution::resolved || !ui) {
        DeleteLocal(env, ui);
        (void)ClearException(env, error, "main-menu owner observation failed");
        return false;
    }
    if (route != CoJUiDispatchRoute::global_menu) {
        DeleteLocal(env, ui);
        return true;
    }
    void* main_class = find_class(env, "MenuMain");
    if (ClearException(env, error, "MenuMain lookup failed") || !main_class) {
        DeleteLocal(env, main_class); DeleteLocal(env, ui); return false;
    }
    const bool main = is_instance(env, ui, main_class) != 0;
    bool failed = ClearException(env, error, "MenuMain type observation failed");
    bool visible = false;
    std::uint32_t identity = 0;
    if (main && !failed) {
        void* ui_class = get_class(env, ui);
        failed = ClearException(env, error, "MenuMain class observation failed") || !ui_class;
        if (!failed) {
            void* visibility = get_method(env, ui_class, "IsActuallyVisible", "()Z");
            failed = ClearException(env, error, "MenuMain visibility lookup failed") || !visibility;
            if (!failed) {
                visible = call_boolean(env, ui, visibility, nullptr) != 0;
                failed = ClearException(env, error, "MenuMain visibility read failed");
            }
            if (visible && !failed) {
                void* get_id = get_method(env, ui_class, "GetThisID", "()I");
                failed = ClearException(env, error, "MenuMain identity lookup failed") || !get_id;
                if (!failed) {
                    identity = static_cast<std::uint32_t>(call_int(env, ui, get_id, nullptr));
                    failed = ClearException(env, error, "MenuMain identity read failed") ||
                        !IsCoJNativeObjectIdentity(identity);
                }
            }
        }
        DeleteLocal(env, ui_class);
    }
    DeleteLocal(env, main_class); DeleteLocal(env, ui);
    active = !failed && main && visible && identity;
    if (owner && active) *owner = identity;
    return !failed;
}

bool JavaPlayerBridge::TryReadUiPointer(
    JavaPlayerPosition& position, std::string* error, std::int32_t* ui_index) noexcept {
    position = {};
    if (ui_index) *ui_index = 0;
    void* env = Environment(error);
    if (!env) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    if (!get_class || !get_method || !call_boolean || !new_object ||
        !EnvFunction<GetFloatFieldFn>(env, kGetFloatField) ||
        !EnvFunction<ExceptionOccurredFn>(env, kExceptionOccurred) ||
        !EnvFunction<ExceptionClearFn>(env, kExceptionClear) ||
        !EnvFunction<DeleteLocalRefFn>(env, kDeleteLocalRef)) {
        SetError(error, "required JNI UI cursor observation functions are unavailable");
        return false;
    }
    if (ClearException(env, error, "pending JNI exception before UI cursor observation")) {
        return false;
    }
    void* cursor = nullptr;
    std::int32_t observed_index = 0;
    if (!TryResolveUiCursor(env, cursor, error, true, ui_index ? &observed_index : nullptr)) {
        (void)ClearException(env, error, "UI cursor owner lookup failed");
        return false;
    }
    void* ui = nullptr;
    CoJUiDispatchRoute route = CoJUiDispatchRoute::none;
    const auto resolution = TryResolveCurrentGameUi(env, ui, route, error, false);
    if (resolution == CoJCurrentUiResolution::error) {
        DeleteLocal(env, cursor);
        return false;
    }
    const bool input_position = resolution == CoJCurrentUiResolution::resolved && ui;
    void* position_owner = input_position ? ui : cursor;
    void* cursor_class = get_class(env, position_owner);
    if (ClearException(env, error, "UICursorGame class lookup failed") || !cursor_class) {
        DeleteLocal(env, cursor_class);
        DeleteLocal(env, ui);
        DeleteLocal(env, cursor);
        return false;
    }
    // Active controls consume GetMousePos in X/Z, not the cursor sprite's X/Y.
    // Sprite echo remains useful only for startup states without a concrete UI.
    void* get_position = get_method(env, cursor_class,
        input_position ? "GetMousePos" : "GetPos", "(LVector;)Z");
    DeleteLocal(env, cursor_class);
    if (ClearException(env, error, "UICursor.GetPos lookup failed") || !get_position) {
        DeleteLocal(env, ui);
        DeleteLocal(env, cursor);
        return false;
    }
    if (!EnsureVectorAccess(env, error)) {
        (void)ClearException(env, error, "Vector lookup for UI cursor observation failed");
        DeleteLocal(env, ui);
        DeleteLocal(env, cursor);
        return false;
    }
    void* vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (ClearException(env, error, "Vector construction for UI cursor observation failed") ||
        !vector) {
        DeleteLocal(env, vector);
        DeleteLocal(env, ui);
        DeleteLocal(env, cursor);
        return false;
    }
    JValue args[1]{};
    args[0].l = vector;
    const bool available = call_boolean(env, position_owner, get_position, args) != 0;
    DeleteLocal(env, ui);
    DeleteLocal(env, cursor);
    const bool failed = ClearException(env, error, "UICursor.GetPos call failed");
    if (failed || !available) {
        DeleteLocal(env, vector);
        if (!failed) SetError(error, "UICursor.GetPos position is unavailable");
        return false;
    }
    JavaPlayerPosition observed{};
    const bool read = ReadVector(env, vector, observed, error);
    DeleteLocal(env, vector);
    if (!read) {
        if (!std::isfinite(observed.x) || !std::isfinite(observed.y) ||
            !std::isfinite(observed.z)) {
            SetError(error, "UI cursor position is nonfinite");
        }
        return false;
    }
    position = input_position
        ? JavaPlayerPosition{observed.x, observed.z, 0.0F} : observed;
    if (ui_index) *ui_index = observed_index;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TryProcessUiPointer(
    const float pixel_x,
    const float pixel_y,
    std::string* error,
    const CoJNativeUiMouseDispatch dispatch_mouse,
    bool* input_consumed) noexcept {
    if (input_consumed) *input_consumed = false;
    if (!std::isfinite(pixel_x) || !std::isfinite(pixel_y) || pixel_x < 0.0F || pixel_y < 0.0F) {
        SetError(error, "game UI pointer coordinates are invalid");
        return false;
    }
    void* env = Environment(error);
    if (!env) return false;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    if (!get_class || !get_method || !call_object || !call_void || !new_object) {
        SetError(error, "required JNI game-UI mouse functions are unavailable");
        return false;
    }
    // Deliver to the native sprite tree before visual SetPos overwrites the
    // module's previous mouse position. Enabling ProcessMouse alone generates
    // no enter/move/leave events and is not a successful input delivery.
    void* ui = nullptr;
    CoJUiDispatchRoute ui_route = CoJUiDispatchRoute::none;
    const auto ui_resolution = TryResolveCurrentGameUi(env, ui, ui_route, error, false);
    if (ui_resolution == CoJCurrentUiResolution::error) return false;
    if (ui) {
        const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
        if (!dispatch_mouse || !call_int) {
            DeleteLocal(env, ui);
            SetError(error, "exact-build native UI mouse dispatcher is unavailable");
            return false;
        }
        void* ui_class = get_class(env, ui);
        if (ClearException(env, error, "GameUserInterface class lookup failed") || !ui_class) {
            DeleteLocal(env, ui_class);
            DeleteLocal(env, ui);
            return false;
        }
        void* process_mouse = get_method(env, ui_class, "SetProcessMouse", "()V");
        if (ClearException(env, error, "GameUserInterface.SetProcessMouse lookup failed") || !process_mouse) {
            DeleteLocal(env, ui_class);
            DeleteLocal(env, ui);
            return false;
        }
        void* get_id = get_method(env, ui_class, "GetThisID", "()I");
        DeleteLocal(env, ui_class);
        if (ClearException(env, error, "GameObject.GetThisID lookup failed") || !get_id) {
            DeleteLocal(env, ui);
            return false;
        }
        const auto object_id = static_cast<std::uint32_t>(call_int(env, ui, get_id, nullptr));
        if (ClearException(env, error, "GameObject.GetThisID call failed") || !object_id) {
            DeleteLocal(env, ui);
            SetError(error, "active UI native object handle is unavailable");
            return false;
        }
        call_void(env, ui, process_mouse, nullptr);
        if (ClearException(env, error, "GameUserInterface.SetProcessMouse call failed")) {
            DeleteLocal(env, ui);
            return false;
        }
        const bool delivered = dispatch_mouse(object_id, pixel_x, pixel_y, error);
        DeleteLocal(env, ui);
        const bool failed = ClearException(env, error, "native UI mouse dispatch failed");
        if (!delivered || failed) return false;
    }
    void* cursor = nullptr;
    if (!TryResolveUiCursor(env, cursor, error)) return false;
    void* cursor_class = get_class(env, cursor);
    if (!cursor_class || ClearException(env, error, "UICursorGame class lookup failed")) {
        DeleteLocal(env, cursor_class);
        DeleteLocal(env, cursor);
        return false;
    }
    void* set_cursor = get_method(env, cursor_class, "SetPos", "(LVector;)V");
    void* move_cursor = get_method(env, cursor_class, "OnMouseMove", "(FFI)V");
    DeleteLocal(env, cursor_class);
    if (!set_cursor || !move_cursor ||
        ClearException(env, error, "UICursor.SetPos/OnMouseMove lookup failed")) {
        DeleteLocal(env, cursor);
        return false;
    }
    if (!EnsureVectorAccess(env, error)) {
        DeleteLocal(env, cursor);
        return false;
    }
    void* logical_position = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!logical_position ||
        ClearException(env, error, "Vector construction for UI cursor failed")) {
        DeleteLocal(env, logical_position);
        DeleteLocal(env, cursor);
        return false;
    }
    if (!WriteVector(env, logical_position, {pixel_x, pixel_y, 0.0F}, error)) {
        DeleteLocal(env, logical_position);
        DeleteLocal(env, cursor);
        return false;
    }
    JValue set_args[1]{};
    set_args[0].l = logical_position;
    call_void(env, cursor, set_cursor, set_args);
    DeleteLocal(env, logical_position);
    if (ClearException(env, error, "UICursor.SetPos call failed")) {
        DeleteLocal(env, cursor);
        return false;
    }
    JValue move_args[3]{};
    move_args[0].f = pixel_x;
    move_args[1].f = pixel_y;
    move_args[2].i = 0;
    call_void(env, cursor, move_cursor, move_args);
    DeleteLocal(env, cursor);
    if (ClearException(env, error, "UICursorGame.OnMouseMove call failed")) {
        return false;
    }

    if (input_consumed) *input_consumed = ui_resolution == CoJCurrentUiResolution::resolved;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TryDispatchMissionEndKey(
    void* env, const bool back, bool& handled, std::string* error) noexcept {
    handled = false;
    if (!EnsureCampaignAccess(env, error)) return false;
    const auto get_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_bool = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!get_object || !is_instance || !get_method || !call_bool || !call_void) {
        SetError(error, "required JNI mission-end input functions are unavailable");
        return false;
    }
    void* module = get_object(env, lawman_game_class_, active_game_module_field_);
    if (ClearException(env, error, "mission-end module read failed")) {
        DeleteLocal(env, module); return false;
    }
    if (!module) return true; // Startup menus have no campaign owner.
    const bool single = is_instance(env, module, lawman_module_single_class_) != 0;
    if (ClearException(env, error, "mission-end module type check failed")) {
        DeleteLocal(env, module); return false;
    }
    if (!single) { DeleteLocal(env, module); return true; }
    void* visible = get_method(env, lawman_module_single_class_, "IsMenuMissionEndVisible", "()Z");
    if (ClearException(env, error, "mission-end visibility lookup failed") || !visible) {
        DeleteLocal(env, module); return false;
    }
    const bool shown = call_bool(env, module, visible, nullptr) != 0;
    if (ClearException(env, error, "mission-end visibility read failed")) {
        DeleteLocal(env, module); return false;
    }
    if (!shown) { DeleteLocal(env, module); return true; }
    handled = true;
    // Hash-qualified shipped LawmanModuleSingle.OnInputKey, PC48/PC81:
    // Escape exits; Space continues. MenuMissionEnd itself has no Enter or
    // mouse consumer. Invoke the module, preserving its own save/load policy.
    void* input = get_method(env, lawman_module_single_class_, "OnInputKey", "(IZC)V");
    if (ClearException(env, error, "mission-end OnInputKey lookup failed") || !input) {
        DeleteLocal(env, module); return false;
    }
    JValue args[3]{};
    args[0].i = back ? 1 : 57;
    args[1].z = 1;
    call_void(env, module, input, args);
    if (ClearException(env, error, "mission-end key press failed")) {
        DeleteLocal(env, module); return false;
    }
    args[1].z = 0;
    call_void(env, module, input, args);
    DeleteLocal(env, module);
    if (ClearException(env, error, "mission-end key release failed")) return false;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TryDispatchMovieSkipPress(std::uint64_t expected_movie_epoch,CoJMovieSkipResult* result) noexcept {
    if(result){*result={};result->reason="bridge_owner_unavailable";}
    CoJPresentationOwner current{};
    if(!expected_movie_epoch||!TryGetActiveGamePresentationOwner(current)||
        !current.immersive_movie_allowed()||current.movie_input_epoch!=expected_movie_epoch)return false;
    void* env=Environment(nullptr);
    if(!env||!EnsureCampaignAccess(env,nullptr))return false;
    const auto get_static=EnvFunction<GetStaticObjectFieldFn>(env,kGetStaticObjectField);
    const auto instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    if(!get_static||!instance||!same)return false;
    void* module=get_static(env,lawman_game_class_,active_game_module_field_);
    if(ClearException(env,nullptr,"movie skip module read failed")||!module){DeleteLocal(env,module);return false;}
    const bool exact=instance(env,module,lawman_module_single_class_)!=0;
    if(ClearException(env,nullptr,"movie skip module type failed")||!exact){DeleteLocal(env,module);return false;}
    const auto validate_current=[](void* context,void* environment,void* retained) noexcept {
        auto& bridge=*static_cast<JavaPlayerBridge*>(context);
        const auto get=EnvFunction<GetStaticObjectFieldFn>(environment,kGetStaticObjectField);
        const auto equal=EnvFunction<IsSameObjectFn>(environment,kIsSameObject);
        void* active=get(environment,bridge.lawman_game_class_,bridge.active_game_module_field_);
        if(bridge.ClearException(environment,nullptr,"movie skip active module reread failed")||!active){DeleteLocal(environment,active);return false;}
        const bool matches=equal(environment,active,retained)!=0;
        const bool failed=bridge.ClearException(environment,nullptr,"movie skip module identity failed");
        DeleteLocal(environment,active);return matches&&!failed;
    };
    const bool delivered=DispatchCoJMovieSkip(env,module,validate_current,this,result);
    DeleteLocal(env,module);return delivered;
}

bool JavaPlayerBridge::TryDispatchUiBackPress(
    std::string* error,
    CoJUiDispatchRoute* route) noexcept {
    if (route) *route = CoJUiDispatchRoute::none;
    void* env = Environment(error);
    if (!env) return false;
    bool mission_end = false;
    if (!TryDispatchMissionEndKey(env, true, mission_end, error)) return false;
    if (mission_end) {
        if (route) *route = CoJUiDispatchRoute::active_game_module;
        return true;
    }
    void* ui = nullptr;
    CoJUiDispatchRoute ui_route = CoJUiDispatchRoute::none;
    std::string ui_error;
    const CoJCurrentUiResolution ui_resolution =
        TryResolveCurrentGameUi(env, ui, ui_route, &ui_error);
    if (ui_resolution == CoJCurrentUiResolution::error) {
        DeleteLocal(env, ui);
        SetError(error, ui_error.c_str());
        return false;
    }
    const bool current_ui_available =
        ui_resolution == CoJCurrentUiResolution::resolved && ui != nullptr;
    const auto policy = BuildCoJUiBackDispatchPolicy(current_ui_available && ui != nullptr);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    if (!get_class || !get_method || !call_void || !get_static_object) {
        DeleteLocal(env, ui);
        SetError(error, "required JNI game-UI back functions are unavailable");
        return false;
    }

    if (ShouldFallbackCoJUiBack(ui_resolution)) {
        DeleteLocal(env, ui);
        if (!EnsureCampaignAccess(env, error)) return false;
        void* module = get_static_object(env, lawman_game_class_, active_game_module_field_);
        if (!module ||
            ClearException(env, error, "LawmanGame.sm_cActiveGameModule Escape read failed")) {
            DeleteLocal(env, module);
            if (error && !ui_error.empty()) {
                try { *error += "; ui=" + ui_error; } catch (...) {}
            }
            return false;
        }
        void* module_class = get_class(env, module);
        if (!module_class ||
            ClearException(env, error, "active LawmanModule class lookup failed for Escape")) {
            DeleteLocal(env, module_class);
            DeleteLocal(env, module);
            return false;
        }
        void* on_input_key = get_method(env, module_class, "OnInputKey", "(IZC)V");
        DeleteLocal(env, module_class);
        if (!on_input_key ||
            ClearException(env, error, "LawmanModule.OnInputKey lookup failed for Escape")) {
            DeleteLocal(env, module);
            return false;
        }
        JValue args[3]{};
        args[0].i = policy.key_code;
        args[1].z = policy.press ? 1 : 0;
        args[2].c = 0;
        call_void(env, module, on_input_key, args);
        if (ClearException(env, error, "LawmanModule Escape press failed")) {
            DeleteLocal(env, module);
            return false;
        }
        args[1].z = policy.release ? 0 : 1;
        call_void(env, module, on_input_key, args);
        DeleteLocal(env, module);
        if (ClearException(env, error, "LawmanModule Escape release failed")) return false;
        if (route) *route = CoJUiDispatchRoute::active_game_module;
        SetError(error, "");
        return true;
    }

    void* ui_class = get_class(env, ui);
    if (!ui_class || ClearException(env, error, "GameUserInterface class lookup failed for back")) {
        DeleteLocal(env, ui_class);
        DeleteLocal(env, ui);
        return false;
    }
    void* call_input = get_method(env, ui_class, "CallOnInputKeyGlobal", "(IZI)V");
    DeleteLocal(env, ui_class);
    if (!call_input || ClearException(env, error, "GameUserInterface.CallOnInputKeyGlobal lookup failed")) {
        DeleteLocal(env, ui);
        return false;
    }

    JValue args[3]{};
    args[0].i = policy.key_code;
    args[1].z = policy.press ? 1 : 0;
    args[2].i = 0;
    call_void(env, ui, call_input, args);
    if (ClearException(env, error, "GameUserInterface Escape press failed")) {
        DeleteLocal(env, ui);
        return false;
    }
    args[1].z = policy.release ? 0 : 1;
    call_void(env, ui, call_input, args);
    DeleteLocal(env, ui);
    if (ClearException(env, error, "GameUserInterface Escape release failed")) return false;
    if (route) *route = ui_route;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TryDispatchUiSelectPress(
    const bool require_loading_ui,
    bool* current_ui_is_loading,
    std::string* error,
    bool* paused_hint_dismissed,
    CoJUiDispatchRoute* route) noexcept {
    if (current_ui_is_loading) *current_ui_is_loading = false;
    if (paused_hint_dismissed) *paused_hint_dismissed = false;
    if (route) *route = CoJUiDispatchRoute::none;
    void* env = Environment(error);
    if (!env) return false;

    bool mission_end = false;
    if (!require_loading_ui && !TryDispatchMissionEndKey(env, false, mission_end, error)) return false;
    if (mission_end) {
        if (route) *route = CoJUiDispatchRoute::active_game_module;
        return true;
    }

    bool dismissed_hint = false;
    std::string hint_error;
    if (!TryDismissPausedHint(env, dismissed_hint, &hint_error)) {
        // IntroModule exists before the campaign module is guaranteed to be
        // available. Do not let a pre-game hint-manager lookup prevent the
        // exact startup video/logo skip route.
        if (!require_loading_ui && TryDispatchIntroSkip(env, error)) {
            if (route) *route = CoJUiDispatchRoute::intro_skip;
            return true;
        }
        SetError(error, hint_error.c_str());
        return false;
    }
    if (dismissed_hint) {
        if (paused_hint_dismissed) *paused_hint_dismissed = true;
        if (route) *route = CoJUiDispatchRoute::paused_hint;
        return true;
    }

    void* ui = nullptr;
    CoJUiDispatchRoute ui_route = CoJUiDispatchRoute::none;
    const CoJCurrentUiResolution ui_resolution =
        TryResolveCurrentGameUi(env, ui, ui_route, error);
    if (ui_resolution != CoJCurrentUiResolution::resolved) {
        if (!require_loading_ui && TryDispatchIntroSkip(env, error)) {
            if (route) *route = CoJUiDispatchRoute::intro_skip;
            return true;
        }
        return false;
    }

    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    if (!find_class || !get_class || !get_method || !call_void || !is_instance) {
        DeleteLocal(env, ui);
        SetError(error, "required JNI game-UI input functions are unavailable");
        return false;
    }

    void* loading_class = find_class(env, "GameUILoading");
    if (!loading_class || ClearException(env, error, "FindClass(GameUILoading) failed")) {
        DeleteLocal(env, loading_class);
        DeleteLocal(env, ui);
        return false;
    }
    const bool is_loading = is_instance(env, ui, loading_class) != 0;
    DeleteLocal(env, loading_class);
    if (ClearException(env, error, "GameUILoading type check failed")) {
        DeleteLocal(env, ui);
        return false;
    }
    if (current_ui_is_loading) *current_ui_is_loading = is_loading;
    if (require_loading_ui && !is_loading) {
        DeleteLocal(env, ui);
        SetError(error, "current game UI is not GameUILoading");
        return false;
    }

    void* ui_class = get_class(env, ui);
    if (!ui_class || ClearException(env, error, "GameUserInterface class lookup failed")) {
        DeleteLocal(env, ui_class);
        DeleteLocal(env, ui);
        return false;
    }
    if (is_loading) {
        void* continuation = get_method(env, ui_class, "cojvrContinueLoading", "()Z");
        DeleteLocal(env, ui_class);
        const auto boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
        if (!continuation || !boolean || ClearException(env, error, "Qualified loading continuation unavailable")) {
            DeleteLocal(env, ui); return false;
        }
        const bool delivered = boolean(env, ui, continuation, nullptr)!=0;
        if (ClearException(env, error, "Qualified loading continuation failed")) {DeleteLocal(env,ui);return false;}
        if (!delivered) {
            // Report why a fresh edge was refused without advancing native fade,
            // timer, precache or mission state. UI references stay on this thread.
            void* type=get_class(env,ui);
            const bool type_valid=!ClearException(env,nullptr,"loading state type");
            void* state=type&&type_valid?get_method(env,type,"cojvrLoadingState","()I"):nullptr;
            const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
            const int value=state&&integer&&!ClearException(env,nullptr,"loading state lookup")?
                integer(env,ui,state,nullptr):-1;
            const bool valid=!ClearException(env,nullptr,"loading state observation");
            DeleteLocal(env,type);DeleteLocal(env,ui);
            SetError(error,valid&&value==2?"loading continuation already queued; native fade owns completion":
                valid&&value==0?"loading continuation waiting for native exclusive registration":"loading readiness unavailable");
            return false;
        }
        DeleteLocal(env, ui);
        if (route) *route = CoJUiDispatchRoute::loading_ui;
        SetError(error, ""); return true;
    }
    void* press = get_method(env, ui_class, "CallEnterKeyPressed", "()V");
    void* release = get_method(env, ui_class, "CallEnterKeyReleased", "()V");
    DeleteLocal(env, ui_class);
    if (!press || !release ||
        ClearException(env, error, "GameUserInterface Enter helpers lookup failed")) {
        DeleteLocal(env, ui);
        return false;
    }

    call_void(env, ui, press, nullptr);
    if (ClearException(env, error, "GameUserInterface.CallEnterKeyPressed failed")) {
        DeleteLocal(env, ui);
        return false;
    }
    call_void(env, ui, release, nullptr);
    DeleteLocal(env, ui);
    if (ClearException(env, error, "GameUserInterface.CallEnterKeyReleased failed")) {
        return false;
    }
    if (route) *route = ui_route;
    return true;
}

bool JavaPlayerBridge::TryDispatchUiPointerSelectPress(
    const bool require_loading_ui,
    const CoJNativeUiMouseButtonDispatch dispatch_button,
    bool* current_ui_is_loading,
    std::string* error,
    bool* paused_hint_dismissed,
    CoJUiDispatchRoute* route) noexcept {
    if (current_ui_is_loading) *current_ui_is_loading = false;
    if (paused_hint_dismissed) *paused_hint_dismissed = false;
    if (route) *route = CoJUiDispatchRoute::none;
    void* env = Environment(error);
    if (!env) return false;

    bool mission_end = false;
    if (!require_loading_ui && !TryDispatchMissionEndKey(env, false, mission_end, error)) return false;
    if (mission_end) {
        if (route) *route = CoJUiDispatchRoute::active_game_module;
        return true;
    }

    bool dismissed_hint = false;
    std::string hint_error;
    if (!TryDismissPausedHint(env, dismissed_hint, &hint_error)) {
        if (!require_loading_ui && TryDispatchIntroSkip(env, error)) {
            if (route) *route = CoJUiDispatchRoute::intro_skip;
            return true;
        }
        SetError(error, hint_error.c_str());
        return false;
    }
    if (dismissed_hint) {
        if (paused_hint_dismissed) *paused_hint_dismissed = true;
        if (route) *route = CoJUiDispatchRoute::paused_hint;
        return true;
    }

    void* ui = nullptr;
    CoJUiDispatchRoute ui_route = CoJUiDispatchRoute::none;
    const CoJCurrentUiResolution ui_resolution =
        TryResolveCurrentGameUi(env, ui, ui_route, error, false);
    if (ui_resolution != CoJCurrentUiResolution::resolved) {
        if (!require_loading_ui && TryDispatchIntroSkip(env, error)) {
            if (route) *route = CoJUiDispatchRoute::intro_skip;
            return true;
        }
        return false;
    }

    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    const auto is_instance = EnvFunction<IsInstanceOfFn>(env, kIsInstanceOf);
    if (!find_class || !get_class || !get_method || !call_void || !call_int || !is_instance) {
        DeleteLocal(env, ui);
        SetError(error, "required JNI game-UI pointer-selection functions are unavailable");
        return false;
    }

    void* loading_class = find_class(env, "GameUILoading");
    if (!loading_class || ClearException(env, error, "FindClass(GameUILoading) failed")) {
        DeleteLocal(env, loading_class);
        DeleteLocal(env, ui);
        return false;
    }
    const bool is_loading = is_instance(env, ui, loading_class) != 0;
    DeleteLocal(env, loading_class);
    if (ClearException(env, error, "GameUILoading type check failed")) {
        DeleteLocal(env, ui);
        return false;
    }
    if (current_ui_is_loading) *current_ui_is_loading = is_loading;
    if (require_loading_ui && !is_loading) {
        DeleteLocal(env, ui);
        SetError(error, "current game UI is not GameUILoading");
        return false;
    }

    void* ui_class = get_class(env, ui);
    if (!ui_class || ClearException(env, error, "GameUserInterface class lookup failed")) {
        DeleteLocal(env, ui_class);
        DeleteLocal(env, ui);
        return false;
    }
    if (is_loading) {
        void* continuation = get_method(env, ui_class, "cojvrContinueLoading", "()Z");
        DeleteLocal(env, ui_class);
        const auto boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
        if (!continuation || !boolean || ClearException(env, error, "Qualified loading continuation unavailable")) {
            DeleteLocal(env, ui); return false;
        }
        const bool delivered = boolean(env, ui, continuation, nullptr)!=0;
        if (ClearException(env, error, "Qualified loading continuation failed")) {DeleteLocal(env,ui);return false;}
        if (!delivered) {
            // Report why a fresh edge was refused without advancing native fade,
            // timer, precache or mission state. UI references stay on this thread.
            void* type=get_class(env,ui);
            const bool type_valid=!ClearException(env,nullptr,"loading state type");
            void* state=type&&type_valid?get_method(env,type,"cojvrLoadingState","()I"):nullptr;
            const auto integer=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
            const int value=state&&integer&&!ClearException(env,nullptr,"loading state lookup")?
                integer(env,ui,state,nullptr):-1;
            const bool valid=!ClearException(env,nullptr,"loading state observation");
            DeleteLocal(env,type);DeleteLocal(env,ui);
            SetError(error,valid&&value==2?"loading continuation already queued; native fade owns completion":
                valid&&value==0?"loading continuation waiting for native exclusive registration":"loading readiness unavailable");
            return false;
        }
        DeleteLocal(env, ui);
        if (route) *route = CoJUiDispatchRoute::loading_ui;
        SetError(error, ""); return true;
    }
    if (!dispatch_button) {
        DeleteLocal(env, ui_class);
        DeleteLocal(env, ui);
        SetError(error, "exact-build native UI mouse-button dispatcher is unavailable");
        return false;
    }
    void* process_mouse = get_method(env, ui_class, "SetProcessMouse", "()V");
    void* get_id = get_method(env, ui_class, "GetThisID", "()I");
    DeleteLocal(env, ui_class);
    if (!process_mouse || !get_id ||
        ClearException(env, error, "GameUserInterface pointer-selection lookup failed")) {
        DeleteLocal(env, ui);
        return false;
    }
    const auto object_id = static_cast<std::uint32_t>(call_int(env, ui, get_id, nullptr));
    if (ClearException(env, error, "GameObject.GetThisID call failed") || !object_id) {
        DeleteLocal(env, ui);
        SetError(error, "active UI native object handle is unavailable");
        return false;
    }
    call_void(env, ui, process_mouse, nullptr);
    if (ClearException(env, error, "GameUserInterface.SetProcessMouse call failed")) {
        DeleteLocal(env, ui);
        return false;
    }
    const bool delivered = dispatch_button(object_id, error);
    DeleteLocal(env, ui);
    if (!delivered || ClearException(env, error, "native UI mouse-button dispatch failed")) return false;
    if (route) *route = ui_route;
    SetError(error, "");
    return true;
}

bool JavaPlayerBridge::TrySetPerHandAimDirection(
    const int hand,
    const JavaPlayerPosition& direction,
    std::string* error) noexcept {
    if (hand < 0 || hand > 1 || !std::isfinite(direction.x) ||
        !std::isfinite(direction.y) || !std::isfinite(direction.z)) {
        SetError(error, "per-hand aim direction input is invalid");
        return false;
    }
    const float length_squared = direction.x * direction.x + direction.y * direction.y +
        direction.z * direction.z;
    if (!std::isfinite(length_squared) || length_squared <= 1.0e-8F) {
        SetError(error, "per-hand aim direction is degenerate");
        return false;
    }
    if (!being_ && !Refresh(error)) return false;
    void* env = Environment(error);
    if (!env || !being_ || !EnsureAimAccess(env, error)) return false;
    const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    const auto get_length = EnvFunction<GetArrayLengthFn>(env, kGetArrayLength);
    const auto get_element = EnvFunction<GetObjectArrayElementFn>(env, kGetObjectArrayElement);
    if (!get_object || !get_length || !get_element) {
        SetError(error, "required JNI per-hand aim functions are unavailable");
        return false;
    }
    void* directions = get_object(env, being_, look_dir_for_hand_field_);
    if (!directions || ClearException(env, error, "per-hand aim array read failed")) {
        DeleteLocal(env, directions);
        return false;
    }
    const std::int32_t count = get_length(env, directions);
    if (ClearException(env, error, "per-hand aim array length read failed") || count <= hand) {
        DeleteLocal(env, directions);
        SetError(error, "per-hand aim array is incomplete");
        return false;
    }
    void* vector = get_element(env, directions, hand);
    if (!vector || ClearException(env, error, "per-hand aim vector read failed")) {
        DeleteLocal(env, vector);
        DeleteLocal(env, directions);
        return false;
    }
    const float inverse_length = 1.0F / std::sqrt(length_squared);
    const JavaPlayerPosition normalized{
        direction.x * inverse_length,
        direction.y * inverse_length,
        direction.z * inverse_length,
    };
    const bool written = WriteVector(env, vector, normalized, error);
    DeleteLocal(env, vector);
    DeleteLocal(env, directions);
    return written;
}

bool JavaPlayerBridge::TrySetPerHandAimOrigin(
    const int hand,
    const JavaPlayerPosition& origin,
    std::string* error) noexcept {
    if (hand < 0 || hand > 1 || !std::isfinite(origin.x) ||
        !std::isfinite(origin.y) || !std::isfinite(origin.z)) {
        SetError(error, "per-hand aim origin input is invalid");
        return false;
    }
    if (!being_ && !Refresh(error)) return false;
    void* env = Environment(error);
    if (!env || !being_ || !EnsureAimAccess(env, error)) return false;
    const auto get_object = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    const auto get_length = EnvFunction<GetArrayLengthFn>(env, kGetArrayLength);
    const auto get_element = EnvFunction<GetObjectArrayElementFn>(env, kGetObjectArrayElement);
    if (!get_object || !get_length || !get_element) {
        SetError(error, "required JNI per-hand aim-origin functions are unavailable");
        return false;
    }
    void* origins = get_object(env, being_, aim_from_point_field_);
    if (!origins || ClearException(env, error, "per-hand aim-origin array read failed")) {
        DeleteLocal(env, origins);
        return false;
    }
    const std::int32_t count = get_length(env, origins);
    if (ClearException(env, error, "per-hand aim-origin array length read failed") || count <= hand) {
        DeleteLocal(env, origins);
        SetError(error, "per-hand aim-origin array is incomplete");
        return false;
    }
    void* vector = get_element(env, origins, hand);
    if (!vector || ClearException(env, error, "per-hand aim-origin vector read failed")) {
        DeleteLocal(env, vector);
        DeleteLocal(env, origins);
        return false;
    }
    const bool written = WriteVector(env, vector, origin, error);
    DeleteLocal(env, vector);
    DeleteLocal(env, origins);
    return written;
}

void JavaPlayerBridge::ClearBeing(void* env) noexcept {
    ClearDynamiteMotionOwner(env);
    if (dynamite_motion_weapon_) return;
    dynamite_motion_release_player_=0;
    if (!ClearLongGunGripOwner()) return;
    if (body_restore_owner_count_) return;
    if (single_round_reload_pending_ && !ClearSingleRoundReloadField(env, nullptr)) return;
    gameplay_ui_cache_ = {};
    gameplay_ui_player_generation_ = 0;
    gameplay_ui_sample_tick_ = 0;
    gameplay_ui_sample_valid_ = false;
    hud_text_cache_ = {};
    hud_text_sample_tick_ = 0;
    hud_text_sample_valid_ = false;
    // Keep the captured actor and its method bindings until restoration succeeds.
    if (!TryPublishBowDrawHold(false) || !CancelManualReload() || !RestoreTrackedHands() || !RestoreTrackedWeapons() || !ClearTrackedWhip(true)) return;
    if (being_) {
        (void)TryPublishInteractionRay({}, {}, false);
        (void)TryPublishWeaponRay(0, {}, {}, false);
        (void)TryPublishWeaponRay(1, {}, {}, false);
    }
    weapon_ray_fields_ = {};
    bow_draw_hold_field_=nullptr;
    interaction_ray_fields_ = {};
    if (being_ && env) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, being_);
        }
    }
    being_ = nullptr;
    independent_hand_generation_ = 0;
    manual_reload_capability_ = {};
    get_mesh_element_method_ = nullptr;
    get_element_id_method_ = nullptr;
    hide_element_method_ = nullptr;
    unhide_element_method_ = nullptr;
    is_element_hidden_method_ = nullptr;
    get_bone_joint_method_ = nullptr;
    get_bone_direction_method_ = nullptr;
    get_bone_perpendicular_method_ = nullptr;
    get_element_position_method_ = nullptr;
    get_element_left_method_ = nullptr;
    get_element_up_method_ = nullptr;
    set_element_world_basis_method_ = nullptr;
    rotate_element_with_children_method_ = nullptr;
    bone_rotate_method_ = nullptr;
    get_position_vector_method_ = nullptr;
    set_position_method_ = nullptr;
    rotate_horizontally_method_ = nullptr;
    get_time_method_ = nullptr;
    get_time_delta_method_ = nullptr;
    get_forward_speed_method_ = nullptr;
    get_side_speed_method_ = nullptr;
    get_current_vertical_speed_method_ = nullptr;
    get_wanted_local_speed_method_ = nullptr;
    get_run_method_ = nullptr;
    can_run_method_ = nullptr;
    get_speed_state_method_ = nullptr;
    can_jump_method_ = nullptr;
    is_jumping_method_ = nullptr;
    get_jump_height_method_ = nullptr;
    get_stair_height_method_ = nullptr;
    get_ode_walk_state_method_ = nullptr;
    update_body_rotation_method_ = nullptr;
    current_head_vertical_field_ = nullptr;
    current_head_horizontal_field_ = nullptr;
    current_spine_vertical_field_ = nullptr;
    current_spine_horizontal_field_ = nullptr;
    body_rotation_lookup_attempted_ = false;
    movement_observation_lookup_attempted_ = false;
    bone_read_lookup_attempted_ = false;
    element_world_read_lookup_attempted_ = false;
    element_world_basis_lookup_attempted_ = false;
    element_rotation_lookup_attempted_ = false;
    bone_rotation_lookup_attempted_ = false;
    element_visibility_lookup_attempted_ = false;
    aim_lookup_attempted_ = false;
    look_dir_for_hand_field_ = nullptr;
    aim_from_point_field_ = nullptr;
    weapon_reload_lookup_attempted_ = false;
    is_weapon_reloading_method_ = nullptr;
}

bool JavaPlayerBridge::EnsureMovementObservationAccess(
    void* env, std::string* error) noexcept {
    if (movement_observation_lookup_attempted_) {
        if (get_time_method_ && get_time_delta_method_ && get_forward_speed_method_ &&
            get_side_speed_method_ && get_current_vertical_speed_method_ &&
            get_wanted_local_speed_method_ && get_run_method_ && can_run_method_ &&
            get_speed_state_method_ && can_jump_method_ && is_jumping_method_ &&
            get_jump_height_method_ && get_stair_height_method_ &&
            get_ode_walk_state_method_) {
            return EnsureVectorAccess(env, error);
        }
        SetError(error, "player movement observation path is unavailable");
        return false;
    }
    movement_observation_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method || !being_) {
        SetError(error, "required JNI movement lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(movement) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    get_time_method_ = get_method(env, player_class, "GetTime", "()F");
    get_time_delta_method_ = get_method(env, player_class, "GetTimeDelta", "()F");
    get_forward_speed_method_ = get_method(env, player_class, "GetForwardSpeed", "()F");
    get_side_speed_method_ = get_method(env, player_class, "GetSideSpeed", "()F");
    get_current_vertical_speed_method_ =
        get_method(env, player_class, "GetCurrentVertSpeed", "()F");
    get_wanted_local_speed_method_ =
        get_method(env, player_class, "ODEWalk_GetWantedLocalSpeed", "(LVector;)V");
    get_run_method_ = get_method(env, player_class, "GetRun", "()Z");
    can_run_method_ = get_method(env, player_class, "CanRun", "()Z");
    get_speed_state_method_ = get_method(env, player_class, "GetSpeedState", "()I");
    can_jump_method_ = get_method(env, player_class, "CanJump", "()Z");
    is_jumping_method_ = get_method(env, player_class, "IsJumping", "()Z");
    // PropGetJumpHeight is side-effect free. PlayerBeing.GetJumpHeight clears
    // the one-shot big-jump flag and must never be called by diagnostics.
    get_jump_height_method_ = get_method(env, player_class, "PropGetJumpHeight", "()F");
    get_stair_height_method_ =
        get_method(env, player_class, "ODEWalk_GetStairHeight", "()F");
    get_ode_walk_state_method_ = get_method(env, player_class, "ODEWalk_GetState", "()I");
    const bool failed = ClearException(env, error, "movement method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !get_time_method_ || !get_time_delta_method_ ||
        !get_forward_speed_method_ || !get_side_speed_method_ ||
        !get_current_vertical_speed_method_ || !get_wanted_local_speed_method_ ||
        !get_run_method_ || !can_run_method_ || !get_speed_state_method_ ||
        !can_jump_method_ || !is_jumping_method_ || !get_jump_height_method_ ||
        !get_stair_height_method_ || !get_ode_walk_state_method_) {
        return false;
    }
    return EnsureVectorAccess(env, error);
}

bool JavaPlayerBridge::ResolveBeingMethods(
    void* env, void* local_being, std::string* error) noexcept {
    if (body_restore_owner_count_) {
        SetError(error, "captured body actor restoration remains pending");
        return false;
    }
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto new_global = EnvFunction<NewGlobalRefFn>(env, kNewGlobalRef);
    if (!get_class || !get_method || !new_global) {
        SetError(error, "required JNI player method lookup functions are unavailable");
        return false;
    }

    void* player_class = get_class(env, local_being);
    if (!player_class || ClearException(env, error, "GetObjectClass(player being) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }

    void* get_mesh = get_method(env, player_class, "GetMeshElemFromBoneID", "(B)I");
    void* get_position = get_method(env, player_class, "GetPositionVectorVolatile", "()LVector;");
    void* set_position = get_method(env, player_class, "SetPosition", "(FFF)V");
    void* rotate_horizontally = get_method(env, player_class, "RotateHorizontally", "(F)V");
    const bool lookup_failed = ClearException(env, error, "player native-method lookup failed");
    DeleteLocal(env, player_class);
    if (lookup_failed || !get_mesh || !get_position || !set_position || !rotate_horizontally) {
        SetError(error, "player native-method lookup was incomplete");
        return false;
    }

    void* global_being = new_global(env, local_being);
    if (!global_being || ClearException(env, error, "NewGlobalRef(player being) failed")) return false;

    if (!TryPublishBowDrawHold(false,error) || !CancelManualReload(error) || (single_round_reload_pending_ && !ClearSingleRoundReloadField(env,error)) ||
        !RestoreTrackedHands(error) || !RestoreTrackedWeapons(error) || !ClearTrackedWhip(true,error)) {
        if (const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef)) del(env,global_being);
        return false;
    }
    ClearBeing(env);
    if(being_){
        if(const auto del=EnvFunction<DeleteGlobalRefFn>(env,kDeleteGlobalRef))del(env,global_being);
        SetError(error,"previous player restoration remains pending");return false;
    }
    being_ = global_being;
    ++being_generation_;
    if (being_generation_ == 0) being_generation_ = 1;
    get_mesh_element_method_ = get_mesh;
    get_position_vector_method_ = get_position;
    set_position_method_ = set_position;
    rotate_horizontally_method_ = rotate_horizontally;
    return true;
}

bool JavaPlayerBridge::EnsureElementVisibilityAccess(
    void* env, std::string* error) noexcept {
    if (element_visibility_lookup_attempted_) {
        if (get_element_id_method_ && hide_element_method_ && unhide_element_method_ &&
            is_element_hidden_method_) {
            return true;
        }
        SetError(error, "player mesh-element visibility path is unavailable");
        return false;
    }
    element_visibility_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method || !being_) {
        SetError(error, "required JNI mesh-element visibility lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(element visibility) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    get_element_id_method_ =
        get_method(env, player_class, "GetElementID", "(Ljava/lang/String;)I");
    hide_element_method_ = get_method(env, player_class, "HideElement", "(I)Z");
    unhide_element_method_ = get_method(env, player_class, "UnhideElement", "(I)Z");
    is_element_hidden_method_ = get_method(env, player_class, "IsElementHidden", "(I)Z");
    const bool failed = ClearException(env, error, "mesh-element visibility method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !get_element_id_method_ || !hide_element_method_ ||
        !unhide_element_method_ || !is_element_hidden_method_) {
        get_element_id_method_ = nullptr;
        hide_element_method_ = nullptr;
        unhide_element_method_ = nullptr;
        is_element_hidden_method_ = nullptr;
        return false;
    }
    return true;
}

bool JavaPlayerBridge::EnsureAimAccess(void* env, std::string* error) noexcept {
    if (aim_lookup_attempted_) {
        if (look_dir_for_hand_field_ && aim_from_point_field_) return true;
        SetError(error, "player per-hand aim path is unavailable");
        return false;
    }
    aim_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    if (!get_class || !get_field || !being_) {
        SetError(error, "required JNI per-hand aim lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(per-hand aim) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    look_dir_for_hand_field_ =
        get_field(env, player_class, "m_avLookDirDevForHand", "[LVector;");
    aim_from_point_field_ =
        get_field(env, player_class, "m_avAimFromPoint", "[LVector;");
    const bool failed = ClearException(env, error, "per-hand aim field lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !look_dir_for_hand_field_ || !aim_from_point_field_) {
        look_dir_for_hand_field_ = nullptr;
        aim_from_point_field_ = nullptr;
        return false;
    }
    return true;
}

bool JavaPlayerBridge::EnsureVectorAccess(void* env, std::string* error) noexcept {
    if (vector_class_ && vector_constructor_ && vector_x_field_ && vector_y_field_ &&
        vector_z_field_) {
        return true;
    }
    const auto find_class = EnvFunction<FindClassFn>(env, kFindClass);
    const auto new_global = EnvFunction<NewGlobalRefFn>(env, kNewGlobalRef);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    if (!find_class || !new_global || !get_method || !get_field) {
        SetError(error, "required JNI Vector lookup functions are unavailable");
        return false;
    }

    void* local_class = find_class(env, "Vector");
    if (ClearException(env, error, "FindClass(Vector) failed") || !local_class) {
        DeleteLocal(env, local_class);
        return false;
    }
    void* global_class = new_global(env, local_class);
    DeleteLocal(env, local_class);
    if (ClearException(env, error, "NewGlobalRef(Vector) failed") || !global_class) return false;

    void* constructor = get_method(env, global_class, "<init>", "()V");
    void* x_field = get_field(env, global_class, "fX", "F");
    void* y_field = get_field(env, global_class, "fY", "F");
    void* z_field = get_field(env, global_class, "fZ", "F");
    const bool failed = ClearException(env, error, "Vector member lookup failed");
    if (failed || !constructor || !x_field || !y_field || !z_field) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, global_class);
        }
        return false;
    }
    if (vector_class_) {
        if (const auto delete_global = EnvFunction<DeleteGlobalRefFn>(env, kDeleteGlobalRef)) {
            delete_global(env, vector_class_);
        }
    }
    vector_class_ = global_class;
    vector_constructor_ = constructor;
    vector_x_field_ = x_field;
    vector_y_field_ = y_field;
    vector_z_field_ = z_field;
    return true;
}

bool JavaPlayerBridge::EnsureBoneReadAccess(void* env, std::string* error) noexcept {
    if (bone_read_lookup_attempted_) {
        if (get_bone_joint_method_ && get_bone_direction_method_ &&
            get_bone_perpendicular_method_) {
            return EnsureVectorAccess(env, error);
        }
        SetError(error, "player bone-read path is unavailable");
        return false;
    }
    bone_read_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method) {
        SetError(error, "required JNI bone-read lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(bone reader) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    get_bone_joint_method_ = get_method(env, player_class, "GetBoneJointPos", "(BLVector;)Z");
    get_bone_direction_method_ = get_method(env, player_class, "GetBoneDirVector", "(BLVector;)Z");
    get_bone_perpendicular_method_ =
        get_method(env, player_class, "GetBonePerpVector", "(BLVector;)Z");
    const bool failed = ClearException(env, error, "player bone-read method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !get_bone_joint_method_ || !get_bone_direction_method_ ||
        !get_bone_perpendicular_method_) {
        get_bone_joint_method_ = nullptr;
        get_bone_direction_method_ = nullptr;
        get_bone_perpendicular_method_ = nullptr;
        return false;
    }
    return EnsureVectorAccess(env, error);
}

bool JavaPlayerBridge::EnsureElementWorldReadAccess(void* env, std::string* error) noexcept {
    if (element_world_read_lookup_attempted_) {
        if (get_element_position_method_ && get_element_left_method_ && get_element_up_method_) {
            return EnsureVectorAccess(env, error);
        }
        SetError(error, "player element world-read path is unavailable");
        return false;
    }
    element_world_read_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method) {
        SetError(error, "required JNI element world-read lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(element reader) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    get_element_position_method_ =
        get_method(env, player_class, "GetElementPos", "(ILVector;)Z");
    get_element_left_method_ =
        get_method(env, player_class, "GetElementLeftVector", "(ILVector;)Z");
    get_element_up_method_ =
        get_method(env, player_class, "GetElementUpVector", "(ILVector;)Z");
    const bool failed =
        ClearException(env, error, "player element world-read method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !get_element_position_method_ || !get_element_left_method_ ||
        !get_element_up_method_) {
        get_element_position_method_ = nullptr;
        get_element_left_method_ = nullptr;
        get_element_up_method_ = nullptr;
        return false;
    }
    return EnsureVectorAccess(env, error);
}

bool JavaPlayerBridge::EnsureElementWorldBasisAccess(void* env, std::string* error) noexcept {
    if (element_world_basis_lookup_attempted_) {
        if (set_element_world_basis_method_) return EnsureVectorAccess(env, error);
        SetError(error, "player element world-basis path is unavailable");
        return false;
    }
    element_world_basis_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method) {
        SetError(error, "required JNI element world-basis lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(element writer) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    set_element_world_basis_method_ = get_method(
        env, player_class, "FromUpForwardPosElementWorld",
        "(ILVector;LVector;LVector;)V");
    const bool failed =
        ClearException(env, error, "player element world-basis method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !set_element_world_basis_method_) {
        set_element_world_basis_method_ = nullptr;
        return false;
    }
    return EnsureVectorAccess(env, error);
}

bool JavaPlayerBridge::EnsureElementRotationAccess(void* env, std::string* error) noexcept {
    if (element_rotation_lookup_attempted_) {
        if (rotate_element_with_children_method_) return EnsureVectorAccess(env, error);
        SetError(error, "player element hierarchy-rotation path is unavailable");
        return false;
    }
    element_rotation_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method) {
        SetError(error, "required JNI element rotation lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(element rotation) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    rotate_element_with_children_method_ = get_method(
        env, player_class, "RotateElementWithChildren", "(ILVector;F)V");
    const bool failed = ClearException(env, error, "RotateElementWithChildren method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !rotate_element_with_children_method_) {
        rotate_element_with_children_method_ = nullptr;
        return false;
    }
    return EnsureVectorAccess(env, error);
}

bool JavaPlayerBridge::EnsureBoneRotationAccess(void* env, std::string* error) noexcept {
    if (bone_rotation_lookup_attempted_) {
        if (bone_rotate_method_) return EnsureVectorAccess(env, error);
        SetError(error, "player BoneRotate path is unavailable");
        return false;
    }
    bone_rotation_lookup_attempted_ = true;
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    if (!get_class || !get_method) {
        SetError(error, "required JNI BoneRotate lookup functions are unavailable");
        return false;
    }
    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(BoneRotate) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }
    bone_rotate_method_ =
        get_method(env, player_class, "BoneRotate", "(BLVector;FZ)V");
    const bool failed = ClearException(env, error, "BoneRotate method lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !bone_rotate_method_) {
        bone_rotate_method_ = nullptr;
        return false;
    }
    return EnsureVectorAccess(env, error);
}

bool JavaPlayerBridge::ReadVector(
    void* env, void* vector, JavaPlayerPosition& value, std::string* error) noexcept {
    value = {};
    if (!vector || !EnsureVectorAccess(env, error)) return false;
    const auto get_float = EnvFunction<GetFloatFieldFn>(env, kGetFloatField);
    if (!get_float) {
        SetError(error, "JNI GetFloatField is unavailable");
        return false;
    }
    JavaPlayerPosition observed{};
    observed.x = get_float(env, vector, vector_x_field_);
    if (ClearException(env, error, "Vector x read failed")) return false;
    observed.y = get_float(env, vector, vector_y_field_);
    if (ClearException(env, error, "Vector y read failed")) return false;
    observed.z = get_float(env, vector, vector_z_field_);
    if (ClearException(env, error, "Vector z read failed") ||
        !std::isfinite(observed.x) || !std::isfinite(observed.y) || !std::isfinite(observed.z)) return false;
    value=observed;
    return true;
}

bool JavaPlayerBridge::WriteVector(
    void* env, void* vector, const JavaPlayerPosition& value, std::string* error) noexcept {
    if (!vector || !EnsureVectorAccess(env, error) ||
        !std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) {
        SetError(error, "Vector write value is invalid");
        return false;
    }
    const auto set_float = EnvFunction<SetFloatFieldFn>(env, kSetFloatField);
    if (!set_float) {
        SetError(error, "JNI SetFloatField is unavailable");
        return false;
    }
    set_float(env, vector, vector_x_field_, value.x);
    set_float(env, vector, vector_y_field_, value.y);
    set_float(env, vector, vector_z_field_, value.z);
    return !ClearException(env, error, "Vector write failed");
}

bool JavaPlayerBridge::EnsureBodyRotationAccess(void* env, std::string* error) noexcept {
    if (body_rotation_lookup_attempted_) {
        const bool available = update_body_rotation_method_ && current_head_vertical_field_ &&
            current_head_horizontal_field_ && current_spine_vertical_field_ &&
            current_spine_horizontal_field_;
        if (!available) SetError(error, "ArmedPlayerBeing body-rotation path is unavailable");
        return available;
    }
    body_rotation_lookup_attempted_ = true;

    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_method = EnvFunction<GetMethodIdFn>(env, kGetMethodId);
    const auto get_field = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    if (!get_class || !get_method || !get_field) {
        SetError(error, "required JNI body-rotation lookup functions are unavailable");
        return false;
    }

    void* player_class = get_class(env, being_);
    if (!player_class || ClearException(env, error, "GetObjectClass(body player) failed")) {
        DeleteLocal(env, player_class);
        return false;
    }

    update_body_rotation_method_ =
        get_method(env, player_class, "UpdateBodyRotation", "(FZZ)V");
    current_head_vertical_field_ =
        get_field(env, player_class, "m_fCurrentHeadVertRotAngle", "F");
    current_head_horizontal_field_ =
        get_field(env, player_class, "m_fCurrentHeadHorzRotAngle", "F");
    current_spine_vertical_field_ =
        get_field(env, player_class, "m_fCurrentSpineVertRotAngle", "F");
    current_spine_horizontal_field_ =
        get_field(env, player_class, "m_fCurrentSpineHorzRotAngle", "F");
    const bool failed = ClearException(env, error, "ArmedPlayerBeing body-rotation lookup failed");
    DeleteLocal(env, player_class);
    if (failed || !update_body_rotation_method_ || !current_head_vertical_field_ ||
        !current_head_horizontal_field_ || !current_spine_vertical_field_ ||
        !current_spine_horizontal_field_) {
        update_body_rotation_method_ = nullptr;
        current_head_vertical_field_ = nullptr;
        current_head_horizontal_field_ = nullptr;
        current_spine_vertical_field_ = nullptr;
        current_spine_horizontal_field_ = nullptr;
        SetError(error, "ArmedPlayerBeing body-rotation lookup was incomplete");
        return false;
    }
    return true;
}

bool JavaPlayerBridge::Refresh(std::string* error) noexcept {
    void* env = Environment(error);
    if (!env || !EnsureSession(env, error)) return false;

    const auto get_static_object = EnvFunction<GetStaticObjectFieldFn>(env, kGetStaticObjectField);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field_id = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_object_field = EnvFunction<GetObjectFieldFn>(env, kGetObjectField);
    const auto is_same = EnvFunction<IsSameObjectFn>(env, kIsSameObject);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    const auto call_object = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    if (!get_static_object || !get_class || !get_field_id || !get_object_field || !is_same ||
        !call_int || !call_object) {
        SetError(error, "required JNI player discovery functions are unavailable");
        return false;
    }

    void* local_player = get_static_object(env, session_class_, session_local_player_field_);
    if (ClearException(env, error, "Session.sm_LocalPlayer read failed")) {
        DeleteLocal(env, local_player);
        ClearBeing(env);
        return false;
    }
    single_player_fallback_used_ = false;
    campaign_module_fallback_used_ = false;
    if (!local_player) {
        void* players = get_static_object(env, session_class_, session_players_field_);
        if (ClearException(env, error, "Session.sm_Players read failed") || !players) {
            DeleteLocal(env, players);
            ClearBeing(env);
            SetError(error, "local player is unavailable and the session player list is unavailable");
            return false;
        }

        const std::int32_t player_count = call_int(env, players, vector_size_method_, nullptr);
        if (ClearException(env, error, "Session.sm_Players size read failed")) {
            DeleteLocal(env, players);
            ClearBeing(env);
            return false;
        }
        if (player_count == 0) {
            DeleteLocal(env, players);
            if (TryResolveCampaignBeing(env, error)) return true;
            ClearBeing(env);
            return false;
        }
        if (player_count != 1) {
            DeleteLocal(env, players);
            ClearBeing(env);
            SetError(error, "local player is unavailable and the session player list is ambiguous");
            return false;
        }

        JValue args[1]{};
        args[0].i = 0;
        local_player = call_object(env, players, vector_get_method_, args);
        DeleteLocal(env, players);
        if (ClearException(env, error, "Session.sm_Players[0] read failed") || !local_player) {
            DeleteLocal(env, local_player);
            ClearBeing(env);
            SetError(error, "single-player session entry is unavailable");
            return false;
        }
        single_player_fallback_used_ = true;
    }

    if (!net_player_being_field_) {
        void* player_class = get_class(env, local_player);
        if (!player_class || ClearException(env, error, "GetObjectClass(local player) failed")) {
            DeleteLocal(env, player_class);
            DeleteLocal(env, local_player);
            return false;
        }
        net_player_being_field_ = get_field_id(env, player_class, "m_Being", "LBeing;");
        const bool failed = ClearException(env, error, "NetPlayer.m_Being lookup failed");
        DeleteLocal(env, player_class);
        if (failed || !net_player_being_field_) {
            DeleteLocal(env, local_player);
            net_player_being_field_ = nullptr;
            return false;
        }
    }

    void* local_being = get_object_field(env, local_player, net_player_being_field_);
    DeleteLocal(env, local_player);
    if (ClearException(env, error, "NetPlayer.m_Being read failed") || !local_being) {
        DeleteLocal(env, local_being);
        ClearBeing(env);
        SetError(error, "local player being is unavailable");
        return false;
    }

    const bool same = being_ && is_same(env, being_, local_being) != 0;
    if (!same && !ResolveBeingMethods(env, local_being, error)) {
        DeleteLocal(env, local_being);
        return false;
    }
    DeleteLocal(env, local_being);
    return being_ != nullptr;
}

bool JavaPlayerBridge::TryGetMeshElement(
    const std::int8_t bone, int& element, std::string* error) noexcept {
    element = -1;
    void* env = Environment(error);
    if (!env || !being_ || !get_mesh_element_method_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    const auto call = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    if (!call) {
        SetError(error, "JNI CallIntMethodA is unavailable");
        return false;
    }
    JValue args[1]{};
    args[0].b = bone;
    const std::int32_t result = call(env, being_, get_mesh_element_method_, args);
    if (ClearException(env, error, "GetMeshElemFromBoneID call failed") || result < 0) {
        SetError(error, "bone does not map to a mesh element");
        return false;
    }
    element = result;
    return true;
}

bool JavaPlayerBridge::TryGetMeshElementByName(
    const char* name, int& element, std::string* error) noexcept {
    element = -1;
    if (!name || !*name) {
        SetError(error, "mesh element name is empty");
        return false;
    }
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureElementVisibilityAccess(env, error)) return false;
    const auto new_string = EnvFunction<NewStringUtfFn>(env, kNewStringUtf);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    if (!new_string || !call_int) {
        SetError(error, "required JNI mesh-element name lookup functions are unavailable");
        return false;
    }
    void* java_name = new_string(env, name);
    if (ClearException(env, error, "NewStringUTF(element name) failed") || !java_name) {
        DeleteLocal(env, java_name);
        return false;
    }
    JValue args[1]{};
    args[0].l = java_name;
    const std::int32_t result = call_int(env, being_, get_element_id_method_, args);
    const bool failed = ClearException(env, error, "GetElementID call failed");
    DeleteLocal(env, java_name);
    if (failed || result < 0) {
        if (!failed && error) try { *error=std::string("named mesh element is unavailable: ")+name; } catch(...) {}
        return false;
    }
    element = result;
    return true;
}

bool JavaPlayerBridge::TryGetMeshElementHidden(
    const int element, bool& hidden, std::string* error) noexcept {
    hidden = false;
    if (element < 0) {
        SetError(error, "mesh element id is invalid");
        return false;
    }
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureElementVisibilityAccess(env, error)) return false;
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!call_boolean) {
        SetError(error, "JNI CallBooleanMethodA is unavailable");
        return false;
    }
    JValue args[1]{};
    args[0].i = element;
    hidden = call_boolean(env, being_, is_element_hidden_method_, args) != 0;
    return !ClearException(env, error, "IsElementHidden call failed");
}

bool JavaPlayerBridge::TrySetMeshElementHidden(
    const int element, const bool hidden, std::string* error) noexcept {
    if (element < 0) {
        SetError(error, "mesh element id is invalid");
        return false;
    }
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureElementVisibilityAccess(env, error)) return false;
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!call_boolean) {
        SetError(error, "JNI CallBooleanMethodA is unavailable");
        return false;
    }
    JValue args[1]{};
    args[0].i = element;
    const bool changed = call_boolean(
        env,
        being_,
        hidden ? hide_element_method_ : unhide_element_method_,
        args) != 0;
    if (ClearException(env, error, hidden ? "HideElement call failed" : "UnhideElement call failed")) {
        return false;
    }
    if (!changed) {
        bool current = false;
        if (!TryGetMeshElementHidden(element, current, error) || current != hidden) {
            SetError(error, hidden ? "HideElement did not hide the element" : "UnhideElement did not show the element");
            return false;
        }
    }
    return true;
}

bool JavaPlayerBridge::TryGetBoneJointPosition(
    const std::int8_t bone, JavaPlayerPosition& position, std::string* error) noexcept {
    position = {};
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureBoneReadAccess(env, error)) return false;

    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!new_object || !call_boolean) {
        SetError(error, "required JNI bone-read functions are unavailable");
        return false;
    }

    void* vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!vector || ClearException(env, error, "Vector construction for bone joint failed")) {
        DeleteLocal(env, vector);
        return false;
    }

    JValue args[2]{};
    args[0].b = bone;
    args[1].l = vector;
    const bool available = call_boolean(env, being_, get_bone_joint_method_, args) != 0;
    if (ClearException(env, error, "GetBoneJointPos call failed") || !available) {
        DeleteLocal(env, vector);
        if (!available) SetError(error, "bone joint position is unavailable");
        return false;
    }

    const bool read = ReadVector(env, vector, position, error);
    DeleteLocal(env, vector);
    return read;
}

bool JavaPlayerBridge::TryGetBoneDirection(
    const std::int8_t bone, JavaPlayerPosition& direction, std::string* error) noexcept {
    direction = {};
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureBoneReadAccess(env, error)) return false;

    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!new_object || !call_boolean) {
        SetError(error, "required JNI bone-read functions are unavailable");
        return false;
    }

    void* vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!vector || ClearException(env, error, "Vector construction for bone direction failed")) {
        DeleteLocal(env, vector);
        return false;
    }

    JValue args[2]{};
    args[0].b = bone;
    args[1].l = vector;
    const bool available = call_boolean(env, being_, get_bone_direction_method_, args) != 0;
    if (ClearException(env, error, "GetBoneDirVector call failed") || !available) {
        DeleteLocal(env, vector);
        if (!available) SetError(error, "bone direction is unavailable");
        return false;
    }

    const bool read = ReadVector(env, vector, direction, error);
    DeleteLocal(env, vector);
    return read;
}

bool JavaPlayerBridge::TryGetBonePerpendicular(
    const std::int8_t bone, JavaPlayerPosition& direction, std::string* error) noexcept {
    direction = {};
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureBoneReadAccess(env, error)) return false;

    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!new_object || !call_boolean) {
        SetError(error, "required JNI bone-read functions are unavailable");
        return false;
    }
    void* vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!vector || ClearException(env, error, "Vector construction for bone perpendicular failed")) {
        DeleteLocal(env, vector);
        return false;
    }
    JValue args[2]{};
    args[0].b = bone;
    args[1].l = vector;
    const bool available = call_boolean(env, being_, get_bone_perpendicular_method_, args) != 0;
    if (ClearException(env, error, "GetBonePerpVector call failed") || !available) {
        DeleteLocal(env, vector);
        if (!available) SetError(error, "bone perpendicular is unavailable");
        return false;
    }
    const bool read = ReadVector(env, vector, direction, error);
    DeleteLocal(env, vector);
    return read;
}

bool JavaPlayerBridge::TryGetElementWorldBasis(
    const int element, JavaPlayerPosition& position, JavaPlayerPosition& up,
    JavaPlayerPosition& forward, std::string* error) noexcept {
    return ReadObjectElementFrame(being_, element, position, up, forward, error);
}

bool JavaPlayerBridge::ReadObjectElementFrame(
    void* object,
    const int element,
    JavaPlayerPosition& position,
    JavaPlayerPosition& up,
    JavaPlayerPosition& forward,
    std::string* error,
    const bool require_rigid_source) noexcept {
    position = {};
    up = {};
    forward = {};
    if (element < 0) {
        SetError(error, "mesh element is invalid");
        return false;
    }
    void* const player=being_;
    void* const vm=vm_;
    const auto generation=being_generation_;
    const auto current=[&]() noexcept {return player&&being_==player&&vm_==vm&&being_generation_==generation;};
    void* env = Environment(error);
    if (!env || !current()) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureElementWorldReadAccess(env, error) || !current()) return false;

    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_boolean = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    if (!new_object || !call_boolean) {
        SetError(error, "required JNI element world-read functions are unavailable");
        return false;
    }
    void* vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (ClearException(env, error, "Vector construction for element frame failed") || !vector || !current()) {
        DeleteLocal(env, vector);
        return false;
    }

    const auto read_element_vector = [&](
                                         void* method,
                                         const char* call_error,
                                         const char* unavailable_error,
                                         JavaPlayerPosition& value) noexcept {
        if(!method||!current())return false;
        JValue args[2]{};
        args[0].i = element;
        args[1].l = vector;
        const bool available = call_boolean(env, object, method, args) != 0;
        if (ClearException(env, error, call_error) || !available) {
            if (!available) SetError(error, unavailable_error);
            return false;
        }
        return current()&&ReadVector(env, vector, value, error)&&current();
    };

    JavaPlayerPosition element_x_axis{};
    const bool read =
        read_element_vector(
            get_element_position_method_, "GetElementPos call failed",
            "element world position is unavailable", position) &&
        read_element_vector(
            get_element_left_method_, "GetElementLeftVector call failed",
            "element world X axis is unavailable", element_x_axis) &&
        read_element_vector(
            get_element_up_method_, "GetElementUpVector call failed",
            "element world up axis is unavailable", up);
    DeleteLocal(env, vector);
    if (!read) return false;

    if(require_rigid_source && !IsCoJLongGunSourceFrameRigid(
        {position.x,position.y,position.z},{element_x_axis.x,element_x_axis.y,element_x_axis.z},
        {up.x,up.y,up.z})) {
        position={};up={};forward={};
        SetError(error,"natural element world source is not rigid");
        return false;
    }

    // Exact ChromeEngine3 disassembly shows GetElementLeftVector transforms local
    // +X by the element world matrix. FromUpForwardPosElementWorld stores that same
    // +X row as up x forward, so rebuild forward from the paired X/up getters instead
    // of using GetElementForwardVector (whose shipped native handler writes the
    // vector but incorrectly returns false).
    const auto length = [](const JavaPlayerPosition value) noexcept {
        return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
    };
    const auto scale = [](const JavaPlayerPosition value, const float factor) noexcept {
        return JavaPlayerPosition{value.x * factor, value.y * factor, value.z * factor};
    };
    const auto dot = [](const JavaPlayerPosition left, const JavaPlayerPosition right) noexcept {
        return left.x * right.x + left.y * right.y + left.z * right.z;
    };
    const auto cross = [](const JavaPlayerPosition left, const JavaPlayerPosition right) noexcept {
        return JavaPlayerPosition{
            left.y * right.z - left.z * right.y,
            left.z * right.x - left.x * right.z,
            left.x * right.y - left.y * right.x,
        };
    };

    const float up_length = length(up);
    if (!std::isfinite(up_length) || up_length <= 1.0e-5F) {
        SetError(error, "element world up axis is degenerate");
        return false;
    }
    up = scale(up, 1.0F / up_length);
    element_x_axis = {
        element_x_axis.x - up.x * dot(element_x_axis, up),
        element_x_axis.y - up.y * dot(element_x_axis, up),
        element_x_axis.z - up.z * dot(element_x_axis, up),
    };
    const float x_length = length(element_x_axis);
    if (!std::isfinite(x_length) || x_length <= 1.0e-5F) {
        SetError(error, "element world X axis is degenerate");
        return false;
    }
    element_x_axis = scale(element_x_axis, 1.0F / x_length);
    forward = cross(element_x_axis, up);
    const float forward_length = length(forward);
    if (!std::isfinite(forward_length) || forward_length <= 1.0e-5F) {
        SetError(error, "element world forward axis is degenerate");
        return false;
    }
    forward = scale(forward, 1.0F / forward_length);
    return true;
}

bool JavaPlayerBridge::TrySetElementWorldBasis(
    const int element, const JavaPlayerPosition& up, const JavaPlayerPosition& forward,
    const JavaPlayerPosition& position, std::string* error) noexcept {
    return WriteObjectElementFrame(being_, element, up, forward, position, error);
}

bool JavaPlayerBridge::WriteObjectElementFrame(
    void* object,
    const int element,
    const JavaPlayerPosition& up,
    const JavaPlayerPosition& forward,
    const JavaPlayerPosition& position,
    std::string* error) noexcept {
    if (element < 0) {
        SetError(error, "mesh element is invalid");
        return false;
    }
    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureElementWorldBasisAccess(env, error)) return false;
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!new_object || !call_void) {
        SetError(error, "required JNI element world-basis functions are unavailable");
        return false;
    }

    void* up_vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    void* forward_vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    void* position_vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!up_vector || !forward_vector || !position_vector ||
        ClearException(env, error, "Vector construction for element world basis failed")) {
        DeleteLocal(env, up_vector);
        DeleteLocal(env, forward_vector);
        DeleteLocal(env, position_vector);
        return false;
    }
    if (!WriteVector(env, up_vector, up, error) ||
        !WriteVector(env, forward_vector, forward, error) ||
        !WriteVector(env, position_vector, position, error)) {
        DeleteLocal(env, up_vector);
        DeleteLocal(env, forward_vector);
        DeleteLocal(env, position_vector);
        return false;
    }

    JValue args[4]{};
    args[0].i = element;
    args[1].l = up_vector;
    args[2].l = forward_vector;
    args[3].l = position_vector;
    call_void(env, object, set_element_world_basis_method_, args);
    const bool failed = ClearException(env, error, "FromUpForwardPosElementWorld call failed");
    DeleteLocal(env, up_vector);
    DeleteLocal(env, forward_vector);
    DeleteLocal(env, position_vector);
    return !failed;
}

bool JavaPlayerBridge::TryRotateElementWithChildren(
    const int element,
    const JavaPlayerPosition& axis,
    const float angle_degrees,
    std::string* error) noexcept {
    if (element < 0 || !std::isfinite(axis.x) || !std::isfinite(axis.y) ||
        !std::isfinite(axis.z) || !std::isfinite(angle_degrees)) {
        SetError(error, "element rotation input is invalid");
        return false;
    }
    const float axis_length =
        std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (axis_length <= 1.0e-5F || std::fabs(angle_degrees) > 180.0001F) {
        SetError(error, "element rotation axis/angle is degenerate");
        return false;
    }

    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureElementRotationAccess(env, error)) return false;
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!new_object || !call_void) {
        SetError(error, "required JNI RotateElementWithChildren functions are unavailable");
        return false;
    }

    void* axis_vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!axis_vector ||
        ClearException(env, error, "Vector construction for RotateElementWithChildren failed")) {
        DeleteLocal(env, axis_vector);
        return false;
    }
    const JavaPlayerPosition normalized_axis{
        axis.x / axis_length,
        axis.y / axis_length,
        axis.z / axis_length,
    };
    if (!WriteVector(env, axis_vector, normalized_axis, error)) {
        DeleteLocal(env, axis_vector);
        return false;
    }

    JValue args[3]{};
    args[0].i = element;
    args[1].l = axis_vector;
    args[2].f = angle_degrees;
    call_void(env, being_, rotate_element_with_children_method_, args);
    const bool failed = ClearException(env, error, "RotateElementWithChildren call failed");
    DeleteLocal(env, axis_vector);
    return !failed;
}

bool JavaPlayerBridge::TryRotateBone(
    const std::int8_t bone,
    const JavaPlayerPosition& axis,
    const float angle_degrees,
    const bool update_hierarchy,
    std::string* error) noexcept {
    if (bone < 0 || !std::isfinite(axis.x) || !std::isfinite(axis.y) ||
        !std::isfinite(axis.z) || !std::isfinite(angle_degrees)) {
        SetError(error, "bone rotation input is invalid");
        return false;
    }
    const float axis_length =
        std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (axis_length <= 1.0e-5F || std::fabs(angle_degrees) > 180.0001F) {
        SetError(error, "bone rotation axis/angle is degenerate");
        return false;
    }

    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureBoneRotationAccess(env, error)) return false;
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!new_object || !call_void) {
        SetError(error, "required JNI BoneRotate functions are unavailable");
        return false;
    }

    void* axis_vector = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!axis_vector || ClearException(env, error, "Vector construction for BoneRotate failed")) {
        DeleteLocal(env, axis_vector);
        return false;
    }
    const JavaPlayerPosition normalized_axis{
        axis.x / axis_length,
        axis.y / axis_length,
        axis.z / axis_length,
    };
    if (!WriteVector(env, axis_vector, normalized_axis, error)) {
        DeleteLocal(env, axis_vector);
        return false;
    }

    JValue args[4]{};
    args[0].b = bone;
    args[1].l = axis_vector;
    args[2].f = angle_degrees;
    args[3].z = update_hierarchy ? 1 : 0;
    call_void(env, being_, bone_rotate_method_, args);
    const bool failed = ClearException(env, error, "BoneRotate call failed");
    DeleteLocal(env, axis_vector);
    return !failed;
}

bool JavaPlayerBridge::TryGetPosition(
    JavaPlayerPosition& position, std::string* error) noexcept {
    position = {};
    void* env = Environment(error);
    if (!env || !being_ || !get_position_vector_method_) {
        SetError(error, "player being is not resolved");
        return false;
    }

    const auto call = EnvFunction<CallObjectMethodAFn>(env, kCallObjectMethodA);
    const auto get_class = EnvFunction<GetObjectClassFn>(env, kGetObjectClass);
    const auto get_field_id = EnvFunction<GetFieldIdFn>(env, kGetFieldId);
    const auto get_float = EnvFunction<GetFloatFieldFn>(env, kGetFloatField);
    if (!call || !get_class || !get_field_id || !get_float) {
        SetError(error, "required JNI position functions are unavailable");
        return false;
    }

    void* vector = call(env, being_, get_position_vector_method_, nullptr);
    const bool position_failed=ClearException(env, error, "GetPositionVectorVolatile call failed");
    if (!vector || position_failed) {
        DeleteLocal(env, vector);
        return false;
    }

    if (!vector_x_field_ || !vector_y_field_ || !vector_z_field_) {
        void* vector_class = get_class(env, vector);
        if (!vector_class || ClearException(env, error, "GetObjectClass(Vector) failed")) {
            DeleteLocal(env, vector_class);
            DeleteLocal(env, vector);
            return false;
        }
        vector_x_field_ = get_field_id(env, vector_class, "fX", "F");
        vector_y_field_ = get_field_id(env, vector_class, "fY", "F");
        vector_z_field_ = get_field_id(env, vector_class, "fZ", "F");
        const bool failed = ClearException(env, error, "Vector fX/fY/fZ lookup failed");
        DeleteLocal(env, vector_class);
        if (failed || !vector_x_field_ || !vector_y_field_ || !vector_z_field_) {
            DeleteLocal(env, vector);
            return false;
        }
    }

    position.x = get_float(env, vector, vector_x_field_);
    position.y = get_float(env, vector, vector_y_field_);
    position.z = get_float(env, vector, vector_z_field_);
    const bool failed = ClearException(env, error, "Vector position read failed");
    DeleteLocal(env, vector);
    return !failed;
}

bool JavaPlayerBridge::TryObserveMovement(
    CoJMovementObservation& observation,
    std::string* error) noexcept {
    observation = {};
    if (!TryGetPosition(observation.position, error)) return false;

    void* env = Environment(error);
    if (!env || !being_ || !EnsureMovementObservationAccess(env, error)) return false;
    const auto call_float = EnvFunction<CallFloatMethodAFn>(env, kCallFloatMethodA);
    const auto call_bool = EnvFunction<CallBooleanMethodAFn>(env, kCallBooleanMethodA);
    const auto call_int = EnvFunction<CallIntMethodAFn>(env, kCallIntMethodA);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    const auto new_object = EnvFunction<NewObjectAFn>(env, kNewObjectA);
    if (!call_float || !call_bool || !call_int || !call_void || !new_object) {
        SetError(error, "required JNI movement observation functions are unavailable");
        return false;
    }

    void* wanted = new_object(env, vector_class_, vector_constructor_, nullptr);
    if (!wanted || ClearException(env, error, "Vector allocation for movement failed")) {
        DeleteLocal(env, wanted);
        return false;
    }
    JValue wanted_arg{};
    wanted_arg.l = wanted;
    call_void(env, being_, get_wanted_local_speed_method_, &wanted_arg);
    if (ClearException(env, error, "ODEWalk_GetWantedLocalSpeed call failed") ||
        !ReadVector(env, wanted, observation.wanted_local_speed, error)) {
        DeleteLocal(env, wanted);
        return false;
    }
    DeleteLocal(env, wanted);

    observation.game_time = call_float(env, being_, get_time_method_, nullptr);
    observation.game_time_delta = call_float(env, being_, get_time_delta_method_, nullptr);
    observation.forward_speed = call_float(env, being_, get_forward_speed_method_, nullptr);
    observation.side_speed = call_float(env, being_, get_side_speed_method_, nullptr);
    observation.current_vertical_speed =
        call_float(env, being_, get_current_vertical_speed_method_, nullptr);
    const float property_jump_height =
        call_float(env, being_, get_jump_height_method_, nullptr);
    observation.stair_height = call_float(env, being_, get_stair_height_method_, nullptr);
    observation.jump_height = property_jump_height - observation.stair_height;
    observation.speed_state = call_int(env, being_, get_speed_state_method_, nullptr);
    observation.ode_walk_state = call_int(env, being_, get_ode_walk_state_method_, nullptr);
    observation.run = call_bool(env, being_, get_run_method_, nullptr) != 0;
    observation.can_run = call_bool(env, being_, can_run_method_, nullptr) != 0;
    observation.can_jump = call_bool(env, being_, can_jump_method_, nullptr) != 0;
    observation.jumping = call_bool(env, being_, is_jumping_method_, nullptr) != 0;
    if (ClearException(env, error, "movement observation call failed")) return false;

    const float values[]{
        observation.position.x,
        observation.position.y,
        observation.position.z,
        observation.wanted_local_speed.x,
        observation.wanted_local_speed.y,
        observation.wanted_local_speed.z,
        observation.game_time,
        observation.game_time_delta,
        observation.forward_speed,
        observation.side_speed,
        observation.current_vertical_speed,
        observation.jump_height,
        observation.stair_height,
    };
    if (!std::all_of(std::begin(values), std::end(values), [](const float value) {
            return std::isfinite(value);
        })) {
        SetError(error, "movement observation contained non-finite values");
        return false;
    }
    if (error) error->clear();
    return true;
}

bool JavaPlayerBridge::TryGetMovementClock(
    float& game_time,
    float& game_time_delta,
    std::string* error) noexcept {
    game_time = 0.0F;
    game_time_delta = 0.0F;
    void* env = Environment(error);
    if (!env || !being_ || !EnsureMovementObservationAccess(env, error)) return false;
    const auto call_float = EnvFunction<CallFloatMethodAFn>(env, kCallFloatMethodA);
    if (!call_float) {
        SetError(error, "JNI CallFloatMethodA is unavailable");
        return false;
    }
    game_time = call_float(env, being_, get_time_method_, nullptr);
    game_time_delta = call_float(env, being_, get_time_delta_method_, nullptr);
    if (ClearException(env, error, "movement clock call failed") ||
        !std::isfinite(game_time) || !std::isfinite(game_time_delta)) {
        SetError(error, "movement clock contained non-finite values");
        return false;
    }
    if (error) error->clear();
    return true;
}

bool JavaPlayerBridge::TrySetPosition(
    const JavaPlayerPosition& position, std::string* error) noexcept {
    void* env = Environment(error);
    if (!env || !being_ || !set_position_method_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    const auto call = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!call) {
        SetError(error, "JNI CallVoidMethodA is unavailable");
        return false;
    }
    JValue args[3]{};
    args[0].f = position.x;
    args[1].f = position.y;
    args[2].f = position.z;
    call(env, being_, set_position_method_, args);
    return !ClearException(env, error, "SetPosition(FFF) call failed");
}

bool JavaPlayerBridge::TryApplyUpperBodyTracking(
    const float head_horizontal_offset_degrees,
    const float spine_horizontal_offset_degrees,
    const float head_vertical_offset_degrees,
    std::string* error) noexcept {
    if (!std::isfinite(head_horizontal_offset_degrees) ||
        !std::isfinite(spine_horizontal_offset_degrees) ||
        !std::isfinite(head_vertical_offset_degrees)) {
        SetError(error, "upper-body tracking offsets are not finite");
        return false;
    }

    void* env = Environment(error);
    if (!env || !being_) {
        SetError(error, "player being is not resolved");
        return false;
    }
    if (!EnsureBodyRotationAccess(env, error)) return false;

    const auto get_float = EnvFunction<GetFloatFieldFn>(env, kGetFloatField);
    const auto set_float = EnvFunction<SetFloatFieldFn>(env, kSetFloatField);
    const auto call_void = EnvFunction<CallVoidMethodAFn>(env, kCallVoidMethodA);
    if (!get_float || !set_float || !call_void) {
        SetError(error, "required JNI body-rotation functions are unavailable");
        return false;
    }

    const float original_head_vertical =
        get_float(env, being_, current_head_vertical_field_);
    const float original_head_horizontal =
        get_float(env, being_, current_head_horizontal_field_);
    const float original_spine_vertical =
        get_float(env, being_, current_spine_vertical_field_);
    const float original_spine_horizontal =
        get_float(env, being_, current_spine_horizontal_field_);
    if (ClearException(env, error, "ArmedPlayerBeing rotation-state read failed") ||
        !std::isfinite(original_head_vertical) || !std::isfinite(original_head_horizontal) ||
        !std::isfinite(original_spine_vertical) || !std::isfinite(original_spine_horizontal)) {
        SetError(error, "ArmedPlayerBeing rotation state is invalid");
        return false;
    }

    set_float(
        env, being_, current_head_vertical_field_,
        original_head_vertical + head_vertical_offset_degrees);
    set_float(
        env, being_, current_head_horizontal_field_,
        original_head_horizontal + head_horizontal_offset_degrees);
    set_float(
        env, being_, current_spine_horizontal_field_,
        original_spine_horizontal + spine_horizontal_offset_degrees);
    if (ClearException(env, error, "ArmedPlayerBeing VR rotation-state write failed")) {
        set_float(env, being_, current_head_vertical_field_, original_head_vertical);
        set_float(env, being_, current_head_horizontal_field_, original_head_horizontal);
        set_float(env, being_, current_spine_vertical_field_, original_spine_vertical);
        set_float(env, being_, current_spine_horizontal_field_, original_spine_horizontal);
        (void)ClearException(env, nullptr, "ArmedPlayerBeing rotation-state rollback failed");
        return false;
    }

    // UpdateBodyRotation(dt, forceRemoteMode, recomputeAngles). Passing the
    // final flag as false is the key contract recovered from shipped bytecode:
    // it rebuilds the animated element chain from the current fields without
    // recomputing them from mouse/weapon look. The fields are restored
    // immediately afterwards, so the VR overlay does not become game state.
    JValue args[3]{};
    args[0].f = 0.0F;
    args[1].z = 0;
    args[2].z = 0;
    call_void(env, being_, update_body_rotation_method_, args);
    const bool update_failed =
        ClearException(env, error, "ArmedPlayerBeing.UpdateBodyRotation VR overlay failed");

    set_float(env, being_, current_head_vertical_field_, original_head_vertical);
    set_float(env, being_, current_head_horizontal_field_, original_head_horizontal);
    set_float(env, being_, current_spine_vertical_field_, original_spine_vertical);
    set_float(env, being_, current_spine_horizontal_field_, original_spine_horizontal);
    const bool restore_failed =
        ClearException(env, error, "ArmedPlayerBeing rotation-state restore failed");
    return !update_failed && !restore_failed;
}

namespace {
// All references in this read are local to one synchronous game-thread call.
// Do not cache jobject values or use numeric pointer equality as JNI identity.
struct DuelJniRead {
    void* env;
    std::array<void*,16> refs{};
    std::size_t count=0;
    void* module=nullptr;
    void* duel=nullptr;
    void* controller=nullptr;
    void* player_class=nullptr;
    int state=-1;
    std::uint32_t action_identity=0;
    explicit DuelJniRead(void* environment) noexcept:env(environment){}
    ~DuelJniRead(){while(count)DeleteLocal(env,refs[--count]);}
    void* Keep(void* ref) noexcept {
        if(!ref)return nullptr;
        if(count==refs.size()){DeleteLocal(env,ref);return nullptr;}
        refs[count++]=ref;return ref;
    }
};

bool ClearDuelException(void* env,std::string* error) noexcept {
    const auto occurred=EnvFunction<ExceptionOccurredFn>(env,kExceptionOccurred);
    const auto clear=EnvFunction<ExceptionClearFn>(env,kExceptionClear);
    void* exception=occurred(env);if(!exception)return false;
    clear(env);DeleteLocal(env,exception);
    SetError(error,"duel owner observation failed");return true;
}

bool ReadDuelOwner(void* env,void* player,DuelJniRead& read,std::string* error) noexcept {
    const auto find=EnvFunction<FindClassFn>(env,kFindClass);
    const auto get_class=EnvFunction<GetObjectClassFn>(env,kGetObjectClass);
    const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto static_field=EnvFunction<GetStaticFieldIdFn>(env,kGetStaticFieldId);
    const auto object=EnvFunction<GetObjectFieldFn>(env,kGetObjectField);
    const auto static_object=EnvFunction<GetStaticObjectFieldFn>(env,kGetStaticObjectField);
    const auto integer=EnvFunction<GetIntFieldFn>(env,kGetIntField);
    const auto same=EnvFunction<IsSameObjectFn>(env,kIsSameObject);
    const auto instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto call_int=EnvFunction<CallIntMethodAFn>(env,kCallIntMethodA);
    if(!player||!find||!get_class||!field||!static_field||!object||!static_object||
        !integer||!same||!instance||!method||!call_int||
        !EnvFunction<DeleteLocalRefFn>(env,kDeleteLocalRef)||
        !EnvFunction<ExceptionOccurredFn>(env,kExceptionOccurred)||
        !EnvFunction<ExceptionClearFn>(env,kExceptionClear)) {
        SetError(error,"duel observation JNI boundary is unavailable");return false;
    }
    const auto clean=[&](){return !ClearDuelException(env,error);};
    if(!clean())return false;
    const auto klass=[&](const char* name)->void*{
        void* result=read.Keep(find(env,name));return clean()?result:nullptr;
    };
    void* game_class=klass("LawmanGame");if(!game_class)return false;
    void* single_class=klass("LawmanModuleSingle");if(!single_class)return false;
    void* armed_class=klass("ArmedPlayerBeing");if(!armed_class)return false;
    const bool armed=instance(env,player,armed_class)!=0;if(!clean()||!armed)return false;
    void* active=static_field(env,game_class,"sm_cActiveGameModule","LLawmanModule;");
    if(!clean()||!active)return false;
    read.module=read.Keep(static_object(env,game_class,active));
    if(!clean()||!read.module)return false;
    const bool single=instance(env,read.module,single_class)!=0;if(!clean()||!single)return false;
    read.player_class=read.Keep(get_class(env,player));if(!clean()||!read.player_class)return false;
    void* player_module_field=field(env,read.player_class,"m_Module","LLawmanModule;");
    if(!clean()||!player_module_field)return false;
    void* player_module=read.Keep(object(env,player,player_module_field));if(!clean()||!player_module)return false;
    const bool owned_module=same(env,read.module,player_module)!=0;if(!clean()||!owned_module)return false;
    void* duel_field=field(env,single_class,"m_cDuel","LDuel;");if(!clean()||!duel_field)return false;
    read.duel=read.Keep(object(env,read.module,duel_field));if(!clean()||!read.duel)return false;
    void* duel_class=klass("Duel");if(!duel_class)return false;
    const bool typed_duel=instance(env,read.duel,duel_class)!=0;if(!clean()||!typed_duel)return false;
    void* state_field=field(env,duel_class,"m_iState","I");if(!clean()||!state_field)return false;
    read.state=integer(env,read.duel,state_field);if(!clean()||read.state < -1||read.state>3)return false;
    if(read.state==-1)return true;
    void* player_field=field(env,duel_class,"m_cPlayer","LBeing;");if(!clean()||!player_field)return false;
    void* duel_player=read.Keep(object(env,read.duel,player_field));if(!clean()||!duel_player)return false;
    const bool owned_player=same(env,duel_player,player)!=0;if(!clean()||!owned_player)return false;
    void* module_field=field(env,duel_class,"m_cModule","LLawmanModule;");if(!clean()||!module_field)return false;
    void* duel_module=read.Keep(object(env,read.duel,module_field));if(!clean()||!duel_module)return false;
    const bool owned_duel=same(env,duel_module,read.module)!=0;if(!clean()||!owned_duel)return false;
    void* action_field=field(env,duel_class,"m_cAction","Lact_Duel;");if(!clean()||!action_field)return false;
    void* action=read.Keep(object(env,read.duel,action_field));if(!clean()||!action)return false;
    void* action_class=read.Keep(get_class(env,action));if(!clean()||!action_class)return false;
    void* id_method=method(env,action_class,"GetThisID","()I");if(!clean()||!id_method)return false;
    read.action_identity=static_cast<std::uint32_t>(call_int(env,action,id_method,nullptr));
    if(!clean()||!read.action_identity||read.action_identity==0xffffffffU)return false;
    void* controller_field=static_field(env,game_class,"sm_cInputController","LGameInputController;");
    if(!clean()||!controller_field)return false;
    read.controller=read.Keep(static_object(env,game_class,controller_field));
    return clean()&&read.controller;
}
} // namespace

bool JavaPlayerBridge::TryObserveDuel(bool& duel_active,std::string* error) noexcept {
    duel_active=false;
    void* env=Environment(error);DuelJniRead read(env);
    if(!env||!ReadDuelOwner(env,being_,read,error)) {duel_input_state_.Invalidate();return false;}
    duel_active=read.state>=0;
    if(!duel_active)duel_input_state_.Invalidate();
    SetError(error,"");return true;
}

bool JavaPlayerBridge::TryApplyDuelInput(const runtime::GameplayInputState& input,
    const std::uint64_t monotonic_us,const runtime::Pose& right_aim,
    const std::uint64_t pose_sequence,std::string* error,CoJDuelTutorialSample* tutorial) noexcept {
    if(tutorial)*tutorial={};
    if(!input.active||!input.turn_available||input.weapon_radial){duel_input_state_.Invalidate();return true;}
    void* env=Environment(error);DuelJniRead read(env);
    const auto fail=[&](){duel_input_state_.Invalidate();if(tutorial)*tutorial={};return false;};
    if(!env||!ReadDuelOwner(env,being_,read,error))return fail();
    if(read.state<1){duel_input_state_.Invalidate();return true;}
    const auto find=EnvFunction<FindClassFn>(env,kFindClass);
    const auto instance=EnvFunction<IsInstanceOfFn>(env,kIsInstanceOf);
    const auto field=EnvFunction<GetFieldIdFn>(env,kGetFieldId);
    const auto real=EnvFunction<GetFloatFieldFn>(env,kGetFloatField);
    const auto method=EnvFunction<GetMethodIdFn>(env,kGetMethodId);
    const auto call_float=EnvFunction<CallFloatMethodAFn>(env,kCallFloatMethodA);
    const auto call_bool=EnvFunction<CallBooleanMethodAFn>(env,kCallBooleanMethodA);
    const auto call_void=EnvFunction<CallVoidMethodAFn>(env,kCallVoidMethodA);
    if(!real||!call_float||!call_bool||!call_void)return fail();
    const auto clean=[&](){return !ClearException(env,error,"duel input JNI boundary failed");};
    void* controller_class=read.Keep(find(env,"GameInputController"));if(!clean()||!controller_class)return fail();
    const bool typed=instance(env,read.controller,controller_class)!=0;if(!clean()||!typed)return fail();
    void* allowed=method(env,controller_class,"CanProcessInputs","()Z");if(!clean()||!allowed)return fail();
    const bool can_process=call_bool(env,read.controller,allowed,nullptr)!=0;if(!clean())return fail();
    if(!can_process){duel_input_state_.Invalidate();return true;}
    void* native_clock=method(env,read.player_class,"GetTime","()F");if(!clean()||!native_clock)return fail();
    const float game_time=call_float(env,being_,native_clock,nullptr);if(!clean())return fail();
    CoJDuelPadParameters pad;
    const char* names[]{"fPadSensX","fPadSensY","fPadSpeedXTresh","fPadSpeedYTresh"};
    float* destinations[]{&pad.sensitivity_x,&pad.sensitivity_y,&pad.threshold_x,&pad.threshold_y};
    for(int i=0;i<4;++i){
        void* id=field(env,controller_class,names[i],"F");if(!clean()||!id)return fail();
        *destinations[i]=real(env,read.controller,id);if(!clean())return fail();
    }
    void* mouse=method(env,controller_class,"OnInputMouseAxis","(IF)V");if(!clean()||!mouse)return fail();
    CoJDuelDrawParameters draw;
    void* hands=method(env,read.player_class,"HasSomethingInHands","()Z");if(!clean()||!hands)return fail();
    draw.hands_empty=call_bool(env,being_,hands,nullptr)==0;if(!clean())return fail();
    if(draw.hands_empty&&input.turn.y<0) {
        const auto static_method=EnvFunction<GetStaticMethodIdFn>(env,kGetStaticMethodId);
        const auto static_field=EnvFunction<GetStaticFieldIdFn>(env,kGetStaticFieldId);
        // Stable JNI 1.4 ABI: CallStaticFloatMethodA / GetStaticFloatField.
        const auto static_float=EnvFunction<CallFloatMethodAFn>(env,137);
        const auto static_real=EnvFunction<GetFloatFieldFn>(env,152);
        if(!static_method||!static_field||!static_float||!static_real)return fail();
        void* settings=read.Keep(find(env,"InputSettings"));if(!clean()||!settings)return fail();
        void* game_object=read.Keep(find(env,"GameObject"));if(!clean()||!game_object)return fail();
        void* ratio=static_method(env,settings,"GetMouseSensitivity","()F");if(!clean()||!ratio)return fail();
        draw.input_sensitivity=static_float(env,settings,ratio,nullptr);if(!clean())return fail();
        void* sensitivity=static_method(env,game_object,"GetMouseSensitivityY","()F");
        if(!clean()||!sensitivity)return fail();
        draw.mouse_sensitivity_y=static_float(env,game_object,sensitivity,nullptr);if(!clean())return fail();
        void* threshold=static_field(env,read.player_class,"s_fDuelMouseMinVertVel","F");
        if(!clean()||!threshold)return fail();
        draw.minimum_displacement=static_real(env,read.player_class,threshold);if(!clean())return fail();
        void* delta=method(env,read.player_class,"GetTimeDelta","()F");if(!clean()||!delta)return fail();
        const float game_delta=call_float(env,being_,delta,nullptr);if(!clean())return fail();
        void* real_delta=method(env,read.player_class,"GetRealDT","(F)F");if(!clean()||!real_delta)return fail();
        JValue delta_args[1]{};delta_args[0].f=game_delta;
        draw.real_dt=call_float(env,being_,real_delta,delta_args);if(!clean())return fail();
    }
    if(tutorial){
        tutorial->owner_known=true;tutorial->can_process_inputs=can_process;
        tutorial->native_phase=read.state;tutorial->hands_empty=draw.hands_empty;
        tutorial->owner={being_generation_,read.action_identity,game_time};
        tutorial->raw=input;tutorial->right_aim=right_aim;
        tutorial->pose_sequence=pose_sequence;tutorial->monotonic_us=monotonic_us;
    }
    const auto axes=duel_input_state_.UpdatePhysical(input,
        {being_generation_,read.action_identity,game_time},pad,monotonic_us,draw,right_aim,pose_sequence);
    if(!axes.dispatch){SetError(error,"");return true;}
    // Consume the clock fence before the first call. Partial failure is never
    // replayed; the original native method owns inversion/permissions/timing.
    for(int axis=0;axis<2;++axis){
        const float value=axis==0?axes.x:axes.y;if(value==0)continue;
        JValue args[2]{};args[0].i=axis;args[1].f=value;
        call_void(env,read.controller,mouse,args);if(!clean())return fail();
    }
    if(tutorial)tutorial->delivered_axes=axes;
    SetError(error,"");return true;
}

bool JavaPlayerBridge::IsDuelTutorialOwnerCurrent(const CoJDuelTutorialSample& tutorial) noexcept {
    if(!tutorial.owner_known||tutorial.owner.player_generation!=being_generation_||!being_)return false;
    void* env=Environment(nullptr);DuelJniRead read(env);
    return env&&ReadDuelOwner(env,being_,read,nullptr)&&
        tutorial.owner.player_generation==being_generation_&&read.action_identity==tutorial.owner.action_identity&&
        read.state==tutorial.native_phase;
}

} // namespace cojvr::games::call_of_juarez
