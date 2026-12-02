#include "backends/openvr/stereo_presenter.hpp"
#include "backends/openvr/reticle_pixels.hpp"

#include "backends/d3d9/content_hash.hpp"
#include "backends/openvr/d3d11_compositor.hpp"
#include "backends/openvr/hud_text_overlay.hpp"
#include "backends/openvr/subtitle_eye_capture.hpp"
#include "backends/openvr/d3d11_session.hpp"
#include "backends/openvr/d3d9_shared_texture_bridge.hpp"
#include "backends/openvr/presentation_cadence.hpp"
#include "backends/openvr/fixed_output_bank.hpp"
#include "backends/openvr/fixed_output_frame_mailbox.hpp"
#include "runtime/hmd_frame_pacing.hpp"
#include "runtime/ui_pointer_ownership.hpp"
#include "runtime/openvr_runtime.hpp"
#include "runtime/gameplay_utility.hpp"
#include "runtime/reload_haptics.hpp"
#include "runtime/bow_draw_haptics.hpp"
#include "runtime/vr_math.hpp"
#include "backends/openvr/flat_menu_composition.hpp"
#include "backends/openvr/spatial_image_processor.hpp"
#include "backends/openvr/neural_presenter.hpp"
#include "runtime/neural_status.hpp"
#include "runtime/graphics_settings.hpp"

#include <d3d11.h>
#include <d3d9.h>
#include <openvr.h>
#include <wrl/client.h>

#include <atomic>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace cojvr::backends::openvr {
namespace {

using Microsoft::WRL::ComPtr;

double MillisecondsBetween(
    const std::chrono::steady_clock::time_point begin,
    const std::chrono::steady_clock::time_point end) noexcept {
    return std::chrono::duration<double, std::milli>(end - begin).count();
}

bool ShouldLogSequence(const std::uint64_t sequence) noexcept {
    return sequence > 0 && (sequence <= 8 || (sequence % 90) == 0);
}

const char* LifecycleName(const runtime::OpenVrLifecycleState state) noexcept {
    switch (state) {
    case runtime::OpenVrLifecycleState::idle: return "idle";
    case runtime::OpenVrLifecycleState::initializing: return "initializing";
    case runtime::OpenVrLifecycleState::ready: return "ready";
    case runtime::OpenVrLifecycleState::shutdown_requested: return "shutdown_requested";
    case runtime::OpenVrLifecycleState::shutdown_complete: return "shutdown_complete";
    case runtime::OpenVrLifecycleState::failed: return "failed";
    }
    return "unknown";
}

bool SameRuntimeState(
    const runtime::OpenVrRuntimeState& left,
    const runtime::OpenVrRuntimeState& right) noexcept {
    return left.lifecycle == right.lifecycle &&
        left.initialized == right.initialized &&
        left.connected == right.connected &&
        left.focused == right.focused &&
        left.tracking_valid == right.tracking_valid &&
        left.presenting == right.presenting &&
        left.shutdown_requested == right.shutdown_requested;
}

double PoseAgeMilliseconds(const std::chrono::steady_clock::time_point capture_time) noexcept {
    if (capture_time == std::chrono::steady_clock::time_point{}) return 0.0;
    return MillisecondsBetween(capture_time, std::chrono::steady_clock::now());
}

std::uint32_t FrameWidth(const d3d9::StereoCpuFrame& frame) noexcept {
    return frame.transport == d3d9::StereoFrameTransport::d3d9ex_shared_texture
        ? frame.shared_eyes[0].width
        : frame.eyes[0].width;
}

std::uint32_t FrameHeight(const d3d9::StereoCpuFrame& frame) noexcept {
    return frame.transport == d3d9::StereoFrameTransport::d3d9ex_shared_texture
        ? frame.shared_eyes[0].height
        : frame.eyes[0].height;
}

DXGI_FORMAT FrameDxgiFormat(const d3d9::StereoCpuFrame& frame) noexcept {
    if (frame.transport != d3d9::StereoFrameTransport::d3d9ex_shared_texture) {
        return DXGI_FORMAT_B8G8R8A8_UNORM;
    }
    switch (static_cast<D3DFORMAT>(frame.shared_eyes[0].d3d_format)) {
    case D3DFMT_A8R8G8B8: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case D3DFMT_X8R8G8B8: return DXGI_FORMAT_B8G8R8X8_UNORM;
    default: return DXGI_FORMAT_UNKNOWN;
    }
}

const std::uint8_t* CpuEyeData(const d3d9::CpuEyeFrame& eye) noexcept {
    return eye.borrowed_pixels ? eye.borrowed_pixels : eye.pixels.data();
}

} // namespace

struct OpenVrStereoPresenter::Impl {
    d3d9::FrameMailbox mailbox;
    runtime::GameplayUiFeedbackContextMailbox feedback_context;
    std::atomic<std::uint64_t> reload_feedback_owner{0};
    std::atomic<std::uint64_t> tutorial_owner{0};
    std::atomic<std::uint64_t> bow_feedback_owner{0};
    std::array<std::atomic<std::uint64_t>,2> flourish_feedback_owners{};
    std::thread worker;
    std::atomic_bool stop_requested{false};
    std::atomic_bool running{false};
    std::atomic_bool input_ready{false};
    std::atomic<float> display_frequency_hz{0.0F};

    mutable std::mutex init_mutex;
    std::condition_variable init_cv;
    std::atomic_bool init_done{false};
    bool init_ok = false;
    std::array<runtime::EyeView, 2> eyes{};
    HudTextCompositor hud_text_compositor;
    runtime::SubtitleDiagnosticBudget subtitle_diagnostic_budget;
    std::atomic_uint64_t settings_context{0};
    bool latest_settings_capture=true;
    std::uint64_t latest_ui_context_token=0;

    mutable std::mutex tracking_mutex;
    runtime::Pose latest_pose{};
    runtime::Pose latest_left_controller{};
    runtime::Pose latest_right_controller{};
    runtime::Pose latest_left_aim{};
    runtime::Pose latest_right_aim{};
    runtime::FingerTrackingState latest_left_fingers{};
    runtime::FingerTrackingState latest_right_fingers{};
    bool latest_left_handgrip_active = false;
    bool latest_right_handgrip_active = false;
    bool latest_left_aim_active = false;
    bool latest_right_aim_active = false;
    runtime::GameplayInputState latest_gameplay{};
    std::uint64_t gameplay_context_generation = 0;
    bool gameplay_context_active = false;
    std::uint64_t pose_sequence = 0;
    bool recenter_pending = false;
    runtime::AuxiliaryObjectivesPending objectives_pending{};
    runtime::AuxiliaryButtonGesture create_gesture{};
    bool latest_ui_select_left = false;
    bool latest_ui_select_right = false;
    bool ui_select_left_pressed_pending = false;
    bool ui_select_right_pressed_pending = false;
    bool latest_ui_accept = false;
    bool latest_ui_back = false;
    bool latest_ui_actions_allowed = false;
    bool ui_accept_pressed_pending = false;
    bool ui_back_pressed_pending = false;
    bool pause_pressed_pending = false;

    mutable std::mutex error_mutex;
    std::string error;

    std::atomic_uint64_t pose_updates{0};
    std::atomic_uint64_t frames_uploaded{0};
    std::atomic_uint64_t new_frame_submissions{0};
    std::atomic_uint64_t repeated_frame_submissions{0};
    std::atomic_uint64_t rejected_frames{0};
    std::atomic_uint64_t submit_failures{0};
    std::atomic_uint64_t shared_frames_copied{0};
    std::atomic_uint64_t shared_resources_opened{0};
    std::atomic_uint64_t shared_copy_fences_completed{0};
    std::atomic_uint64_t shared_open_failures{0};
    std::atomic_uint64_t shared_copy_failures{0};
    std::atomic_uint64_t shared_pending_copy_fences{0};
    std::atomic_uint64_t shared_pending_copy_fences_peak{0};
    std::atomic_bool shutdown_complete{false};

    std::string action_manifest_path;
    PresenterLogCallback log_callback = nullptr;
    void* log_context = nullptr;
    FlatUiPointerCallback flat_ui_callback = nullptr;
    void* flat_ui_context = nullptr;
    FixedOutputConfiguration fixed_configuration{};
    std::atomic_bool fixed_policy_enabled{false};
    std::atomic_bool fixed_native_failed{false};
    FixedOutputFrameAuthority fixed_frame_authority;
    FixedOutputFrameMailbox fixed_frame_mailbox;
    FixedOutputBank* fixed_outputs = nullptr; // Process-lifetime root; never delete.
    mutable std::mutex fixed_mutex;
    FixedOutputReadiness fixed_readiness{};
    bool fixed_theater_capture_initialized = false;

    void SnapshotFixedOutputs() noexcept {
        if (!fixed_outputs) return;
        std::lock_guard lock(fixed_mutex);
        fixed_readiness = fixed_outputs->Readiness();
        fixed_readiness.theater_capture_initialized = fixed_theater_capture_initialized;
    }

    void Log(const std::string_view line) const noexcept {
        if (log_callback) log_callback(log_context, line);
    }

    void SetError(std::string value) noexcept {
        try {
            std::lock_guard lock(error_mutex);
            error = std::move(value);
        } catch (...) {
        }
    }

    bool PublishFlatUiPointer(const FlatUiPointerSample& sample) const noexcept {
        if (!flat_ui_callback) return true;
        try {
            return flat_ui_callback(flat_ui_context, sample);
        } catch (...) {
            return false;
        }
    }

    void LogPresentationState(
        const runtime::OpenVrPresentationState& state,
        const std::string_view phase) const noexcept {
        std::ostringstream line;
        line << "openvr_scene_state: phase=" << phase
             << ";process_id=" << state.process_id
             << ";scene_focus_process_id=" << state.scene_focus_process_id
             << ";can_render_scene=" << (state.can_render_scene ? "true" : "false")
             << ";input_available=" << (state.input_available ? "true" : "false")
             << ";dashboard_visible=" << (state.dashboard_visible ? "true" : "false")
             << ";should_pause=" << (state.should_pause ? "true" : "false")
             << ";should_reduce_rendering_work="
             << (state.should_reduce_rendering_work ? "true" : "false");
        Log(line.str());
    }

    void LogPresentationState(
        runtime::OpenVrRuntime& runtime,
        const std::string_view phase) const noexcept {
        runtime::OpenVrPresentationState state{};
        if (!runtime.ReadPresentationState(state)) return;
        LogPresentationState(state, phase);
    }

    void LogRuntimeState(
        const runtime::OpenVrRuntimeState& state,
        const std::string_view phase) const noexcept {
        try {
            std::ostringstream line;
            line << "openvr_runtime_state: phase=" << phase
                 << ";lifecycle=" << LifecycleName(state.lifecycle)
                 << ";initialized=" << (state.initialized ? "true" : "false")
                 << ";connected=" << (state.connected ? "true" : "false")
                 << ";focused=" << (state.focused ? "true" : "false")
                 << ";tracking_valid=" << (state.tracking_valid ? "true" : "false")
                 << ";presenting=" << (state.presenting ? "true" : "false")
                 << ";shutdown_requested="
                 << (state.shutdown_requested ? "true" : "false");
            Log(line.str());
        } catch (...) {
        }
    }

    void SignalInitialization(const bool ok) noexcept {
        try {
            std::lock_guard lock(init_mutex);
            init_ok = ok;
            init_done.store(true, std::memory_order_release);
            init_cv.notify_all();
        } catch (...) {
        }
    }

    bool EnsureTextures(
        D3D11SessionBridge& d3d11,
        const d3d9::StereoCpuFrame& frame,
        std::array<ComPtr<ID3D11Texture2D>, 2>& textures,
        std::uint32_t& texture_width,
        std::uint32_t& texture_height,
        DXGI_FORMAT& texture_format) noexcept {
        const auto& left = frame.eyes[0];
        const auto& right = frame.eyes[1];
        const bool shared =
            frame.transport == d3d9::StereoFrameTransport::d3d9ex_shared_texture;
        if (shared) {
            const auto& shared_left = frame.shared_eyes[0];
            const auto& shared_right = frame.shared_eyes[1];
            if (shared_left.shared_handle == 0 || shared_right.shared_handle == 0 ||
                shared_left.width == 0 || shared_left.height == 0 ||
                shared_left.width != shared_right.width ||
                shared_left.height != shared_right.height ||
                shared_left.d3d_format != shared_right.d3d_format) {
                SetError("presenter rejected inconsistent D3D9Ex shared stereo frame layout");
                return false;
            }
        } else {
            if (left.width == 0 || left.height == 0 ||
                left.width != right.width || left.height != right.height ||
                left.stride < left.width * 4U || right.stride < right.width * 4U ||
                left.format != d3d9::CpuPixelFormat::bgrx8_unorm ||
                right.format != d3d9::CpuPixelFormat::bgrx8_unorm) {
                SetError("presenter rejected inconsistent stereo CPU frame layout");
                return false;
            }
        }
        const bool flat_theater =
            frame.presentation_mode == d3d9::FramePresentationMode::flat_theater;
        if (shared && flat_theater) {
            SetError("flat theater currently requires the CPU composition fallback");
            return false;
        }
        const std::uint32_t source_width = FrameWidth(frame);
        const std::uint32_t source_height = FrameHeight(frame);
        std::uint32_t desired_width = source_width;
        std::uint32_t desired_height = source_height;
        if (flat_theater) {
            // Angular presentation never participates in the allocation key.
            const bool geometry_ok = runtime::ComputeFlatTheaterTextureExtent(
                eyes, source_width, source_height, desired_width, desired_height);
            if (!geometry_ok) {
                SetError("presenter rejected invalid flat-theater eye geometry");
                return false;
            }
        }
        if (desired_width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
            desired_height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION) {
            SetError("presenter eye texture exceeds the D3D11 extent limit");
            return false;
        }
        const DXGI_FORMAT desired_format = FrameDxgiFormat(frame);
        if (desired_format == DXGI_FORMAT_UNKNOWN) {
            SetError("presenter rejected unsupported D3D9Ex shared texture format");
            return false;
        }
        if (fixed_outputs) {
            if ((!flat_theater && !shared) ||
                !fixed_outputs->Select(d3d11.device(), d3d11.context(), flat_theater,
                    source_width, source_height, desired_format, textures)) {
                SetError("fixed outputs rejected unprepared layout, transport or consumer; fresh natural theater required");
                return false;
            }
            texture_width = desired_width;
            texture_height = desired_height;
            texture_format = desired_format;
            return true;
        }
        if (textures[0] && textures[1] &&
            texture_width == desired_width && texture_height == desired_height &&
            texture_format == desired_format) {
            return true;
        }
        for (auto& texture : textures) texture.Reset();
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = desired_width;
        desc.Height = desired_height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = desired_format;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        for (auto& texture : textures) {
            const HRESULT hr = d3d11.device()->CreateTexture2D(&desc, nullptr, &texture);
            if (FAILED(hr) || !texture) {
                SetError("presenter D3D11 eye texture creation failed");
                for (auto& cleanup : textures) cleanup.Reset();
                return false;
            }
            if (flat_theater) {
                ComPtr<ID3D11RenderTargetView> view;
                if (SUCCEEDED(d3d11.device()->CreateRenderTargetView(texture.Get(), nullptr, &view)) &&
                    view) {
                    constexpr float black[4] = {0.0F, 0.0F, 0.0F, 1.0F};
                    d3d11.context()->ClearRenderTargetView(view.Get(), black);
                }
            }
        }
        texture_width = desired_width;
        texture_height = desired_height;
        texture_format = desired_format;
        return true;
    }

    bool UploadFrame(
        D3D11SessionBridge& d3d11,
        D3D9SharedTextureBridge& shared_bridge,
        SubtitleEyeCapture& subtitle_capture,
        d3d9::StereoCpuFrame& frame,
        std::uint64_t fixed_authority_epoch,
        const FlatUiPointerSample& input_flat_ui_pointer,
        std::vector<std::uint8_t>& flat_pointer_scratch,
        FlatMenuCompositor& flat_menu_compositor,
        bool& menu_gpu_disabled,
        SpatialImageProcessor& spatial_processor,
        neural::Presenter& neural_processor,
        std::uint64_t graphics_revision,
        bool neural_allowed,
        bool neural_replay,
        const runtime::GraphicsSettings& graphics,
        bool& spatial_disabled,
        bool clear_flat_canvas,
        std::array<ComPtr<ID3D11Texture2D>, 2>& textures,
        std::uint32_t& texture_width,
        std::uint32_t& texture_height,
        DXGI_FORMAT& texture_format,
        std::uint64_t& left_hash,
        std::uint64_t& right_hash,
        double& hash_ms,
        double& upload_ms,
        D3D9SharedTextureCopyTiming& shared_timing) noexcept {
        subtitle_capture.DiscardUnsubmitted();
        const auto capture_native_subtitle_eyes = [&]() noexcept {
            if (!fixed_outputs && frame.presentation_mode == d3d9::FramePresentationMode::native_stereo)
                subtitle_capture.Begin(d3d11.context(), {textures[0].Get(), textures[1].Get()},
                    {frame.device_id, frame.generation, frame.capture_sequence, frame.render_pose_sequence}, frame.hud_text);
        };
        bool composition_ok = true;
        bool old_text_discarded=false;
        const auto discard_old_text=[&]() noexcept {
            if(!old_text_discarded){hud_text_compositor.DiscardRepeatedText();old_text_discarded=true;}
        };
        auto flat_ui_pointer = input_flat_ui_pointer;
        const auto authority_ok = [&]() noexcept {
            return !fixed_outputs || fixed_frame_authority.Allows(fixed_authority_epoch);
        };
        const auto run_authorized = [&](auto&& operation) noexcept {
            return fixed_outputs
                ? fixed_frame_authority.Execute(fixed_authority_epoch, operation)
                : operation();
        };
        // The adapter owns the angular aperture and its physical-eye projection.
        // Admit complete lenses aligned with this capture's right-weapon markers.
        const auto& scope_marker=frame.gameplay_reticle.weapons[0];
        const bool scope_view=frame.presentation_mode==d3d9::FramePresentationMode::native_stereo&&
            IsCurrentCenteredScopeReticle(frame.gameplay_reticle,frame.capture_sequence);
        bool scope_mask_applied=false;
        const auto process_graphics = [&]() noexcept {
            const auto neural_begin=std::chrono::steady_clock::now();
            const bool neural_applied=neural_replay;
            if(!neural_replay)(void)neural_processor.Process(d3d11.device(),d3d11.context(),
                {textures[0].Get(),textures[1].Get()},frame,eyes,graphics_revision,neural_allowed&&!fixed_outputs&&!scope_view);
            if(neural_processor.enabled()){
                // Applied frames are sampled as well; never format telemetry
                // on every inference in a long session.
                static thread_local std::string previous_neural_status;
                static thread_local unsigned neural_transitions=0;
                const bool changed=previous_neural_status!=neural_processor.status();
                if((changed&&neural_transitions<256)||ShouldLogSequence(frame.capture_sequence)){
                    if(changed)++neural_transitions;
                    previous_neural_status=neural_processor.status();
                    std::ostringstream line;line<<"native_stereo_neural: status="<<neural_processor.status()
                        <<";frame_sequence="<<frame.capture_sequence<<";render_pose_sequence="<<frame.render_pose_sequence
                        <<";device_id="<<frame.device_id<<";generation="<<frame.generation
                        <<";applied="<<neural_applied
                        <<";cpu_total_ms="<<MillisecondsBetween(neural_begin,std::chrono::steady_clock::now());Log(line.str());
                }
            }
            if(FAILED(d3d11.device()->GetDeviceRemovedReason()))return false;
            const auto horse_lease_ms=runtime::CurrentMountedMotionLeaseMs();
            const float horse_dimming=horse_lease_ms?
                (graphics.horse_comfort==1?.55F:graphics.horse_comfort==2?.85F:0.F):0.F;
            const auto report_horse=[&](unsigned route,const char* status,float applied) noexcept {
                // Bound transition diagnostics as well as ordinary sequence
                // sampling; do not format/write every mounted frame.
                static thread_local unsigned last_state=~0U,transitions=0;
                const unsigned state=route*16+unsigned(graphics.horse_comfort)*2+(horse_lease_ms!=0);
                const bool changed=state!=last_state;last_state=state;
                if(!ShouldLogSequence(frame.capture_sequence)&&!(changed&&transitions<256))return;
                if(changed&&transitions<256)++transitions;
                try {
                    std::ostringstream line;
                    line<<"native_stereo_horse_comfort: status="<<status
                        <<";frame_sequence="<<frame.capture_sequence<<";render_pose_sequence="<<frame.render_pose_sequence
                        <<";device_id="<<frame.device_id<<";generation="<<frame.generation
                        <<";horse_comfort="<<unsigned(graphics.horse_comfort)<<";color_enabled="<<graphics.enabled
                        <<";motion_lease_remaining_ms="<<horse_lease_ms<<";requested_dimming="<<horse_dimming
                        <<";applied_dimming="<<applied<<";applied_dimming_known="<<(route!=5);
                    Log(line.str());
                } catch (...) {}
            };
            // Only fresh ordinary native captures reach this point. Theater and
            // the separate experimental private bank retain their own contracts.
            if(fixed_outputs) {report_horse(1,"private_bank",0);return true;}
            if(spatial_disabled) {report_horse(2,"processor_disabled",0);return true;}
            if(frame.presentation_mode!=d3d9::FramePresentationMode::native_stereo) {
                report_horse(3,"theater",0);return true;
            }
            if(!runtime::GraphicsEffectsActive(graphics)&&horse_dimming==0&&!scope_view) {
                report_horse(4,graphics.horse_comfort==0?"off":"no_motion_lease",0);return true;
            }
            const std::array<ID3D11Texture2D*,2> targets{textures[0].Get(),textures[1].Get()};
            if(!spatial_processor.Process(d3d11.device(),d3d11.context(),targets,graphics,horse_dimming,scope_view,
                    scope_view?&frame.gameplay_reticle.scope_lenses:nullptr,scope_view&&scope_marker.no_shoot,&eyes)) {
                const auto failure=spatial_processor.last_result();
                spatial_disabled=true;
                report_horse(5,"processing_failed",0);
                std::ostringstream line;line<<"native_stereo_graphics: status=disabled;hr=0x"<<std::hex<<failure
                    <<";device_removed=0x"<<d3d11.device()->GetDeviceRemovedReason();Log(line.str());
                spatial_processor.Reset();
                // Setup/validation failures precede writes and retain the native
                // pair. A removed device cannot qualify either eye for submit.
                return SUCCEEDED(d3d11.device()->GetDeviceRemovedReason());
            }
            scope_mask_applied=scope_view;
            report_horse(6,scope_view?"scope":"processed",scope_view?0.F:horse_dimming);
            if(ShouldLogSequence(frame.capture_sequence)) {
                std::ostringstream line;line<<"native_stereo_graphics: status=processed;frame_sequence="<<frame.capture_sequence
                    <<";device_id="<<frame.device_id<<";generation="<<frame.generation
                    <<";width="<<texture_width<<";height="<<texture_height
                    <<";scope_view="<<scope_view
                    <<";color_enabled="<<graphics.enabled<<";sharpness="<<graphics.sharpness
                    <<";contrast="<<graphics.contrast<<";saturation="<<graphics.saturation
                    <<";gamma="<<graphics.gamma<<";edge_smoothing="<<graphics.edge_smoothing
                    <<";cpu_queue_ms="<<spatial_processor.last_queue_ms()
                    <<";scratch_allocations="<<spatial_processor.scratch_allocations()
                    <<";scratch_bytes="<<std::uint64_t(texture_width)*texture_height*4;
                Log(line.str());
            }
            return true;
        };
        const auto update_output = [&](std::size_t eye, const D3D11_BOX* box,
                                       const void* pixels, UINT row_pitch) noexcept {
            const bool updated = run_authorized([&]() noexcept {
                // The first actual world write retires the preceding frame's
                // preimage. A rejected no-write upload may still repeat it.
                discard_old_text();
                d3d11.context()->UpdateSubresource(textures[eye].Get(), 0, box, pixels, row_pitch, 0);
                return true;
            });
            if (!updated) composition_ok = false;
            return updated;
        };
        const auto draw_hud_text = [&]() noexcept {
            if (!authority_ok()) { composition_ok = false; return; }
            // Scope presentation keeps its black surround and only the optical
            // sight. Later wrist/text/guide writes must not repaint the mask;
            // the new world upload already retired any preceding HUD preimage.
            if(scope_mask_applied)return;
            if (frame.presentation_mode != d3d9::FramePresentationMode::native_stereo ||
                frame.hud_text.frame_sequence != frame.capture_sequence) return;
            const std::array<ID3D11Texture2D*, 2> targets{textures[0].Get(), textures[1].Get()};
            if (!run_authorized([&]() noexcept {
                    return hud_text_compositor.Draw(d3d11.device(), d3d11.context(),
                        frame.hud_text, frame.capture_sequence, targets,runtime::CurrentHolsterGuidesEnabled(),
                        reload_feedback_owner.load(std::memory_order_acquire),
                        bow_feedback_owner.load(std::memory_order_acquire),
                        tutorial_owner.load(std::memory_order_acquire),frame.render_hmd_pose);
                })) {
                composition_ok = false;
                if (frame.capture_sequence <= 8 || frame.capture_sequence % 127 == 0)
                    SetError("native HUD text composition unavailable");
            }
            const auto& source=frame.hud_text.subtitle_capture;
            if(source.source==runtime::SubtitleSource::none||source.pose_sequence!=frame.render_pose_sequence)return;
            const auto d=hud_text_compositor.LastSubtitleDiagnostic();
            const auto& text=frame.hud_text.text.subtitle;
            const bool visible=!text.view().empty();
            const auto fingerprint=visible?runtime::SubtitleFingerprint(text.view()):0;
            const bool same_capture=d.capture_sequence==frame.capture_sequence;
            unsigned eye_status=source.read_valid?1U:0U;
            if(same_capture)for(unsigned eye=0;eye<2;++eye) {
                const unsigned outcome=(d.projected[eye]?1U:0U)|(d.clipped[eye]?2U:0U)|
                    (d.offscreen[eye]?4U:0U)|(d.draw_queued[eye]?8U:0U);
                eye_status|=outcome<<(1+4*eye);
            }
            if(!subtitle_diagnostic_budget.Admit(frame.capture_sequence,source.source,source.owner_epoch,
                fingerprint,eye_status,visible))return;
            try {
                std::ostringstream line;
                line<<"native_stereo_subtitle: frame_sequence="<<frame.capture_sequence
                    <<";pose_sequence="<<source.pose_sequence<<";recenter_sequence="<<source.recenter_sequence
                    <<";generation="<<frame.generation<<";device="<<frame.device_id
                    <<";source="<<static_cast<unsigned>(source.source)<<";owner_epoch="<<source.owner_epoch
                    <<";read_valid="<<source.read_valid<<";characters="<<text.length<<";fingerprint="<<fingerprint
                    <<";projection_attempted="<<(same_capture&&d.projection_attempted);
                if(same_capture&&visible) {
                    line<<";raster="<<d.panel_width<<'x'<<d.panel_height
                        <<";distance_m="<<d.placement.distance_m<<";center_y_m="<<d.placement.center_y_m;
                    for(unsigned eye=0;eye<2;++eye) {
                        line<<";eye"<<eye<<'='<<d.projected[eye]<<','<<d.clipped[eye]<<','
                            <<d.offscreen[eye]<<','<<d.draw_queued[eye];
                        if(d.projected[eye]||d.offscreen[eye])for(const auto& corner:d.quads[eye].clip_positions)
                            for(float value:corner)line<<','<<value;
                    }
                }
                Log(line.str());
            } catch(...) {}
        };
        const auto draw_gameplay_reticle = [&]() noexcept {
            if (!authority_ok()) { composition_ok = false; return; }
            // The GPU scope pass already drew its sight after scene filters.
            // Neither the ordinary cross nor secondary markers may repaint it.
            if(scope_mask_applied)return;
            if (!frame.gameplay_reticle.active() ||
                frame.gameplay_reticle.frame_sequence != frame.capture_sequence ||
                frame.presentation_mode != d3d9::FramePresentationMode::native_stereo ||
                texture_width == 0 || texture_height == 0 ||
                (texture_format != DXGI_FORMAT_B8G8R8A8_UNORM &&
                 texture_format != DXGI_FORMAT_B8G8R8X8_UNORM)) {
                return;
            }
            constexpr std::uint32_t kOutlineRadius = 8U;
            constexpr std::uint32_t kInnerRadius = 6U;
            constexpr std::uint32_t kBlack = 0xFF000000U;
            constexpr std::uint32_t kWhite = 0xFFFFFFFFU;
            std::array<std::uint32_t, kOutlineRadius * 2U + 1U> pixels{};
            const auto draw_horizontal = [&](const std::size_t eye,
                                             const std::uint32_t center_x,
                                             const std::uint32_t center_y,
                                             const std::uint32_t radius,
                                             const std::uint32_t color) noexcept {
                const std::uint32_t left = center_x > radius ? center_x - radius : 0U;
                const std::uint32_t right = std::min(texture_width, center_x + radius + 1U);
                const std::uint32_t count = right - left;
                std::fill_n(pixels.begin(), count, color);
                D3D11_BOX box{left, center_y, 0U, right, center_y + 1U, 1U};
                (void)update_output(eye, &box, pixels.data(), count * 4U);
            };
            const auto draw_vertical = [&](const std::size_t eye,
                                           const std::uint32_t center_x,
                                           const std::uint32_t center_y,
                                           const std::uint32_t radius,
                                           const std::uint32_t color) noexcept {
                const std::uint32_t top = center_y > radius ? center_y - radius : 0U;
                const std::uint32_t bottom = std::min(texture_height, center_y + radius + 1U);
                const std::uint32_t count = bottom - top;
                std::fill_n(pixels.begin(), count, color);
                D3D11_BOX box{center_x, top, 0U, center_x + 1U, bottom, 1U};
                (void)update_output(eye, &box, pixels.data(), 4U);
            };
            for (const auto& marker : frame.gameplay_reticle.weapons) {
                if (!marker.active || !marker.eyes[0].valid || !marker.eyes[1].valid) continue;
                for (std::size_t eye = 0; eye < 2; ++eye) {
                    const auto& point = marker.eyes[eye];
                    if (!point.valid || !std::isfinite(point.u) || !std::isfinite(point.v) ||
                        point.u < 0.0F || point.u > 1.0F || point.v < 0.0F || point.v > 1.0F) {
                        continue;
                    }
                    const std::uint32_t center_x = std::min(
                        texture_width - 1U,
                        static_cast<std::uint32_t>(
                            point.u * static_cast<float>(texture_width - 1U) + 0.5F));
                    const std::uint32_t center_y = std::min(
                        texture_height - 1U,
                        static_cast<std::uint32_t>(
                            point.v * static_cast<float>(texture_height - 1U) + 0.5F));
                    if (marker.no_shoot) {
                        // Upload only contiguous opaque spans of the warning;
                        // transparent gaps keep the captured world untouched.
                        for(int y=-8;y<=8;++y){
                            const int py=static_cast<int>(center_y)+y;
                            if(py<0||py>=static_cast<int>(texture_height))continue;
                            for(int x=-8;x<=8;){
                                const int px=static_cast<int>(center_x)+x;
                                if(px<0||px>=static_cast<int>(texture_width)||!NoShootReticlePixel(x,y)){++x;continue;}
                                const int first=px;std::uint32_t count=0;
                                while(x<=8&&static_cast<int>(center_x)+x<static_cast<int>(texture_width)){
                                    const auto color=NoShootReticlePixel(x,y);if(!color)break;
                                    pixels[count++]=color;++x;
                                }
                                D3D11_BOX box{static_cast<UINT>(first),static_cast<UINT>(py),0U,
                                    static_cast<UINT>(first)+count,static_cast<UINT>(py)+1U,1U};
                                if (!update_output(eye, &box, pixels.data(), count*4U)) return;
                            }
                        }
                        continue;
                    }
                    for (int offset = -1; offset <= 1; ++offset) {
                        const int horizontal_y = static_cast<int>(center_y) + offset;
                        const int vertical_x = static_cast<int>(center_x) + offset;
                        if (horizontal_y >= 0 && horizontal_y < static_cast<int>(texture_height)) {
                            draw_horizontal(
                                eye, center_x, static_cast<std::uint32_t>(horizontal_y),
                                kOutlineRadius, kBlack);
                        }
                        if (vertical_x >= 0 && vertical_x < static_cast<int>(texture_width)) {
                            draw_vertical(
                                eye, static_cast<std::uint32_t>(vertical_x), center_y,
                                kOutlineRadius, kBlack);
                        }
                    }
                    draw_horizontal(eye, center_x, center_y, kInnerRadius, kWhite);
                    draw_vertical(eye, center_x, center_y, kInnerRadius, kWhite);
                }
            }
        };
        if (!EnsureTextures(
                d3d11, frame, textures, texture_width, texture_height, texture_format)) {
            return false;
        }
        if(neural_replay){
            // Pump restored/processed the retained world pair without overlays.
            // Recompose from its own captured metadata. No native traversal,
            // source transport, haptic observation or frame upload event repeats.
            discard_old_text();
            if(!process_graphics())return false;
            draw_gameplay_reticle();draw_hud_text();return true;
        }
        // Persistent pairs must never acquire authority from half an update.
        // Reserve all pointer scratch and validate BOTH placements before writing.
        if (fixed_outputs && frame.presentation_mode == d3d9::FramePresentationMode::flat_theater) {
            for (std::size_t eye=0; eye<2; ++eye) {
                runtime::FlatTheaterEyePlacement placement{};
                if (!runtime::ComputeFlatTheaterEyePlacement(eyes[eye], FrameWidth(frame), FrameHeight(frame),
                        texture_width, texture_height, placement)) {
                    SetError("fixed theater rejected incompatible placement"); return false;
                }
            }
            try {
                flat_pointer_scratch.reserve(static_cast<std::size_t>(FrameWidth(frame))*FrameHeight(frame)*4U);
            } catch (...) {
                SetError("fixed theater could not reserve pointer scratch"); return false;
            }
        }
        if (frame.transport == d3d9::StereoFrameTransport::d3d9ex_shared_texture) {
            const std::array<ID3D11Texture2D*, 2> destination{
                textures[0].Get(), textures[1].Get()};
            if (!run_authorized([&]() noexcept {
                    // The bridge owns the complete source-lease/copy transaction.
                    // Invalidation during it cannot cancel already queued copies.
                    return shared_bridge.CopyFrame(d3d11.device(), d3d11.context(),
                        frame, destination, shared_timing);
                })) {
                SetError(std::string(shared_bridge.last_error()));
                return false;
            }
            upload_ms = shared_timing.open_ms + shared_timing.copy_queue_ms;
            discard_old_text();
            capture_native_subtitle_eyes();
            if(!process_graphics())return false;
            draw_gameplay_reticle();
            draw_hud_text();
            return !fixed_outputs || (composition_ok && authority_ok());
        }
        const auto& left = frame.eyes[0];
        const auto& right = frame.eyes[1];
        const bool flat_theater =
            frame.presentation_mode == d3d9::FramePresentationMode::flat_theater;
        const std::size_t left_required = static_cast<std::size_t>(left.stride) * left.height;
        const std::size_t right_required = static_cast<std::size_t>(right.stride) * right.height;
        const bool borrowed = frame.transport ==
            d3d9::StereoFrameTransport::classic_d3d9_locked_systemmem;
        if ((!borrowed &&
             (left.pixels.size() < left_required || right.pixels.size() < right_required)) ||
            (borrowed && (!left.borrowed_pixels || !right.borrowed_pixels))) {
            SetError("presenter rejected truncated stereo CPU frame pixels");
            return false;
        }
        // Full-frame hashes are evidence telemetry, not a presentation primitive.
        // Preserve them for the sampled frames that are logged while keeping them
        // off the per-frame hot path. Sampled stereo hashes also prove that the
        // retained evidence frames contain distinct left/right eye content.
        if (ShouldLogSequence(frame.capture_sequence)) {
            const auto hash_begin = std::chrono::steady_clock::now();
            left_hash = d3d9::HashBgrxSurfaceIgnoringAlpha(
                CpuEyeData(left), left.stride, left.width, left.height);
            right_hash = d3d9::HashBgrxSurfaceIgnoringAlpha(
                CpuEyeData(right), right.stride, right.width, right.height);
            const auto hash_end = std::chrono::steady_clock::now();
            hash_ms = MillisecondsBetween(hash_begin, hash_end);
            if (left_hash == 0 || right_hash == 0 ||
                (!flat_theater && left_hash == right_hash)) {
                SetError("presenter diagnostic hashes did not preserve distinct eye content");
                return false;
            }
        }

        const auto upload_begin = std::chrono::steady_clock::now();
        const bool menu_profile=flat_theater && !menu_gpu_disabled && frame.flat_reference_owner &&
            frame.flat_reference_width && frame.flat_reference_height;
        if (menu_profile) {
            std::uint32_t width=0,height=0;
            std::array<MenuDrawRectangle,2> rectangles{};
            bool valid=CpuEyeData(left)==CpuEyeData(right) && runtime::ComputeFlatTheaterMenuRectangle(
                eyes,left.width,left.height,frame.flat_reference_width,frame.flat_reference_height,
                texture_width,texture_height,width,height);
            for(unsigned eye=0;eye<2&&valid;++eye) {
                runtime::FlatTheaterEyePlacement placement{};
                valid=runtime::ComputeFlatTheaterEyePlacement(eyes[eye],width,height,texture_width,texture_height,placement);
                rectangles[eye]={placement.left,placement.top,width,height};
            }
            const bool pointer_valid=flat_ui_pointer.active && flat_ui_pointer.source_width==left.width &&
                flat_ui_pointer.source_height==left.height;
            MenuDrawPointer pointer{pointer_valid,float(flat_ui_pointer.pixel_x),float(flat_ui_pointer.pixel_y),
                float(flat_ui_pointer.beam_origin_valid?flat_ui_pointer.beam_origin_x:flat_ui_pointer.pixel_x),
                float(flat_ui_pointer.beam_origin_valid?flat_ui_pointer.beam_origin_y:flat_ui_pointer.pixel_y)};
            if(valid && flat_menu_compositor.Draw(d3d11.device(),d3d11.context(),CpuEyeData(left),
                left.width,left.height,left.stride,{textures[0].Get(),textures[1].Get()},rectangles,pointer,clear_flat_canvas)) {
                discard_old_text();
                upload_ms=MillisecondsBetween(upload_begin,std::chrono::steady_clock::now());
                if(ShouldLogSequence(frame.capture_sequence)) {
                    std::ostringstream timing;
                    timing<<"native_stereo_menu_gpu: status=ok;frame_sequence="<<frame.capture_sequence
                        <<";cpu_queue_ms="<<upload_ms<<";source_allocations="<<flat_menu_compositor.source_allocations()
                        <<";source_payload_bytes="<<std::uint64_t(left.width)*left.height*4;
                    Log(timing.str());
                }
                return true;
            }
            // One failed attempt per session, then retain the ordinary usable UI.
            // Clear the metadata too so pointer projection matches that fallback.
            menu_gpu_disabled=true;
            frame.flat_reference_width=frame.flat_reference_height=frame.flat_reference_owner=0;
            clear_flat_canvas=true;flat_ui_pointer={};
            std::ostringstream failure;failure<<"native_stereo_menu_gpu: status=fallback;reason="
                <<(valid?"gpu_prepare_or_draw_failed":"layout_failed")<<";hr=0x"<<std::hex<<flat_menu_compositor.last_result();
            Log(failure.str());flat_menu_compositor.Reset();
        }
        if (clear_flat_canvas && flat_theater) {
            std::array<ComPtr<ID3D11RenderTargetView>,2> views;
            for (unsigned eye=0;eye<2;++eye)
                if (FAILED(d3d11.device()->CreateRenderTargetView(textures[eye].Get(),nullptr,&views[eye]))) return false;
            constexpr float black[4]={0,0,0,1};
            discard_old_text();
            for (const auto& view:views) d3d11.context()->ClearRenderTargetView(view.Get(),black);
        }
        for (std::size_t eye = 0; eye < 2; ++eye) {
            if (!authority_ok()) return false;
            const auto& source = frame.eyes[eye];
            if (flat_theater) {
                runtime::FlatTheaterEyePlacement placement{};
                if (!runtime::ComputeFlatTheaterEyePlacement(
                        eyes[eye], source.width, source.height,
                        texture_width, texture_height, placement)) {
                    SetError("presenter could not project the flat-theater plane into the runtime eye");
                    return false;
                }
                const std::uint32_t left_offset = placement.left;
                const std::uint32_t top_offset = placement.top;
                D3D11_BOX box{};
                box.left = left_offset;
                box.top = top_offset;
                box.front = 0;
                box.right = left_offset + source.width;
                box.bottom = top_offset + source.height;
                box.back = 1;
                if (!update_output(eye, &box, CpuEyeData(source), source.stride)) return false;

                if (flat_ui_pointer.active &&
                    flat_ui_pointer.source_width == source.width &&
                    flat_ui_pointer.source_height == source.height) {
                    constexpr std::uint32_t kRadius = 9U;
                    const std::uint32_t center_x = std::min(
                        flat_ui_pointer.pixel_x, source.width - 1U);
                    const std::uint32_t center_y = std::min(
                        flat_ui_pointer.pixel_y, source.height - 1U);
                    runtime::FlatTheaterPointerBeam beam{};
                    const std::uint32_t beam_origin_x = flat_ui_pointer.beam_origin_valid
                        ? std::min(flat_ui_pointer.beam_origin_x, source.width - 1U)
                        : center_x;
                    const std::uint32_t beam_origin_y = flat_ui_pointer.beam_origin_valid
                        ? std::min(flat_ui_pointer.beam_origin_y, source.height - 1U)
                        : center_y;
                    if (!runtime::ComputeFlatTheaterPointerBeam(
                            beam_origin_x, beam_origin_y, center_x, center_y,
                            source.width, source.height, beam)) {
                        SetError("presenter could not build flat-theater pointer beam");
                        return false;
                    }
                    constexpr std::uint32_t kBeamPadding = 2U;
                    const std::uint32_t content_left = std::min(center_x, beam.start_x);
                    const std::uint32_t content_top = std::min(center_y, beam.start_y);
                    const std::uint32_t content_right = std::max(center_x, beam.start_x);
                    const std::uint32_t content_bottom = std::max(center_y, beam.start_y);
                    const std::uint32_t patch_left = content_left > kRadius
                        ? content_left - kRadius
                        : 0U;
                    const std::uint32_t patch_top = content_top > kRadius
                        ? content_top - kRadius
                        : 0U;
                    const std::uint32_t patch_right = std::min(
                        source.width,
                        std::max(center_x + kRadius + 1U,
                                 content_right + kBeamPadding + 1U));
                    const std::uint32_t patch_bottom = std::min(
                        source.height,
                        std::max(center_y + kRadius + 1U,
                                 content_bottom + kBeamPadding + 1U));
                    const std::uint32_t patch_width = patch_right - patch_left;
                    const std::uint32_t patch_height = patch_bottom - patch_top;
                    // This patch can cover a large part of a menu. Reuse its
                    // storage across both eyes and subsequent captures instead
                    // of allocating twice per presented frame. OOM must not
                    // escape this noexcept presenter path.
                    try {
                        flat_pointer_scratch.resize(
                            static_cast<std::size_t>(patch_width) * patch_height * 4U);
                    } catch (...) {
                        SetError("presenter could not allocate flat UI pointer patch");
                        return false;
                    }
                    for (std::uint32_t row = 0; row < patch_height; ++row) {
                        const auto* source_row = CpuEyeData(source) +
                            static_cast<std::size_t>(patch_top + row) * source.stride +
                            static_cast<std::size_t>(patch_left) * 4U;
                        std::memcpy(
                            flat_pointer_scratch.data() +
                                static_cast<std::size_t>(row) * patch_width * 4U,
                            source_row,
                            static_cast<std::size_t>(patch_width) * 4U);
                    }
                    const auto set_pixel = [&](const std::uint32_t x,
                                               const std::uint32_t y,
                                               const std::uint8_t blue,
                                               const std::uint8_t green,
                                               const std::uint8_t red) noexcept {
                        if (x >= patch_width || y >= patch_height) return;
                        auto* pixel = flat_pointer_scratch.data() +
                            (static_cast<std::size_t>(y) * patch_width + x) * 4U;
                        pixel[0] = blue;
                        pixel[1] = green;
                        pixel[2] = red;
                        pixel[3] = 0xFFU;
                    };
                    const std::uint32_t local_x = center_x - patch_left;
                    const std::uint32_t local_y = center_y - patch_top;

                    // Projected Sense origin -> menu hit on the same theater plane.
                    std::int32_t x0 = static_cast<std::int32_t>(beam.start_x - patch_left);
                    std::int32_t y0 = static_cast<std::int32_t>(beam.start_y - patch_top);
                    const std::int32_t x1 = static_cast<std::int32_t>(local_x);
                    const std::int32_t y1 = static_cast<std::int32_t>(local_y);
                    const std::int32_t dx = std::abs(x1 - x0);
                    const std::int32_t sx = x0 < x1 ? 1 : -1;
                    const std::int32_t dy = -std::abs(y1 - y0);
                    const std::int32_t sy = y0 < y1 ? 1 : -1;
                    std::int32_t line_error = dx + dy;
                    for (;;) {
                        for (std::int32_t oy = -1; oy <= 1; ++oy) {
                            for (std::int32_t ox = -1; ox <= 1; ++ox) {
                                const std::int32_t px = x0 + ox;
                                const std::int32_t py = y0 + oy;
                                if (px >= 0 && py >= 0) {
                                    set_pixel(
                                        static_cast<std::uint32_t>(px),
                                        static_cast<std::uint32_t>(py),
                                        0xFFU, 0xF0U, 0x20U);
                                }
                            }
                        }
                        if (x0 == x1 && y0 == y1) break;
                        const std::int32_t doubled = 2 * line_error;
                        if (doubled >= dy) {
                            line_error += dy;
                            x0 += sx;
                        }
                        if (doubled <= dx) {
                            line_error += dx;
                            y0 += sy;
                        }
                    }
                    for (std::uint32_t offset = 2U; offset <= kRadius; ++offset) {
                        if (local_x >= offset) set_pixel(local_x - offset, local_y, 0, 0, 0);
                        if (local_x + offset < patch_width) set_pixel(local_x + offset, local_y, 0, 0, 0);
                        if (local_y >= offset) set_pixel(local_x, local_y - offset, 0, 0, 0);
                        if (local_y + offset < patch_height) set_pixel(local_x, local_y + offset, 0, 0, 0);
                    }
                    for (std::uint32_t offset = 3U; offset + 1U <= kRadius; ++offset) {
                        if (local_x >= offset) set_pixel(local_x - offset, local_y, 0xFFU, 0xF0U, 0x20U);
                        if (local_x + offset < patch_width) set_pixel(local_x + offset, local_y, 0xFFU, 0xF0U, 0x20U);
                        if (local_y >= offset) set_pixel(local_x, local_y - offset, 0xFFU, 0xF0U, 0x20U);
                        if (local_y + offset < patch_height) set_pixel(local_x, local_y + offset, 0xFFU, 0xF0U, 0x20U);
                    }
                    set_pixel(local_x, local_y, 0xFFU, 0xFFU, 0xFFU);
                    D3D11_BOX cursor_box{};
                    cursor_box.left = left_offset + patch_left;
                    cursor_box.top = top_offset + patch_top;
                    cursor_box.front = 0;
                    cursor_box.right = left_offset + patch_right;
                    cursor_box.bottom = top_offset + patch_bottom;
                    cursor_box.back = 1;
                    if (!update_output(eye, &cursor_box,
                            flat_pointer_scratch.data(), patch_width * 4U)) return false;
                }
            } else {
                if (!update_output(eye, nullptr, CpuEyeData(source), source.stride)) return false;
            }
        }
        capture_native_subtitle_eyes();
        if(!process_graphics())return false;
        draw_gameplay_reticle();
        draw_hud_text();
        const auto upload_end = std::chrono::steady_clock::now();
        upload_ms = MillisecondsBetween(upload_begin, upload_end);
        return !fixed_outputs || (composition_ok && authority_ok());
    }

    bool SubmitEyes(
        runtime::OpenVrRuntime& runtime,
        const std::array<ComPtr<ID3D11Texture2D>, 2>& textures,
        const runtime::Pose& render_hmd_pose,
        std::uint64_t fixed_authority_epoch,
        int& left_result,
        int& right_result,
        double& submit_ms,
        bool& scene_focus_pending) noexcept {
        scene_focus_pending = false;
        const auto submit_begin = std::chrono::steady_clock::now();
        std::string submit_error;
        const auto authority_ok = [&]() noexcept {
            if (!fixed_outputs || fixed_frame_authority.Allows(fixed_authority_epoch)) return true;
            SetError("fixed output capture authority invalidated during submission"); return false;
        };
        const auto submit_eye = [&](ID3D11Texture2D* texture, EyeSubmission eye, int& result) noexcept {
            const auto submit = [&]() noexcept {
                return SubmitEyeD3D11WithPose(runtime, texture, eye, render_hmd_pose, result, submit_error);
            };
            return fixed_outputs ? fixed_frame_authority.Execute(fixed_authority_epoch, submit) : submit();
        };
        if (!authority_ok()) return false;
        if (!submit_eye(textures[0].Get(), EyeSubmission::Left, left_result)) {
            if (!authority_ok()) return false;
            SetError(submit_error);
            if (IsOpenVrSceneFocusPending(left_result)) {
                scene_focus_pending = true;
                return false;
            }
            ++submit_failures;
            return false;
        }
        if (!authority_ok()) return false;
        if (!submit_eye(textures[1].Get(), EyeSubmission::Right, right_result)) {
            if (!authority_ok()) return false;
            SetError(submit_error);
            if (IsOpenVrSceneFocusPending(right_result)) {
                scene_focus_pending = true;
                return false;
            }
            ++submit_failures;
            return false;
        }
        const auto submit_end = std::chrono::steady_clock::now();
        submit_ms = MillisecondsBetween(submit_begin, submit_end);
        return authority_ok();
    }

    void Worker() noexcept {
        struct FixedSessionScope {
            Impl& owner;
            ~FixedSessionScope() {
                if (owner.fixed_outputs) {
                    owner.fixed_outputs->Seal();
                    owner.SnapshotFixedOutputs();
                }
            }
        } fixed_session_scope{*this};
        runtime::OpenVrRuntime runtime;
        D3D11SessionBridge d3d11;
        D3D9SharedTextureBridge shared_bridge;
        const auto neural_options=neural::LoadGameOptions();
        neural::Presenter neural_processor(neural_options);
        runtime::VrInputReleaseGate input_release_gate;
        const auto settings_path=runtime::DefaultVrSettingsPath();
        SubtitleEyeCapture subtitle_capture;
        try {
            if (!fixed_configuration.enabled && !settings_path.empty())
                subtitle_capture.Load(settings_path.parent_path() / L"subtitle-eye-capture.txt");
        } catch (...) {}
        auto& preference_store=runtime::SharedVrPreferences();
        const auto loaded_settings=preference_store.Initialize(settings_path);
        auto& graphics_store=runtime::SharedGraphicsPreferences();
        const auto loaded_graphics=graphics_store.Initialize(runtime::DefaultGraphicsSettingsPath());
        auto active_graphics=loaded_graphics;
        runtime::PublishSettingsInputCapture(true);
        std::array<ComPtr<ID3D11Texture2D>, 2> textures{};
        std::uint32_t texture_width = 0;
        std::uint32_t texture_height = 0;
        DXGI_FORMAT texture_format = DXGI_FORMAT_UNKNOWN;
        bool fixed_submission_attempted = false;
        std::uint64_t active_fixed_authority_epoch = 0;
        std::uint64_t active_device_id = 0;
        std::uint64_t active_generation = 0;
        std::uint64_t active_capture_sequence = 0;
        std::uint64_t active_transport_sequence = 0;
        std::uint64_t active_render_pose_sequence = 0;
        std::uint64_t active_diagnostic_present_sequence = 0;
        std::chrono::steady_clock::time_point active_capture_time{};
        runtime::Pose active_render_hmd_pose{};
        std::uint32_t active_source_width = 0;
        std::uint32_t active_flat_reference_width = 0, active_flat_reference_height = 0;
        std::uint32_t active_flat_reference_owner = 0;
        std::uint32_t active_source_height = 0;
        runtime::Pose flat_theater_anchor_pose{};
        bool flat_theater_anchor_valid = false;
        FlatUiPointerSample flat_ui_pointer{};
        std::vector<std::uint8_t> flat_pointer_scratch;
        FlatMenuCompositor flat_menu_compositor;
        bool menu_gpu_disabled=false;
        SpatialImageProcessor spatial_processor;
        bool spatial_disabled=false;
        runtime::UiPointerOwnership pointer_ownership;
        runtime::UiPointerGameplayGate pointer_gameplay_gate;
        runtime::EquipmentWheelHaptics wheel_haptics;
        runtime::ReloadInsertionHaptics reload_haptics;
        runtime::BowDrawHaptics bow_haptics;
        runtime::UiHapticTime flourish_context_since{}, flourish_resource_since{};
        runtime::UiHapticTime flourish_baseline_capture{};
        std::uint64_t flourish_native_context = 0;
        std::uint64_t last_flourish_capture_sequence = 0;
        std::uint64_t input_sample_sequence = 0;
        std::uint64_t last_input_log_sequence = 0;
        std::uint32_t last_raw_pressed = 0;
        std::uint32_t last_raw_available = 0;
        std::uint32_t last_input_flags = 0;
        bool flat_ui_fire_release_required = false;
        std::uint64_t flat_ui_pointer_sequence = 0;
        bool flat_ui_rejection_logged = false;
        d3d9::FramePresentationMode active_presentation_mode =
            d3d9::FramePresentationMode::native_stereo;
        bool have_active_presentation_mode = false;
        PresentationCadence cadence;
        runtime::OpenVrRuntimeState previous_runtime_state{};
        bool have_previous_runtime_state = false;
        runtime::OpenVrPresentationState previous_presentation_state{};
        bool have_previous_presentation_state = false;
        std::uint64_t presentation_poll_sequence = 0;
        auto next_display_frequency_read = std::chrono::steady_clock::time_point{};
        bool display_timing_logged = false;
        struct LeaseTelemetry {
            std::uintptr_t device_id = 0;
            std::uint64_t generation = 0;
            std::uint64_t frame_sequence = 0;
            std::uint32_t slot = 0;
            std::uint64_t copy_ordinal = 0;
        };
        std::deque<LeaseTelemetry> pending_lease_telemetry;
        D3D9SharedTextureBridgeStats logged_recovery{};

        const auto log_recovery = [&](const D3D9SharedTextureBridgeStats& stats) noexcept {
            try {
                const auto event = [&](const char* status) {
                    std::ostringstream line;
                    line << "native_stereo_gpu_recovery: status=" << status
                         << ";first_copy=" << stats.recovery_first_copy
                         << ";last_copy=" << stats.recovery_last_copy
                         << ";pending=" << stats.pending_copy_fences
                         << ";queries_started=" << stats.recovery_queries_started
                         << ";recoveries_completed=" << stats.recoveries_completed
                         << ";recovery_failures=" << stats.recovery_failures
                         << ";copy_failures=" << stats.copy_failures;
                    Log(line.str());
                };
                if (stats.recovery_queries_started > logged_recovery.recovery_queries_started) event("begun");
                if (stats.recoveries_completed > logged_recovery.recoveries_completed) event("completed");
                if (stats.recovery_failures > logged_recovery.recovery_failures) event("failed");
                logged_recovery = stats;
            } catch (...) {
            }
        };

        const auto log_retired_leases = [&](const std::uint64_t completed) noexcept {
            try {
                while (!pending_lease_telemetry.empty() &&
                       pending_lease_telemetry.front().copy_ordinal <= completed) {
                    const LeaseTelemetry retired = pending_lease_telemetry.front();
                    pending_lease_telemetry.pop_front();
                    std::ostringstream line;
                    line << "native_stereo_startup_event: event=lease_retired"
                         << ";thread_id=" << GetCurrentThreadId()
                         << ";device=0x" << std::hex << retired.device_id << std::dec
                         << ";generation=" << retired.generation
                         << ";frame_sequence=" << retired.frame_sequence
                         << ";slot=" << retired.slot;
                    Log(line.str());
                }
            } catch (...) {
            }
        };

        try {
            if (!runtime.Initialize("Call of Juarez VR native stereo presenter")) {
                SetError(std::string(runtime.last_error()));
                SignalInitialization(false);
                return;
            }
            if (!runtime.ReadEyeConfiguration(eyes)) {
                SetError(std::string(runtime.last_error()));
                Log("native_stereo_presenter_shutdown: stage=runtime_begin init_failed=true");
                runtime.Shutdown();
                Log("native_stereo_presenter_shutdown: stage=runtime_end init_failed=true");
                SignalInitialization(false);
                return;
            }
            // Read-only provenance. Do not identify/rebind this process: the
            // Steam application identity also owns the accepted input bindings.
            {
                std::array<char,vr::k_unMaxApplicationKeyLength> key{};
                auto* applications=vr::VRApplications();
                const bool known=applications && applications->GetApplicationKeyByProcessId(
                    GetCurrentProcessId(),key.data(),static_cast<std::uint32_t>(key.size()))==vr::VRApplicationError_None;
                key.back()='\0';
                for (char& c:key) if(c && !((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
                    (c>='0'&&c<='9')||c=='.'||c=='_'||c=='-')) c='?';
                std::ostringstream identity;
                identity << "openvr_resolution_identity: application_key=" << (known?key.data():"unavailable")
                         << ";recommended=" << eyes[0].width << 'x' << eyes[0].height
                         << ";adapter=" << runtime.system_info().dxgi_adapter_index
                         << ";identity_changed=false;recommendation_equivalence=unqualified";
                Log(identity.str());
            }
            for (const auto& eye : eyes) {
                std::ostringstream optics;
                optics << "native_stereo_eye_optics: eye="
                       << (eye.eye == runtime::Eye::left ? "left" : "right")
                       << ";recommended=" << eye.width << 'x' << eye.height
                       << ";fov=" << eye.fov.angle_left << ',' << eye.fov.angle_right
                       << ',' << eye.fov.angle_up << ',' << eye.fov.angle_down
                       << ";eye_to_head_position=" << eye.eye_to_head.position.x
                       << ',' << eye.eye_to_head.position.y << ',' << eye.eye_to_head.position.z
                       << ";eye_to_head_orientation=" << eye.eye_to_head.orientation.x
                       << ',' << eye.eye_to_head.orientation.y << ',' << eye.eye_to_head.orientation.z
                       << ',' << eye.eye_to_head.orientation.w;
                Log(optics.str());
            }
            if (!action_manifest_path.empty()) {
                input_ready.store(
                    runtime.InitializeGlobalActions(action_manifest_path),
                    std::memory_order_release);
                if (input_ready.load(std::memory_order_acquire)) {
                    Log("openvr_input: status=started action_sets=/actions/global,/actions/gameplay recenter=/actions/global/in/recenter hand_pose=/user/hand/{left,right}/pose/handgrip aim_pose=/user/hand/{left,right}/pose/tip gameplay=semantic_sense_profile owner=presenter_thread");
                } else {
                    Log("openvr_input: status=unavailable owner=presenter_thread error=" +
                        std::string(runtime.last_error()));
                }
            }
            if (!d3d11.Initialize(runtime)) {
                SetError(std::string(d3d11.last_error()));
                Log("native_stereo_presenter_shutdown: stage=runtime_begin d3d11_init_failed=true");
                runtime.Shutdown();
                Log("native_stereo_presenter_shutdown: stage=runtime_end d3d11_init_failed=true");
                SignalInitialization(false);
                return;
            }

            if (fixed_outputs) {
                std::uint32_t width=0, height=0;
                // A rejected optics/configuration is still a consumed attempt.
                (void)runtime::ComputeFlatTheaterTextureExtent(eyes,
                    fixed_configuration.desktop_width, fixed_configuration.desktop_height, width, height);
                fixed_outputs->Prepare(d3d11.device(), d3d11.context(), fixed_configuration, width, height);
                SnapshotFixedOutputs();
                const auto readiness = fixed_outputs->Readiness();
                Log("native_stereo_fixed_outputs: state=" + std::to_string(static_cast<int>(readiness.state)) +
                    ";failure=" + std::to_string(static_cast<int>(readiness.failure)) +
                    ";retained_textures=" + std::to_string(readiness.retained_textures) +
                    ";payload_bytes=" + std::to_string(readiness.payload_bytes) +
                    ";lifetime=process;compositor_retirement=unproven");
                if (readiness.state != FixedOutputState::ready && readiness.state != FixedOutputState::theater_ready) {
                    SetError("fixed output preparation failed; process restart required");
                    // Use common owner-thread cleanup; do not bypass root sealing.
                    throw std::runtime_error("fixed output preparation failed");
                }
            }

            running.store(true, std::memory_order_release);
            Log(std::string("vr_settings: editor=native_options;pause=fresh_press;config_load=")+
                std::to_string(static_cast<int>(loaded_settings.load_status))+";error="+std::to_string(loaded_settings.load_error));
            {
                const auto& values=loaded_graphics.values;
                std::ostringstream line;line<<"native_stereo_graphics: config_load="<<static_cast<int>(loaded_graphics.load_status)
                    <<";error="<<loaded_graphics.load_error<<";active="<<(runtime::GraphicsEffectsActive(values)&&!fixed_outputs)
                    <<";sharpness="<<values.sharpness<<";contrast="<<values.contrast<<";saturation="<<values.saturation
                    <<";gamma="<<values.gamma<<";edge_smoothing="<<values.edge_smoothing
                    <<";scope=fresh_native_before_overlays;experimental=true";
                Log(line.str());
            }
            const float initial_refresh = runtime.ReadDisplayFrequency();
            display_frequency_hz.store(
                runtime::HmdFramePacer::ValidRefresh(initial_refresh) ? initial_refresh : 0.0F,
                std::memory_order_release);
            SignalInitialization(true);
            // Compile/cache the tiny text pipeline before campaign frames.
            Log(std::string("native_hud_text_pipeline: status=") +
                (hud_text_compositor.Prepare(d3d11.device()) ? "ready" : "unavailable"));
            Log("native_stereo_presenter: status=started owner_thread=openvr+d3d11 mode=flat_theater_to_native_stereo");
            Log("openvr_gpu_handoff: native_stereo=D3D9Ex_shared_texture+CopyResource;flat_fallback=UpdateSubresource;producer_sync=nonblocking_D3D9_event_query;consumer_sync=nonblocking_D3D11_event_query;submit=Submit_TextureWithPose;handoff=PostPresentHandoff");
            if (runtime.ReadPresentationState(previous_presentation_state)) {
                have_previous_presentation_state = true;
                LogPresentationState(previous_presentation_state, "initialized");
            }
            previous_runtime_state = runtime.state();
            have_previous_runtime_state = true;
            LogRuntimeState(previous_runtime_state, "initialized");

            while (!stop_requested.load(std::memory_order_acquire)) {
                subtitle_capture.Poll(d3d11.context());
                if (fixed_outputs && !fixed_frame_authority.Allows(active_fixed_authority_epoch)) cadence.Invalidate();
                shared_bridge.Poll(d3d11.context());
                {
                    const auto shared_stats = shared_bridge.stats();
                    log_recovery(shared_stats);
                    log_retired_leases(shared_stats.copy_fences_completed);
                    shared_frames_copied.store(
                        shared_stats.frames_copied, std::memory_order_release);
                    shared_resources_opened.store(
                        shared_stats.resources_opened, std::memory_order_release);
                    shared_copy_fences_completed.store(
                        shared_stats.copy_fences_completed, std::memory_order_release);
                    shared_open_failures.store(
                        shared_stats.open_failures, std::memory_order_release);
                    shared_copy_failures.store(
                        shared_stats.copy_failures, std::memory_order_release);
                    shared_pending_copy_fences.store(
                        shared_stats.pending_copy_fences, std::memory_order_release);
                    shared_pending_copy_fences_peak.store(
                        shared_stats.pending_copy_fences_peak, std::memory_order_release);
                }
                const auto pose_begin = std::chrono::steady_clock::now();
                // The configured refresh comes from the HMD, never a monitor
                // mode or a fixed 90 Hz assumption. Only this owner calls OpenVR.
                if (pose_begin >= next_display_frequency_read) {
                    next_display_frequency_read = pose_begin + std::chrono::seconds(1);
                    const float reported_hz = runtime.ReadDisplayFrequency();
                    const float refresh_hz = runtime::HmdFramePacer::ValidRefresh(reported_hz)
                        ? reported_hz : 0.0F;
                    if (display_frequency_hz.exchange(refresh_hz, std::memory_order_acq_rel) != refresh_hz ||
                        !display_timing_logged) {
                        display_timing_logged = true;
                        std::ostringstream line;
                        line << "openvr_display_timing: source=hmd_property;refresh_hz="
                             << refresh_hz << ";compositor_pacing=WaitGetPoses";
                        Log(line.str());
                    }
                }
                runtime::OpenVrTrackedPoses tracked_poses{};
                // Enter compositor pacing as soon as either flat-theater or native
                // stereo content is presentable. This gives CoJ scene ownership
                // during intro/menu rendering instead of leaving SteamVR's
                // dashboard as the only visible layer until gameplay begins.
                const bool dashboard_visible_before_poll =
                    have_previous_presentation_state &&
                    previous_presentation_state.dashboard_visible;
                const bool compositor_pacing =
                    cadence.scene_submission_allowed(dashboard_visible_before_poll) ||
                    (fixed_outputs && fixed_submission_attempted);
                const bool pose_ok =
                    (compositor_pacing
                         ? runtime.WaitForTrackedPoses(tracked_poses)
                         : runtime.ReadTrackedPoses(tracked_poses)) &&
                    tracked_poses.hmd.orientation_valid;
                const auto pose_end = std::chrono::steady_clock::now();
                const runtime::OpenVrRuntimeState runtime_state = runtime.state();
                if (!have_previous_runtime_state ||
                    !SameRuntimeState(runtime_state, previous_runtime_state)) {
                    const bool focus_changed = have_previous_runtime_state &&
                        runtime_state.focused != previous_runtime_state.focused;
                    LogRuntimeState(runtime_state, "transition");
                    if (focus_changed) {
                        LogPresentationState(
                            runtime,
                            runtime_state.focused ? "focus_gained" : "focus_lost");
                    }
                    previous_runtime_state = runtime_state;
                    have_previous_runtime_state = true;
                }
                ++presentation_poll_sequence;
                if (!have_previous_presentation_state || (presentation_poll_sequence % 8U) == 0U) {
                    runtime::OpenVrPresentationState presentation_state{};
                    if (runtime.ReadPresentationState(presentation_state)) {
                        if (have_previous_presentation_state &&
                            presentation_state.dashboard_visible !=
                                previous_presentation_state.dashboard_visible) {
                            LogPresentationState(
                                presentation_state,
                                presentation_state.dashboard_visible
                                    ? "dashboard_opened"
                                    : "dashboard_closed");
                            Log(std::string(
                                    "native_stereo_presenter_transition: status=") +
                                (presentation_state.dashboard_visible
                                     ? "dashboard_visible action=neutralize_gameplay_keep_scene_submission"
                                     : "dashboard_hidden action=resume_gameplay_keep_scene_submission"));
                        }
                        previous_presentation_state = presentation_state;
                        have_previous_presentation_state = true;
                    }
                }
                const bool dashboard_visible =
                    have_previous_presentation_state &&
                    previous_presentation_state.dashboard_visible;
                if (runtime_state.shutdown_requested) {
                    Log("native_stereo_presenter_transition: status=runtime_shutdown_requested action=stop_presenter");
                    break;
                }
                if (stop_requested.load(std::memory_order_acquire)) break;
                bool wheel_haptic_context = false;
                bool wheel_haptic_deflected = false;
                bool reload_haptic_context = false;
                if (pose_ok) {
                    bool recenter = false;
                    bool objectives = false;
                    bool auxiliary_available = false;
                    runtime::OpenVrGlobalActions actions{};
                    runtime::GameplayInputState gameplay{};
                    runtime::GameplayInputState polled_gameplay{};
                    runtime::OpenVrHandPoses hand_poses{};
                    bool input_polled = false;
                    if (input_ready.load(std::memory_order_acquire)) {
                        if (runtime.PollActions(actions, polled_gameplay, hand_poses)) {
                            input_polled = true;
                            const bool native_gameplay_active =
                                have_active_presentation_mode &&
                                active_presentation_mode ==
                                    d3d9::FramePresentationMode::native_stereo;
                            auxiliary_available = actions.recenter_active && runtime_state.focused &&
                                !dashboard_visible && tracked_poses.hmd.orientation_valid &&
                                tracked_poses.hmd.position_valid && !input_release_gate.input_captured() && !actions.pause;
                            const auto auxiliary=create_gesture.Update(
                                auxiliary_available,
                                actions.recenter_held, GetTickCount64(),
                                native_gameplay_active && !polled_gameplay.weapon_radial);
                            recenter = auxiliary.recenter;
                            objectives = auxiliary.objectives;
                            if (recenter && tracked_poses.hmd.orientation_valid &&
                                tracked_poses.hmd.position_valid) {
                                flat_theater_anchor_pose = tracked_poses.hmd;
                                flat_theater_anchor_valid = true;
                                hud_text_compositor.ResetReadingAnchor();
                                Log("native_stereo_flat_theater: status=recentered source=global_action");
                            }
                            const auto shoulder_gameplay = pointer_gameplay_gate.Filter(
                                have_active_presentation_mode && !native_gameplay_active, polled_gameplay);
                            if (!dashboard_visible && runtime_state.focused &&
                                native_gameplay_active) {
                                gameplay = shoulder_gameplay;
                                if (flat_ui_fire_release_required) {
                                    gameplay.fire_left = false;
                                    gameplay.fire_right = false;
                                    gameplay.digital_available &= ~3U;
                                    if ((polled_gameplay.digital_available & 3U) == 3U &&
                                        !polled_gameplay.fire_left && !polled_gameplay.fire_right) {
                                        flat_ui_fire_release_required = false;
                                    }
                                }
                            }
                            // Retain pre-policy availability/buttons and the
                            // shoulder result separately. Analog jitter does
                            // not trigger logging; the heartbeat still records
                            // both sticks at least once per 90 successful polls.
                            ++input_sample_sequence;
                            std::uint32_t raw_pressed = 0;
                            for (std::size_t i = 0; i < runtime::kGameplayDigitalMembers.size(); ++i)
                                if (polled_gameplay.*runtime::kGameplayDigitalMembers[i]) raw_pressed |= 1U << i;
                            for (std::size_t i = 0; i < polled_gameplay.equipment_select.size(); ++i)
                                if (polled_gameplay.equipment_select[i])
                                    raw_pressed |= 1U << (runtime::kGameplayDigitalMembers.size() + i);
                            int raw_turn_sector = -1;
                            if (polled_gameplay.turn_available && std::isfinite(polled_gameplay.turn.x) &&
                                std::isfinite(polled_gameplay.turn.y)) {
                                const float magnitude = std::hypot(polled_gameplay.turn.x, polled_gameplay.turn.y);
                                raw_turn_sector = 9; // between center and selection thresholds
                                if (magnitude <= .25F) raw_turn_sector = 0;
                                else if (magnitude >= .65F) {
                                    float angle = std::atan2(polled_gameplay.turn.x, polled_gameplay.turn.y) * 57.295779513F;
                                    if (angle < 0) angle += 360.0F;
                                    raw_turn_sector = 1 + static_cast<int>(std::floor((angle + 22.5F) / 45.0F)) % 8;
                                }
                            }
                            const std::uint32_t input_flags =
                                (polled_gameplay.weapon_radial ? 1U : 0U) |
                                (polled_gameplay.radial_available ? 1U << 1 : 0U) |
                                (polled_gameplay.move_available ? 1U << 2 : 0U) |
                                (polled_gameplay.turn_available ? 1U << 3 : 0U) |
                                (actions.ui_pointer_left_active ? 1U << 4 : 0U) |
                                (actions.ui_pointer_left ? 1U << 5 : 0U) |
                                (actions.ui_pointer_right_active ? 1U << 6 : 0U) |
                                (actions.ui_pointer_right ? 1U << 7 : 0U) |
                                (pointer_gameplay_gate.left_blocked() ? 1U << 8 : 0U) |
                                (pointer_gameplay_gate.right_blocked() ? 1U << 9 : 0U) |
                                (native_gameplay_active ? 1U << 10 : 0U) |
                                (runtime_state.focused ? 1U << 11 : 0U) |
                                (dashboard_visible ? 1U << 12 : 0U) |
                                (flat_ui_fire_release_required ? 1U << 13 : 0U) |
                                (static_cast<std::uint32_t>(raw_turn_sector + 1) << 14);
                            const bool input_changed = last_input_log_sequence == 0 ||
                                raw_pressed != last_raw_pressed ||
                                polled_gameplay.digital_available != last_raw_available ||
                                input_flags != last_input_flags;
                            if (input_changed || input_sample_sequence - last_input_log_sequence >= 90) {
                                std::ostringstream detail;
                                detail << "openvr_raw_input: status=observed;sample_sequence=" << input_sample_sequence
                                       << ";reason=" << (input_changed ? "change" : "heartbeat")
                                       << ";raw_available_mask=0x" << std::hex << polled_gameplay.digital_available
                                       << ";raw_pressed_mask=0x" << raw_pressed
                                       << ";forwarded_available_mask=0x" << gameplay.digital_available << std::dec
                                       << ";weapon_radial=" << polled_gameplay.weapon_radial
                                       << ";radial_available=" << polled_gameplay.radial_available
                                       << ";move_available=" << polled_gameplay.move_available
                                       << ";turn_available=" << polled_gameplay.turn_available
                                       << ";move=" << polled_gameplay.move.x << ',' << polled_gameplay.move.y
                                       << ";turn=" << polled_gameplay.turn.x << ',' << polled_gameplay.turn.y
                                       << ";turn_sector=" << raw_turn_sector
                                       << ";raw_reload=" << polled_gameplay.reload
                                       << ";raw_jump=" << polled_gameplay.jump
                                       << ";raw_kick=" << polled_gameplay.kick
                                       << ";raw_run=" << polled_gameplay.run
                                       << ";raw_crouch=" << polled_gameplay.crouch
                                       << ";raw_fire_left=" << polled_gameplay.fire_left
                                       << ";raw_fire_right=" << polled_gameplay.fire_right
                                       << ";global_left_available=" << actions.ui_pointer_left_active
                                       << ";global_left_held=" << actions.ui_pointer_left
                                       << ";global_right_available=" << actions.ui_pointer_right_active
                                       << ";global_right_held=" << actions.ui_pointer_right
                                       << ";left_shoulder_blocked=" << pointer_gameplay_gate.left_blocked()
                                       << ";right_shoulder_blocked=" << pointer_gameplay_gate.right_blocked()
                                       << ";raw_interact=" << polled_gameplay.interact
                                       << ";raw_weapon_next=" << polled_gameplay.weapon_next
                                       << ";forwarded_interact=" << gameplay.interact
                                       << ";forwarded_weapon_next=" << gameplay.weapon_next
                                       << ";native_gameplay=" << native_gameplay_active
                                       << ";focused=" << runtime_state.focused
                                       << ";dashboard=" << dashboard_visible
                                       << ";forwarded_active=" << gameplay.active;
                                Log(detail.str());
                                last_input_log_sequence = input_sample_sequence;
                                last_raw_pressed = raw_pressed;
                                last_raw_available = polled_gameplay.digital_available;
                                last_input_flags = input_flags;
                            }
                        }
                    }
                    // Keep pose/render fallback independent from gameplay ownership.
                    if (!tracked_poses.hmd.orientation_valid || !tracked_poses.hmd.position_valid)
                        gameplay = {};
                    const bool raw_ui_actions_allowed = input_polled && runtime_state.focused &&
                        !dashboard_visible && tracked_poses.hmd.position_valid &&
                        tracked_poses.hmd.orientation_valid;
                    runtime::UiReleaseInput settings_input{};
                    settings_input.available=raw_ui_actions_allowed;
                    settings_input.global_available=static_cast<std::uint16_t>(
                        (actions.pause_active?1U:0U)|(actions.ui_accept_active?2U:0U)|(actions.ui_back_active?4U:0U)|
                        (actions.ui_select_left_active?8U:0U)|(actions.ui_select_right_active?16U:0U)|
                        (actions.recenter_active?32U:0U)|(actions.ui_pointer_left_active?64U:0U)|(actions.ui_pointer_right_active?128U:0U));
                    settings_input.context_token=settings_context.load(std::memory_order_acquire);
                    settings_input.monotonic_ms=GetTickCount64();
                    settings_input.options=actions.pause;settings_input.accept=actions.ui_accept;settings_input.back=actions.ui_back;
                    settings_input.select_left=actions.ui_select_left;settings_input.select_right=actions.ui_select_right;
                    settings_input.auxiliary=actions.recenter_held;
                    settings_input.shoulder_left=actions.ui_pointer_left;settings_input.shoulder_right=actions.ui_pointer_right;
                    settings_input.gameplay=polled_gameplay;
                    const auto settings_result=input_release_gate.Update(settings_input);
                    runtime::PublishSettingsInputCapture(settings_result.input_captured);
                    const bool ui_actions_allowed=raw_ui_actions_allowed&&!settings_result.input_captured;
                    // Only unavailable/changed input owns this release fence.
                    // Options itself is forwarded immediately on a fresh press.
                    actions.pause_pressed=settings_result.native_pause;
                    if(settings_result.input_captured){
                        gameplay={};recenter=objectives=auxiliary_available=false;
                        (void)create_gesture.Update(false,false,GetTickCount64());
                    }
                    if (!ui_actions_allowed) runtime.InvalidateActionEdges();
                    if (gameplay.active != gameplay_context_active) {
                        ++gameplay_context_generation;
                        gameplay_context_active = gameplay.active;
                    }
                    gameplay.input_context_generation = gameplay_context_generation;
                    gameplay.objectives_event_available = auxiliary_available;
                    if (!input_polled)
                        (void)create_gesture.Update(false,false,GetTickCount64());
                    const bool left_handgrip_valid = input_polled &&
                        hand_poses.left_grip_active &&
                        hand_poses.left_grip.position_valid &&
                        hand_poses.left_grip.orientation_valid;
                    const bool right_handgrip_valid = input_polled &&
                        hand_poses.right_grip_active &&
                        hand_poses.right_grip.position_valid &&
                        hand_poses.right_grip.orientation_valid;
                    reload_haptic_context=left_handgrip_valid&&right_handgrip_valid&&
                        runtime::ReloadHapticInputAvailable(polled_gameplay,gameplay.active,
                            input_polled,runtime_state.focused,dashboard_visible,
                            tracked_poses.hmd,hand_poses.left_grip,hand_poses.right_grip)&&
                        !actions.pause&&!actions.ui_back&&!actions.ui_accept&&!recenter&&!objectives;
                    if(reload_haptic_context){
                        runtime::OpenVrPresentationState current{};
                        reload_haptic_context=runtime.ReadPresentationState(current)&&
                            current.can_render_scene&&current.scene_focus_process_id==current.process_id&&
                            current.input_available&&!current.dashboard_visible&&!current.should_pause;
                    }
                    // Current raw held Triangle and finite right-stick input
                    // gate captured wheel metadata; a delayed wheel cannot buzz
                    // after release. The captured highlight remains authoritative.
                    wheel_haptic_context = right_handgrip_valid &&
                        runtime::WheelHapticInputAvailable(polled_gameplay,
                            gameplay.active, input_polled, runtime_state.focused,
                            dashboard_visible, tracked_poses.hmd, hand_poses.right_grip) &&
                        !actions.pause && !actions.ui_back && !actions.ui_accept && !recenter && !objectives;
                    if (wheel_haptic_context) {
                        runtime::OpenVrPresentationState current{};
                        wheel_haptic_context = runtime.ReadPresentationState(current) &&
                            current.can_render_scene && current.scene_focus_process_id == current.process_id &&
                            current.input_available && !current.dashboard_visible && !current.should_pause;
                        // The mapper clears selection at <= .55. Suppress output
                        // immediately if raw input has already returned to center;
                        // do not derive a sector or selection from that stick.
                        wheel_haptic_deflected = std::hypot(polled_gameplay.turn.x, polled_gameplay.turn.y) > .55F;
                    }
                    const bool left_aim_valid = input_polled &&
                        hand_poses.left_aim_active &&
                        hand_poses.left_aim.position_valid &&
                        hand_poses.left_aim.orientation_valid;
                    const bool right_aim_valid = input_polled &&
                        hand_poses.right_aim_active &&
                        hand_poses.right_aim.position_valid &&
                        hand_poses.right_aim.orientation_valid;
                    FlatUiPointerSample pointer{};
                    const bool flat_mode_active =
                        have_active_presentation_mode &&
                        active_presentation_mode ==
                            d3d9::FramePresentationMode::flat_theater;
                    const bool pointer_allowed =
                        flat_mode_active && flat_theater_anchor_valid && ui_actions_allowed &&
                        active_source_width > 0 && active_source_height > 0 &&
                        texture_width >= active_source_width &&
                        texture_height >= active_source_height;
                    const auto pointer_hand = pointer_ownership.Update(
                        pointer_allowed && !recenter, input_polled,
                        actions.ui_select_left_pressed, actions.ui_select_right_pressed,
                        left_aim_valid || left_handgrip_valid,
                        right_aim_valid || right_handgrip_valid,
                        hand_poses.left_aim_active || hand_poses.left_grip_active,
                        hand_poses.right_aim_active || hand_poses.right_grip_active);
                    if (pointer_allowed) {
                        const auto try_pointer = [&](const runtime::Pose& aim_pose,
                                                     const bool valid,
                                                     const bool using_left_hand) noexcept {
                            if (!valid || pointer.active) return;
                            runtime::FlatTheaterPointerProjection projected{};
                            std::uint32_t draw_width=active_source_width,draw_height=active_source_height;
                            if (active_flat_reference_owner && !runtime::ComputeFlatTheaterMenuRectangle(
                                    eyes,active_source_width,active_source_height,
                                    active_flat_reference_width,active_flat_reference_height,
                                    texture_width,texture_height,draw_width,draw_height)) return;
                            if (!runtime::ProjectFlatTheaterSourcePointer(
                                    flat_theater_anchor_pose, aim_pose,
                                    eyes[0].fov, eyes[1].fov,
                                    active_source_width, active_source_height,
                                    draw_width, draw_height,
                                    texture_width, texture_height, projected)) {
                                return;
                            }
                            pointer.active = true;
                            pointer.using_left_hand = using_left_hand;
                            pointer.claim = pointer_ownership.claim();
                            pointer.u = projected.u;
                            pointer.v = projected.v;
                            pointer.pixel_x = projected.pixel_x;
                            pointer.pixel_y = projected.pixel_y;
                            pointer.beam_origin_valid = projected.beam_origin_valid;
                            pointer.beam_origin_x = projected.beam_origin_x;
                            pointer.beam_origin_y = projected.beam_origin_y;
                            pointer.source_width = active_source_width;
                            pointer.source_height = active_source_height;
                            pointer.ray_distance_m = projected.ray_distance_m;
                        };
                        // A valid tip that misses the screen must not silently
                        // switch to a different ray or the other controller.
                        if (pointer_hand == runtime::UiPointerHand::right)
                            try_pointer(right_aim_valid ? hand_poses.right_aim : hand_poses.right_grip,
                                right_aim_valid || right_handgrip_valid, false);
                        else if (pointer_hand == runtime::UiPointerHand::left)
                            try_pointer(left_aim_valid ? hand_poses.left_aim : hand_poses.left_grip,
                                left_aim_valid || left_handgrip_valid, true);
                        if (pointer.active && flat_ui_pointer.active && !recenter &&
                            pointer.using_left_hand == flat_ui_pointer.using_left_hand &&
                            pointer.source_width == flat_ui_pointer.source_width &&
                            pointer.source_height == flat_ui_pointer.source_height) {
                            constexpr float kPointerSmoothing = 0.40F;
                            pointer.u = flat_ui_pointer.u +
                                (pointer.u - flat_ui_pointer.u) * kPointerSmoothing;
                            pointer.v = flat_ui_pointer.v +
                                (pointer.v - flat_ui_pointer.v) * kPointerSmoothing;
                            pointer.pixel_x = std::min(
                                pointer.source_width - 1U,
                                static_cast<std::uint32_t>(
                                    pointer.u * static_cast<float>(pointer.source_width)));
                            pointer.pixel_y = std::min(
                                pointer.source_height - 1U,
                                static_cast<std::uint32_t>(
                                    pointer.v * static_cast<float>(pointer.source_height)));
                        }
                        pointer.select_down = pointer.active &&
                            runtime::UiPointerSelect(pointer_hand, actions.ui_select_left, actions.ui_select_right);
                        pointer.select_pressed = pointer.active &&
                            runtime::UiPointerSelect(pointer_hand,
                                actions.ui_select_left_pressed, actions.ui_select_right_pressed);
                        if (pointer.select_down) flat_ui_fire_release_required = true;
                    }
                    flat_ui_pointer = pointer;
                    if (!PublishFlatUiPointer(flat_ui_pointer)) {
                        pointer_ownership.Suspend();
                        if (flat_ui_pointer.active && !flat_ui_rejection_logged)
                            Log("flat_ui_pointer: status=released;reason=game_input_rejected_or_mouse_priority");
                        flat_ui_rejection_logged = true;
                        flat_ui_pointer = {};
                    } else if (flat_ui_pointer.active) flat_ui_rejection_logged = false;
                    ++flat_ui_pointer_sequence;
                    if (flat_ui_pointer.active &&
                        ShouldLogSequence(flat_ui_pointer_sequence)) {
                        std::ostringstream line;
                        line << "flat_ui_pointer: status=hit"
                             << ";hand=" << (flat_ui_pointer.using_left_hand ? "left" : "right")
                             << ";activation=automatic;pose=tip_with_grip_fallback"
                             << ";u=" << std::fixed << std::setprecision(4) << flat_ui_pointer.u
                             << ";v=" << flat_ui_pointer.v
                             << ";pixel=" << flat_ui_pointer.pixel_x << ',' << flat_ui_pointer.pixel_y
                             << ";beam_origin=";
                        if (flat_ui_pointer.beam_origin_valid) {
                            line << flat_ui_pointer.beam_origin_x << ','
                                 << flat_ui_pointer.beam_origin_y;
                        } else {
                            line << "invalid";
                        }
                        line
                             << ";source=" << flat_ui_pointer.source_width << 'x'
                             << flat_ui_pointer.source_height
                             << ";select=" << (flat_ui_pointer.select_down ? "true" : "false")
                             << ";smoothing=0.40"
                             << ";visual=cyan_beam_reticle"
                             << ";route=flat_theater_menu_pointer";
                        Log(line.str());
                    }
                    {
                        std::lock_guard lock(tracking_mutex);
                        latest_ui_context_token=settings_input.context_token;
                        latest_settings_capture=settings_result.input_captured;
                        if(settings_result.input_captured)recenter_pending=false;
                        latest_pose = tracked_poses.hmd;
                        latest_left_controller = left_handgrip_valid
                            ? hand_poses.left_grip
                            : runtime::Pose{};
                        latest_right_controller = right_handgrip_valid
                            ? hand_poses.right_grip
                            : runtime::Pose{};
                        latest_left_aim = left_aim_valid
                            ? hand_poses.left_aim
                            : runtime::Pose{};
                        latest_right_aim = right_aim_valid
                            ? hand_poses.right_aim
                            : runtime::Pose{};
                        if (latest_left_handgrip_active != left_handgrip_valid ||
                            latest_right_handgrip_active != right_handgrip_valid ||
                            pose_sequence == 0) {
                            std::ostringstream line;
                            line << "openvr_controller_pose: source=handgrip"
                                 << ";left_active="
                                 << (left_handgrip_valid ? "true" : "false")
                                 << ";right_active="
                                 << (right_handgrip_valid ? "true" : "false")
                                 << ";raw_role_fallback=false";
                            Log(line.str());
                        }
                        latest_left_handgrip_active = left_handgrip_valid;
                        latest_right_handgrip_active = right_handgrip_valid;
                        if (latest_left_aim_active != left_aim_valid ||
                            latest_right_aim_active != right_aim_valid ||
                            pose_sequence == 0) {
                            std::ostringstream line;
                            line << "openvr_controller_pose: source=tip"
                                 << ";left_active="
                                 << (left_aim_valid ? "true" : "false")
                                 << ";right_active="
                                 << (right_aim_valid ? "true" : "false")
                                 << ";purpose=weapon_aim";
                            Log(line.str());
                        }
                        latest_left_aim_active = left_aim_valid;
                        latest_right_aim_active = right_aim_valid;
                        latest_gameplay = gameplay;
                        objectives_pending.Observe(auxiliary_available,
                            gameplay.active && !gameplay.weapon_radial, objectives);
                        // Finger samples are gameplay presentation values. A
                        // failed poll or focus/menu/tracking loss must discard
                        // them, even if the skeletal source remains active.
                        latest_left_fingers = gameplay.active && left_handgrip_valid
                            ? hand_poses.left_fingers : runtime::FingerTrackingState{};
                        latest_right_fingers = gameplay.active && right_handgrip_valid
                            ? hand_poses.right_fingers : runtime::FingerTrackingState{};
                        latest_ui_actions_allowed = ui_actions_allowed;
                        latest_ui_select_left = latest_ui_actions_allowed && actions.ui_select_left;
                        latest_ui_select_right = latest_ui_actions_allowed && actions.ui_select_right;
                        latest_ui_accept = latest_ui_actions_allowed && actions.ui_accept;
                        latest_ui_back = latest_ui_actions_allowed && actions.ui_back;
                        if (!latest_ui_actions_allowed) {
                            ui_select_left_pressed_pending = false;
                            ui_select_right_pressed_pending = false;
                            ui_accept_pressed_pending = false;
                            ui_back_pressed_pending = false;
                            pause_pressed_pending = false;
                        }
                        if (latest_ui_actions_allowed && actions.ui_select_left_pressed) {
                            ui_select_left_pressed_pending = true;
                        }
                        if (latest_ui_actions_allowed && actions.ui_select_right_pressed) {
                            ui_select_right_pressed_pending = true;
                        }
                        if (latest_ui_actions_allowed && actions.ui_accept_pressed) {
                            ui_accept_pressed_pending = true;
                        }
                        if (latest_ui_actions_allowed && actions.ui_back_pressed) {
                            ui_back_pressed_pending = true;
                        }
                        if (latest_ui_actions_allowed && actions.pause_pressed) {
                            pause_pressed_pending = true;
                        }
                        ++pose_sequence;
                        if (recenter) {recenter_pending = true;neural_processor.Invalidate();}
                        if(polled_gameplay.turn_available&&polled_gameplay.turn.x!=0.F)neural_processor.Invalidate();
                    }
                    ++pose_updates;
                } else {
                    input_release_gate.Invalidate();runtime::PublishSettingsInputCapture(true);
                    runtime.InvalidateActionEdges();
                    (void)create_gesture.Update(false,false,GetTickCount64());
                    pointer_ownership.Suspend();
                    flat_ui_pointer = {};
                    PublishFlatUiPointer(flat_ui_pointer);
                    std::lock_guard lock(tracking_mutex);
                    latest_settings_capture=true;latest_ui_context_token=0;recenter_pending=false;
                    latest_gameplay = {};
                    objectives_pending.Observe(false,false,false);
                    latest_left_fingers = {};
                    latest_right_fingers = {};
                    if (gameplay_context_active) ++gameplay_context_generation;
                    gameplay_context_active = false;
                    latest_pose = {};
                    latest_ui_actions_allowed = false;
                    latest_ui_accept = latest_ui_back = false;
                    ui_select_left_pressed_pending = ui_select_right_pressed_pending = false;
                    ui_accept_pressed_pending = ui_back_pressed_pending = false;
                    pause_pressed_pending = false;
                }

                wheel_haptics.UpdateNativeContext(feedback_context.Snapshot(),
                    std::chrono::steady_clock::now());
                wheel_haptics.UpdateContext(wheel_haptic_context, gameplay_context_generation,
                    std::chrono::steady_clock::now());
                reload_haptics.UpdateContext(reload_haptic_context,gameplay_context_generation,
                    feedback_context.Snapshot(),std::chrono::steady_clock::now());
                reload_haptics.UpdateOwner(reload_feedback_owner.load(std::memory_order_acquire));
                bow_haptics.UpdateContext(reload_haptic_context,gameplay_context_generation,
                    feedback_context.Snapshot(),std::chrono::steady_clock::now());
                bow_haptics.UpdateOwner(bow_feedback_owner.load(std::memory_order_acquire));
                const auto native_feedback_context = feedback_context.Snapshot();
                if (!reload_haptic_context ||
                    !runtime::GameplayUiFeedbackContextMailbox::Available(native_feedback_context)) {
                    flourish_context_since = {};
                } else if (flourish_context_since == runtime::UiHapticTime{} ||
                           flourish_native_context != native_feedback_context) {
                    flourish_context_since = std::chrono::steady_clock::now();
                    flourish_baseline_capture = {};
                }
                flourish_native_context = native_feedback_context;
                d3d9::StereoCpuFrame frame{};
                neural_processor.ObserveContext(pose_ok&&runtime_state.focused&&runtime_state.connected&&
                    runtime_state.tracking_valid&&!dashboard_visible);
                const auto neural_preferences=runtime::CurrentGraphicsPreferences();
                neural_processor.SetRequested(neural_preferences.values.neural,neural_preferences.revision);
                std::uint64_t incoming_fixed_authority_epoch = 0;
                bool have_new_frame = fixed_outputs
                    ? fixed_frame_mailbox.Consume(mailbox, frame, incoming_fixed_authority_epoch)
                    : mailbox.WaitConsumeLatest(frame, cadence.scene_submission_allowed(dashboard_visible) ? 0U : 2U);
                bool neural_packet_discarded=false;
                const bool held_neural_pair=neural_processor.busy();
                if(held_neural_pair&&have_new_frame){
                    if(frame.device_id!=active_device_id||frame.generation!=active_generation||
                       frame.presentation_mode!=active_presentation_mode||frame.gameplay_reticle.scope_view){
                        neural_processor.Invalidate();
                    }else{
                        // Keep the already displayed native pair and pose while
                        // its private proxy/result completes. Drop newer packets,
                        // releasing their producer leases through ordinary RAII.
                        if(frame.transport==d3d9::StereoFrameTransport::cpu_bgrx)mailbox.Recycle(std::move(frame));
                        have_new_frame=false;neural_packet_discarded=true;
                    }
                }
                const bool neural_context=pose_ok&&runtime_state.focused&&runtime_state.connected&&
                    runtime_state.tracking_valid&&!dashboard_visible&&!fixed_outputs&&
                    active_presentation_mode==d3d9::FramePresentationMode::native_stereo;
                const bool neural_completed=neural_processor.Pump(d3d11.device(),d3d11.context(),
                    {textures[0].Get(),textures[1].Get()},active_capture_sequence,active_device_id,active_generation,neural_context);
                if(neural_completed){
                    active_diagnostic_present_sequence = 0;
                    std::uint64_t replay_left=0,replay_right=0;double replay_hash=0,replay_upload=0;
                    D3D9SharedTextureCopyTiming replay_timing{};
                    auto& retained=neural_processor.RetainedFrame();
                    if(!UploadFrame(d3d11,shared_bridge,subtitle_capture,retained,0,{},flat_pointer_scratch,flat_menu_compositor,
                        menu_gpu_disabled,spatial_processor,neural_processor,neural_preferences.revision,true,true,
                        neural_preferences.values,spatial_disabled,false,textures,texture_width,texture_height,texture_format,
                        replay_left,replay_right,replay_hash,replay_upload,replay_timing)){
                        cadence.Invalidate();neural_processor.Invalidate();
                    }
                }
                if(neural_options.enabled&&FAILED(d3d11.device()->GetDeviceRemovedReason())){
                    cadence.ConsumerFailed();SetError("Neural consumer device removed");break;
                }
                {
                    using runtime::NeuralState;
                    const std::string_view state=neural_processor.status();
                    NeuralState visible=NeuralState::fallback;
                    if(!neural_preferences.values.neural)visible=NeuralState::off;
                    else if(!neural_options.enabled||state=="unavailable"||state=="helper_unavailable")visible=NeuralState::unavailable;
                    else if(state=="starting")visible=NeuralState::starting;
                    else if(state=="warming")visible=NeuralState::warming;
                    else if(state=="applied")visible=NeuralState::active;
                    else if(state=="capture_pending"||state=="processing"||state=="resolve_pending")visible=NeuralState::processing;
                    else if(state=="helper_failed"||state=="disabled_after_failures"||state=="exception_bypass")visible=NeuralState::failed;
                    runtime::PublishNeuralStatus(visible,neural_processor.applied_pairs());
                }
                std::uint64_t left_hash = 0;
                std::uint64_t right_hash = 0;
                double hash_ms = 0.0;
                double upload_ms = 0.0;
                D3D9SharedTextureCopyTiming shared_timing{};
                if (have_new_frame) {
                    const std::uint64_t incoming_transport_sequence =
                        frame.transport_sequence != 0
                            ? frame.transport_sequence
                            : frame.capture_sequence;
                    const bool stale = active_transport_sequence != 0 &&
                        incoming_transport_sequence <= active_transport_sequence;
                    const bool stale_generation = active_generation != 0 &&
                        (frame.generation < active_generation ||
                         (frame.generation == active_generation &&
                          frame.device_id != active_device_id));
                    if (stale || stale_generation ||
                        (fixed_outputs && !fixed_frame_authority.Allows(incoming_fixed_authority_epoch))) {
                        flourish_context_since = {};
                        bow_haptics.UpdateContext(false,gameplay_context_generation,
                            feedback_context.Snapshot(),std::chrono::steady_clock::now());
                        ++rejected_frames;
                        Log("native_stereo_presenter_frame: status=rejected reason=stale frame_sequence=" +
                            std::to_string(frame.capture_sequence));
                    } else {
                        if (frame.generation != active_generation ||
                            frame.device_id != active_device_id) {
                            last_flourish_capture_sequence = 0;
                            flourish_resource_since = std::chrono::steady_clock::now();
                            flourish_baseline_capture = {};
                            hud_text_compositor.ResetReadingAnchor();
                            flat_theater_anchor_valid = false;
                            for (auto& texture : textures) texture.Reset();
                            shared_bridge.ResetOpenedResources();
                            texture_width = 0;
                            texture_height = 0;
                            texture_format = DXGI_FORMAT_UNKNOWN;
                            active_generation = frame.generation;
                            active_device_id = frame.device_id;
                            active_transport_sequence = 0;
                            active_render_pose_sequence = 0;
                            active_diagnostic_present_sequence = 0;
                            active_render_hmd_pose = {};
                            active_source_width = 0;
                            active_source_height = 0;
                            cadence.Invalidate();
                        }
                        const bool shared_frame = frame.transport ==
                            d3d9::StereoFrameTransport::d3d9ex_shared_texture;
                        const auto shared_stats_before = shared_bridge.stats();
                        if(menu_gpu_disabled) frame.flat_reference_width=frame.flat_reference_height=frame.flat_reference_owner=0;
                        bool flat_reference_changed =
                            active_flat_reference_width != frame.flat_reference_width ||
                            active_flat_reference_height != frame.flat_reference_height ||
                            active_flat_reference_owner != frame.flat_reference_owner;
                        if(frame.presentation_mode==d3d9::FramePresentationMode::flat_theater) {
                            hud_text_compositor.ResetReadingAnchor();
                        }
                        if (flat_reference_changed) {
                            pointer_ownership.Suspend();
                            flat_ui_pointer = {};
                            PublishFlatUiPointer(flat_ui_pointer);
                        }
                        // Publication has its own short lock and never waits on
                        // the menu owner's persistence lock or reads the file.
                        // Apply one coherent tuple only at a fresh capture; old
                        // images retain their existing processing on repeats.
                        const auto published_graphics=runtime::CurrentGraphicsPreferences();
                        if(published_graphics.revision!=active_graphics.revision) {
                            active_graphics=published_graphics;
                            // A deliberate new OK may retry optional setup on a
                            // healthy consumer. A terminal consumer never reaches
                            // this loop again and cannot be revived by settings.
                            spatial_disabled=false;
                            std::ostringstream line;line<<"native_stereo_graphics: status=settings_applied;revision="
                                <<active_graphics.revision<<";frame_sequence="<<frame.capture_sequence
                                <<";active="<<runtime::GraphicsEffectsActive(active_graphics.values)
                                <<";horse_comfort="<<unsigned(active_graphics.values.horse_comfort)
                                <<";color_enabled="<<active_graphics.values.enabled
                                <<";sharpness="<<active_graphics.values.sharpness
                                <<";contrast="<<active_graphics.values.contrast
                                <<";saturation="<<active_graphics.values.saturation
                                <<";gamma="<<active_graphics.values.gamma
                                <<";edge_smoothing="<<active_graphics.values.edge_smoothing;
                            Log(line.str());
                        }
                        if (fixed_outputs) cadence.Invalidate();
                        // A rejected upload can replace or write the destination
                        // before it fails. Only a fresh commit can associate
                        // those textures with a diagnostic Present.
                        active_diagnostic_present_sequence = 0;
                        const bool uploaded = (!fixed_outputs || fixed_frame_authority.Allows(incoming_fixed_authority_epoch)) && UploadFrame(
                                d3d11, shared_bridge, subtitle_capture, frame, incoming_fixed_authority_epoch, flat_ui_pointer,
                                flat_pointer_scratch, flat_menu_compositor, menu_gpu_disabled,
                                spatial_processor, neural_processor, active_graphics.revision,
                                pose_ok&&runtime_state.focused&&runtime_state.connected&&runtime_state.tracking_valid&&!dashboard_visible,
                                false,
                                active_graphics.values, spatial_disabled, flat_reference_changed,
                                textures, texture_width, texture_height, texture_format,
                                left_hash, right_hash, hash_ms, upload_ms, shared_timing);
                        if (!uploaded) subtitle_capture.DiscardUnsubmitted();
                        // An optional filter setup failure may fall back to a
                        // healthy native pair. Removed consumer resources may
                        // already contain partial writes: revoke old/new cadence
                        // and leave the worker before any repeat or submission.
                        if((neural_processor.enabled()||runtime::GraphicsEffectsActive(active_graphics.values)||active_graphics.values.horse_comfort>0||
                            frame.gameplay_reticle.scope_view)&&
                           FAILED(d3d11.device()->GetDeviceRemovedReason())) {
                            cadence.ConsumerFailed();
                            SetError("graphics consumer device removed; presenter restart required");
                            Log("native_stereo_graphics: status=consumer_lost;submission=revoked;session=stopped");
                            break;
                        }
                        if(!flat_reference_changed && active_flat_reference_owner!=frame.flat_reference_owner) {
                            flat_reference_changed=true;
                            pointer_ownership.Suspend();flat_ui_pointer={};PublishFlatUiPointer(flat_ui_pointer);
                        }
                        const auto shared_stats_after = shared_bridge.stats();
                        log_retired_leases(shared_stats_after.copy_fences_completed);
                        if (uploaded && (!fixed_outputs ||
                            (fixed_frame_authority.Allows(incoming_fixed_authority_epoch) &&
                             fixed_outputs->HealthyEndpoints(d3d11.device(), d3d11.context())))) {
                            // Feedback observes only fresh accepted captures;
                            // compositor repeats, rejected uploads and stale
                            // metadata never produce events. Resource replacement
                            // and context reacquisition establish silent baselines.
                            const bool native_feedback_frame =
                                frame.presentation_mode == d3d9::FramePresentationMode::native_stereo &&
                                frame.hud_text.frame_sequence == frame.capture_sequence &&
                                frame.render_pose_sequence != 0 &&
                                frame.render_hmd_pose.orientation_valid && frame.render_hmd_pose.position_valid;
                            if (native_feedback_frame) {
                                // Upload may span a native loss/reacquire edge.
                                wheel_haptics.UpdateNativeContext(feedback_context.Snapshot(),
                                    std::chrono::steady_clock::now());
                                const auto pulse = wheel_haptics.Observe(frame.hud_text.ui.wheel,
                                    frame.capture_sequence, frame.generation, frame.device_id,
                                    frame.capture_time, std::chrono::steady_clock::now(),
                                    frame.hud_text.feedback_context_token);
                                if (pulse && wheel_haptic_deflected) {
                                    const bool delivered = feedback_context.Matches(frame.hud_text.feedback_context_token) &&
                                        runtime.SubmitUiHapticPulse(*pulse);
                                    // No delivery failure is retained for retry;
                                    // context failures also require a fresh baseline.
                                    if (!delivered) wheel_haptics.UpdateContext(false,
                                        gameplay_context_generation, std::chrono::steady_clock::now());
                                    runtime::OptionalUiHapticDiagnostic([&] {
                                    std::ostringstream feedback;
                                    feedback << "openvr_ui_haptic: event=wheel_highlight;hand=right"
                                             << ";status=" << (delivered ? "submitted" : "dropped")
                                             << ";frame_sequence=" << frame.capture_sequence
                                             << ";device_id=" << frame.device_id
                                             << ";generation=" << frame.generation
                                             << ";context_generation=" << gameplay_context_generation
                                             << ";sector=" << frame.hud_text.ui.wheel.selected
                                             << ";duration_seconds=" << pulse->duration_seconds
                                             << ";frequency_hz=" << pulse->frequency_hz
                                             << ";amplitude=" << pulse->amplitude;
                                    Log(feedback.str());
                                    });
                                }
                                const auto reload_now=std::chrono::steady_clock::now();
                                reload_haptics.UpdateOwner(reload_feedback_owner.load(std::memory_order_acquire));
                                reload_haptics.UpdateContext(reload_haptic_context,gameplay_context_generation,
                                    feedback_context.Snapshot(),reload_now);
                                const auto reload_pulse=reload_haptics.Observe(frame.hud_text.reload_feedback,
                                    frame.capture_sequence,frame.generation,frame.device_id,
                                    frame.capture_time,reload_now,frame.hud_text.feedback_context_token);
                                if(reload_pulse){
                                    const bool delivered=feedback_context.Matches(frame.hud_text.feedback_context_token)&&
                                        reload_feedback_owner.load(std::memory_order_acquire)==frame.hud_text.reload_feedback.owner_token&&
                                        runtime.SubmitUiHapticPulse(*reload_pulse);
                                    if(!delivered)reload_haptics.UpdateContext(false,gameplay_context_generation,
                                        feedback_context.Snapshot(),std::chrono::steady_clock::now());
                                    if(frame.hud_text.reload_feedback.diagnostics)runtime::OptionalUiHapticDiagnostic([&]{
                                        std::ostringstream feedback;
                                        feedback<<"openvr_reload_haptic: event="
                                            <<(frame.hud_text.reload_feedback.ejected?"ejected":
                                                frame.hud_text.reload_feedback.unload_refused?"unload_refused":
                                                frame.hud_text.reload_feedback.accepted?"insert_accepted":"zone_entered")<<";hand="
                                            <<(reload_pulse->hand==runtime::UiHapticHand::left?"left":"right")
                                            <<";status="<<(delivered?"submitted":"dropped")
                                            <<";frame_sequence="<<frame.capture_sequence
                                            <<";device_id="<<frame.device_id<<";generation="<<frame.generation
                                            <<";context_generation="<<gameplay_context_generation
                                            <<";feedback_owner="<<frame.hud_text.reload_feedback.owner_token
                                            <<";duration_seconds="<<reload_pulse->duration_seconds
                                            <<";frequency_hz="<<reload_pulse->frequency_hz
                                            <<";amplitude="<<reload_pulse->amplitude;
                                        Log(feedback.str());
                                    });
                                }
                                const auto bow_now=std::chrono::steady_clock::now();
                                bow_haptics.UpdateOwner(bow_feedback_owner.load(std::memory_order_acquire));
                                bow_haptics.UpdateContext(reload_haptic_context,gameplay_context_generation,
                                    feedback_context.Snapshot(),bow_now);
                                const auto bow_pulse=bow_haptics.Observe(frame.hud_text.bow_feedback,
                                    frame.capture_sequence,frame.generation,frame.device_id,
                                    frame.capture_time,bow_now,frame.hud_text.feedback_context_token);
                                if(bow_pulse){
                                    const bool delivered=feedback_context.Matches(frame.hud_text.feedback_context_token)&&
                                        bow_feedback_owner.load(std::memory_order_acquire)==frame.hud_text.bow_feedback.owner_token&&
                                        runtime.SubmitUiHapticPulse(*bow_pulse);
                                    if(!delivered)bow_haptics.UpdateContext(false,gameplay_context_generation,
                                        feedback_context.Snapshot(),std::chrono::steady_clock::now());
                                }
                            } else {
                                flourish_context_since = {};
                                wheel_haptics.UpdateContext(false,gameplay_context_generation,
                                    std::chrono::steady_clock::now());
                                reload_haptics.UpdateContext(false,gameplay_context_generation,
                                    feedback_context.Snapshot(),std::chrono::steady_clock::now());
                                bow_haptics.UpdateContext(false,gameplay_context_generation,
                                    feedback_context.Snapshot(),std::chrono::steady_clock::now());
                            }
                            if (shared_frame) {
                                // Frame-copy ordinals retain the exact retirement
                                // association without allocating a telemetry
                                // record for every unsampled GPU frame.
                                if (ShouldLogSequence(frame.capture_sequence)) {
                                    pending_lease_telemetry.push_back(LeaseTelemetry{
                                        .device_id = frame.device_id,
                                        .generation = frame.generation,
                                        .frame_sequence = frame.capture_sequence,
                                        .slot = frame.producer_slot,
                                        .copy_ordinal = shared_stats_after.frames_copied,
                                    });
                                    std::ostringstream acquired;
                                    acquired << "native_stereo_startup_event: event=lease_acquired"
                                             << ";thread_id=" << GetCurrentThreadId()
                                             << ";device=0x" << std::hex << frame.device_id << std::dec
                                             << ";generation=" << frame.generation
                                             << ";frame_sequence=" << frame.capture_sequence
                                             << ";slot=" << frame.producer_slot;
                                    Log(acquired.str());
                                }

                                if (shared_stats_after.resources_opened >
                                    shared_stats_before.resources_opened) {
                                    std::ostringstream opened;
                                    opened << "native_stereo_startup_event: event=shared_resource_opened"
                                           << ";thread_id=" << GetCurrentThreadId()
                                           << ";device=0x" << std::hex << frame.device_id << std::dec
                                           << ";generation=" << frame.generation
                                           << ";frame_sequence=" << frame.capture_sequence
                                           << ";slot=" << frame.producer_slot
                                           << ";count="
                                           << (shared_stats_after.resources_opened -
                                               shared_stats_before.resources_opened)
                                           << ";hr=0x0";
                                    Log(opened.str());
                                }
                                if (ShouldLogSequence(frame.capture_sequence)) {
                                    std::ostringstream queued;
                                    queued << "native_stereo_startup_event: event=copy_resource_queued"
                                           << ";thread_id=" << GetCurrentThreadId()
                                           << ";device=0x" << std::hex << frame.device_id << std::dec
                                           << ";generation=" << frame.generation
                                           << ";frame_sequence=" << frame.capture_sequence
                                           << ";slot=" << frame.producer_slot
                                           << ";pending_fences="
                                           << shared_timing.pending_copy_fences;
                                    Log(queued.str());
                                }
                            }
                            const bool first_presentable_frame = !cadence.presentable();
                            const bool mode_changed = !have_active_presentation_mode ||
                                active_presentation_mode != frame.presentation_mode;
                            const auto commit_upload = [&]() noexcept {
                                if(frame.presentation_mode==d3d9::FramePresentationMode::flat_theater &&
                                    (!flat_theater_anchor_valid||mode_changed||flat_reference_changed)) {
                                    flat_theater_anchor_pose=frame.render_hmd_pose;
                                    flat_theater_anchor_valid=true;
                                }
                                active_capture_sequence = frame.capture_sequence;
                                active_transport_sequence = incoming_transport_sequence;
                                active_capture_time = frame.capture_time;
                                active_render_pose_sequence = frame.render_pose_sequence;
                                if (frame.presentation_mode == d3d9::FramePresentationMode::native_stereo)
                                    active_diagnostic_present_sequence = frame.diagnostic_present_sequence;
                                active_render_hmd_pose = frame.render_hmd_pose;
                                active_source_width = FrameWidth(frame);
                                active_flat_reference_width = frame.flat_reference_width;
                                active_flat_reference_height = frame.flat_reference_height;
                                active_flat_reference_owner = frame.flat_reference_owner;
                                active_source_height = FrameHeight(frame);
                                active_presentation_mode = frame.presentation_mode;
                                active_fixed_authority_epoch = incoming_fixed_authority_epoch;
                                have_active_presentation_mode = true;
                                cadence.FrameUploaded();
                                return true;
                            };
                            const bool committed = fixed_outputs
                                ? fixed_frame_authority.Execute(incoming_fixed_authority_epoch, commit_upload)
                                : commit_upload();
                            if (!committed) {
                                flourish_context_since = {};
                                cadence.Invalidate();
                                ++rejected_frames;
                                if (frame.transport == d3d9::StereoFrameTransport::cpu_bgrx)
                                    mailbox.Recycle(std::move(frame));
                                continue;
                            }
                            if (native_feedback_frame && frame.capture_sequence > last_flourish_capture_sequence) {
                                // Consume this capture sequence before optional delivery.
                                last_flourish_capture_sequence = frame.capture_sequence;
                                const auto now = std::chrono::steady_clock::now();
                                constexpr auto maximum_age = runtime::ReloadInsertionHaptics::maximum_age;
                                const auto baseline = std::exchange(flourish_baseline_capture, {});
                                if (flourish_context_since != runtime::UiHapticTime{} &&
                                    frame.device_id != 0 && frame.generation != 0 &&
                                    frame.capture_time >= flourish_context_since &&
                                    frame.capture_time >= flourish_resource_since && frame.capture_time >= baseline &&
                                    frame.capture_time <= now && now - frame.capture_time <= maximum_age &&
                                    frame.hud_text.feedback_context_token == flourish_native_context &&
                                    feedback_context.Matches(flourish_native_context)) {
                                    flourish_baseline_capture = frame.capture_time;
                                }
                                const auto& flourish = frame.hud_text.flourish_feedback;
                                if (flourish_baseline_capture != runtime::UiHapticTime{} &&
                                    baseline != runtime::UiHapticTime{} && now - baseline <= maximum_age &&
                                    flourish.hand_mask != 0 && (flourish.hand_mask & ~0x3U) == 0 &&
                                    flourish.event_sequence == frame.capture_sequence &&
                                    flourish.input_generation != 0 &&
                                    flourish.input_generation == gameplay_context_generation &&
                                    flourish.native_context == flourish_native_context) {
                                    const auto pulse_hand = [&](std::size_t index, runtime::UiHapticHand hand) {
                                        if ((flourish.hand_mask & (1U<<index)) && flourish.owners[index] &&
                                            flourish.owners[index]==flourish_feedback_owners[index].load(std::memory_order_acquire) &&
                                            (!fixed_outputs || fixed_frame_authority.Allows(incoming_fixed_authority_epoch)) &&
                                            feedback_context.Matches(flourish.native_context)) {
                                            (void)runtime.SubmitUiHapticPulse({hand, .010F, 100.F, .12F});
                                        }
                                    };
                                    pulse_hand(0, runtime::UiHapticHand::right);
                                    pulse_hand(1, runtime::UiHapticHand::left);
                                }
                            }
                            if (fixed_outputs && frame.presentation_mode == d3d9::FramePresentationMode::flat_theater &&
                                frame.capture_sequence && frame.render_pose_sequence &&
                                frame.render_hmd_pose.orientation_valid && frame.render_hmd_pose.position_valid &&
                                !fixed_theater_capture_initialized) {
                                fixed_theater_capture_initialized = true;
                                SnapshotFixedOutputs();
                            }
                            ++frames_uploaded;
                            if (mode_changed || flat_reference_changed) {
                                Log(std::string("native_stereo_presenter_transition: status=content_mode mode=") +
                                    (frame.presentation_mode == d3d9::FramePresentationMode::flat_theater
                                         ? "flat_theater"
                                         : "native_stereo"));
                                if (frame.presentation_mode ==
                                    d3d9::FramePresentationMode::flat_theater) {
                                    runtime::FlatTheaterEyePlacement left_placement{};
                                    runtime::FlatTheaterEyePlacement right_placement{};
                                    std::uint32_t draw_width=FrameWidth(frame),draw_height=FrameHeight(frame);
                                    if (frame.flat_reference_owner) (void)runtime::ComputeFlatTheaterMenuRectangle(
                                        eyes,FrameWidth(frame),FrameHeight(frame),frame.flat_reference_width,
                                        frame.flat_reference_height,texture_width,texture_height,draw_width,draw_height);
                                    if (runtime::ComputeFlatTheaterEyePlacement(
                                            eyes[0], draw_width, draw_height,
                                            texture_width, texture_height, left_placement) &&
                                        runtime::ComputeFlatTheaterEyePlacement(
                                            eyes[1], draw_width, draw_height,
                                            texture_width, texture_height, right_placement)) {
                                        std::ostringstream geometry;
                                        geometry << "native_stereo_flat_theater_geometry: status=active"
                                                 << ";plane_distance_m=1.500"
                                                 << ";texture=" << texture_width << 'x' << texture_height
                                                 << ";source=" << FrameWidth(frame) << 'x'
                                                 << FrameHeight(frame)
                                                 << ";logical_reference=" << frame.flat_reference_width << 'x'
                                                 << frame.flat_reference_height
                                                 << ";visible_rectangle=" << draw_width << 'x' << draw_height
                                                 << ";menu_owner=" << frame.flat_reference_owner
                                                 << ";left_texture_identity=" << textures[0].Get()
                                                 << ";right_texture_identity=" << textures[1].Get()
                                                 << ";allocation_policy=source_only"
                                                 << ";left_offset=" << left_placement.left << ','
                                                 << left_placement.top
                                                 << ";right_offset=" << right_placement.left << ','
                                                 << right_placement.top
                                                 << ";binocular_projection=eye_to_head_fov";
                                        Log(geometry.str());
                                    }
                                }
                            }
                            if (first_presentable_frame) {
                                Log("native_stereo_presenter_transition: status=scene_ready action=claim_compositor_focus_with_presentable_content");
                                LogPresentationState(runtime, "frame_ready");
                            }
                            if (active_diagnostic_present_sequence) {
                                try {
                                    std::ostringstream receipt;
                                    receipt << "native_stereo_luma_presenter: stage=upload frame_sequence="
                                            << frame.capture_sequence << ";render_pose_sequence=" << frame.render_pose_sequence
                                            << ";device=" << frame.device_id << ";generation=" << frame.generation
                                            << ";presentation_mode=native_stereo;route_present_sequence="
                                            << active_diagnostic_present_sequence
                                            << ";frame_age_ms=" << PoseAgeMilliseconds(frame.capture_time);
                                    Log(receipt.str());
                                } catch (...) {} // Diagnostics cannot interrupt presentation.
                            }
                            if (ShouldLogSequence(frame.capture_sequence)) {
                                D3D11_TEXTURE2D_DESC left_desc{}, right_desc{};
                                if (textures[0]) textures[0]->GetDesc(&left_desc);
                                if (textures[1]) textures[1]->GetDesc(&right_desc);
                                const bool frame_uses_shared_transport = frame.transport ==
                                    d3d9::StereoFrameTransport::d3d9ex_shared_texture;
                                std::ostringstream line;
                                line << "native_stereo_presenter_frame: status=new frame_sequence="
                                     << frame.capture_sequence
                                     << ";render_pose_sequence=" << frame.render_pose_sequence
                                     << ";generation=" << frame.generation
                                     << ";source=" << FrameWidth(frame) << 'x' << FrameHeight(frame)
                                     << ";left_texture=" << left_desc.Width << 'x' << left_desc.Height
                                     << ";right_texture=" << right_desc.Width << 'x' << right_desc.Height
                                     << ";presentation_mode="
                                      << (frame.presentation_mode == d3d9::FramePresentationMode::flat_theater
                                              ? "flat_theater"
                                              : "native_stereo")
                                     << ";transport=";
                                if (frame_uses_shared_transport) {
                                    line << "d3d9ex_shared_texture_ring";
                                } else if (frame.transport ==
                                           d3d9::StereoFrameTransport::classic_d3d9_locked_systemmem) {
                                    line << "classic_d3d9_locked_systemmem_fallback";
                                } else {
                                    line << "cpu_bgrx";
                                }
                                line
                                     << ";left_hash=" << left_hash
                                     << ";right_hash=" << right_hash
                                     << ";distinct_eye_content="
                                     << (frame.presentation_mode == d3d9::FramePresentationMode::flat_theater
                                             ? "not_required"
                                             : (frame_uses_shared_transport ? "not_cpu_sampled" : "true"))
                                     << ";eye_resources_distinct="
                                     << (frame_uses_shared_transport ? "true" : "not_applicable")
                                     << ";distinct_check="
                                     << (frame.presentation_mode == d3d9::FramePresentationMode::flat_theater
                                              ? "not_required_flat_theater"
                                              : (frame_uses_shared_transport
                                                     ? "separate_shared_eye_resources"
                                                     : "sampled_hash"))
                                     << ";hash_mode="
                                     << (frame_uses_shared_transport ? "disabled_gpu_resident" : "sampled_telemetry")
                                     << std::fixed << std::setprecision(3)
                                     << ";hash_ms=" << hash_ms
                                     << ";upload_ms=" << upload_ms
                                     << ";shared_open_ms=" << shared_timing.open_ms
                                     << ";consumer_gpu_copy_queue_ms="
                                     << shared_timing.copy_queue_ms
                                     << ";consumer_wait_ms=" << shared_timing.consumer_wait_ms
                                     << ";consumer_pending_fences="
                                     << shared_timing.pending_copy_fences
                                     << ";frame_age_ms="
                                     << PoseAgeMilliseconds(frame.capture_time);
                                Log(line.str());
                            }
                        } else {
                            flourish_context_since = {};
                            wheel_haptics.UpdateContext(false, gameplay_context_generation,
                                std::chrono::steady_clock::now());
                            bow_haptics.UpdateContext(false,gameplay_context_generation,
                                feedback_context.Snapshot(),std::chrono::steady_clock::now());
                            if(fixed_outputs&&frame.presentation_mode==d3d9::FramePresentationMode::native_stereo&&
                               fixed_frame_authority.Allows(incoming_fixed_authority_epoch)){
                                fixed_native_failed.store(true,std::memory_order_release);
                                fixed_frame_authority.Invalidate();
                            }
                            ++rejected_frames;
                            Log("native_stereo_presenter_frame: status=rejected frame_sequence=" +
                                std::to_string(frame.capture_sequence) + ";error=" + ErrorCopy());
                        }
                    }
                    if (!neural_packet_discarded&&frame.transport == d3d9::StereoFrameTransport::cpu_bgrx) {
                        mailbox.Recycle(std::move(frame));
                    }
                }

                if (!pose_ok) {
                    std::lock_guard lock(tracking_mutex);
                    latest_pose = {};
                }
                if (fixed_outputs && !fixed_frame_authority.Allows(active_fixed_authority_epoch)) cadence.Invalidate();
                if (!cadence.presentable()) {
                    if (fixed_outputs && !have_new_frame) std::this_thread::sleep_for(std::chrono::milliseconds(2));
                    continue;
                }
                if (fixed_outputs && !fixed_outputs->HealthyEndpoints(d3d11.device(), d3d11.context())) {
                    cadence.Invalidate();
                    SetError("fixed output consumer is unavailable; process restart required");
                    break;
                }
                // Do not permanently gate scene submission on the dashboard flag.
                // SteamVR can report the overlay state while transitioning between
                // compositor layers, and dropping all submits here can leave the
                // application stuck on the dashboard when gameplay starts. The
                // runtime owns overlay composition; keep feeding valid scene frames.
                if (!pose_ok || !runtime_state.connected || !runtime_state.tracking_valid) {
                    // Preserve the last valid textures/cadence, but do not submit
                    // them while tracking is invalid or the HMD is disconnected.
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                    continue;
                }
                int left_result = 0;
                int right_result = 0;
                double submit_ms = 0.0;
                bool scene_focus_pending = false;
                const bool flat_theater_active =
                    active_presentation_mode == d3d9::FramePresentationMode::flat_theater;
                const runtime::Pose& submit_pose =
                    flat_theater_active && flat_theater_anchor_valid
                        ? flat_theater_anchor_pose
                        : active_render_hmd_pose;
                if (active_render_pose_sequence == 0 ||
                    !submit_pose.orientation_valid || !submit_pose.position_valid) {
                    ++rejected_frames;
                    Log("native_stereo_presenter_submit: status=failed frame_sequence=" +
                        std::to_string(active_capture_sequence) +
                        ";error=missing exact render pose");
                    cadence.Invalidate();
                    continue;
                }
                const PresentationContent pending_content = cadence.pending_content();
                // Repeats reuse already-composited eye textures. Retire copied
                // controls in place before submission even without a new frame.
                const auto retire_text=[&]() noexcept {
                    hud_text_compositor.RetireStaleText(d3d11.device(),d3d11.context(),
                        {textures[0].Get(),textures[1].Get()},runtime::CurrentHolsterGuidesEnabled(),
                        reload_feedback_owner.load(std::memory_order_acquire),
                        tutorial_owner.load(std::memory_order_acquire));
                    return true;
                };
                const bool text_authorized=fixed_outputs?
                    fixed_frame_authority.Execute(active_fixed_authority_epoch,retire_text):retire_text();
                if(!text_authorized){cadence.Invalidate();continue;}
                if (fixed_outputs) fixed_submission_attempted = true;
                const bool capture_subtitle = pending_content == PresentationContent::new_frame &&
                    subtitle_capture.BeforeSubmit(d3d11.context(), {textures[0].Get(), textures[1].Get()},
                        {active_device_id, active_generation, active_capture_sequence, active_render_pose_sequence});
                if (!SubmitEyes(
                        runtime, textures, submit_pose, active_fixed_authority_epoch,
                        left_result, right_result, submit_ms, scene_focus_pending)) {
                    if (capture_subtitle) subtitle_capture.DiscardUnsubmitted();
                    if (fixed_outputs) cadence.Invalidate();
                    if(fixed_outputs&&!flat_theater_active&&!scene_focus_pending&&
                       fixed_frame_authority.Allows(active_fixed_authority_epoch)){
                        fixed_native_failed.store(true,std::memory_order_release);
                        fixed_frame_authority.Invalidate();
                    }
                    if (scene_focus_pending) {
                        Log("native_stereo_presenter_submit: status=deferred reason=scene_focus_pending frame_sequence=" +
                            std::to_string(active_capture_sequence) + ";runtime_result=" +
                            std::to_string(left_result != 0 ? left_result : right_result));
                    } else {
                        Log("native_stereo_presenter_submit: status=failed frame_sequence=" +
                            std::to_string(active_capture_sequence) + ";error=" + ErrorCopy());
                    }
                    continue;
                }
                cadence.SubmissionSucceeded();
                runtime.PostPresentHandoff();
                const std::uint64_t completed_submissions =
                    new_frame_submissions.load(std::memory_order_acquire) +
                    repeated_frame_submissions.load(std::memory_order_acquire);
                if (completed_submissions == 0) {
                    LogPresentationState(runtime, "first_submit");
                }
                const bool uploaded_new_frame =
                    pending_content == PresentationContent::new_frame;
                if (uploaded_new_frame) {
                    ++new_frame_submissions;
                } else {
                    ++repeated_frame_submissions;
                }
                const std::uint64_t submit_sequence =
                    new_frame_submissions.load(std::memory_order_acquire) +
                    repeated_frame_submissions.load(std::memory_order_acquire);
                if (capture_subtitle) {
                    subtitle_capture.ConfirmSubmitted(submit_sequence);
                    // Kick the optional copies even if the game stops providing
                    // fresh frames. The subsequent readback never waits.
                    d3d11.context()->Flush();
                }
                if (uploaded_new_frame && active_diagnostic_present_sequence) {
                    const auto present_sequence = std::exchange(active_diagnostic_present_sequence, 0);
                    try {
                        std::ostringstream receipt;
                        receipt << "native_stereo_luma_presenter: stage=submit submit_sequence=" << submit_sequence
                                << ";capture_sequence=" << active_capture_sequence
                                << ";render_pose_sequence=" << active_render_pose_sequence
                                << ";pose_mode=explicit_render_pose;presentation_mode=native_stereo;content=new"
                                << ";left_result=" << left_result << ";right_result=" << right_result
                                << ";device=" << active_device_id << ";generation=" << active_generation
                                << ";route_present_sequence=" << present_sequence;
                        Log(receipt.str());
                    } catch (...) {} // Diagnostics cannot interrupt presentation.
                }
                // Keep sampled upload/capture identities observable even when
                // earlier theater/repeated submissions shift the submit cadence.
                if (ShouldLogSequence(submit_sequence) ||
                    (uploaded_new_frame && ShouldLogSequence(active_capture_sequence))) {
                    std::ostringstream line;
                    line << "native_stereo_presenter_timing: status=ok submit_sequence="
                         << submit_sequence
                         << ";capture_sequence=" << active_capture_sequence
                         << ";render_pose_sequence=" << active_render_pose_sequence
                         << ";pose_mode="
                         << (flat_theater_active ? "flat_theater_anchor" : "explicit_render_pose")
                         << ";presentation_mode="
                         << (flat_theater_active ? "flat_theater" : "native_stereo")
                         << ";content=" << (uploaded_new_frame ? "new" : "repeated")
                         << ";left_result=" << left_result
                         << ";right_result=" << right_result
                         << std::fixed << std::setprecision(3)
                         << ";wait_pose_ms=" << MillisecondsBetween(pose_begin, pose_end)
                         << ";submit_ms=" << submit_ms;
                    Log(line.str());

                    std::ostringstream pose_line;
                    pose_line << "native_stereo_pose_telemetry: status=ok"
                              << ";frame_sequence=" << active_capture_sequence
                              << ";render_pose_sequence=" << active_render_pose_sequence
                              << ";presentation_mode="
                              << (flat_theater_active ? "flat_theater" : "native_stereo")
                              << std::fixed << std::setprecision(3)
                              << ";pose_age_ms=" << PoseAgeMilliseconds(active_capture_time)
                              << ";position_x_m=" << active_render_hmd_pose.position.x
                              << ";position_y_m=" << active_render_hmd_pose.position.y
                              << ";position_z_m=" << active_render_hmd_pose.position.z
                              << ";capture_time_valid="
                              << (active_capture_time != std::chrono::steady_clock::time_point{}
                                  ? "true" : "false");
                    Log(pose_line.str());
                }
            }
        } catch (...) {
            SetError("OpenVR presenter worker raised an exception");
            if (!init_done.load(std::memory_order_acquire)) SignalInitialization(false);
        }

        PublishFlatUiPointer({});
        running.store(false, std::memory_order_release);
        shared_bridge.Shutdown(d3d11.context());
        // A final shutdown drain can retire copies after the last frame poll.
        // Record those retirements before emitting the transport summary.
        log_retired_leases(shared_bridge.stats().copy_fences_completed);
        {
            const auto shared_stats = shared_bridge.stats();
            log_recovery(shared_stats);
            shared_frames_copied.store(shared_stats.frames_copied, std::memory_order_release);
            shared_resources_opened.store(
                shared_stats.resources_opened, std::memory_order_release);
            shared_copy_fences_completed.store(
                shared_stats.copy_fences_completed, std::memory_order_release);
            shared_open_failures.store(
                shared_stats.open_failures, std::memory_order_release);
            shared_copy_failures.store(
                shared_stats.copy_failures, std::memory_order_release);
            shared_pending_copy_fences.store(
                shared_stats.pending_copy_fences, std::memory_order_release);
            shared_pending_copy_fences_peak.store(
                shared_stats.pending_copy_fences_peak, std::memory_order_release);
            std::ostringstream summary;
            summary << "native_stereo_gpu_transport_summary: frames_copied="
                    << shared_stats.frames_copied
                    << ";resources_opened=" << shared_stats.resources_opened
                    << ";copy_fences_completed=" << shared_stats.copy_fences_completed
                    << ";copy_fence_poll_pending="
                    << shared_stats.copy_fence_poll_pending
                    << ";pending_fences_peak="
                    << shared_stats.pending_copy_fences_peak
                    << ";open_failures=" << shared_stats.open_failures
                    << ";copy_failures=" << shared_stats.copy_failures
                    << ";abandoned_on_shutdown="
                    << shared_stats.abandoned_on_shutdown
                    << ";recovery_queries_started=" << shared_stats.recovery_queries_started
                    << ";recoveries_completed=" << shared_stats.recoveries_completed
                    << ";recovery_failures=" << shared_stats.recovery_failures
                    << ";recovery_poll_pending=" << shared_stats.recovery_poll_pending
                    << ";identity_rejections=" << shared_stats.identity_rejections
                    << ";transition_deferrals=" << shared_stats.transition_deferrals
                    << std::fixed << std::setprecision(3)
                    << ";last_copy_completion_ms="
                    << shared_stats.last_copy_completion_ms
                    << ";max_copy_completion_ms="
                    << shared_stats.max_copy_completion_ms;
            Log(summary.str());
        }
        for (auto& texture : textures) texture.Reset();
        runtime::PublishSettingsInputCapture(false);
        Log("native_stereo_presenter_shutdown: stage=d3d11_begin");
        hud_text_compositor.Reset();
        flat_menu_compositor.Reset();
        spatial_processor.Reset();
        runtime::PublishNeuralStatus(runtime::NeuralState::off,neural_processor.applied_pairs());
        if (fixed_outputs) {
            if (d3d11.context()) d3d11.context()->ClearState();
            fixed_outputs->Seal();
            SnapshotFixedOutputs();
            Log("native_stereo_fixed_outputs: state=stopped;lifetime=process;compositor_retired=false");
        }
        d3d11.Shutdown();
        Log("native_stereo_presenter_shutdown: stage=d3d11_end");
        Log("native_stereo_presenter_shutdown: stage=runtime_begin");
        runtime.Shutdown();
        shutdown_complete.store(
            runtime.state().lifecycle == runtime::OpenVrLifecycleState::shutdown_complete,
            std::memory_order_release);
        LogRuntimeState(runtime.state(), "shutdown_complete");
        Log("native_stereo_presenter_shutdown: stage=runtime_end");
        input_ready.store(false, std::memory_order_release);
        Log("native_stereo_presenter: status=stopped");
    }

    std::string ErrorCopy() const noexcept {
        try {
            std::lock_guard lock(error_mutex);
            return error;
        } catch (...) {
            return "error unavailable";
        }
    }
};

OpenVrStereoPresenter::OpenVrStereoPresenter() : impl_(std::make_unique<Impl>()) {}
OpenVrStereoPresenter::~OpenVrStereoPresenter() { Stop(); }

void OpenVrStereoPresenter::PublishSettingsContext(std::uint64_t token,bool available) noexcept {
    impl_->settings_context.store(available?token:0,std::memory_order_release);
}

void OpenVrStereoPresenter::PublishGameplayFeedbackContext(bool available) noexcept {
    if(!available)impl_->tutorial_owner.store(0,std::memory_order_release);
    if(!available)runtime::PublishMountedMotion(false);
    impl_->feedback_context.Publish(available);
}

std::uint64_t OpenVrStereoPresenter::GameplayFeedbackContextToken() const noexcept {
    return impl_->feedback_context.Snapshot();
}

void OpenVrStereoPresenter::PublishReloadFeedbackOwner(std::uint64_t token) noexcept {
    impl_->reload_feedback_owner.store(token, std::memory_order_release);
}
void OpenVrStereoPresenter::PublishTutorialOwner(std::uint64_t token) noexcept {
    impl_->tutorial_owner.store(token,std::memory_order_release);
}

void OpenVrStereoPresenter::PublishBowFeedbackOwner(std::uint64_t token) noexcept {
    impl_->bow_feedback_owner.store(token, std::memory_order_release);
}

void OpenVrStereoPresenter::PublishFlourishFeedbackOwners(std::array<std::uint64_t,2> owners) noexcept {
    for (std::size_t i=0; i<owners.size(); ++i)
        impl_->flourish_feedback_owners[i].store(owners[i],std::memory_order_release);
}

bool OpenVrStereoPresenter::Start(
    std::string action_manifest_path,
    const PresenterLogCallback log_callback,
    void* const log_context,
    const FlatUiPointerCallback flat_ui_callback,
    void* const flat_ui_context,
    const FixedOutputConfiguration fixed_outputs) noexcept {
    try {
        Stop();
        {
            std::lock_guard lock(impl_->fixed_mutex);
            impl_->fixed_readiness = {};
            if (FixedOutputBank::ProcessSessionClaimed()) {
                impl_->fixed_readiness.state = FixedOutputState::failed;
                impl_->fixed_readiness.failure = FixedOutputFailure::process_claimed;
                impl_->SetError("fixed output process session already consumed; restart required");
                return false;
            }
            impl_->fixed_configuration = fixed_outputs;
            impl_->fixed_policy_enabled.store(fixed_outputs.enabled, std::memory_order_release);
            impl_->fixed_theater_capture_initialized = false;
            impl_->fixed_outputs = fixed_outputs.enabled ? FixedOutputBank::ClaimProcessSession() : nullptr;
            if (fixed_outputs.enabled) {
                impl_->fixed_readiness.state = impl_->fixed_outputs ? FixedOutputState::preparing : FixedOutputState::failed;
                impl_->fixed_readiness.failure = impl_->fixed_outputs ? FixedOutputFailure::none : FixedOutputFailure::allocation;
                if (!impl_->fixed_outputs) {
                    impl_->SetError("fixed output process claim failed; restart required");
                    return false;
                }
            }
        }
        impl_->mailbox.Reset();
        impl_->stop_requested.store(false, std::memory_order_release);
        impl_->running.store(false, std::memory_order_release);
        impl_->input_ready.store(false, std::memory_order_release);
        impl_->action_manifest_path = std::move(action_manifest_path);
        impl_->log_callback = log_callback;
        impl_->log_context = log_context;
        impl_->flat_ui_callback = flat_ui_callback;
        impl_->flat_ui_context = flat_ui_context;
        {
            std::lock_guard lock(impl_->init_mutex);
            impl_->init_done.store(false, std::memory_order_release);
            impl_->init_ok = false;
            impl_->eyes = {};
        }
        {
            std::lock_guard lock(impl_->tracking_mutex);
            impl_->latest_pose = {};
            impl_->latest_left_controller = {};
            impl_->latest_right_controller = {};
            impl_->latest_left_aim = {};
            impl_->latest_right_aim = {};
            impl_->latest_left_handgrip_active = false;
            impl_->latest_right_handgrip_active = false;
            impl_->latest_left_aim_active = false;
            impl_->latest_right_aim_active = false;
            impl_->latest_gameplay = {};
            impl_->latest_settings_capture=true;
            impl_->latest_ui_context_token=0;
            impl_->latest_left_fingers = {};
            impl_->latest_right_fingers = {};
            impl_->gameplay_context_generation = 0;
            impl_->gameplay_context_active = false;
            impl_->latest_ui_select_left = false;
            impl_->latest_ui_select_right = false;
            impl_->latest_ui_accept = false;
            impl_->latest_ui_back = false;
            impl_->latest_ui_actions_allowed = false;
            impl_->pose_sequence = 0;
            impl_->recenter_pending = false;
            impl_->objectives_pending = {};
            impl_->create_gesture = {};
            impl_->ui_select_left_pressed_pending = false;
            impl_->ui_select_right_pressed_pending = false;
            impl_->ui_accept_pressed_pending = false;
            impl_->ui_back_pressed_pending = false;
            impl_->pause_pressed_pending = false;
        }
        impl_->pose_updates.store(0, std::memory_order_release);
        impl_->frames_uploaded.store(0, std::memory_order_release);
        impl_->new_frame_submissions.store(0, std::memory_order_release);
        impl_->repeated_frame_submissions.store(0, std::memory_order_release);
        impl_->rejected_frames.store(0, std::memory_order_release);
        impl_->submit_failures.store(0, std::memory_order_release);
        impl_->shared_frames_copied.store(0, std::memory_order_release);
        impl_->shared_resources_opened.store(0, std::memory_order_release);
        impl_->shared_copy_fences_completed.store(0, std::memory_order_release);
        impl_->shared_open_failures.store(0, std::memory_order_release);
        impl_->shared_copy_failures.store(0, std::memory_order_release);
        impl_->shared_pending_copy_fences.store(0, std::memory_order_release);
        impl_->shared_pending_copy_fences_peak.store(0, std::memory_order_release);
        impl_->shutdown_complete.store(false, std::memory_order_release);
        impl_->worker = std::thread([state = impl_.get()] { state->Worker(); });

        std::unique_lock lock(impl_->init_mutex);
        const bool signaled = impl_->init_cv.wait_for(
            lock,
            std::chrono::seconds(10),
            [this] { return impl_->init_done.load(std::memory_order_acquire); });
        const bool ok = signaled && impl_->init_ok;
        lock.unlock();
        if (!ok) {
            if (!signaled) impl_->SetError("OpenVR presenter initialization timed out");
            impl_->stop_requested.store(true, std::memory_order_release);
            impl_->mailbox.Stop();
            if (impl_->worker.joinable()) impl_->worker.join();
            return false;
        }
        return true;
    } catch (...) {
        impl_->SetError("OpenVR presenter start raised an exception");
        Stop();
        return false;
    }
}

void OpenVrStereoPresenter::Stop() noexcept {
    if (!impl_) return;
    InvalidateFixedOutputFrameAuthority();
    // Start also calls Stop: invalidate the epoch even if already unavailable.
    // Never reset to zero and accidentally reuse a previous capture token.
    impl_->feedback_context.Reset();
    impl_->reload_feedback_owner.store(0, std::memory_order_release);
    impl_->tutorial_owner.store(0, std::memory_order_release);
    impl_->bow_feedback_owner.store(0, std::memory_order_release);
    PublishFlourishFeedbackOwners({});
    impl_->stop_requested.store(true, std::memory_order_release);
    impl_->mailbox.Stop();
    try {
        if (impl_->worker.joinable()) impl_->worker.join();
    } catch (...) {
        impl_->SetError("OpenVR presenter worker join failed");
    }
    impl_->running.store(false, std::memory_order_release);
}

FixedOutputReadiness OpenVrStereoPresenter::GetFixedOutputReadiness() const noexcept {
    std::lock_guard lock(impl_->fixed_mutex);
    auto result=impl_->fixed_readiness;
    result.native_content_failed=impl_->fixed_native_failed.load(std::memory_order_acquire);
    return result;
}

std::uint64_t OpenVrStereoPresenter::FixedOutputFrameAuthorityEpoch() const noexcept {
    return impl_->fixed_policy_enabled.load(std::memory_order_acquire) ? impl_->fixed_frame_authority.Epoch() : 0;
}

void OpenVrStereoPresenter::InvalidateFixedOutputFrameAuthority() noexcept {
    if (impl_->fixed_policy_enabled.load(std::memory_order_acquire)) impl_->fixed_frame_authority.Invalidate();
}

bool OpenVrStereoPresenter::Publish(d3d9::StereoCpuFrame frame, const std::uint64_t fixed_output_authority_epoch) noexcept {
    if (!impl_->running.load(std::memory_order_acquire)) return false;
    if (impl_->fixed_outputs) return impl_->fixed_frame_mailbox.Publish(
        impl_->mailbox, impl_->fixed_frame_authority, std::move(frame), fixed_output_authority_epoch);
    return impl_->mailbox.Publish(std::move(frame));
}

bool OpenVrStereoPresenter::TryAcquireReusableFrame(d3d9::StereoCpuFrame& frame) noexcept {
    if (!impl_->running.load(std::memory_order_acquire)) return false;
    return impl_->mailbox.TryAcquireRecycled(frame);
}

void OpenVrStereoPresenter::RecycleFrame(d3d9::StereoCpuFrame frame) noexcept {
    if (!impl_->running.load(std::memory_order_acquire)) return;
    impl_->mailbox.Recycle(std::move(frame));
}

OpenVrInputAuthority OpenVrStereoPresenter::InputAuthority() const noexcept {
    try {
        std::lock_guard lock(impl_->tracking_mutex);
        if(!impl_->running.load(std::memory_order_acquire)||impl_->stop_requested.load(std::memory_order_acquire))return {};
        OpenVrInputAuthority authority;
        authority.context=impl_->latest_ui_context_token;
        authority.tracking_valid=impl_->pose_sequence&&impl_->latest_pose.orientation_valid&&impl_->latest_pose.position_valid;
        authority.settings_captured=impl_->latest_settings_capture;
        authority.available=impl_->latest_ui_actions_allowed&&authority.context&&!authority.settings_captured;
        return authority;
    } catch(...) {return {};}
}

bool OpenVrStereoPresenter::LatestTracking(OpenVrTrackingSample& sample) noexcept {
    if (!running()) { sample = {}; return false; }
    sample = {};
    try {
        std::lock_guard lock(impl_->tracking_mutex);
        if (!impl_->running.load(std::memory_order_acquire) ||
            impl_->stop_requested.load(std::memory_order_acquire)) return false;
        if (impl_->pose_sequence == 0 || !impl_->latest_pose.orientation_valid) return false;
        sample.pose = impl_->latest_pose;
        sample.left_controller = impl_->latest_left_controller;
        sample.right_controller = impl_->latest_right_controller;
        sample.left_aim = impl_->latest_left_aim;
        sample.right_aim = impl_->latest_right_aim;
        sample.gameplay = impl_->latest_gameplay;
        sample.left_fingers = impl_->latest_left_fingers;
        sample.right_fingers = impl_->latest_right_fingers;
        sample.sequence = impl_->pose_sequence;
        sample.recenter_requested = impl_->recenter_pending;
        sample.objectives_requested = impl_->objectives_pending.Consume();
        sample.ui_select_left = impl_->latest_ui_select_left;
        sample.ui_select_right = impl_->latest_ui_select_right;
        sample.ui_select_left_pressed = impl_->ui_select_left_pressed_pending;
        sample.ui_select_right_pressed = impl_->ui_select_right_pressed_pending;
        sample.ui_accept = impl_->latest_ui_accept;
        sample.ui_back = impl_->latest_ui_back;
        sample.ui_accept_pressed = impl_->ui_accept_pressed_pending;
        sample.ui_back_pressed = impl_->ui_back_pressed_pending;
        sample.pause_pressed = impl_->pause_pressed_pending;
        sample.ui_actions_allowed = impl_->latest_ui_actions_allowed;
        sample.ui_context_token=impl_->latest_ui_context_token;
        sample.vr_settings_input_captured=impl_->latest_settings_capture;
        impl_->recenter_pending = false;
        impl_->ui_select_left_pressed_pending = false;
        impl_->ui_select_right_pressed_pending = false;
        impl_->ui_accept_pressed_pending = false;
        impl_->ui_back_pressed_pending = false;
        impl_->pause_pressed_pending = false;
        return true;
    } catch (...) {
        return false;
    }
}

bool OpenVrStereoPresenter::EyeViews(std::array<runtime::EyeView, 2>& eyes) const noexcept {
    eyes = {};
    try {
        std::lock_guard lock(impl_->init_mutex);
        if (!impl_->init_ok) return false;
        eyes = impl_->eyes;
        return true;
    } catch (...) {
        return false;
    }
}

bool OpenVrStereoPresenter::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

float OpenVrStereoPresenter::display_frequency_hz() const noexcept {
    return impl_ && impl_->running.load(std::memory_order_acquire)
        ? impl_->display_frequency_hz.load(std::memory_order_acquire) : 0.0F;
}

bool OpenVrStereoPresenter::input_ready() const noexcept {
    return impl_->input_ready.load(std::memory_order_acquire);
}

OpenVrPresenterStats OpenVrStereoPresenter::stats() const noexcept {
    OpenVrPresenterStats result{};
    result.pose_updates = impl_->pose_updates.load(std::memory_order_acquire);
    result.frames_uploaded = impl_->frames_uploaded.load(std::memory_order_acquire);
    result.new_frame_submissions = impl_->new_frame_submissions.load(std::memory_order_acquire);
    result.repeated_frame_submissions =
        impl_->repeated_frame_submissions.load(std::memory_order_acquire);
    result.rejected_frames = impl_->rejected_frames.load(std::memory_order_acquire);
    result.submit_failures = impl_->submit_failures.load(std::memory_order_acquire);
    result.shared_frames_copied =
        impl_->shared_frames_copied.load(std::memory_order_acquire);
    result.shared_resources_opened =
        impl_->shared_resources_opened.load(std::memory_order_acquire);
    result.shared_copy_fences_completed =
        impl_->shared_copy_fences_completed.load(std::memory_order_acquire);
    result.shared_open_failures =
        impl_->shared_open_failures.load(std::memory_order_acquire);
    result.shared_copy_failures =
        impl_->shared_copy_failures.load(std::memory_order_acquire);
    result.shared_pending_copy_fences =
        impl_->shared_pending_copy_fences.load(std::memory_order_acquire);
    result.shared_pending_copy_fences_peak =
        impl_->shared_pending_copy_fences_peak.load(std::memory_order_acquire);
    result.shutdown_complete = impl_->shutdown_complete.load(std::memory_order_acquire);
    result.mailbox = impl_->mailbox.stats();
    return result;
}

std::string OpenVrStereoPresenter::last_error() const noexcept { return impl_->ErrorCopy(); }

} // namespace cojvr::backends::openvr
