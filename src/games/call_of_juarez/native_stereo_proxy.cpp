#include "games/call_of_juarez/camera_probe.hpp"
#include "games/call_of_juarez/movie_input.hpp"
#include "runtime/native_render_fault.hpp"
#include "games/call_of_juarez/d3d9ex_legacy_resource_compat.hpp"
#include "games/call_of_juarez/game_shutdown_hook.hpp"
#include "games/call_of_juarez/java_player_bridge.hpp"
#include "games/call_of_juarez/ppfx_resource_telemetry.hpp"
#include "games/call_of_juarez/independent_render_scope.hpp"
#include "games/call_of_juarez/independent_resolution_recipe.hpp"
#include "games/call_of_juarez/temporal_source_probe.hpp"
#include "games/call_of_juarez/sampled_scene_depth.hpp"
#include "games/call_of_juarez/sampled_scene_depth_export.hpp"
#include "games/call_of_juarez/sampled_worker_audit.hpp"
#include "games/call_of_juarez/theater_fallback_reason.hpp"
#include "games/call_of_juarez/render_work_observation.hpp"
#include "backends/d3d9/hdr_source_writes.hpp"

#include "backends/d3d9/d3d9_stereo_capture.hpp"
#include "backends/d3d9/depth_observation.hpp"
#include "backends/d3d9/device_vtable_hook.hpp"
#include "backends/d3d9/hud_batch_probe.hpp"
#include "backends/d3d9/factory_vtable_hook.hpp"
#include "backends/d3d9/swapchain_vtable_hook.hpp"
#include "backends/d3d9/system_d3d9.hpp"
#include "backends/openvr/stereo_presenter.hpp"
#include "runtime/log.hpp"
#include "runtime/hmd_frame_pacing.hpp"
#include "runtime/vr_settings.hpp"
#include "runtime/graphics_settings.hpp"
#include "runtime/ui_haptics.hpp"
#include "runtime/ui_pointer_ownership.hpp"
#include "backends/d3d9/vr_present_policy.hpp"
#include "backends/d3d9/source_capture_admission.hpp"
#include "backends/d3d9/frame_luma_probe.hpp"
#include "backends/d3d9/hdr_alpha_probe.hpp"

#include <windows.h>
#include <psapi.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <mutex>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

std::once_flag g_start_once;
std::filesystem::path g_game_directory{};
std::string g_run_id{"unbound"};
std::atomic_bool g_finalization_started{false};
std::atomic_bool g_finalization_completed{false};
std::atomic_bool g_sampled_depth_enabled{false}; // Startup-only.
std::atomic_bool g_sampled_temporal_sequence_enabled{false}; // Startup-only preview bursts.
wchar_t g_process_exit_log_path[32768]{};

struct SourceCaptureAuthorization {
    std::uint64_t sequence = 0, source_epoch = 0, owner_epoch = 0;
    std::uint64_t owner = 0;
    std::uint64_t output_epoch = 0, generation = 0;
    std::uintptr_t device = 0;
};

struct NativeStereoState {
    // Value-only, process-bounded wrapper CPU-wall observation. No D3D draw hooks.
    bool render_work_enabled = false; // Startup-only; excludes heavier probe modes.
    std::mutex render_work_mutex;
    cojvr::games::call_of_juarez::CoJRenderWorkObservation render_work;
    std::atomic_uint64_t render_work_epoch{1}, render_work_contention{0};
    std::atomic_bool render_work_done{false};
    std::uint64_t render_work_observed_epoch = 1; // Under render_work_mutex.
    struct LumaChannel {
        cojvr::backends::d3d9::D3D9FrameLumaProbe probe;
        cojvr::backends::d3d9::FrameLumaSample previous{};
        bool have_previous = false, disabled = false;
        std::uint64_t observations = 0, logged_time_ns = 0;
    };
    bool luma_enabled = false; // Startup-only diagnostic; never a visual writer.
    std::mutex luma_mutex;
    std::array<LumaChannel, 3> luma_channels;
    cojvr::backends::d3d9::FrameLumaOutputWitness luma_output;
    std::uint64_t luma_reset_epoch = 0; // Under luma_mutex.
    std::mutex hdr_alpha_mutex;
    std::recursive_mutex sampled_depth_mutex;
    cojvr::games::call_of_juarez::SampledSceneDepth sampled_depth;
    cojvr::games::call_of_juarez::CoJSampledWorkerAudit sampled_worker;
    std::atomic_uint64_t sampled_final_color_frame{0};
    cojvr::backends::openvr::dlss::SceneWorkerPhase sampled_worker_phase=
        cojvr::backends::openvr::dlss::SceneWorkerPhase::stopped;
    cojvr::backends::openvr::dlss::SceneWorkerAuthority sampled_worker_authority{};
    cojvr::backends::d3d9::D3D9HdrAlphaProbe hdr_alpha_probe{6};
    std::atomic_uint64_t luma_pose_sequence{0};
    std::atomic<std::uint64_t> frame_feedback_context_token{0};
    cojvr::games::call_of_juarez::CoJPresentationInputEpoch input_owner;
    cojvr::backends::d3d9::D3D9StereoCapture capture;
    cojvr::backends::d3d9::D3D9StereoCapture flat_capture;
    cojvr::backends::openvr::OpenVrStereoPresenter presenter;
    // Startup-only opt-in. The deliberately leaked state also keeps this facade
    // out of DLL/static destruction; explicit retirement runs before DestroyGame.
    cojvr::backends::openvr::FixedOutputConfiguration fixed_outputs{};
    cojvr::games::call_of_juarez::CoJIndependentRenderScope independent_render;
    std::mutex source_mutex;
    std::uint64_t source_epoch = 1, source_owner = 0;
    bool source_owner_known = false, source_mode_known = false;
    cojvr::backends::d3d9::FramePresentationMode source_mode{};
    std::array<SourceCaptureAuthorization, 3> source_captures{};
    std::size_t next_source_capture = 0;
    cojvr::backends::d3d9::SourceCaptureAdmission source_capture_admission;
    std::atomic_bool independent_bank_faulted{false};
    std::atomic_bool natural_world_seen{false},natural_frame_ready{true};
    std::atomic_uint64_t natural_owner{0},natural_generation{0},reset_suspended_generation{0};
    std::atomic_bool independent_admission_blocked{true};
    std::uint64_t independent_frame = 0, independent_generation = 0;
    std::uint64_t independent_source_epoch = 0, independent_history_epoch = 0;
    cojvr::runtime::Eye independent_eye = cojvr::runtime::Eye::left;
    cojvr::runtime::HmdFramePacer frame_pacer;
    cojvr::runtime::VrFrameCadence frame_cadence;
    std::atomic_bool desktop_vsync_disabled{false};
    cojvr::backends::d3d9::VrPresentPolicy present_policy;
    bool late_rate_reported = false;
    float last_pacing_hz = 0.0F;
    std::uint64_t pacing_sequence = 0;
    std::array<cojvr::runtime::EyeView, 2> eyes{};
    std::mutex device_mutex;
    IDirect3D9* factory = nullptr;
    IDirect3DDevice9* device = nullptr;
    std::atomic_uint64_t device_generation{0};
    std::atomic<DWORD> native_render_thread{0};
    std::atomic_uint64_t present_telemetry_sequence{0};
    std::atomic_uint64_t capture_resources_generation_logged{0};
    std::atomic_uint64_t transport_sequence{0};
    std::atomic_uint64_t flat_capture_sequence{0};
    cojvr::backends::d3d9::NativeStereoQueuePolicy stereo_queue;
    std::atomic_uint64_t frame_owner_epoch{0};
    std::atomic_bool frame_settings_captured{false};
    std::atomic_bool flat_capture_active{false};
    std::atomic_uint64_t last_error_frame{0};
    std::atomic_uintptr_t game_window{0};
    std::mutex present_hook_worker_mutex;
    std::jthread present_hook_worker;
    std::atomic_bool present_hook_conflict_logged{false};
    std::mutex flat_ui_mutex;
    bool flat_ui_pointer_active = false;
    cojvr::runtime::UiPointerSelection flat_ui_pointer_selection;
    std::uint32_t flat_ui_pointer_x = 0;
    std::uint32_t flat_ui_pointer_y = 0;
    std::uint32_t flat_ui_source_width = 0, flat_ui_source_height = 0;
    std::uint64_t flat_ui_source_generation = 0;
    bool flat_ui_pointer_game_route_logged = false;
    bool flat_ui_pointer_game_error_logged = false;
    std::uint64_t flat_ui_pointer_delivery_sequence = 0;
    cojvr::runtime::UiPointerMousePriority flat_ui_mouse_priority;
    std::atomic_uint64_t flat_ui_mouse_override_until_ms{0};
    cojvr::runtime::UiPointerSelectionSnapshot flat_ui_applied_selection{};
    std::uint32_t flat_ui_applied_x = 0, flat_ui_applied_y = 0;
    bool flat_ui_target_applied = false;
    std::int32_t flat_ui_menu_index = 0;
    bool flat_ui_menu_known = false;
    bool flat_loading_resume_pending = false;
    bool flat_ui_select_release_required = false;
    cojvr::games::call_of_juarez::CoJUiSelectRetryState flat_ui_select_retry{};
    std::array<bool, 2> capture_source_logged{};
    std::atomic_bool capture_readback_enabled{true};
    bool runtime_ready = false;
};

// Finalize explicitly drains owners before DestroyGame. If abnormal exit bypasses
// that boundary, Windows owns the remaining allocations; DLL static destruction
// must not join killed threads or release GPU resources under the loader lock.
NativeStereoState& g_stereo = *new NativeStereoState;
auto& g_sampled_depth = g_stereo.sampled_depth;
auto& g_sampled_depth_mutex = g_stereo.sampled_depth_mutex;
std::uint64_t PublishSettingsOwner(NativeStereoState&,
    const cojvr::games::call_of_juarez::CoJPresentationOwner&,bool) noexcept;

std::filesystem::path GameDirectory() noexcept {
    try {
        if (!g_game_directory.empty()) return g_game_directory;
        std::vector<wchar_t> buffer(32768);
        const DWORD length = GetModuleFileNameW(
            nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0 || length >= buffer.size()) return {};
        g_game_directory = std::filesystem::path(
            std::wstring_view(buffer.data(), length)).parent_path();
        return g_game_directory;
    } catch (...) {
        return {};
    }
}

std::filesystem::path LogPath() noexcept {
    try {
        const auto directory = GameDirectory();
        return directory.empty() ? std::filesystem::path{} : directory / L"cojvr.log";
    } catch (...) {
        return {};
    }
}

void LogLine(const std::string_view line) noexcept {
    const auto path = LogPath();
    if (!path.empty()) cojvr::runtime::AppendLogLine(path, line);
}

using RenderWorkRoute = cojvr::games::call_of_juarez::CoJRenderWorkRoute;
const char* RenderWorkRouteName(RenderWorkRoute route) noexcept {
    switch (route) {
    case RenderWorkRoute::gameplay: return "gameplay";
    case RenderWorkRoute::settings: return "settings";
    case RenderWorkRoute::movie: return "movie";
    default: return "invalid";
    }
}

void ObserveRenderWork(cojvr::runtime::Eye eye, std::uint64_t frame, std::uintptr_t owner,
    bool begin, bool complete, const char* route_name) noexcept {
    if (!g_stereo.render_work_enabled || g_stereo.render_work_done.load(std::memory_order_relaxed) ||
        g_finalization_started.load(std::memory_order_acquire)) return;
    try {
        // Never wait on a diagnostic lock at the native wrapper boundary. A gap
        // retires continuity even if it happened on another thread or at Reset.
        std::unique_lock lock(g_stereo.render_work_mutex, std::try_to_lock);
        if (!lock.owns_lock()) {
            g_stereo.render_work_contention.fetch_add(1, std::memory_order_relaxed);
            g_stereo.render_work_epoch.fetch_add(1, std::memory_order_acq_rel);
            return;
        }
        const auto epoch = g_stereo.render_work_epoch.load(std::memory_order_acquire);
        if (epoch != g_stereo.render_work_observed_epoch) {
            g_stereo.render_work.Invalidate();
            g_stereo.render_work_observed_epoch = epoch;
        }
        const std::string_view route = route_name ? route_name : "";
        const auto work_route = route == "gameplay" ? RenderWorkRoute::gameplay :
            route == "settings" ? RenderWorkRoute::settings :
            route == "movie" ? RenderWorkRoute::movie : RenderWorkRoute::invalid;
        const unsigned index = eye == cojvr::runtime::Eye::left ? 0u :
            eye == cojvr::runtime::Eye::right ? 1u : 2u;
        const cojvr::games::call_of_juarez::CoJRenderWorkStamp stamp{frame, owner,
            g_stereo.device_generation.load(std::memory_order_acquire), epoch,
            GetCurrentThreadId(), index, work_route};
        const auto now_ns = g_stereo.render_work.NeedsTimestamp(stamp, begin) ?
            static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count()) : 0;
        g_stereo.render_work.Observe(stamp, begin, complete, now_ns);
        g_stereo.render_work_done.store(g_stereo.render_work.finished(), std::memory_order_relaxed);
    } catch (...) {
        g_stereo.render_work_epoch.fetch_add(1, std::memory_order_acq_rel);
    }
}

void ReportRenderWork() noexcept {
    // Called once after camera shutdown, outside all timed/render scopes.
    g_stereo.render_work_done.store(true, std::memory_order_release);
    try {
        cojvr::games::call_of_juarez::CoJRenderWorkObservation snapshot;
        {
            std::lock_guard lock(g_stereo.render_work_mutex);
            g_stereo.render_work.Invalidate();
            snapshot = g_stereo.render_work;
        }
        const auto counters = snapshot.counters();
        std::ostringstream summary;
        summary << "native_render_work: event=summary;schema=1;measurement=cpu_wall_ns"
                << ";enabled=" << (g_stereo.render_work_enabled ? "true" : "false")
                << ";boundary=full_wrapper_callback;gpu_timing=false;fps=false;draw_counts=unavailable"
                << ";coverage=bounded_observation_window;pairs=" << snapshot.samples().size()
                << ";attempts=" << counters.attempts << ";wrapper_begins=" << counters.begins
                << ";wrapper_completes=" << counters.completes << ";rejected=" << counters.rejected
                << ";nested=" << counters.nested << ";unbalanced=" << counters.unbalanced
                << ";discarded_left=" << counters.discarded_left << ";invalidations=" << counters.invalidations
                << ";contention_gaps=" << g_stereo.render_work_contention.load();
        LogLine(summary.str());
        for (const auto& pair : snapshot.samples()) {
            std::ostringstream line;
            line << "native_render_work: event=pair;schema=1;measurement=cpu_wall_ns"
                 << ";frame=" << pair.left.frame << ";owner=" << pair.left.owner
                 << ";generation=" << pair.left.generation << ";epoch=" << pair.left.epoch
                 << ";thread=" << pair.left.thread << ";route=" << RenderWorkRouteName(pair.left.route)
                 << ";left_eye=" << pair.left.eye << ";right_eye=" << pair.right.eye
                 << ";left_cpu_wall_ns=" << pair.left_cpu_wall_ns
                 << ";right_cpu_wall_ns=" << pair.right_cpu_wall_ns;
            LogLine(line.str());
        }
        for (auto route : {RenderWorkRoute::gameplay, RenderWorkRoute::settings, RenderWorkRoute::movie}) {
            for (unsigned eye = 0; eye != 3; ++eye) {
                const auto stats = snapshot.Statistics(route, eye);
                if (!stats.count) continue;
                std::ostringstream line;
                line << "native_render_work: event=statistics;schema=1;measurement=cpu_wall_ns"
                     << ";route=" << RenderWorkRouteName(route)
                     << ";eye=" << (eye == 0 ? "left" : eye == 1 ? "right" : "wrapper_sum")
                     << ";pairs=" << stats.count << ";mean_ns=" << stats.mean_ns
                     << ";min_ns=" << stats.min_ns << ";max_ns=" << stats.max_ns
                     << ";p50_ns=" << stats.p50_ns << ";p95_ns=" << stats.p95_ns
                     << ";p99_ns=" << stats.p99_ns << ";percentile=nearest_rank";
                LogLine(line.str());
            }
        }
    } catch (...) {} // A diagnostic serialization failure cannot change teardown.
}

void ResetFrameLumaProbes() noexcept {
    {std::lock_guard lock(g_stereo.hdr_alpha_mutex);g_stereo.hdr_alpha_probe.Reset();}
    std::lock_guard lock(g_stereo.luma_mutex);
    ++g_stereo.luma_reset_epoch;
    g_stereo.luma_output.Reset();
    for (auto& channel : g_stereo.luma_channels) {
        channel.probe.Reset();
        channel.have_previous = false;
        channel.logged_time_ns = 0;
    }
    g_stereo.luma_pose_sequence.store(0);
    if (g_stereo.luma_enabled) LogLine("native_stereo_luma_probe: status=reset;pending_samples=discarded");
}

void LogLumaSample(std::size_t stream, const cojvr::backends::d3d9::FrameLumaSample& sample) {
    static constexpr const char* names[]{"left", "right", "desktop"};
    std::ostringstream line;
    line << "native_stereo_luma_probe: status=sample;stream=" << names[stream]
         << ";sequence=" << sample.sequence << ";generation=" << sample.generation
         << ";pose_sequence=" << sample.pose_sequence << ";time_ns=" << sample.timestamp_ns
         << ";device=" << sample.device << ";source=" << sample.source
         << ";source_width=" << sample.source_width << ";source_height=" << sample.source_height
         << ";format=" << static_cast<unsigned>(sample.source_format)
         << std::fixed << std::setprecision(4)
         << ";mean=" << (sample.mean_r + sample.mean_g + sample.mean_b) / 3.0
         << ";mean_r=" << sample.mean_r << ";mean_g=" << sample.mean_g << ";mean_b=" << sample.mean_b
         << ";white_fraction=" << sample.white_fraction
         << ";queue_ms=" << sample.queue_ms << ";readback_ms=" << sample.readback_ms;
    if (sample.route_present_sequence)
        line << ";route_present_sequence=" << sample.route_present_sequence;
    LogLine(line.str());
}

void AppendHdrCopyWitness(std::ostream& out,std::uint64_t calls,std::uintptr_t source,
    const RECT& from,const RECT& to,bool observed,std::uint32_t format,
    std::uint64_t write_call,unsigned width,unsigned height,bool current) {
    out<<",\"sourceCopyCalls\":"<<calls<<",\"sourceLastCopySource\":"<<source
       <<",\"sourceCopyRectanglesObserved\":"<<(observed?"true":"false")
       <<",\"sourceLastCopySourceFormat\":"<<format
       <<",\"sourceCopyWriteCall\":"<<write_call
       <<",\"sourceLastCopySourceWidth\":"<<width<<",\"sourceLastCopySourceHeight\":"<<height
       <<",\"sourceCopyBoundaryCurrent\":"<<(current?"true":"false")
       <<",\"sourceLastCopySourceRect\":["<<from.left<<','<<from.top<<','<<from.right<<','<<from.bottom<<']'
       <<",\"sourceLastCopyDestinationRect\":["<<to.left<<','<<to.top<<','<<to.right<<','<<to.bottom<<']';
}
void AppendHdrProducerWitness(std::ostream& out,const cojvr::backends::d3d9::HdrProducerWrites& p,bool complete) {
    const auto& b=p.first_alpha_blend;
    const auto& clear=p.first_color_clear;
    out<<",\"sourceCopyProducer\":{\"surface\":"<<p.surface<<",\"drawCalls\":"<<p.draw_calls
       <<",\"alphaDrawCalls\":"<<p.alpha_draw_calls<<",\"alphaBlendDrawCalls\":"<<p.alpha_blend_draw_calls
       <<",\"clearCalls\":"<<p.clear_calls<<",\"firstColorClear\":{\"rectangles\":"<<unsigned(clear.rectangles)
       <<",\"drawsBefore\":"<<clear.draws_before<<",\"stateComplete\":"<<(clear.state_complete?"true":"false")
       <<",\"fullViewport\":"<<(clear.full_viewport?"true":"false")
       <<",\"scissorEnabled\":"<<(clear.scissor_enabled?"true":"false")
       <<",\"leadingFullViewport\":"<<(complete&&p.HasLeadingFullClear()?"true":"false")<<'}'
       <<",\"firstAlphaShader\":"<<p.first_alpha_shader
       <<",\"incomingStretchRect\":{\"surface\":"<<p.ingress_surface<<",\"calls\":"<<p.incoming_copies
       <<",\"complete\":"<<(p.incoming_copy_observation_complete?"true":"false")<<'}'
       <<",\"directDeviceWrites\":{\"surface\":"<<p.ingress_surface<<",\"calls\":"<<p.direct_writes
       <<",\"complete\":"<<(p.direct_write_observation_complete?"true":"false")<<'}'
       <<",\"secondaryTargetBinding\":{\"surface\":"<<p.ingress_surface
       <<",\"bound\":"<<(p.was_secondary_target?"true":"false")
       <<",\"complete\":"<<(p.secondary_target_observation_complete?"true":"false")<<'}'
       <<",\"lastAlphaShader\":"<<p.last_alpha_shader<<",\"firstAlphaBlend\":{\"observed\":"<<(b.observed?"true":"false")
       <<",\"shader\":"<<b.shader<<",\"stateComplete\":"<<(b.state_complete?"true":"false")
       <<",\"separateAlpha\":"<<(b.separate_alpha?"true":"false")<<",\"sourceBlend\":"<<b.source_blend
       <<",\"destinationBlend\":"<<b.destination_blend<<",\"blendOperation\":"<<b.blend_operation
       <<",\"blendFactor\":"<<b.blend_factor<<",\"shaderComplete\":"<<(b.shader_complete?"true":"false")
       <<",\"shaderBytes\":"<<b.shader_bytes<<",\"bytecode\":[";
    if(b.shader_complete&&b.shader_bytes<=sizeof(b.bytecode))for(unsigned i=0;i<b.shader_bytes/sizeof(DWORD);++i)
        out<<(i?",":"")<<b.bytecode[i];
    out<<"]},\"vertexPrograms\":";
    cojvr::backends::d3d9::AppendHdrVertexPrograms(out,p.vertex_programs);
    out<<",\"observationComplete\":"<<(complete?"true":"false")
       <<",\"coverage\":\"same_extent_fp16_rt0_draw_clear_only\"}";
}
void PollFrameLumaProbes() noexcept {
    {
        std::lock_guard lock(g_stereo.hdr_alpha_mutex);
        cojvr::backends::d3d9::HdrAlphaSample sample;
        while(g_stereo.hdr_alpha_probe.Poll(sample))try {
            std::ostringstream line;line<<"native_hdr_alpha_probe: {\"frame\":"<<sample.frame
                <<",\"generation\":"<<sample.generation<<",\"scope\":"<<sample.scope
                <<",\"owner\":"<<sample.owner<<",\"device\":"<<sample.device<<",\"source\":"<<sample.source
                <<",\"eye\":"<<sample.eye<<",\"width\":"<<sample.width<<",\"height\":"<<sample.height
                <<",\"pose\":"<<sample.pose<<",\"consumer\":"<<sample.phase<<",\"sampler\":"<<sample.sampler
                <<",\"target\":"<<sample.target<<",\"shader\":"<<sample.shader<<",\"scopeKind\":\"hdr_source\""
                <<",\"sourceWriteCalls\":"<<sample.source_write_calls
                <<",\"sourceAlphaWriteCalls\":"<<sample.source_alpha_write_calls
                <<",\"sourceLastWriterShader\":"<<sample.source_last_writer_shader
                <<",\"sourceWriteObservationComplete\":"<<(sample.source_write_observation_complete?"true":"false")
                <<",\"sourceWriteCoverage\":\"rt0_typed_device_writes_and_secondary_target_intents\"";
            AppendHdrCopyWitness(line,sample.source_copy_calls,sample.source_copy_source,
                sample.source_copy_source_rect,sample.source_copy_destination_rect,sample.source_copy_rectangles_observed,
                sample.source_copy_source_format,sample.source_copy_write_call,
                sample.source_copy_source_width,sample.source_copy_source_height,sample.source_copy_boundary_current);
            AppendHdrProducerWitness(line,sample.source_copy_producer,sample.source_copy_producer_complete);
            line
                <<",\"sampling\":\"16x16_point\",\"temporalAdmitted\":false,\"alpha\":[";
            for(std::size_t n=0;n<sample.alpha.size();++n) {
                if(n)line<<',';if(std::isfinite(sample.alpha[n]))line<<sample.alpha[n];else line<<"null";
            }
            line<<"],\"rgb\":[";
            for(std::size_t n=0;n<sample.color.size();++n) {
                if(n)line<<',';if(std::isfinite(sample.color[n]))line<<sample.color[n];else line<<"null";
            }
            line<<"]}";LogLine(line.str());
        }catch(...) {}
    }
    if (!g_stereo.luma_enabled) return;
    try {
        std::lock_guard lock(g_stereo.luma_mutex);
        for (std::size_t stream = 0; stream < g_stereo.luma_channels.size(); ++stream) {
            auto& channel = g_stereo.luma_channels[stream];
            if (channel.disabled) continue;
            cojvr::backends::d3d9::FrameLumaSample sample{};
            // One non-flushing query poll per channel; never spin for completion.
            if (!channel.probe.Poll(sample)) {
                if (FAILED(channel.probe.last_result)) {
                    channel.disabled = true;
                    LogLine("native_stereo_luma_probe: status=disabled;reason=readback_failed;stream=" + std::to_string(stream));
                    channel.probe.Reset();
                }
                continue;
            }
            ++channel.observations;
            const bool same = channel.have_previous && sample.generation == channel.previous.generation &&
                sample.device == channel.previous.device && sample.source == channel.previous.source &&
                sample.source_width == channel.previous.source_width && sample.source_height == channel.previous.source_height;
            const auto mean = [](const auto& value) { return (value.mean_r+value.mean_g+value.mean_b)/3.0; };
            const bool changed = same && (std::abs(mean(sample)-mean(channel.previous)) >= 24.0 ||
                (sample.white_fraction >= .75) != (channel.previous.white_fraction >= .75));
            if (changed && channel.previous.timestamp_ns > channel.logged_time_ns) {
                LogLumaSample(stream, channel.previous);
                channel.logged_time_ns = channel.previous.timestamp_ns;
            }
            if (sample.route_present_sequence || !same || changed || channel.observations % 90 == 0) {
                LogLumaSample(stream, sample);
                channel.logged_time_ns = sample.timestamp_ns;
            }
            channel.previous = sample;
            channel.have_previous = true;
        }
    } catch (...) {} // Diagnostic allocation/logging cannot alter rendering.
}

void QueueFrameLumaProbe(IDirect3DDevice9* device, IDirect3DSurface9* source,
                         std::size_t stream, std::uint64_t sequence,
                         const cojvr::backends::d3d9::FrameLumaOutputRoute* output_route = nullptr,
                         std::uint64_t route_reset_epoch = 0) noexcept {
    if (!g_stereo.luma_enabled || !device || !source || !sequence ||
        g_finalization_started.load(std::memory_order_acquire)) return;
    try {
        std::lock_guard lock(g_stereo.luma_mutex);
        auto& channel = g_stereo.luma_channels[stream];
        if (channel.disabled) return;
        if (channel.probe.Queue(device, source, sequence, g_stereo.device_generation.load(),
                g_stereo.luma_pose_sequence.load())) {
            if (output_route && output_route->frame && route_reset_epoch == g_stereo.luma_reset_epoch)
                channel.probe.MarkOutputRoute(output_route->context, sequence, output_route->pose, sequence);
        } else if (FAILED(channel.probe.last_result)) {
            // Unavailable diagnostic is never a capture/gameplay failure or retry loop.
            channel.disabled = true;
            std::ostringstream line;
            line << "native_stereo_luma_probe: status=disabled;stream=" << stream
                 << ";hr=" << channel.probe.last_result;
            LogLine(line.str());
            channel.probe.Reset();
        }
    } catch (...) {}
}

// The source fence covers both producers. In particular, a blocked owner that
// remains blocked must not invalidate every natural Present and starve theater.
void InvalidateSourceLocked(NativeStereoState& state) noexcept {
    state.source_capture_admission.Invalidate();
    ++state.source_epoch;
    state.source_captures = {};
    state.presenter.InvalidateFixedOutputFrameAuthority();
}

void InvalidateSourceAuthority(NativeStereoState& state) noexcept {
    state.source_capture_admission.Invalidate();
    state.stereo_queue.Invalidate();
    if (!state.fixed_outputs.enabled) return;
    std::lock_guard lock(state.source_mutex);
    InvalidateSourceLocked(state);
}

void ObserveSourceOwner(NativeStereoState& state, std::uint64_t owner) noexcept {
    if (!state.fixed_outputs.enabled) return;
    std::lock_guard lock(state.source_mutex);
    if (state.source_owner_known && state.source_owner != owner)
        InvalidateSourceLocked(state);
    state.source_owner = owner;
    state.source_owner_known = true;
}

SourceCaptureAuthorization AuthorizeSourceCapture(NativeStereoState& state,
    std::uint64_t sequence, std::uint64_t owner_epoch, std::uint64_t generation,
    IDirect3DDevice9* device,
    cojvr::backends::d3d9::FramePresentationMode mode) noexcept {
    if (!state.fixed_outputs.enabled) return {};
    std::lock_guard lock(state.source_mutex);
    if (state.source_mode_known && state.source_mode != mode)
        InvalidateSourceLocked(state);
    state.source_mode = mode;
    state.source_mode_known = true;
    // This is the ORIGINAL presenter token, before CaptureEye/CaptureFlatFrame.
    const SourceCaptureAuthorization authorization{sequence, state.source_epoch,
        owner_epoch, state.source_owner, state.presenter.FixedOutputFrameAuthorityEpoch(), generation,
        reinterpret_cast<std::uintptr_t>(device)};
    if (mode == cojvr::backends::d3d9::FramePresentationMode::native_stereo)
        state.source_captures[state.next_source_capture++ % state.source_captures.size()] = authorization;
    return authorization;
}

SourceCaptureAuthorization FindSourceCapture(NativeStereoState& state,
    std::uint64_t sequence) noexcept {
    std::lock_guard lock(state.source_mutex);
    for (const auto& capture : state.source_captures)
        if (sequence && capture.sequence == sequence) return capture;
    return {};
}

bool SourceCaptureCurrent(NativeStereoState& state,
    const SourceCaptureAuthorization& capture) noexcept {
    std::lock_guard lock(state.source_mutex);
    return capture.sequence && capture.source_epoch == state.source_epoch &&
        capture.owner == state.source_owner &&
        capture.generation == state.device_generation.load(std::memory_order_acquire);
}

void IndependentBankFault(NativeStereoState& state, const char* stage) noexcept {
    InvalidateSourceAuthority(state);
    state.presenter.PublishGameplayFeedbackContext(false);
    // Allocation/unsupported-family faults latch until an explicit owner-thread
    // reset/retirement. Never retry a failed bank allocation on every eye/frame.
    if (state.independent_bank_faulted.exchange(true, std::memory_order_acq_rel)) return;
    try {
        LogLine(std::string("independent_eye_bank: status=failed stage=") + stage +
            " error=" + std::string(state.independent_render.last_error()));
    } catch (...) {}
}

bool RetireIndependentBank(NativeStereoState& state, const char* boundary) noexcept {
    if (!state.fixed_outputs.enabled) return true;
    InvalidateSourceAuthority(state);
    // The adapter owns restoration and release checks, including thread identity.
    // Always attempt retirement before forwarding Reset, even a failed Reset.
    if(state.independent_render.restoration_pending())(void)state.independent_render.End();
    const bool captures_retired=state.capture.TryInvalidateResources();
    const bool retired=captures_retired&&state.independent_render.InvalidateBeforeReset();
    if(!retired)state.independent_bank_faulted.store(true,std::memory_order_release);
    state.independent_history_epoch = 0;
    if (retired) state.independent_frame = 0;
    if (retired) state.capture.InvalidateResources();
    if (!retired) {
        try {
            LogLine(std::string("independent_eye_bank: status=retirement_failed boundary=") +
                boundary + " error=" + std::string(state.independent_render.last_error()));
        } catch (...) {}
    }
    return retired;
}

void CancelResourceProbe() noexcept;
void AbortHudBatch(cojvr::backends::d3d9::hud::Fault) noexcept;
void DrainHudBatch() noexcept;
bool AllowDeviceReset(IDirect3DDevice9*) noexcept {
    // Retire timing on attempted Reset/ResetEx, including vetoes and failures.
    g_stereo.render_work_epoch.fetch_add(1, std::memory_order_acq_rel);
    if (g_sampled_depth_enabled) {
        std::lock_guard lock(g_sampled_depth_mutex);
        if (!g_stereo.sampled_worker.Retire()) return false;
        if (!g_sampled_depth.Retire()) return false;
    }
    AbortHudBatch(cojvr::backends::d3d9::hud::unterminated);
    DrainHudBatch();
    ResetFrameLumaProbes(); // Called before both Reset and ResetEx, even failed attempts.
    if (!g_stereo.fixed_outputs.enabled) return true;
    CancelResourceProbe();
    g_stereo.reset_suspended_generation.store(g_stereo.device_generation.load());
    g_stereo.natural_frame_ready.store(false);
    // Called by both Reset entry points on their caller/owner thread. Failure
    // vetoes forwarding, retaining all pending restoration references intact.
    return RetireIndependentBank(g_stereo, "Reset_or_ResetEx");
}


using ResourceProbe = cojvr::backends::d3d9::D3D9RenderResourceProbe;
using ResourceContext = cojvr::backends::d3d9::D3D9RenderResourceContext;
std::atomic_bool g_resource_probe_enabled{false};
cojvr::backends::d3d9::RenderResourceRouteBudget g_resource_probe_pairs;
std::atomic_uint64_t g_resource_probe_resets{0};
cojvr::backends::d3d9::RenderResourceCallBoundary g_resource_call_boundary;
struct ResourceProbeThread {
    std::unique_ptr<ResourceProbe> probe;
    IDirect3DDevice9* device = nullptr; // value-only; current wrapper owns the device
    std::uint64_t frame=0, generation=0;
    std::uintptr_t owner=0;
    unsigned route=0,eye=0;
    std::uint64_t integrity_epoch=0;
    bool active=false, selected=false;
    std::uintptr_t alpha_candidate=0;
    std::uint32_t alpha_width=0,alpha_height=0;
    bool alpha_attempted=false;
    std::uint64_t alpha_scope=0;
    bool alpha_active=false,alpha_copying=false,alpha_pair=false;
    unsigned alpha_count=0,alpha_eye=0;
    std::uint64_t alpha_pair_frame=0,alpha_frame=0,alpha_owner=0,alpha_generation=0,alpha_epoch=0;
    cojvr::games::call_of_juarez::CoJTemporalProbeSchedule alpha_schedule;
    cojvr::games::call_of_juarez::CoJTemporalProbePhases alpha_phases;
    cojvr::backends::d3d9::HdrSourceWrites alpha_writes;
};
thread_local ResourceProbeThread g_resource_probe_thread;
std::atomic_uint64_t g_hdr_scope{0};
void BeginHdrSource(ResourceProbeThread& trace,std::uint64_t frame,std::uintptr_t owner,
                    unsigned eye,IDirect3DDevice9* device,std::uint64_t generation) noexcept {
    trace.alpha_candidate=0;trace.alpha_count=0;trace.alpha_attempted=false;trace.alpha_phases={};
    trace.alpha_writes={};
    trace.alpha_copying=false;trace.alpha_frame=frame;trace.alpha_owner=owner;trace.alpha_eye=eye;
    trace.alpha_generation=generation;trace.alpha_scope=++g_hdr_scope;trace.alpha_active=true;
    const auto snapshot=cojvr::games::call_of_juarez::ObserveInstalledCoJPostprocessResources();
    if(!snapshot.valid||snapshot.device!=reinterpret_cast<std::uintptr_t>(device))return;
    for(std::size_t n=0;n<snapshot.buffer_count;++n)if(std::string_view(snapshot.buffers[n].name.data())=="1B_16") {
        if(trace.alpha_candidate){trace.alpha_candidate=0;return;}
        trace.alpha_candidate=snapshot.buffers[n].texture.texture_2d;
        trace.alpha_width=snapshot.buffers[n].texture.width;trace.alpha_height=snapshot.buffers[n].texture.height;
    }
    if(trace.alpha_candidate)
        cojvr::backends::d3d9::ObserveHdrInitialSecondaryTargets(device,trace.alpha_writes);
}
void EndHdrSource(ResourceProbeThread& trace,bool complete) noexcept {
    if(!trace.alpha_active)return;
    trace.alpha_active=false;
    try {std::ostringstream out;out<<"native_hdr_source_scope: {\"scope\":"<<trace.alpha_scope
        <<",\"frame\":"<<trace.alpha_frame<<",\"owner\":"<<trace.alpha_owner<<",\"generation\":"<<trace.alpha_generation
        <<",\"device\":"<<reinterpret_cast<std::uintptr_t>(trace.device)<<",\"thread\":"<<GetCurrentThreadId()
        <<",\"continuity\":"<<trace.alpha_epoch<<",\"hookEpoch\":"<<trace.integrity_epoch
        <<",\"sourceTexture\":"<<trace.alpha_candidate<<",\"sourceSurface\":"<<trace.alpha_writes.source_surface
        <<",\"eye\":"<<trace.alpha_eye<<",\"complete\":"<<(complete?"true":"false")
        <<",\"attemptedConsumers\":"<<trace.alpha_count
        <<",\"sourceWriteCalls\":"<<trace.alpha_writes.calls
        <<",\"sourceAlphaWriteCalls\":"<<trace.alpha_writes.alpha_calls
        <<",\"sourceLastWriterShader\":"<<trace.alpha_writes.last_shader
        <<",\"sourceWriteObservationComplete\":"<<(trace.alpha_writes.complete?"true":"false")
        <<",\"sourceWriteCoverage\":\"rt0_typed_device_writes_and_secondary_target_intents\"";
        AppendHdrCopyWitness(out,trace.alpha_writes.copy_calls,trace.alpha_writes.copy_source,
            trace.alpha_writes.copy_source_rect,trace.alpha_writes.copy_destination_rect,trace.alpha_writes.copy_rectangles_observed,
            trace.alpha_writes.copy_source_format,trace.alpha_writes.copy_write_call,
            trace.alpha_writes.copy_source_width,trace.alpha_writes.copy_source_height,
            cojvr::backends::d3d9::HasCurrentEyeHdrCopy(trace.alpha_writes,trace.alpha_width,trace.alpha_height));
        AppendHdrProducerWitness(out,trace.alpha_writes.copy_producer,trace.alpha_writes.copy_producer_complete);
        out<<",\"sourceCopyDrawPairs\":";
        cojvr::backends::d3d9::AppendHdrDrawPairs(out,trace.alpha_writes.copy_producer.draw_pairs);
        out<<",\"temporalAdmitted\":false}";LogLine(out.str());}catch(...){}
}
namespace hud = cojvr::backends::d3d9::hud;
hud::Collector g_hud_batch;
std::atomic_bool g_hud_batch_active{false};
std::atomic_uint g_hud_next_output{0};
std::atomic_flag g_hud_output_busy = ATOMIC_FLAG_INIT;
void DrainHudBatch() noexcept;
void AbortHudBatch(hud::Fault reason) noexcept {
    g_hud_batch.Abort(reason);
    g_hud_batch_active.store(false, std::memory_order_release);
}

// Caller holds the nonblocking device-owner lock for this synchronous read.
bool HudIdentityLocked(IDirect3DDevice9* device, std::uint64_t frame,
    std::uint64_t native_hook_epoch, std::uint64_t permission_epoch, hud::Identity& identity) noexcept {
    if (!device || device != g_stereo.device || GetCurrentThreadId() !=
        g_stereo.native_render_thread.load(std::memory_order_acquire)) return false;
    const auto hooks = cojvr::backends::d3d9::TryInspectHudBatchHookContinuity(device);
    if (!hooks.intact) return false;
    identity.device = reinterpret_cast<std::uintptr_t>(device);
    identity.native_generation = g_stereo.device_generation.load(std::memory_order_acquire);
    identity.continuity_epoch = identity.native_generation + g_resource_probe_resets.load(std::memory_order_acquire);
    identity.hook_epoch = hooks.epoch; identity.native_hook_epoch = native_hook_epoch;
    identity.permission_epoch = permission_epoch;
    identity.frame = frame; identity.present = g_stereo.present_telemetry_sequence.load(std::memory_order_acquire);
    identity.thread = GetCurrentThreadId();
    return true;
}
void HudBatchCall(IDirect3DDevice9* device, bool entering) noexcept {
    g_hud_batch.Call(device, entering);
}
void HudBatchDraw(IDirect3DDevice9* device,
    const cojvr::backends::d3d9::RenderResourceEvent& event, bool entering) noexcept {
    if (!g_hud_batch_active.load(std::memory_order_acquire)) return;
    const auto permission = cojvr::games::call_of_juarez::ReadCoJHudDiagnosticPermission();
    if (!g_resource_probe_enabled.load(std::memory_order_acquire) ||
        g_finalization_started.load(std::memory_order_acquire) ||
        !permission.available || !permission.enabled) {
        AbortHudBatch(hud::disabled); return;
    }
    const auto scope = cojvr::games::call_of_juarez::InspectCoJHudDrawScope();
    std::unique_lock lock(g_stereo.device_mutex, std::try_to_lock);
    hud::Identity identity{};
    if (!lock.owns_lock() || !HudIdentityLocked(device, permission.frame, scope.hook_epoch,
        permission.source_epoch, identity)) {
        AbortHudBatch(hud::identity_changed); return;
    }
    const hud::DrawWitness witness{
        {scope.sprite_depth, scope.flush_depth, scope.hook_epoch, scope.hook_intact, scope.interval_faulted},
        scope.pass_sequence, scope.flush_depth ? scope.flush_owner : scope.sprite_depth ? scope.sprite_owner : 0,
        scope.option};
    g_hud_batch.Draw(device, identity, witness, event, entering);
    // Both locks and every temporary getter reference retire before returning
    // to the hook, which alone forwards the original draw. No logging here.
}

void ObserveHudBatch(const cojvr::games::call_of_juarez::CoJHudBoundaryEvent& event,
    std::uint64_t frame) noexcept {
    using NativeStage = cojvr::games::call_of_juarez::CoJHudBoundaryStage;
    if (event.stage == NativeStage::sprites_begin && g_hud_batch_active.load())
        AbortHudBatch(event.sprite_depth > 1 || event.flush_depth ? hud::nested : hud::unterminated);
    const hud::BoundaryWitness witness{event.sprite_depth, event.flush_depth,
        event.hook_epoch, event.hook_intact, event.interval_faulted};
    const auto permission = cojvr::games::call_of_juarez::ReadCoJHudDiagnosticPermission();
    if (!permission.available || !permission.enabled || permission.frame != frame) {
        AbortHudBatch(hud::disabled); DrainHudBatch(); return;
    }
    {
        std::unique_lock lock(g_stereo.device_mutex, std::try_to_lock);
        hud::Identity identity{};
        if (!lock.owns_lock() || !HudIdentityLocked(g_stereo.device, frame, event.hook_epoch,
            permission.source_epoch, identity)) {
            AbortHudBatch(hud::identity_changed);
        } else if (event.stage == NativeStage::sprites_begin) {
            hud::Context context{}; context.identity = identity; context.boundary = witness;
            context.pass = event.pass_sequence; context.sprite_owner = reinterpret_cast<std::uintptr_t>(event.owner);
            const hud::Admission admission{g_resource_probe_enabled.load(), true, event.hook_intact, true, true};
            g_hud_batch_active.store(g_hud_batch.Begin(context, admission) == hud::Rejection::none,
                std::memory_order_release);
        } else if (g_hud_batch_active.load()) {
            const auto stage = event.stage == NativeStage::sprites_end ? hud::Stage::sprites_end :
                event.stage == NativeStage::flush_begin ? hud::Stage::flush_begin : hud::Stage::flush_end;
            g_hud_batch.Boundary(stage, identity, witness, event.pass_sequence,
                reinterpret_cast<std::uintptr_t>(event.owner), event.option);
            if (stage == hud::Stage::flush_end) g_hud_batch_active.store(false, std::memory_order_release);
        }
    }
    DrainHudBatch(); // At boundaries only; no formatting while forwarding draws.
}

void WriteResourceInfo(std::ostream& out,
    const cojvr::backends::d3d9::D3D9RenderResourceInfo& r) {
    out << "{\"object\":" << r.object << ",\"parent\":" << r.parent
        << ",\"surface\":" << r.surface << ",\"width\":" << r.width
        << ",\"height\":" << r.height << ",\"depth\":" << r.depth
        << ",\"levels\":" << r.levels << ",\"format\":" << r.format
        << ",\"usage\":" << r.usage << ",\"pool\":" << r.pool
        << ",\"samples\":" << r.samples << ",\"quality\":" << r.quality
        << ",\"type\":" << r.type << ",\"bound\":" << r.bound
        << ",\"valid\":" << r.valid << '}';
}
template<class T> void WriteResourceArray(std::ostream& out, const T& values) {
    out << '['; bool first=true;
    for(const auto value:values){ if(!first)out<<',';first=false;out<<value; }
    out << ']';
}
void DrainHudBatch() noexcept {
    if (g_hud_output_busy.test_and_set(std::memory_order_acquire)) return;
    struct Release { ~Release() { g_hud_output_busy.clear(std::memory_order_release); } } release;
    try {
        for (unsigned index = g_hud_next_output.load(); index < hud::Collector::max_passes; ++index) {
            hud::Pass pass{};
            if (!g_hud_batch.CopyPass(index, pass) || !pass.closed) break;
            // A failed serialization is missing evidence, never a retry loop on
            // every subsequent boundary. At most six pass serialization attempts.
            g_hud_next_output.store(index + 1);
            const auto& c = pass.context; const auto& id = c.identity;
            std::ostringstream out;
            out << "hud_batch_probe: {\"schema\":1,\"event\":\"hud_natural_pass\",\"pass\":" << c.pass
                << ",\"device\":" << id.device << ",\"nativeGeneration\":" << id.native_generation
                << ",\"continuityEpoch\":" << id.continuity_epoch << ",\"drawHookEpoch\":" << id.hook_epoch
                << ",\"nativeHookEpoch\":" << id.native_hook_epoch << ",\"frame\":" << id.frame
                << ",\"cachedPermissionEpoch\":" << id.permission_epoch
                << ",\"present\":" << id.present << ",\"thread\":" << id.thread
                << ",\"spriteOwner\":" << c.sprite_owner << ",\"spriteEndOwner\":" << pass.sprite_end_owner
                << ",\"flushOwner\":" << pass.flush_owner << ",\"flushEndOwner\":" << pass.flush_end_owner
                << ",\"option\":" << pass.option << ",\"flushEndOption\":" << pass.flush_end_option
                << ",\"route\":\"unknown\",\"nativeCaller\":\"unknown\",\"complete\":" << pass.complete
                << ",\"faults\":" << pass.faults << ",\"draws\":" << pass.draws << ",\"samples\":" << pass.samples
                << ",\"flushDraws\":" << pass.flush_draws
                << ",\"correlationOnly\":true,\"captureAdmitted\":false,\"occlusionAdmitted\":false,\"boundaries\":[";
            bool first = true;
            for (const auto& b : {c.boundary, pass.sprite_end, pass.flush_begin, pass.flush_end}) {
                if (!first) out << ','; first = false;
                out << "{\"spriteDepth\":" << b.sprite_depth << ",\"flushDepth\":" << b.flush_depth
                    << ",\"epoch\":" << b.hook_epoch << ",\"intact\":" << b.intact << ",\"faulted\":" << b.faulted << '}';
            }
            out << "],\"records\":["; first = true;
            for (std::size_t n = 0; n < pass.records; ++n) {
                const auto& r = pass.values[n]; const auto& s = r.state;
                if (!first) out << ','; first = false;
                out << "{\"ordinal\":" << r.ordinal << ",\"repeat\":" << r.repeat << ",\"phase\":" << unsigned(r.stage)
                    << ",\"operation\":" << unsigned(r.event.operation) << ",\"result\":" << r.event.result
                    << ",\"drawIngressAddress\":" << r.event.caller << ",\"nativeOwner\":" << r.witness.native_owner
                    << ",\"option\":" << r.witness.option
                    << ",\"spriteDepth\":" << r.witness.boundary.sprite_depth
                    << ",\"flushDepth\":" << r.witness.boundary.flush_depth
                    << ",\"nativeHookEpoch\":" << r.witness.boundary.hook_epoch << ",\"rt0\":";
                WriteResourceInfo(out, s.rt0); out << ",\"depth\":"; WriteResourceInfo(out, s.depth);
                out << ",\"texture0\":"; WriteResourceInfo(out, s.texture0);
                out << ",\"vertexShader\":[" << s.vertex_shader.object << ',' << s.vertex_shader.bytes << ',' << s.vertex_shader.valid
                    << "],\"pixelShader\":[" << s.pixel_shader.object << ',' << s.pixel_shader.bytes << ',' << s.pixel_shader.valid << ']';
                out << ",\"viewport\":"; WriteResourceArray(out, s.viewport);
                out << ",\"viewportDepth\":[";
                for (std::size_t z = 0; z < s.viewport_depth.size(); ++z) {
                    if (z) out << ',';
                    if (std::isfinite(s.viewport_depth[z])) out << s.viewport_depth[z]; else out << "null";
                }
                out << "],\"viewportValid\":" << s.viewport_valid << ",\"scissorValid\":" << s.scissor_valid;
                out << ",\"scissor\":"; WriteResourceArray(out, s.scissor);
                out << ",\"stateKeys\":"; WriteResourceArray(out, hud::state_keys);
                out << ",\"states\":"; WriteResourceArray(out, s.states);
                out << ",\"stateValid\":"; WriteResourceArray(out, s.state_valid);
                out << ",\"valid\":" << s.valid << '}';
            }
            out << "]}"; LogLine(out.str()); g_hud_next_output.store(index + 1);
        }
    } catch (...) { /* Diagnostic serialization cannot alter native rendering. */ }
}
void EmitNativePostprocessObservation(const ResourceContext& context,
    const cojvr::backends::d3d9::D3D9RenderResourceSummary* summary) noexcept {
    try {
        using namespace cojvr::games::call_of_juarez;
        const auto snapshot=ObserveInstalledCoJPostprocessResources();
        CoJPostprocessObservationContext provenance;
        provenance.scope=context.scope;provenance.thread=context.thread;
        provenance.frame=context.frame;provenance.owner=context.owner;
        provenance.device=context.device;provenance.device_generation=context.device_generation;
        provenance.probe_epoch=context.generation;provenance.eye=context.eye;
        provenance.route=context.route;provenance.begin=summary==nullptr;
        provenance.scope_complete=summary&&summary->complete;
        LogLine(FormatCoJPostprocessObservation(snapshot,provenance));
    } catch (...) { LogLine("native_ppfx_resource_probe_error: serialization_failed"); }
}
void ResourceProbeSink(void*, const ResourceContext& context,
    const cojvr::backends::d3d9::D3D9RenderResourceRecord* record,
    const cojvr::backends::d3d9::D3D9RenderResourceSummary* summary) noexcept {
    if(!record)EmitNativePostprocessObservation(context,summary);
    try {
        std::ostringstream out; out << std::boolalpha;
        out << "render_resource_probe: {\"schema\":1,\"event\":\""
            << (record?"record":summary?"end":"begin")
            << "\",\"coverage\":\"binding_state_only\",\"readOnly\":true,\"resizingAdmitted\":false"
            << ",\"scope\":" << context.scope << ",\"thread\":" << context.thread
            << ",\"frame\":" << context.frame << ",\"owner\":" << context.owner
            << ",\"device\":" << context.device << ",\"generation\":" << context.generation
            << ",\"eye\":" << context.eye << ",\"route\":" << context.route;
        if(context.device_generation)out << ",\"deviceGeneration\":" << context.device_generation;
        if(record) {
            const auto& r=*record;const auto& state=r.state;
            out << ",\"ordinal\":" << r.ordinal << ",\"repeat\":" << r.repeat
                << ",\"op\":" << static_cast<unsigned>(r.event.operation)
                << ",\"selector\":" << r.event.selector << ",\"hr\":" << static_cast<std::uint32_t>(r.event.result)
                << ",\"caller\":" << r.event.caller << ",\"source\":" << r.event.source
                << ",\"destination\":" << r.event.destination
                << ",\"state\":{\"valid\":" << state.valid
                << ",\"targetSlots\":" << state.target_slots << ",\"textureSlots\":" << state.texture_slots
                << ",\"targets\":[";
            for(unsigned i=0;i<state.target_slots;++i){if(i)out<<',';WriteResourceInfo(out,state.targets[i]);}
            out << "],\"depth\":";WriteResourceInfo(out,state.depth);
            out << ",\"textures\":[";
            for(unsigned i=0;i<state.texture_slots;++i){if(i)out<<',';WriteResourceInfo(out,state.textures[i]);}
            out << "],\"viewport\":";WriteResourceArray(out,state.viewport);
            out << ",\"viewportDepth\":";WriteResourceArray(out,state.viewport_depth);
            out << ",\"scissor\":";WriteResourceArray(out,state.scissor);
            out << ",\"scissorEnabled\":" << state.scissor_enabled;
            out << ",\"z\":";WriteResourceArray(out,state.z);
            out << ",\"vertexShader\":" << state.vertex_shader << ",\"pixelShader\":" << state.pixel_shader
                << ",\"transformsValid\":" << state.transforms_valid << ",\"transforms\":";
            WriteResourceArray(out,state.transforms);out << '}';
        }
        if(summary)out << ",\"calls\":" << summary->calls << ",\"records\":" << summary->records
            << ",\"readFailures\":" << summary->read_failures << ",\"complete\":" << summary->complete
            << ",\"truncated\":" << summary->truncated;
        out << '}'; LogLine(out.str());
    } catch (...) { LogLine("render_resource_probe_error: serialization_failed"); }
}
void ResourceProbeCall(IDirect3DDevice9* device,bool entering) noexcept {
    if(entering)g_resource_call_boundary.Enter(device);else g_resource_call_boundary.Leave();
}
void CancelResourceProbe() noexcept;
void ResourceProbeCopy(IDirect3DDevice9* device,IDirect3DSurface9* source,const RECT* source_rect,
    IDirect3DSurface9* destination,const RECT* destination_rect,HRESULT result) noexcept {
    if (g_sampled_depth_enabled) {
        std::lock_guard lock(g_sampled_depth_mutex);
        g_sampled_depth.AfterCopy(device, source, source_rect, destination, destination_rect, result,
            +[](unsigned eye,std::uint64_t frame,std::uint64_t pose) noexcept {
                return cojvr::games::call_of_juarez::ObserveCoJNativeTemporalOptics(eye,frame,pose);
            });
    }
    if(!g_resource_probe_enabled.load(std::memory_order_acquire))return;
    auto& trace=g_resource_probe_thread;
    if(trace.alpha_active&&trace.device==device&&trace.alpha_candidate&&!trace.alpha_copying&&
       trace.alpha_epoch==g_stereo.device_generation.load()+g_resource_probe_resets.load())
        cojvr::backends::d3d9::ObserveHdrSourceCopy(device,trace.alpha_candidate,trace.alpha_width,trace.alpha_height,
            source,source_rect,destination,destination_rect,result,trace.alpha_writes);
}
void ResourceProbeWrite(IDirect3DDevice9* device,cojvr::backends::d3d9::ResourceWriteKind kind,
    IDirect3DSurface9* surface,IDirect3DBaseTexture9* texture,HRESULT result) noexcept {
    if(!g_resource_probe_enabled.load(std::memory_order_acquire))return;
    auto& trace=g_resource_probe_thread;
    if(trace.alpha_active&&trace.device==device&&trace.alpha_candidate&&!trace.alpha_copying&&
       trace.alpha_epoch==g_stereo.device_generation.load()+g_resource_probe_resets.load()){
        using namespace cojvr::backends::d3d9;
        if(kind==ResourceWriteKind::patch_draw)
            ObserveHdrPatchWrite(device,result,trace.alpha_width,trace.alpha_height,trace.alpha_writes);
        else
            ObserveHdrDeviceWrite(kind,surface,texture,result,trace.alpha_width,trace.alpha_height,trace.alpha_writes);
    }
}
void ResourceProbeEvent(IDirect3DDevice9* device,
    const cojvr::backends::d3d9::RenderResourceEvent& event) noexcept {
    if(event.operation==cojvr::backends::d3d9::RenderResourceOperation::reset) {
        AbortHudBatch(hud::unterminated); DrainHudBatch();
        if (g_resource_probe_enabled.load(std::memory_order_acquire)) {
            CancelResourceProbe();g_resource_probe_resets.fetch_add(1,std::memory_order_acq_rel);
        }
        return;
    }
    if (g_stereo.fixed_outputs.enabled && g_stereo.independent_render.active() &&
        (g_stereo.independent_frame <= 8 || g_stereo.independent_frame % 90 == 0)) {
        using Operation = cojvr::backends::d3d9::RenderResourceOperation;
        if (event.operation == Operation::draw || event.operation == Operation::draw_indexed ||
            event.operation == Operation::draw_up || event.operation == Operation::draw_indexed_up)
            g_stereo.independent_render.RecordNativeDraw(device, event.caller);
    }
    if (!g_resource_probe_enabled.load(std::memory_order_acquire)) return;
    auto& trace=g_resource_probe_thread;
    using Operation=cojvr::backends::d3d9::RenderResourceOperation;
    const bool draw=event.operation==Operation::draw||event.operation==Operation::draw_indexed||
        event.operation==Operation::draw_up||event.operation==Operation::draw_indexed_up;
    if(trace.alpha_active&&trace.device==device&&trace.alpha_candidate&&!trace.alpha_copying&&
       trace.alpha_epoch==g_stereo.device_generation.load()+g_resource_probe_resets.load())
        cojvr::backends::d3d9::ObserveHdrSourceWrites(device,trace.alpha_candidate,
            trace.alpha_width,trace.alpha_height,event,trace.alpha_writes);
    if(trace.alpha_active&&trace.device==device&&trace.alpha_candidate&&trace.alpha_count<3&&
       !trace.alpha_copying&&draw&&SUCCEEDED(event.result)&&
       trace.alpha_epoch==g_stereo.device_generation.load()+g_resource_probe_resets.load()&&
       cojvr::backends::d3d9::HasCurrentEyeHdrCopy(trace.alpha_writes,trace.alpha_width,trace.alpha_height)) {
        Microsoft::WRL::ComPtr<IDirect3DTexture9> texture;
        Microsoft::WRL::ComPtr<IDirect3DSurface9> target;
        Microsoft::WRL::ComPtr<IDirect3DPixelShader9> shader;
        unsigned sampler=~0U;
        if(cojvr::backends::d3d9::FindHdrAlphaSource(device,trace.alpha_candidate,
            trace.alpha_width,trace.alpha_height,texture,sampler)&&
            SUCCEEDED(device->GetRenderTarget(0,&target))&&target&&SUCCEEDED(device->GetPixelShader(&shader))&&shader) {
            const auto phase=trace.alpha_phases.Observe(reinterpret_cast<std::uintptr_t>(target.Get()),
                reinterpret_cast<std::uintptr_t>(shader.Get()),sampler);
            if(!phase){if(trace.active&&trace.probe)(void)trace.probe->Record(device,event);return;}
            trace.alpha_count=phase;trace.alpha_attempted=true;trace.alpha_copying=true;
            cojvr::backends::d3d9::HdrAlphaSample sample;
            sample.frame=trace.alpha_frame;sample.generation=trace.alpha_generation;
            sample.scope=trace.alpha_scope;sample.owner=trace.alpha_owner;sample.eye=trace.alpha_eye;
            sample.pose=g_stereo.luma_pose_sequence.load();sample.phase=phase;sample.sampler=sampler;
            sample.target=reinterpret_cast<std::uintptr_t>(target.Get());sample.shader=reinterpret_cast<std::uintptr_t>(shader.Get());
            sample.source_write_calls=trace.alpha_writes.calls;
            sample.source_alpha_write_calls=trace.alpha_writes.alpha_calls;
            sample.source_last_writer_shader=trace.alpha_writes.last_shader;
            sample.source_write_observation_complete=trace.alpha_writes.complete;
            sample.source_copy_calls=trace.alpha_writes.copy_calls;sample.source_copy_source=trace.alpha_writes.copy_source;
            sample.source_copy_source_format=trace.alpha_writes.copy_source_format;
            sample.source_copy_source_width=trace.alpha_writes.copy_source_width;
            sample.source_copy_source_height=trace.alpha_writes.copy_source_height;
            sample.source_copy_write_call=trace.alpha_writes.copy_write_call;
            sample.source_copy_boundary_current=true; // Gate above; scoped observer readiness, never depth admission.
            sample.source_copy_source_rect=trace.alpha_writes.copy_source_rect;
            sample.source_copy_destination_rect=trace.alpha_writes.copy_destination_rect;
            sample.source_copy_rectangles_observed=trace.alpha_writes.copy_rectangles_observed;
            sample.source_copy_producer=trace.alpha_writes.copy_producer;
            sample.source_copy_producer_complete=trace.alpha_writes.copy_producer_complete;
            bool queued=false;HRESULT result=E_FAIL;
            {std::lock_guard lock(g_stereo.hdr_alpha_mutex);
                queued=g_stereo.hdr_alpha_probe.Queue(device,texture.Get(),sample);
                result=g_stereo.hdr_alpha_probe.last_result();}
            trace.alpha_copying=false;
            try {LogLine(std::string("native_hdr_alpha_queue: status=")+(queued?"queued":"skipped")+
                ";phase=matching_native_sampler_draw;sampler="+std::to_string(sampler)+
                ";consumer="+std::to_string(phase)+";eye="+std::to_string(trace.alpha_eye)+";frame="+std::to_string(trace.alpha_frame)+
                ";hr="+std::to_string(static_cast<std::uint32_t>(result))+";temporal_admitted=false");}catch(...){}
        }
    }
    if(trace.active&&trace.probe) (void)trace.probe->Record(device,event);
}
void CancelResourceProbe() noexcept {
    auto& trace=g_resource_probe_thread;
    (void)g_resource_call_boundary.End(trace.device);
    if(trace.active&&trace.probe)(void)trace.probe->End(trace.device,false);
    EndHdrSource(trace,false);
    trace.active=false;trace.selected=false;
}
cojvr::backends::d3d9::ResourceProbeHookContinuity CurrentProbeContinuity(IDirect3DDevice9* expected) noexcept {
    std::lock_guard lock(g_stereo.device_mutex);
    // The scope stores values, not a COM lease. Do not dereference an old
    // device after replacement may have released its final retained reference.
    if(!expected||g_stereo.device!=expected)return {};
    return cojvr::backends::d3d9::InspectResourceProbeHookContinuity(expected);
}
IDirect3DSurface9* MapSampledDepth(IDirect3DDevice9* device, IDirect3DSurface9* surface) noexcept {
    std::lock_guard lock(g_sampled_depth_mutex);
    return g_sampled_depth.MapDepth(device, surface);
}
void BeforeSampledDepthClear(IDirect3DDevice9* device, DWORD count, const D3DRECT* rects,
                             DWORD flags, float z) noexcept {
    std::lock_guard lock(g_sampled_depth_mutex);
    g_sampled_depth.BeforeClear(device, count, rects, flags, z);
}
void AfterSampledDepthClear(IDirect3DDevice9* device, HRESULT result) noexcept {
    std::lock_guard lock(g_sampled_depth_mutex);
    g_sampled_depth.AfterClear(device, result);
}
bool RetrySampledDepthRestore(void*, cojvr::runtime::Eye, std::uint64_t) noexcept {
    std::lock_guard lock(g_sampled_depth_mutex);
    return g_sampled_depth.Restore();
}
bool SampledDepthRestorationPending(void*) noexcept {
    std::lock_guard lock(g_sampled_depth_mutex);
    return g_sampled_depth.rollback_pending();
}
const char* SampledWorkerOutcome(cojvr::backends::openvr::dlss::SceneWorkerOutcome outcome) noexcept {
    using Outcome=cojvr::backends::openvr::dlss::SceneWorkerOutcome;
    switch(outcome){case Outcome::copied:return "copied";case Outcome::reconstructed:return "unexpected_reconstruction";
        case Outcome::cancelled:return "cancelled";case Outcome::expired:return "expired";default:return "failed";}
}
void PollSampledDepth() noexcept {
    using Phase=cojvr::backends::openvr::dlss::SceneWorkerPhase;
    cojvr::backends::openvr::dlss::SceneWorkerAuthority authority;
    std::uint64_t native_context=0;
    if(g_stereo.sampled_worker.status().phase!=Phase::stopped){
        cojvr::games::call_of_juarez::CoJPresentationOwner owner{};
        const bool observed=cojvr::games::call_of_juarez::ObserveCameraGamePresentationOwner(owner);
        native_context=PublishSettingsOwner(g_stereo,owner,observed);
        const auto input=g_stereo.presenter.InputAuthority();
        authority.settings_revision=cojvr::runtime::CurrentGraphicsPreferences().revision;
        authority.input_context=input.context;authority.history_epoch=native_context;
        authority.tracking_valid=input.tracking_valid;
        authority.available=authority.settings_revision&&native_context&&observed&&owner.valid&&!owner.blocked()&&g_stereo.runtime_ready&&
            !g_finalization_started.load(std::memory_order_acquire)&&input.available&&
            input.context==native_context&&!input.settings_captured&&!cojvr::runtime::SettingsInputCaptured()&&
            !g_stereo.frame_settings_captured.load(std::memory_order_acquire)&&!g_stereo.flat_ui_select_release_required&&
            cojvr::runtime::GameplayUiFeedbackContextMailbox::Available(g_stereo.presenter.GameplayFeedbackContextToken());
    }
    std::lock_guard lock(g_sampled_depth_mutex);
    if(authority!=g_stereo.sampled_worker_authority){
        g_stereo.sampled_worker_authority=authority;
        try{
            std::ostringstream line;line<<"native_sampled_worker_authority: available="<<(authority.available?"true":"false")
                <<";tracking_valid="<<(authority.tracking_valid?"true":"false")
                <<";settings_revision="<<authority.settings_revision<<";input_context="<<authority.input_context
                <<";native_context="<<native_context<<";history_epoch="<<authority.history_epoch
                <<";neural_active=false;temporal_admitted=false";LogLine(line.str());
        }catch(...){}
    }
    if(const auto report=g_stereo.sampled_worker.Poll(authority)){
        try{
            const auto& r=report->worker;
            std::ostringstream line;line<<"native_sampled_worker: status="<<SampledWorkerOutcome(r.outcome)
                <<";mode=copy_audit;frame_sequence="<<r.source.frame<<";pose_sequence="<<r.source.pose
                <<";owner="<<r.source.owner<<";generation="<<r.source.generation<<";resource_epoch="<<r.source.epoch
                <<";integrity_epoch="<<r.source.integrity<<";width="<<r.width<<";height="<<r.height
                <<";producer_device="<<r.source.device
                <<";settings_revision="<<r.authority.settings_revision<<";input_context="<<r.authority.input_context
                <<";history_epoch="<<r.authority.history_epoch<<";worker_thread="<<r.worker_thread
                <<";source_thread="<<GetCurrentThreadId()<<";pixels_checked="<<(report->pixels_checked?"true":"false")
                <<";pixels_match="<<(report->pixels_match?"true":"false")
                <<";copy_ms="<<r.copy_ms<<";processing_ms="<<r.processing_ms<<";age_ms="<<r.age_ms
                <<";timing_basis=cpu_wall"
                <<";neural_active=false;temporal_admitted=false";
            if(r.error[0])line<<";reason="<<r.error.data();LogLine(line.str());
        }catch(...){}
    }
    const auto worker_status=g_stereo.sampled_worker.status();
    if(worker_status.phase!=g_stereo.sampled_worker_phase){
        g_stereo.sampled_worker_phase=worker_status.phase;
        try{
            std::ostringstream line;line<<"native_sampled_worker_state: phase="<<static_cast<unsigned>(worker_status.phase)
                <<";submitted="<<worker_status.submitted<<";completed="<<worker_status.completed
                <<";source_pairs_retired="<<worker_status.source_pairs_retired
                <<";worker_thread="<<worker_status.worker_thread<<";neural_active=false;temporal_admitted=false";
            if(worker_status.error[0])line<<";reason="<<worker_status.error.data();LogLine(line.str());
        }catch(...){}
    }
    g_sampled_depth.PollPreviews([](const auto& packet,HRESULT result,const auto& optics) noexcept {
        const auto frame=packet.stamp.frame,pose=packet.stamp.pose;
        const auto owner=packet.stamp.owner;const auto eye=packet.eye;const auto& snapshot=packet.snapshot;
        try {
            std::array<std::uint32_t,64> grid{};
            const HRESULT readback = result == S_OK ? snapshot.ReadDiagnosticGrid(grid) : result;
            std::ostringstream line;
            line << "native_sampled_depth: status=" << (result == S_OK ? "ready" : "failed")
                 << ";frame_sequence=" << frame << ";pose_sequence=" << pose << ";eye=" << eye << ";owner=" << owner
                 << ";generation=" << snapshot.generation() << ";width=" << snapshot.width()
                 << ";height=" << snapshot.height() << ";encoding=device_z_rgb24;temporal_admitted=false"
                 << ";capture_sequence=" << snapshot.sequence() << ";resource_epoch=" << packet.stamp.epoch
                 << ";integrity_epoch=" << packet.stamp.integrity << ";producer_device=" << packet.stamp.device
                 << ";producer_thread=" << snapshot.producer_thread()
                 << ";readback_hr=0x" << std::hex << static_cast<unsigned long>(readback) << std::dec;
            if (SUCCEEDED(readback)) {
                line << ";grid8x8=";
                for (std::size_t n = 0; n < grid.size(); ++n) line << (n ? "," : "") << grid[n];
            }
            LogLine(line.str());
            if (result == S_OK) {
                if (!g_sampled_temporal_sequence_enabled) {
                    const cojvr::backends::openvr::dlss::SceneDepthEye worker_packet{
                        packet.stamp,packet.eye,packet.snapshot,packet.capture_time};
                    const auto offered=g_stereo.sampled_worker.Offer(worker_packet);
                    if(offered==cojvr::games::call_of_juarez::CoJSampledWorkerAudit::OfferResult::queued)
                        LogLine("native_sampled_worker: status=queued;mode=copy_audit;frame_sequence="+std::to_string(frame)+
                            ";pose_sequence="+std::to_string(pose)+";neural_active=false;temporal_admitted=false");
                    else if(offered==cojvr::games::call_of_juarez::CoJSampledWorkerAudit::OfferResult::failed)
                        LogLine(std::string("native_sampled_worker: status=source_rejected;reason=")+g_stereo.sampled_worker.last_error()+
                            ";neural_active=false;temporal_admitted=false");
                    else if(offered==cojvr::games::call_of_juarez::CoJSampledWorkerAudit::OfferResult::skipped)
                        LogLine(std::string("native_sampled_worker: status=skipped;reason=")+g_stereo.sampled_worker.last_error()+
                            ";frame_sequence="+std::to_string(frame)+";eye="+std::to_string(eye)+
                            ";neural_active=false;temporal_admitted=false");
                }
                cojvr::backends::d3d9::D3D9SampledDepthPreview preview;
                const auto preview_hr=snapshot.ReadDiagnosticPreview(preview);
                std::filesystem::path exported;
                if (SUCCEEDED(preview_hr)) {
                    const cojvr::games::call_of_juarez::CoJSceneDepthPreviewIdentity identity{
                        frame,pose,owner,snapshot.generation(),snapshot.sequence(),eye,snapshot.width(),snapshot.height()};
                    exported=cojvr::games::call_of_juarez::ExportCoJSceneDepthPreview(
                        GameDirectory()/".cojvr-evidence"/"runs"/g_run_id,g_run_id,identity,preview,optics);
                }
                std::ostringstream report;
                report << "native_sampled_depth_preview: status=" << (exported.empty()?"failed":"written")
                    << ";frame_sequence=" << frame << ";pose_sequence=" << pose << ";eye=" << eye
                    << ";generation=" << snapshot.generation() << ";width=" << preview.width << ";height=" << preview.height
                    << ";readback_hr=0x" << std::hex << static_cast<unsigned long>(preview_hr)
                    << ";final_color=" << (preview.final_color_bgra8.empty()?"unavailable":"captured")
                    << ";temporal_admitted=false";
                if (!exported.empty()) report << ";manifest=" << exported.filename().string();
                LogLine(report.str());
            }
        } catch (...) {}
    });
}
void ObserveSampledDepth(cojvr::runtime::Eye eye, std::uint64_t frame, std::uintptr_t owner,
    bool begin, bool complete, bool gameplay) noexcept {
    thread_local cojvr::games::call_of_juarez::CoJTemporalProbeSchedule schedule(
        g_sampled_temporal_sequence_enabled.load(std::memory_order_acquire));
    thread_local std::uint64_t selected_frame = 0;
    thread_local bool entered = false;
    const auto generation = g_stereo.device_generation.load(std::memory_order_acquire);
    const auto index = eye == cojvr::runtime::Eye::left ? 0U : 1U;
    if (begin && index == 0) {
        selected_frame = schedule.Acquire(GetTickCount64(), frame, owner, generation, gameplay) ? frame : 0;
    }
    if (selected_frame != frame || !gameplay) return;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
    { std::lock_guard lock(g_stereo.device_mutex); device = g_stereo.device; }
    const auto integrity = CurrentProbeContinuity(device.Get());
    std::lock_guard lock(g_sampled_depth_mutex);
    if (begin) {
        const auto native = cojvr::games::call_of_juarez::ObserveInstalledCoJPostprocessResources();
        if(index==0)g_stereo.sampled_worker.BeginFrame(frame);
        const auto pose = g_stereo.luma_pose_sequence.load();
        entered = integrity.intact && g_sampled_depth.Begin(device.Get(), native,
            generation, integrity.epoch, frame, owner, index, pose);
        if(entered&&index==0&&!g_sampled_temporal_sequence_enabled){
            (void)g_stereo.sampled_worker.Start(device.Get());
            g_stereo.sampled_worker.BeginFrame(frame);
        }
        if (!entered) {
            try {
                std::ostringstream line;
                line << "native_sampled_depth: status=source_unavailable;temporal_admitted=false"
                     << ";reason=" << (integrity.intact ? g_sampled_depth.last_error() : "hook_integrity")
                     << ";frame_sequence=" << frame << ";pose_sequence=" << pose << ";eye=" << index
                     << ";owner=" << owner << ";generation=" << generation << ";integrity_epoch=" << integrity.epoch
                     << ";native_status=" << static_cast<unsigned>(native.status)
                     << ";native_valid=" << native.valid << ";device=" << reinterpret_cast<std::uintptr_t>(device.Get())
                     << ";native_device=" << native.device << ";buffer_count=" << native.buffer_count
                     << ";initialization_hr=0x" << std::hex
                     << static_cast<unsigned long>(integrity.intact ? g_sampled_depth.last_result() : E_FAIL);
                LogLine(line.str());
                if (index == 0) {
                    cojvr::games::call_of_juarez::CoJPostprocessObservationContext context;
                    context.scope = frame; context.frame = frame; context.owner = owner;
                    context.device = reinterpret_cast<std::uintptr_t>(device.Get());
                    context.device_generation = generation; context.probe_epoch = integrity.epoch;
                    context.thread = GetCurrentThreadId(); context.eye = index; context.begin = true;
                    LogLine(cojvr::games::call_of_juarez::FormatCoJPostprocessObservation(native, context));
                }
            } catch (...) {}
        }
    } else if (entered) {
        entered = false;
        bool queued = false;
        const bool restored = g_sampled_depth.End(frame, index, generation, integrity.epoch, owner,
            complete && integrity.intact, queued);
        if (queued) g_stereo.sampled_final_color_frame.store(frame, std::memory_order_release);
        if (!queued) {
            try {
                LogLine(std::string("native_sampled_depth: status=") + (restored ? "capture_rejected" : "restore_pending") +
                    ";frame_sequence=" + std::to_string(frame) + ";eye=" + std::to_string(index) +
                    ";reason=" + g_sampled_depth.last_error() + ";temporal_admitted=false");
            } catch (...) {}
        }
    }
}
void ObserveDiagnosticRenderPass(void*,cojvr::runtime::Eye eye,std::uint64_t frame,
    std::uintptr_t owner,bool begin,bool complete,const char* route_name) noexcept {
    const DWORD error = GetLastError();
    struct RestoreLastError {
        DWORD value;
        ~RestoreLastError() { SetLastError(value); }
    } restore_error{error};
    if (g_sampled_depth_enabled) {
        ObserveSampledDepth(eye, frame, owner, begin, complete, std::string_view(route_name) == "gameplay");
        SetLastError(error);
    }
    if(!g_resource_probe_enabled.load(std::memory_order_acquire))return;
    auto& trace=g_resource_probe_thread;
    const unsigned route=std::string_view(route_name)=="movie"?2:
        std::string_view(route_name)=="settings"?1:0;
    if(!begin) {
        if(!trace.active&&!trace.alpha_active)return;
        const auto integrity=CurrentProbeContinuity(trace.device);
        const auto current_generation=g_stereo.device_generation.load(std::memory_order_acquire)+
            g_resource_probe_resets.load(std::memory_order_acquire);
        const bool calls_complete=g_resource_call_boundary.End(trace.device);
        const bool census_complete=complete&&trace.frame==frame&&trace.owner==owner&&trace.route==route&&
            trace.eye==(eye==cojvr::runtime::Eye::left?0u:1u)&&trace.generation==current_generation&&
            integrity.intact&&integrity.epoch==trace.integrity_epoch&&
            calls_complete;
        if(trace.active&&trace.probe)(void)trace.probe->End(trace.device,census_complete);
        EndHdrSource(trace,complete&&trace.alpha_frame==frame&&trace.alpha_owner==owner&&route==0&&
            trace.alpha_eye==(eye==cojvr::runtime::Eye::left?0u:1u)&&trace.alpha_epoch==current_generation&&
            integrity.intact&&integrity.epoch==trace.integrity_epoch&&calls_complete);
        trace.active=false;
        return;
    }
    try {
        if(trace.active||trace.alpha_active)CancelResourceProbe();
        Microsoft::WRL::ComPtr<IDirect3DDevice9> retained_device;
        std::uint64_t device_generation=0;
        {
            std::lock_guard lock(g_stereo.device_mutex);
            retained_device=g_stereo.device;
            device_generation=g_stereo.device_generation.load(std::memory_order_acquire);
        }
        auto* const device=retained_device.Get();
        const auto generation=device_generation+
            g_resource_probe_resets.load(std::memory_order_acquire);
        if(eye==cojvr::runtime::Eye::left) {
            trace.alpha_pair=trace.alpha_schedule.Acquire(GetTickCount64(),frame,owner,generation,route==0);
            trace.alpha_pair_frame=frame;
            const bool due=frame>3&&(!trace.frame||trace.owner!=owner||trace.route!=route||
                trace.generation!=generation||frame>trace.frame+900);
            trace.selected=false;
            if(due&&device&&owner) {
                if(g_resource_probe_pairs.TryAcquire(route)) {
                    trace.selected=true;trace.frame=frame;trace.owner=owner;trace.device=device;
                    trace.generation=generation;trace.route=route;
                }
            }
        }
        if(trace.selected&&trace.frame==frame&&trace.owner==owner&&trace.device==device&&
            trace.generation==generation&&trace.route==route) {
            const auto integrity=CurrentProbeContinuity(device);
            if(!integrity.intact||!g_resource_call_boundary.Begin(device)) {
                trace.selected=false;return;
            }
            trace.integrity_epoch=integrity.epoch;
            if(!trace.probe)trace.probe=std::make_unique<ResourceProbe>(&ResourceProbeSink);
            ResourceContext context{};context.device=reinterpret_cast<std::uintptr_t>(device);
            context.device_generation=device_generation;
            context.generation=generation;context.frame=frame;context.owner=owner;
            context.eye=eye==cojvr::runtime::Eye::left?0:1;context.route=route;
            trace.eye=context.eye;
            trace.active=trace.probe->Begin(device,context);
            if(!trace.active)CancelResourceProbe();
        }
        if(route==0&&((trace.alpha_pair&&trace.alpha_pair_frame==frame)||trace.active)) {
            if(!trace.active) {
                const auto integrity=CurrentProbeContinuity(device);
                if(!integrity.intact||!g_resource_call_boundary.Begin(device))return;
                trace.integrity_epoch=integrity.epoch;trace.device=device;
            }
            BeginHdrSource(trace,frame,owner,eye==cojvr::runtime::Eye::left?0:1,device,device_generation);
            trace.alpha_epoch=generation;
        }
    } catch (...) { CancelResourceProbe(); }
}

void ObserveRenderPass(void* context, cojvr::runtime::Eye eye, std::uint64_t frame,
    std::uintptr_t owner, bool begin, bool complete, const char* route_name) noexcept {
    const DWORD error = GetLastError();
    // Timestamp before diagnostic teardown / after diagnostic setup. The
    // ordinary measured path never enables per-draw/resource/depth probes.
    if (!begin) ObserveRenderWork(eye, frame, owner, false, complete, route_name);
    ObserveDiagnosticRenderPass(context, eye, frame, owner, begin, complete, route_name);
    if (begin) ObserveRenderWork(eye, frame, owner, true, complete, route_name);
    if (g_stereo.luma_enabled && !g_stereo.fixed_outputs.enabled) {
        std::lock_guard lock(g_stereo.luma_mutex);
        g_stereo.luma_output.Eye(GetCurrentThreadId(), frame,
            eye == cojvr::runtime::Eye::left ? 0U : 1U, begin, complete);
    }
    SetLastError(error);
}

std::uintptr_t ModuleRva(const std::uintptr_t address) noexcept {
    if (address == 0) return 0;
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(address), &module) ||
        !module) {
        return 0;
    }
    return address - reinterpret_cast<std::uintptr_t>(module);
}

// Return addresses in the pinned ChromeEngine3 HDR allocation and fill paths.
constexpr std::uintptr_t kHdrProducerCaller = 0x210ecb;
constexpr std::uintptr_t kHdrTextureCaller = 0x23def9;
constexpr std::uintptr_t kHdrFillCaller = 0x23e96b;
constexpr unsigned kHdrAllocationLimit = 2048;
std::atomic_uint g_hdr_allocation_events{0};

bool IsHdrAllocationCaller(std::uintptr_t caller, std::uintptr_t expected_rva) noexcept {
    const auto engine = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(L"ChromeEngine3.dll"));
    return engine && caller == engine + expected_rva;
}

void LogHdrAllocation(const char* kind, std::uintptr_t device, std::uintptr_t caller_rva,
    std::uintptr_t object, HRESULT result, auto&& append_fields) noexcept {
    auto emitted = g_hdr_allocation_events.load(std::memory_order_relaxed);
    do {
        if (emitted > kHdrAllocationLimit) return;
    } while (!g_hdr_allocation_events.compare_exchange_weak(emitted,emitted+1,std::memory_order_relaxed));
    const bool overflow = emitted == kHdrAllocationLimit;
    try {
        const auto generation = g_stereo.device_generation.load(std::memory_order_acquire);
        const auto continuity = generation + g_resource_probe_resets.load(std::memory_order_acquire);
        std::ostringstream out;
        out << "native_hdr_allocation: {\"kind\":\"" << (overflow ? "overflow" : kind)
            << "\",\"device\":" << device << ",\"generation\":" << generation
            << ",\"continuity\":" << continuity << ",\"thread\":" << GetCurrentThreadId()
            << ",\"callerRva\":" << (overflow ? 0 : caller_rva) << ",\"object\":" << (overflow ? 0 : object)
            << ",\"result\":" << (overflow ? 0 : static_cast<std::uint32_t>(result));
        if (!overflow) append_fields(out);
        out << '}';
        LogLine(out.str());
    } catch (...) {}
}

void ResourceProbeTargetResource(IDirect3DDevice9* device,
    const cojvr::backends::d3d9::RenderTargetResourceEvent& event) noexcept {
    using Kind = cojvr::backends::d3d9::RenderTargetResourceKind;
    const auto identity = reinterpret_cast<std::uintptr_t>(device);
    if (event.kind == Kind::create && IsHdrAllocationCaller(event.caller,kHdrProducerCaller)) {
        if (SUCCEEDED(event.result) && !event.identity) return;
        LogHdrAllocation("producer",identity,kHdrProducerCaller,event.identity,event.result,[&](std::ostream& out) {
            out << ",\"width\":" << event.width << ",\"height\":" << event.height << ",\"format\":" << unsigned(event.format)
                << ",\"samples\":" << unsigned(event.samples) << ",\"quality\":" << event.quality
                << ",\"lockable\":" << (event.lockable ? "true" : "false")
                << ",\"sharedArgument\":" << (event.shared_argument ? "true" : "false");
        });
    } else if (event.kind == Kind::color_fill && IsHdrAllocationCaller(event.caller,kHdrFillCaller)) {
        if (SUCCEEDED(event.result) && !event.identity) return;
        LogHdrAllocation("fill",identity,kHdrFillCaller,event.identity,event.result,[&](std::ostream& out) {
            out << ",\"fullRect\":" << (event.full_rect ? "true" : "false") << ",\"color\":" << event.color;
        });
    }
}

const char* LegacyTextureKindName(
    const cojvr::games::call_of_juarez::LegacyTextureKind kind) noexcept {
    using Kind = cojvr::games::call_of_juarez::LegacyTextureKind;
    switch (kind) {
    case Kind::texture_2d: return "texture2d";
    case Kind::volume_texture: return "volume_texture";
    case Kind::cube_texture: return "cube_texture";
    }
    return "unknown";
}

// Sample only at bounded allocation boundaries. This reports address capacity
// separately from physical memory; it never frees, retries or changes a resource.
void LogAddressSpace(const std::uint64_t sequence, const bool allocation_failed) noexcept {
    try {
        SYSTEM_INFO info{};
        GetSystemInfo(&info);
        const std::uint64_t limit = reinterpret_cast<std::uintptr_t>(info.lpMaximumApplicationAddress) + 1ULL;
        std::uint64_t free_bytes = 0, largest_free = 0, used_bytes = 0;
        std::uint64_t cursor = reinterpret_cast<std::uintptr_t>(info.lpMinimumApplicationAddress);
        bool complete = true;
        while (cursor < limit) {
            MEMORY_BASIC_INFORMATION region{};
            if (!VirtualQuery(reinterpret_cast<void*>(static_cast<std::uintptr_t>(cursor)), &region, sizeof(region)) ||
                region.RegionSize == 0) { complete = false; break; }
            const auto begin = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(region.BaseAddress));
            const auto end = std::min(limit, begin + region.RegionSize);
            if (end <= cursor) { complete = false; break; }
            const auto bytes = end - cursor;
            if (region.State == MEM_FREE) { free_bytes += bytes; largest_free = std::max(largest_free, bytes); }
            else used_bytes += bytes;
            cursor = end;
        }
        PROCESS_MEMORY_COUNTERS_EX counters{};
        counters.cb = sizeof(counters);
        const bool counters_valid = K32GetProcessMemoryInfo(GetCurrentProcess(),
            reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)) != FALSE;
        std::ostringstream line;
        line << "native_stereo_address_space: sequence=" << sequence
             << ";thread_id=" << GetCurrentThreadId() << ";allocation_failed=" << allocation_failed
             << ";map_complete=" << complete << ";user_address_limit=" << limit
             << ";used_va_bytes=" << used_bytes << ";free_va_bytes=" << free_bytes
             << ";largest_free_region_bytes=" << largest_free << ";counters_valid=" << counters_valid
             << ";private_commit_bytes=" << counters.PrivateUsage
             << ";peak_private_commit_bytes=" << counters.PeakPagefileUsage
             << ";working_set_bytes=" << counters.WorkingSetSize;
        LogLine(line.str());
    } catch (...) {}
}

void LegacyTextureEvent(
    void*,
    const cojvr::games::call_of_juarez::LegacyTextureCreateEvent& event) noexcept {
    using CreatePhase = cojvr::games::call_of_juarez::LegacyTextureCreatePhase;
    using TextureKind = cojvr::games::call_of_juarez::LegacyTextureKind;
    if (g_resource_probe_enabled.load(std::memory_order_acquire) && event.phase == CreatePhase::result &&
        event.kind == TextureKind::texture_2d && event.format == D3DFMT_A16B16G16R16F &&
        (event.effective_usage & D3DUSAGE_RENDERTARGET) && IsHdrAllocationCaller(event.caller,kHdrTextureCaller)) {
        LogHdrAllocation("texture",event.device,kHdrTextureCaller,event.object,event.result,[&](std::ostream& out) {
            out << ",\"width\":" << event.width << ",\"height\":" << event.height << ",\"format\":" << unsigned(event.format)
                << ",\"usage\":" << event.effective_usage << ",\"pool\":" << unsigned(event.effective_pool)
                << ",\"levels\":" << event.levels
                << ",\"sharedArgument\":" << (event.shared_argument ? "true" : "false");
        });
    }
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=legacy_texture_create"
             << ";phase="
             << (event.phase ==
                         cojvr::games::call_of_juarez::LegacyTextureCreatePhase::enter
                     ? "enter"
                     : "result")
             << ";sequence=" << event.sequence
             << ";thread_id=" << event.thread_id
             << ";device=0x" << std::hex << event.device
             << ";caller=0x" << event.caller
             << ";caller_rva=0x" << ModuleRva(event.caller)
             << std::dec
             << ";kind=" << LegacyTextureKindName(event.kind)
             << ";width=" << event.width
             << ";height=" << event.height
             << ";depth=" << event.depth
             << ";levels=" << event.levels
             << ";requested_usage=0x" << std::hex << event.requested_usage
             << ";effective_usage=0x" << event.effective_usage
             << std::dec
             << ";format=" << static_cast<unsigned>(event.format)
             << ";requested_pool=" << static_cast<unsigned>(event.requested_pool)
             << ";effective_pool=" << static_cast<unsigned>(event.effective_pool)
             << ";translated=" << (event.translated ? "true" : "false");
        if (event.phase ==
            cojvr::games::call_of_juarez::LegacyTextureCreatePhase::result) {
            line << ";hr=0x" << std::hex << static_cast<unsigned long>(event.result)
                 << std::dec;
        }
        LogLine(line.str());
        if (event.phase == cojvr::games::call_of_juarez::LegacyTextureCreatePhase::result &&
            (FAILED(event.result) || event.sequence == 1 || event.sequence % 64 == 0)) {
            LogAddressSpace(event.sequence, FAILED(event.result));
        }
    } catch (...) {
    }
}

void ResourceDestroyEvent(
    void*, std::uintptr_t resource,
    cojvr::games::call_of_juarez::LegacyTextureKind kind,
    ULONG refcount) noexcept {
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=resource_destroy"
             << ";thread_id=" << GetCurrentThreadId()
             << ";object=0x" << std::hex << resource << std::dec
             << ";interface=IDirect3DBaseTexture9"
             << ";kind=" << LegacyTextureKindName(kind)
             << ";refcount=" << refcount
             << ";hr=0x0";
        LogLine(line.str());
    } catch (...) {
    }
}

const char* KnownInterface(const IID* iid) noexcept {
    if (!iid) return "none";
    if (*iid == IID_IUnknown) return "IUnknown";
    if (*iid == IID_IDirect3D9) return "IDirect3D9";
    if (*iid == IID_IDirect3D9Ex) return "IDirect3D9Ex";
    if (*iid == IID_IDirect3DDevice9) return "IDirect3DDevice9";
    if (*iid == IID_IDirect3DDevice9Ex) return "IDirect3DDevice9Ex";
    if (*iid == IID_IDirect3DSwapChain9) return "IDirect3DSwapChain9";
    if (*iid == IID_IDirect3DSwapChain9Ex) return "IDirect3DSwapChain9Ex";
    return "other";
}

void LogComTrace(
    const char* kind, void* object, const char* event, const IID* iid,
    void* returned, HRESULT result, ULONG refcount) noexcept {
    if (g_stereo.present_telemetry_sequence.load(std::memory_order_relaxed) > 8 &&
        !(std::string_view(event) == "release" && refcount == 0)) return;
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=" << event
             << ";kind=" << kind
             << ";thread_id=" << GetCurrentThreadId()
             << ";object=0x" << std::hex << reinterpret_cast<std::uintptr_t>(object)
             << ";returned=0x" << reinterpret_cast<std::uintptr_t>(returned)
             << ";hr=0x" << static_cast<unsigned long>(result)
             << std::dec << ";interface=" << KnownInterface(iid);
        if (iid && std::string_view(KnownInterface(iid)) == "other") {
            line << ";iid=" << std::hex << std::setfill('0')
                 << std::setw(8) << iid->Data1 << '-'
                 << std::setw(4) << iid->Data2 << '-'
                 << std::setw(4) << iid->Data3 << '-'
                 << std::setw(2) << static_cast<unsigned>(iid->Data4[0])
                 << std::setw(2) << static_cast<unsigned>(iid->Data4[1]) << '-';
            for (int i = 2; i < 8; ++i) {
                line << std::setw(2) << static_cast<unsigned>(iid->Data4[i]);
            }
            line << std::dec;
        }
        if (std::string_view(event) == "add_ref" ||
            std::string_view(event) == "release") {
            line << ";refcount=" << refcount;
        }
        LogLine(line.str());
        if (refcount == 0 && std::string_view(event) == "release") {
            LogLine(std::string("native_stereo_startup_event: event=") + kind +
                    "_destroy;thread_id=" + std::to_string(GetCurrentThreadId()));
        }
    } catch (...) {
    }
}

void FactoryComTrace(void* object, const char* event, const IID* iid,
                     void* returned, HRESULT result, ULONG refcount) noexcept {
    LogComTrace("factory", object, event, iid, returned, result, refcount);
}

void DeviceComTrace(void* object, const char* event, const IID* iid,
                    void* returned, HRESULT result, ULONG refcount) noexcept {
    LogComTrace("device", object, event, iid, returned, result, refcount);
}

void SwapChainComTrace(void* object, const char* event, const IID* iid,
                       void* returned, HRESULT result, ULONG refcount) noexcept {
    LogComTrace("swapchain", object, event, iid, returned, result, refcount);
}

void DeviceMethodTrace(
    IDirect3DDevice9* device, const char* method, bool entering, HRESULT result) noexcept {
    if (g_stereo.present_telemetry_sequence.load(std::memory_order_relaxed) > 8) return;
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=device_method_"
             << (entering ? "enter" : "exit")
             << ";thread_id=" << GetCurrentThreadId()
             << ";object=0x" << std::hex << reinterpret_cast<std::uintptr_t>(device)
             << ";hr=0x" << static_cast<unsigned long>(result)
             << std::dec << ";method=" << method;
        LogLine(line.str());
    } catch (...) {
    }
}

void SwapChainMethodTrace(
    IDirect3DSwapChain9* chain, const char* method, bool entering, HRESULT result) noexcept {
    if (g_stereo.present_telemetry_sequence.load(std::memory_order_relaxed) > 8) return;
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=swapchain_method_"
             << (entering ? "enter" : "exit")
             << ";thread_id=" << GetCurrentThreadId()
             << ";object=0x" << std::hex << reinterpret_cast<std::uintptr_t>(chain)
             << ";hr=0x" << static_cast<unsigned long>(result)
             << std::dec << ";method=" << method;
        LogLine(line.str());
    } catch (...) {
    }
}

void CameraEvent(const char* event, const char* result, const char* detail) noexcept;

void PresenterLog(void*, const std::string_view line) noexcept { LogLine(line); }

void NeutralizeFlatUiPointer(const char* reason) noexcept {
    try {
        std::lock_guard lock(g_stereo.flat_ui_mutex);
        if (g_stereo.flat_ui_pointer_active) {
            std::ostringstream detail;
            detail << "active=false;reason=" << (reason ? reason : "unknown")
                   << ";route=game_cursor_mailbox";
            CameraEvent("flat_ui_pointer", "neutralized", detail.str().c_str());
        }
        g_stereo.flat_ui_pointer_active = false;
        g_stereo.flat_ui_pointer_selection.Observe(cojvr::runtime::UiPointerHand::none, 0, false, false);
        g_stereo.flat_ui_target_applied = false;
        g_stereo.flat_ui_pointer_x = 0;
        g_stereo.flat_ui_pointer_y = 0;
        g_stereo.flat_ui_source_width = g_stereo.flat_ui_source_height = 0;
        ++g_stereo.flat_ui_source_generation;
        g_stereo.flat_ui_pointer_game_route_logged = false;
        g_stereo.flat_ui_pointer_game_error_logged = false;
    } catch (...) {
    }
}

bool FlatUiPointer(
    void*,
    const cojvr::backends::openvr::FlatUiPointerSample& sample) noexcept {
    try {
        const HWND window = reinterpret_cast<HWND>(
            g_stereo.game_window.load(std::memory_order_acquire));
        HWND root = window ? GetAncestor(window, GA_ROOT) : nullptr;
        if (!root) root = window;
        const bool foreground = root && GetForegroundWindow() == root;
        if (!foreground) {
            NeutralizeFlatUiPointer("game_not_foreground");
            return false;
        }
        if (!sample.active) {
            NeutralizeFlatUiPointer("ray_inactive");
            return true;
        }
        if (GetTickCount64() < g_stereo.flat_ui_mouse_override_until_ms.load(std::memory_order_acquire)) {
            NeutralizeFlatUiPointer("physical_mouse_priority");
            return false;
        }
        if (sample.source_width == 0 || sample.source_height == 0 ||
            sample.pixel_x >= sample.source_width || sample.pixel_y >= sample.source_height ||
            sample.claim == 0) {
            NeutralizeFlatUiPointer("invalid_source");
            return false;
        }

        // Queue source-image coordinates only. Desktop absolute movement is
        // reinterpreted by Chrome's mouse stream and feeds back into its cursor.
        // The game thread applies the target through UICursor.SetPos instead.
        std::lock_guard lock(g_stereo.flat_ui_mutex);
        const bool source_changed = g_stereo.flat_ui_pointer_active &&
            (g_stereo.flat_ui_source_width != sample.source_width ||
             g_stereo.flat_ui_source_height != sample.source_height);
        if (g_stereo.flat_ui_source_width != sample.source_width ||
            g_stereo.flat_ui_source_height != sample.source_height) ++g_stereo.flat_ui_source_generation;
        if (source_changed) {
            // Invalidate click identity, not just pending: an old mouse-motion
            // transaction may still be returning from native dispatch unlocked.
            g_stereo.flat_ui_pointer_selection.Observe(cojvr::runtime::UiPointerHand::none,0,false,false);
            g_stereo.flat_ui_target_applied = false;
            CameraEvent("flat_ui_pointer", "source_changed", "pending_click_cancelled=true;hover_reset=true");
        }
        g_stereo.flat_ui_source_width = sample.source_width;
        g_stereo.flat_ui_source_height = sample.source_height;
        if (!g_stereo.flat_ui_pointer_active) {
            std::ostringstream detail;
            detail << "active=true;hand=" << (sample.using_left_hand ? "left" : "right")
                   << ";source=" << sample.source_width << 'x' << sample.source_height
                   << ";route=game_cursor_mailbox;desktop_injection=false";
            CameraEvent("flat_ui_pointer", "active", detail.str().c_str());
        }
        g_stereo.flat_ui_pointer_active = true;
        const auto previous = g_stereo.flat_ui_pointer_selection.snapshot();
        g_stereo.flat_ui_pointer_selection.Observe(sample.using_left_hand
            ? cojvr::runtime::UiPointerHand::left : cojvr::runtime::UiPointerHand::right,
            sample.claim, sample.select_down, sample.select_pressed && !source_changed);
        const auto current = g_stereo.flat_ui_pointer_selection.snapshot();
        // Retain the click's target until the engine has processed its hover.
        // A later pose cannot move that queued click to another menu option.
        if (!current.pending || !previous.pending || current.hand != previous.hand ||
            current.claim != previous.claim || current.click != previous.click) {
            g_stereo.flat_ui_pointer_x = sample.pixel_x;
            g_stereo.flat_ui_pointer_y = sample.pixel_y;
        }
        return true;
    } catch (...) {
        NeutralizeFlatUiPointer("exception");
        return false;
    }
}

cojvr::runtime::UiPointerSelectionSnapshot FlatUiSelection() noexcept {
    try {
        std::lock_guard lock(g_stereo.flat_ui_mutex);
        return g_stereo.flat_ui_pointer_selection.snapshot();
    } catch (...) {
        return {};
    }
}

void CompleteFlatUiSelection(const cojvr::runtime::UiPointerSelectionSnapshot& selection,
                             bool dispatched) noexcept {
    try {
        std::lock_guard lock(g_stereo.flat_ui_mutex);
        g_stereo.flat_ui_pointer_selection.Complete(selection, dispatched);
    } catch (...) {}
}

cojvr::runtime::UiPointerSelectionSnapshot ApplyFlatUiPointerMotion() noexcept {
    try {
        const HWND window = reinterpret_cast<HWND>(g_stereo.game_window.load(std::memory_order_acquire));
        HWND root = window ? GetAncestor(window, GA_ROOT) : nullptr;
        if (!root) root = window;
        if (!root || GetForegroundWindow() != root) {
            NeutralizeFlatUiPointer("game_not_foreground");
            return {};
        }
        cojvr::games::call_of_juarez::CameraProbeVector previous{};
        std::int32_t menu_index = 0;
        std::string observation_error;
        const bool readable = cojvr::games::call_of_juarez::ObserveCameraUiPointerPosition(
            previous, &observation_error, &menu_index);
        if (readable) {
            const bool changed = g_stereo.flat_ui_menu_known && g_stereo.flat_ui_menu_index != menu_index;
            g_stereo.flat_ui_menu_index = menu_index;
            g_stereo.flat_ui_menu_known = true;
            if (changed) {
                NeutralizeFlatUiPointer("menu_index_changed");
                return {};
            }
        }
        const bool mouse_button = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0 ||
                                  (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        const bool vr_allowed = g_stereo.flat_ui_mouse_priority.Observe(
            previous.x, previous.y, readable, mouse_button, GetTickCount64());
        g_stereo.flat_ui_mouse_override_until_ms.store(
            g_stereo.flat_ui_mouse_priority.override_until_ms(), std::memory_order_release);
        if (!vr_allowed) {
            if (readable) {
                NeutralizeFlatUiPointer("physical_mouse_priority");
            } else {
                std::lock_guard lock(g_stereo.flat_ui_mutex);
                g_stereo.flat_ui_pointer_selection.Cancel(g_stereo.flat_ui_pointer_selection.snapshot());
                g_stereo.flat_ui_target_applied = false;
                if (g_stereo.flat_ui_pointer_active && !g_stereo.flat_ui_pointer_game_error_logged) {
                    const std::string detail =
                        "route=MainMenuModule.FindUI.GetMousePos;owner=game_cursor_only;"
                        "desktop_injection=false;detail=" + observation_error;
                    CameraEvent("flat_ui_pointer_game_route", "failed", detail.c_str());
                    g_stereo.flat_ui_pointer_game_error_logged = true;
                }
            }
            return {};
        }
        cojvr::runtime::UiPointerSelectionSnapshot selection{};
        std::uint32_t pixel_x = 0, pixel_y = 0;
        std::uint64_t source_generation = 0;
        {
            std::lock_guard lock(g_stereo.flat_ui_mutex);
            if (!g_stereo.flat_ui_pointer_active) return {};
            selection = g_stereo.flat_ui_pointer_selection.snapshot();
            pixel_x = g_stereo.flat_ui_pointer_x;
            pixel_y = g_stereo.flat_ui_pointer_y;
            source_generation = g_stereo.flat_ui_source_generation;
        }
        std::string error;
        bool input_consumed = false;
        bool applied = cojvr::games::call_of_juarez::DispatchCameraUiPointerMotion(
            static_cast<float>(pixel_x), static_cast<float>(pixel_y), &error, &input_consumed);
        cojvr::games::call_of_juarez::CameraProbeVector observed{};
        std::int32_t observed_index = 0;
        if (applied) {
            applied = cojvr::games::call_of_juarez::ObserveCameraUiPointerPosition(observed, &error, &observed_index) &&
                observed_index == menu_index &&
                std::abs(observed.x - static_cast<float>(pixel_x)) <= 1.0F &&
                std::abs(observed.y - static_cast<float>(pixel_y)) <= 1.0F;
            if (!applied && error.empty()) error = "logical cursor did not match the projected target";
            if (applied) g_stereo.flat_ui_mouse_priority.Applied(observed.x, observed.y);
        }
        {
            std::lock_guard lock(g_stereo.flat_ui_mutex);
            const auto current = g_stereo.flat_ui_pointer_selection.snapshot();
            if (!g_stereo.flat_ui_pointer_active || source_generation != g_stereo.flat_ui_source_generation ||
                current.hand != selection.hand ||
                current.claim != selection.claim || current.click != selection.click ||
                current.held != selection.held) return {};
            // A failed mouse delivery must not keep its trigger target latched
            // indefinitely. Cancel the click while preserving automatic aim.
            if (!applied) g_stereo.flat_ui_pointer_selection.Cancel(selection);
            const auto previous_delivery = g_stereo.flat_ui_applied_selection;
            const bool hover_ready = g_stereo.flat_ui_target_applied &&
                previous_delivery.hand == selection.hand && previous_delivery.claim == selection.claim &&
                previous_delivery.click == selection.click &&
                g_stereo.flat_ui_applied_x == pixel_x && g_stereo.flat_ui_applied_y == pixel_y &&
                std::abs(previous.x - static_cast<float>(pixel_x)) <= 1.0F &&
                std::abs(previous.y - static_cast<float>(pixel_y)) <= 1.0F;
            g_stereo.flat_ui_target_applied = applied;
            if (applied) {
                g_stereo.flat_ui_applied_selection = selection;
                g_stereo.flat_ui_applied_x = pixel_x;
                g_stereo.flat_ui_applied_y = pixel_y;
            }
            if (selection.pending && !hover_ready) selection.pending = false;
            const auto sequence = ++g_stereo.flat_ui_pointer_delivery_sequence;
            if (!g_stereo.flat_ui_pointer_game_route_logged ||
                (applied && g_stereo.flat_ui_pointer_game_error_logged) ||
                (!applied && !g_stereo.flat_ui_pointer_game_error_logged) ||
                (applied && sequence % 90 == 0)) {
                std::ostringstream detail;
                detail << "route=MainMenuModule.GetGlobalCursor.UICursor.SetPos+OnMouseMove"
                       << ";owner=game_cursor_only;desktop_injection=false;pixel="
                       << pixel_x << ',' << pixel_y << ";claim=" << selection.claim
                       << ";input_consumer=" << (input_consumed ? "native_sprite_tree" : "startup_sprite_only")
                       << ";menu_index=" << menu_index
                       << ";previous=" << previous.x << ',' << previous.y
                       << ";observed=" << observed.x << ',' << observed.y;
                if (!error.empty()) detail << ";detail=" << error;
                CameraEvent("flat_ui_pointer_game_route", applied ? "applied" : "failed", detail.str().c_str());
            }
            g_stereo.flat_ui_pointer_game_route_logged = true;
            g_stereo.flat_ui_pointer_game_error_logged = !applied;
        }
        return applied ? selection : cojvr::runtime::UiPointerSelectionSnapshot{};
    } catch (...) {
        return {};
    }
}

bool DispatchFlatUiPointerSelection(
    const cojvr::runtime::UiPointerSelectionSnapshot& selection,
    bool* loading, std::string* error, bool* hint_dismissed,
    cojvr::games::call_of_juarez::CoJUiDispatchRoute* route) noexcept {
    try {
        const auto reject = [error](const char* reason) {
            if (error) *error = reason;
            return false;
        };
        const auto reject_with_detail = [error](
            const char* reason, const std::string& detail) {
            if (error) {
                *error = reason;
                if (!detail.empty()) {
                    error->append(": ");
                    error->append(detail);
                }
            }
            return false;
        };
        // Serialize validation and dispatch with presenter cancellation/claim
        // changes. An accepted tap can be released while waiting for hover.
        std::lock_guard lock(g_stereo.flat_ui_mutex);
        const auto current = g_stereo.flat_ui_pointer_selection.snapshot();
        const HWND window = reinterpret_cast<HWND>(g_stereo.game_window.load(std::memory_order_acquire));
        HWND root = window ? GetAncestor(window, GA_ROOT) : nullptr;
        if (!root) root = window;
        if (!selection.pending) return reject("selection_not_pending");
        if (!current.pending) return reject("current_not_pending");
        if (!g_stereo.flat_ui_pointer_active) return reject("pointer_inactive");
        if (!g_stereo.flat_ui_target_applied) return reject("target_not_applied");
        if (current.hand != selection.hand || current.claim != selection.claim ||
            current.click != selection.click) {
            return reject("identity_mismatch");
        }
        if (!root) return reject("game_window_unavailable");
        if (GetForegroundWindow() != root) return reject("game_not_foreground");
        cojvr::games::call_of_juarez::CameraProbeVector position{};
        std::int32_t menu_index = 0;
        std::string readback_error;
        const bool readback_ok = cojvr::games::call_of_juarez::ObserveCameraUiPointerPosition(
            position, &readback_error, &menu_index);
        const char* rejection_reason = nullptr;
        if (!readback_ok) {
            rejection_reason = "readback_failed";
        } else if (!g_stereo.flat_ui_menu_known) {
            rejection_reason = "menu_unknown";
        } else if (menu_index != g_stereo.flat_ui_menu_index) {
            rejection_reason = "menu_index_mismatch";
        } else if (std::abs(position.x - static_cast<float>(g_stereo.flat_ui_applied_x)) > 1.0F ||
                   std::abs(position.y - static_cast<float>(g_stereo.flat_ui_applied_y)) > 1.0F) {
            rejection_reason = "coordinate_mismatch";
        }
        if (rejection_reason) {
            g_stereo.flat_ui_pointer_selection.Observe(cojvr::runtime::UiPointerHand::none, 0, false, false);
            g_stereo.flat_ui_target_applied = false;
            return reject_with_detail(rejection_reason, readback_error);
        }
        std::string dispatch_error;
        const bool dispatched = cojvr::games::call_of_juarez::DispatchCameraUiPointerSelectPress(
            false, loading, &dispatch_error, hint_dismissed, route);
        if (!dispatched) return reject_with_detail("dispatch_failed", dispatch_error);
        if (error) error->clear();
        return true;
    } catch (...) {
        try {
            if (error) *error = "exception";
        } catch (...) {}
        return false;
    }
}

bool ShouldLogStereoTiming(const std::uint64_t frame_sequence) noexcept {
    return frame_sequence > 0 && (frame_sequence <= 8 || (frame_sequence % 90) == 0);
}

std::string ReadJsonStringField(const std::string_view text, const std::string_view field) {
    const std::string needle = "\"" + std::string(field) + "\"";
    const std::size_t field_offset = text.find(needle);
    if (field_offset == std::string_view::npos) return {};
    const std::size_t colon = text.find(':', field_offset + needle.size());
    if (colon == std::string_view::npos) return {};
    const std::size_t quote = text.find('"', colon + 1);
    if (quote == std::string_view::npos) return {};
    const std::size_t end = text.find('"', quote + 1);
    if (end == std::string_view::npos) return {};
    return std::string(text.substr(quote + 1, end - quote - 1));
}

std::string ReadRunManifestField(const std::string_view field) noexcept {
    try {
        const auto path = GameDirectory() / L".cojvr-run.json";
        std::ifstream input(path, std::ios::binary);
        if (!input) return {};
        const std::string text{
            std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        return ReadJsonStringField(text, field);
    } catch (...) {
        return {};
    }
}

void CameraEvent(const char* event, const char* result, const char* detail) noexcept {
    try {
        std::ostringstream line;
        line << "camera_probe_event: event=" << (event ? event : "unknown")
             << " result=" << (result ? result : "unknown");
        if (detail && *detail) line << " detail=" << detail;
        LogLine(line.str());
    } catch (...) {
    }
}

void LogTransportFailure(
    const std::uint64_t frame_sequence,
    const char* stage,
    const std::string_view error) noexcept {
    if (frame_sequence == 0 ||
        g_stereo.last_error_frame.exchange(frame_sequence, std::memory_order_acq_rel) ==
            frame_sequence) {
        return;
    }
    try {
        std::ostringstream line;
        line << "native_stereo_transport: status=failed stage=" << stage
             << " frame_sequence=" << frame_sequence << " error=" << error;
        LogLine(line.str());
    } catch (...) {
    }
}

IDirect3DDevice9* RetainCurrentDevice() noexcept {
    try {
        std::lock_guard lock(g_stereo.device_mutex);
        if (!g_stereo.device) return nullptr;
        g_stereo.device->AddRef();
        return g_stereo.device;
    } catch (...) {
        return nullptr;
    }
}

bool PublishCapturedFrame(
    NativeStereoState& state,
    cojvr::backends::d3d9::StereoCpuFrame frame,
    const cojvr::backends::d3d9::FramePresentationMode presentation_mode,
    const char* source,
    const SourceCaptureAuthorization authorization = {}) noexcept {
    try {
        if (state.fixed_outputs.enabled) {
            if (!SourceCaptureCurrent(state, authorization) ||
                authorization.sequence != frame.capture_sequence ||
                authorization.device != frame.device_id ||
                authorization.generation != frame.generation) return false;
            // Fixed native output is an equal-extent shared copy only. A CPU
            // compatibility fallback cannot silently admit the private route.
            if (presentation_mode == cojvr::backends::d3d9::FramePresentationMode::native_stereo) {
                bool valid = frame.transport ==
                    cojvr::backends::d3d9::StereoFrameTransport::d3d9ex_shared_texture;
                for (const auto& eye : frame.shared_eyes)
                    valid = valid && eye.width == state.fixed_outputs.native_width &&
                        eye.height == state.fixed_outputs.native_height &&
                        eye.d3d_format == state.fixed_outputs.native_d3d_format;
                if (!valid) {
                    IndependentBankFault(state, "native_shared_layout");
                    return false;
                }
            }
        }
        frame.presentation_mode = presentation_mode;
        frame.diagnostic_present_sequence = 0;
        if (state.luma_enabled &&
            presentation_mode == cojvr::backends::d3d9::FramePresentationMode::native_stereo) {
            std::lock_guard lock(state.luma_mutex);
            frame.diagnostic_present_sequence = state.luma_output.TakePresented(
                frame.device_id, frame.generation, frame.capture_sequence, frame.render_pose_sequence);
        }
        frame.transport_sequence =
            state.transport_sequence.fetch_add(1, std::memory_order_acq_rel) + 1;
        const std::uint64_t capture_sequence = frame.capture_sequence;
        const bool shared_frame =
            frame.transport ==
            cojvr::backends::d3d9::StereoFrameTransport::d3d9ex_shared_texture;
        const std::uintptr_t device_id = frame.device_id;
        const std::uint64_t generation = frame.generation;
        const std::uint32_t producer_slot = frame.producer_slot;
        if (!state.presenter.Publish(std::move(frame), authorization.output_epoch)) {
            LogTransportFailure(
                capture_sequence, source,
                "presenter mailbox rejected completed CPU frame");
            return false;
        }
        // Producer and consumer diagnostics sample the same frame sequences.
        // Writing a line for every published frame stalls the render hook on I/O.
        if (shared_frame && capture_sequence > 0 &&
            (capture_sequence <= 8 || (capture_sequence % 90) == 0)) {
            std::ostringstream line;
            line << "native_stereo_startup_event: event=shared_frame_published"
                 << ";thread_id=" << GetCurrentThreadId()
                 << ";device=0x" << std::hex << device_id << std::dec
                 << ";generation=" << generation
                 << ";frame_sequence=" << capture_sequence
                 << ";slot=" << producer_slot;
            LogLine(line.str());
        }
        return true;
    } catch (...) {
        return false;
    }
}

bool PaceRenderFrame(NativeStereoState* state) noexcept {
    if (!state || g_finalization_started.load(std::memory_order_acquire)) return false;
    try {
    const float reported_hz = state->presenter.display_frequency_hz();
    const float refresh_hz = state->frame_cadence.Target(
        reported_hz, state->desktop_vsync_disabled.load(std::memory_order_acquire));
    if (refresh_hz != state->last_pacing_hz) {
        state->last_pacing_hz = refresh_hz;
        std::ostringstream line;
        line << "native_stereo_render_pacing: source=hmd_property;target_hz="
             << refresh_hz << ";mode=" << (refresh_hz > 0.0F ? "rate_cap" : "unavailable_fail_open");
        LogLine(line.str());
    }
    if (reported_hz > 0.0F && refresh_hz == 0.0F && !state->late_rate_reported) {
        state->late_rate_reported = true;
        LogLine("native_stereo_render_pacing: status=pending reason=desktop_vsync_reset_required");
    }
    const auto pacing_begin = std::chrono::steady_clock::now();
    const auto now_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        pacing_begin.time_since_epoch()).count();
    const auto deadline = std::chrono::steady_clock::time_point(
        std::chrono::nanoseconds(state->frame_pacer.Deadline(now_ns, refresh_hz)));
    // Intentional CPU render pacing, separate from nonblocking GPU handoff.
    // Refresh changes rebase the cap. Retain the last cadence while the mirror
    // is IMMEDIATE; missing initial timing keeps the game's desktop interval.
    while (std::chrono::steady_clock::now() < deadline) {
        if (g_finalization_started.load(std::memory_order_acquire)) {
            state->frame_pacer.Reset();
            return false;
        }
        std::this_thread::sleep_until(std::min(
            deadline, std::chrono::steady_clock::now() + std::chrono::milliseconds(2)));
    }
    if (ShouldLogStereoTiming(++state->pacing_sequence)) {
        const double wait_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - pacing_begin).count();
        std::ostringstream line;
        line << "native_stereo_render_pacing_timing: sequence=" << state->pacing_sequence
             << ";target_hz=" << refresh_hz << std::fixed << std::setprecision(3)
             << ";pacing_wait_ms=" << wait_ms << ";wait_kind=cpu_render_schedule";
        LogLine(line.str());
    }
    state->frame_cadence.RenderPaced();
    return true;
    } catch (...) {
        state->frame_pacer.Reset();
        return false;
    }
}

std::uint64_t PublishSettingsOwner(NativeStereoState& state,
    const cojvr::games::call_of_juarez::CoJPresentationOwner& owner,
    const bool observed) noexcept {
    // Value-only owner identity. A menu/movie/actor transition cancels an open
    // settings gesture even when the last submitted texture has not changed.
    const auto player=cojvr::games::call_of_juarez::ObserveCameraPlayerGeneration();
    // Startup menus have no campaign module. They still need native UI input
    // and access to local VR settings; campaign mutation remains separately
    // fail-closed. The verified-owner bit fences transition into/out of play.
    const std::uint64_t shape=(player << 6U) | 1U |
        (owner.timer_frozen ? 2U : 0U) | (owner.player_alive ? 4U : 0U) |
        (owner.mission_end_visible ? 8U : 0U) | (owner.movie_playing ? 16U : 0U) |
        (observed && owner.valid ? 32U : 0U);
    std::uint64_t token=0;
    {
        std::lock_guard lock(state.source_mutex);
        token=state.input_owner.Observe(shape,owner.movie_input_epoch);
    }
    state.presenter.PublishSettingsContext(token);
    return token;
}

std::uint64_t ObserveStereoOwner(NativeStereoState& state,
    const cojvr::games::call_of_juarez::CoJPresentationOwner& owner,
    bool observed, bool settings_captured, bool immersive_movie) noexcept {
    const auto token = PublishSettingsOwner(state, owner, observed);
    const bool allowed = observed && (!owner.blocked() || immersive_movie);
    ObserveSourceOwner(state, (token << 2U) |
        (allowed ? (immersive_movie ? 3U : (settings_captured ? 2U : 1U)) : 0U));
    if (!allowed) {
        state.frame_settings_captured.store(false, std::memory_order_release);
        state.frame_owner_epoch.store(0, std::memory_order_release);
    }
    // Exact player/module observations plus the visual route. Settings and
    // movies have different native visuals even though both suppress gameplay.
    return state.stereo_queue.ObserveOwner(allowed ?
        (token << 2U) | (immersive_movie ? 3U : (settings_captured ? 2U : 1U)) : 0);
}

void ObserveNaturalFrame(void* context,bool complete) noexcept {
    auto& state=*static_cast<NativeStereoState*>(context);
    state.natural_world_seen.store(true,std::memory_order_release);
    state.natural_frame_ready.store(false,std::memory_order_release);
    if(!complete)return;
    cojvr::games::call_of_juarez::CoJPresentationOwner owner{};
    const bool observed=cojvr::games::call_of_juarez::ObserveCameraGamePresentationOwner(owner);
    const bool movie=observed&&owner.immersive_movie_allowed()&&
        cojvr::runtime::CurrentCinematicMode()==cojvr::runtime::CinematicsMode::immersive;
    (void)ObserveStereoOwner(state,owner,observed,cojvr::runtime::SettingsInputCaptured(),movie);
    std::lock_guard lock(state.source_mutex);
    state.natural_owner.store(state.source_owner);
    state.natural_generation.store(state.device_generation.load());
    state.natural_frame_ready.store(observed,std::memory_order_release);
}

void ObserveLumaNaturalFrame(void* context, bool complete) noexcept {
    auto& state = *static_cast<NativeStereoState*>(context);
    std::lock_guard lock(state.luma_mutex);
    state.luma_output.Natural(GetCurrentThreadId(), complete);
}

void BeforePresentBoundary(IDirect3DDevice9* device, const char* source) noexcept {
    if (g_sampled_depth_enabled) PollSampledDepth();
    AbortHudBatch(hud::unterminated); DrainHudBatch();
    if (!device || !g_stereo.runtime_ready) {
        cojvr::games::call_of_juarez::ProcessCameraNativeSettings(false);
        InvalidateSourceAuthority(g_stereo);
        g_stereo.presenter.PublishGameplayFeedbackContext(false);
        return;
    }
    if (g_stereo.frame_cadence.PresentNeedsPacing()) {
        if (!PaceRenderFrame(&g_stereo)) {
            InvalidateSourceAuthority(g_stereo);
            g_stereo.presenter.PublishGameplayFeedbackContext(false);
            return;
        }
        (void)g_stereo.frame_cadence.PresentNeedsPacing();
    }
    // A failed native/COM rollback still owns its restore transaction. Do not
    // capture partially redirected targets as natural desktop/theater content.
    if (g_stereo.fixed_outputs.enabled &&
        (g_stereo.independent_render.active() || g_stereo.independent_render.restoration_pending())) return;
    try {
        bool timer_frozen = false;
        std::string timer_error;
        const bool timer_valid =
            cojvr::games::call_of_juarez::ObserveCameraGameTimerFrozen(
                timer_frozen, &timer_error);
        cojvr::games::call_of_juarez::CoJPresentationOwner presentation{};
        const bool presentation_valid=
            cojvr::games::call_of_juarez::ObserveCameraGamePresentationOwner(presentation);
        const bool presentation_blocked=presentation.blocked();
        const bool immersive_selected =
            cojvr::runtime::CurrentCinematicMode()==cojvr::runtime::CinematicsMode::immersive;
        const bool immersive_movie=presentation_valid && presentation.immersive_movie_allowed() &&
            immersive_selected;
        // Native menus use current presenter capture, including its release
        // barrier. A previous stereo frame snapshot cannot latch this gate
        // after death/pause prevents further stereo admission.
        const bool settings_captured=cojvr::runtime::SettingsInputCaptured();
        if (settings_captured) {
            NeutralizeFlatUiPointer("vr_settings_capture");
            g_stereo.flat_ui_select_retry = {};
        }
        const std::uint64_t now_ms = GetTickCount64();
        const auto present_owner_epoch = ObserveStereoOwner(
            g_stereo, presentation, presentation_valid, settings_captured, immersive_movie);
        if (g_stereo.flat_ui_select_release_required) g_stereo.stereo_queue.Invalidate();
        if (g_stereo.fixed_outputs.enabled) {
            const auto sequence = g_stereo.source_capture_admission.queued_sequence();
            const auto authorization = FindSourceCapture(g_stereo, sequence);
            if (g_stereo.source_capture_admission.PreserveForPresent(sequence,
                    presentation_valid && (!presentation_blocked || immersive_movie) &&
                        !g_stereo.flat_ui_select_release_required,
                    present_owner_epoch && authorization.owner_epoch == present_owner_epoch &&
                        g_stereo.stereo_queue.CaptureEpoch(sequence) == present_owner_epoch,
                    SourceCaptureCurrent(g_stereo, authorization))) {
                // Queued does not mean published/fresh. Preserve its token for
                // next Begin's collection, and never recapture the eye mirror
                // under the natural-theater label at this Present boundary.
                g_stereo.flat_capture_active.store(false, std::memory_order_release);
                return; // The private-bank owner provides its own output.
            }
        }
        const bool stereo_fresh = g_stereo.stereo_queue.Fresh(now_ms);
        if (!presentation_valid || presentation_blocked || settings_captured || g_stereo.flat_ui_select_release_required ||
            !stereo_fresh) {
            g_stereo.presenter.PublishGameplayFeedbackContext(false);
        }
        if (presentation_valid && (!presentation_blocked || immersive_movie) && !g_stereo.flat_ui_select_release_required &&
            stereo_fresh) {
            g_stereo.flat_capture_active.store(false, std::memory_order_release);
            return; // A complete published native pair remains available.
        }

        if (!g_stereo.flat_capture_active.exchange(true, std::memory_order_acq_rel)) {
            std::ostringstream entered;
            entered << "native_stereo_flat_theater: status=entered source="
                    << (source ? source : "unknown")
                    << ";reason=" << cojvr::games::call_of_juarez::CoJTheaterFallbackReasonName(
                        cojvr::games::call_of_juarez::ClassifyCoJTheaterFallback(
                            presentation, presentation_valid, immersive_movie, settings_captured,
                            g_stereo.flat_ui_select_release_required))
                    << ";owner_observed=" << presentation_valid
                    << ";owner_valid=" << presentation.valid
                    << ";player_alive=" << presentation.player_alive
                    << ";mission_end_visible=" << presentation.mission_end_visible
                    << ";movie_playing=" << presentation.movie_playing
                    << ";movie_input_epoch=" << presentation.movie_input_epoch
                    << ";movie_target_missing=" << presentation.movie_target_missing
                    << ";immersive_selected=" << immersive_selected
                    << ";immersive_movie=" << immersive_movie << ";stereo_fresh=" << stereo_fresh
                    << ";settings_captured=" << settings_captured
                    << ";ui_release_required=" << g_stereo.flat_ui_select_release_required
                    << ";owner_epoch=" << present_owner_epoch
                    << ";timer_valid=" << timer_valid << ";timer_frozen=" << timer_frozen;
            LogLine(entered.str());
        }


        cojvr::backends::openvr::OpenVrTrackingSample tracking{};
        if (!g_stereo.presenter.LatestTracking(tracking) ||
            !tracking.pose.orientation_valid || !tracking.pose.position_valid || tracking.sequence == 0) {
            cojvr::games::call_of_juarez::ProcessCameraNativeSettings(false);
            g_stereo.stereo_queue.Invalidate();
            g_stereo.presenter.PublishGameplayFeedbackContext(false);
            return;
        }

        const HWND ui_window = reinterpret_cast<HWND>(g_stereo.game_window.load(std::memory_order_acquire));
        HWND ui_root = ui_window ? GetAncestor(ui_window, GA_ROOT) : nullptr;
        if (!ui_root) ui_root = ui_window;
        if(immersive_movie){
            // A delayed immersive pair can temporarily use the natural theater
            // source. Its buttons still belong to the strict movie consumer,
            // never generic UI-back/pause or pointer retries.
            const auto input_owner=PublishSettingsOwner(g_stereo,presentation,presentation_valid);
            const bool skip=cojvr::games::call_of_juarez::CoJMovieSkipRequested(
                true,tracking.ui_actions_allowed,settings_captured||tracking.vr_settings_input_captured,
                input_owner,tracking.ui_context_token,tracking.pause_pressed,tracking.ui_back_pressed,
                tracking.ui_accept_pressed,tracking.ui_select_left_pressed,tracking.ui_select_right_pressed);
            if(skip&&ui_root&&GetForegroundWindow()==ui_root){
                NeutralizeFlatUiPointer("immersive_movie_skip");
                (void)cojvr::games::call_of_juarez::DispatchCameraMovieSkipPress(
                    tracking.sequence,input_owner,presentation.movie_input_epoch);
            }
        }
        const bool menu_dispatch_allowed = !immersive_movie && !settings_captured && !tracking.vr_settings_input_captured &&
            tracking.ui_actions_allowed && ui_root && GetForegroundWindow() == ui_root;
        if (!menu_dispatch_allowed) {
            g_stereo.flat_ui_select_retry = {};
        }
        // Input focus gates menu mutation, not the frame publication that can
        // establish compositor focus during startup.
        if (menu_dispatch_allowed) {
            // Navigation cancels the prior menu's trigger before moving or
            // selecting anything in the destination menu.
            if ((tracking.ui_back_pressed || tracking.pause_pressed) || tracking.ui_accept_pressed)
                NeutralizeFlatUiPointer("ui_navigation");
            if ((tracking.ui_back_pressed || tracking.pause_pressed)) g_stereo.flat_ui_select_retry = {};
            if ((tracking.ui_back_pressed || tracking.pause_pressed)) {
                cojvr::games::call_of_juarez::CoJUiDispatchRoute back_route =
                    cojvr::games::call_of_juarez::CoJUiDispatchRoute::none;
                std::string back_error;
                const bool backed = cojvr::games::call_of_juarez::DispatchCameraUiBackPress(
                    &back_error, &back_route);
                std::ostringstream detail;
                detail << "source=" << (tracking.pause_pressed ? "right_options" : "right_circle") << ";route="
                       << cojvr::games::call_of_juarez::CoJUiBackDispatchRouteName(back_route);
                if (!back_error.empty()) detail << ";detail=" << back_error;
                CameraEvent("flat_ui_back", backed ? "applied" : "failed", detail.str().c_str());
            }
            const auto pointer_selection = ApplyFlatUiPointerMotion();
            const auto pointer_hand = pointer_selection.hand;
            const bool pointer_active = pointer_hand != cojvr::runtime::UiPointerHand::none;
            // Selection may follow only a successfully applied logical cursor
            // target from the same hand/claim/click. No desktop motion is injected.

            if (g_stereo.flat_ui_select_release_required && timer_valid && !timer_frozen &&
                !tracking.ui_select_left && !tracking.ui_select_right && !tracking.ui_accept) {
                g_stereo.flat_ui_select_release_required = false;
                g_stereo.flat_loading_resume_pending = false;
                CameraEvent(
                    "blocking_ui_resume",
                    "observed",
                    "game_timer_valid=true;game_timer_frozen=false;trigger_released=true;route=LawmanModule.TimerStart");
            }

            // Ray edges arrive only after the accepted motion, tagged with its hand
            // and claim. Raw action edges cannot become valid under a later claim.
            const bool pointer_select = pointer_selection.pending;
            g_stereo.flat_ui_select_retry.Observe(!(tracking.ui_back_pressed || tracking.pause_pressed) && tracking.ui_accept_pressed,
                !(tracking.ui_back_pressed || tracking.pause_pressed) && tracking.ui_accept);
            const bool cross_select = g_stereo.flat_ui_select_retry.ShouldDispatch(true, timer_valid && timer_frozen);
            const bool ui_select_pressed = pointer_select || tracking.ui_accept_pressed;
            const bool select_allowed = pointer_active || tracking.ui_accept || (timer_valid && timer_frozen);
            if (pointer_select || cross_select) {
                bool current_ui_is_loading = false;
                bool paused_hint_dismissed = false;
                cojvr::games::call_of_juarez::CoJUiDispatchRoute ui_route =
                    cojvr::games::call_of_juarez::CoJUiDispatchRoute::none;
                std::string ui_error;
                const bool dispatched = select_allowed && (cross_select ?
                    cojvr::games::call_of_juarez::DispatchCameraUiSelectPress(
                        false, &current_ui_is_loading, &ui_error,
                        &paused_hint_dismissed, &ui_route) :
                    DispatchFlatUiPointerSelection(pointer_selection, &current_ui_is_loading,
                        &ui_error, &paused_hint_dismissed, &ui_route));
                g_stereo.flat_ui_select_retry.Complete(dispatched);
                if (pointer_select && !cross_select) CompleteFlatUiSelection(pointer_selection, dispatched);
                if (ui_select_pressed || dispatched) {
                    std::ostringstream detail;
                    detail << "source=";
                    if (cross_select) {
                        detail << "right_cross";
                    } else {
                        detail
                           << (pointer_hand == cojvr::runtime::UiPointerHand::left ? "left_l2" : "right_r2");
                    }
                    detail
                           << ";pointer_active=" << (pointer_active ? "true" : "false")
                           << ";pointer_claim=" << pointer_selection.claim
                           << ";retry=" << (!ui_select_pressed ? "true" : "false")
                           << ";current_ui_is_loading="
                           << (current_ui_is_loading ? "true" : "false")
                           << ";paused_hint_dismissed="
                           << (paused_hint_dismissed ? "true" : "false")
                           << ";route=" <<
                               cojvr::games::call_of_juarez::CoJUiDispatchRouteName(ui_route);
                    if (!ui_error.empty()) detail << ";detail=" << ui_error;
                    CameraEvent(
                        "flat_ui_select",
                        dispatched ? "applied" : "failed",
                        detail.str().c_str());
                }
                if (dispatched && timer_valid && timer_frozen) {
                    g_stereo.flat_loading_resume_pending = true;
                    g_stereo.flat_ui_select_release_required = true;
                    std::ostringstream blocking_detail;
                    blocking_detail << "source="
                                    << (cross_select ? "right_cross" :
                                        (pointer_hand == cojvr::runtime::UiPointerHand::left ? "left_l2" : "right_r2"))
                                    << ";game_timer_valid=true;game_timer_frozen=true"
                                    << ";current_ui_is_loading="
                                    << (current_ui_is_loading ? "true" : "false")
                                    << ";gameplay_suppressed=true"
                                    << ";body_mutation_suppressed=true"
                                    << ";fire_suppressed_until_release=true"
                                    << ";route=" <<
                                        cojvr::games::call_of_juarez::CoJUiDispatchRouteName(ui_route);
                    CameraEvent("blocking_ui_select", "applied", blocking_detail.str().c_str());
                }
            }

        }
        cojvr::games::call_of_juarez::ProcessCameraNativeSettings(menu_dispatch_allowed);
        if(g_stereo.fixed_outputs.enabled&&g_stereo.natural_world_seen.load()){
            std::lock_guard lock(g_stereo.source_mutex);
            if(!g_stereo.natural_frame_ready.load()||g_stereo.natural_owner.load()!=g_stereo.source_owner||
               g_stereo.natural_generation.load()!=g_stereo.device_generation.load())return;
        }
        // The startup/menu fallback does not need a full 60/90 Hz CPU readback.
        // Capture every second Present; the presenter repeats the latest frame
        // at compositor cadence between updates.
        const std::uint64_t present_sequence =
            g_stereo.flat_capture_sequence.fetch_add(1, std::memory_order_acq_rel) + 1;
        if ((present_sequence & 1U) != 0U) return;

        Microsoft::WRL::ComPtr<IDirect3DSurface9> back_buffer;
        const HRESULT back_buffer_result =
            device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back_buffer);
        if (FAILED(back_buffer_result) || !back_buffer) return;
        const std::uint64_t generation =
            g_stereo.device_generation.load(std::memory_order_acquire);
        if (generation == 0) return;
        // Menu dispatch above may have changed native owner synchronously.
        // Freeze the fresh flat owner and source mode before its immediate copy.
        if (g_stereo.fixed_outputs.enabled) {
            cojvr::games::call_of_juarez::CoJPresentationOwner flat_owner{};
            const bool observed = cojvr::games::call_of_juarez::ObserveCameraGamePresentationOwner(flat_owner);
            const bool movie = observed && flat_owner.immersive_movie_allowed() &&
                cojvr::runtime::CurrentCinematicMode() == cojvr::runtime::CinematicsMode::immersive;
            (void)ObserveStereoOwner(g_stereo, flat_owner, observed,
                cojvr::runtime::SettingsInputCaptured(), movie);
        }
        const auto authorization = AuthorizeSourceCapture(g_stereo, present_sequence,
            g_stereo.frame_owner_epoch.load(std::memory_order_acquire), generation, device,
            cojvr::backends::d3d9::FramePresentationMode::flat_theater);
        cojvr::backends::d3d9::StereoCpuFrame completed{};
        if (!g_stereo.flat_capture.CaptureFlatFrameImmediate(
                device, back_buffer.Get(), present_sequence, generation,
                tracking.pose, tracking.sequence, completed)) {
            LogTransportFailure(
                present_sequence, "flat_capture", g_stereo.flat_capture.last_error());
            if (g_stereo.fixed_outputs.enabled) InvalidateSourceAuthority(g_stereo);
            return;
        }
        if (ShouldLogStereoTiming(present_sequence)) {
            LogLine(
                "native_stereo_flat_theater: status=captured " +
                std::string(g_stereo.flat_capture.capture_description()));
        }
        // Presentation only: no native UI, camera, target or cursor mutation.
        // Positive exact-game MenuMain ownership excludes pause/loading/movie.
        std::uint32_t menu_owner = 0;
        if (!g_stereo.fixed_outputs.enabled && completed.eyes[0].width == 2804 &&
            completed.eyes[0].height == 2860 &&
            cojvr::games::call_of_juarez::ObserveCameraMainMenuActive(&menu_owner)) {
            completed.flat_reference_width = 2560;
            completed.flat_reference_height = 1440;
            completed.flat_reference_owner = menu_owner;
        }
        if (PublishCapturedFrame(
                g_stereo, std::move(completed),
                cojvr::backends::d3d9::FramePresentationMode::flat_theater,
                "flat_publish", authorization)) {
            g_stereo.stereo_queue.FlatPublished();
            if (ShouldLogStereoTiming(present_sequence))
                LogLine(
                    "native_stereo_flat_theater: status=published " +
                    std::string(g_stereo.flat_capture.collect_description()));
        }
    } catch (...) {
        g_stereo.presenter.PublishGameplayFeedbackContext(false);
        LogLine("native_stereo_flat_theater: status=exception");
    }
}

thread_local std::uint32_t g_device_present_depth = 0;
thread_local std::uint64_t g_device_present_sequence = 0;
thread_local std::uint32_t g_swapchain_present_depth = 0;
thread_local cojvr::backends::d3d9::FrameLumaOutputRoute g_luma_present_route{};
thread_local std::uintptr_t g_luma_present_backbuffer = 0;
thread_local std::uint64_t g_luma_present_reset_epoch = 0;

using LumaOutputResult = cojvr::backends::d3d9::FrameLumaOutputResult;
using LumaSubmitRejection = cojvr::backends::d3d9::FrameLumaSubmitRejection;

const char* LumaOutputResultName(LumaOutputResult result) noexcept {
    switch (result) {
    case LumaOutputResult::accepted: return "accepted";
    case LumaOutputResult::rejected: return "rejected";
    case LumaOutputResult::bypassed: return "bypassed";
    default: return "unobserved";
    }
}

const char* LumaSubmitRejectionName(LumaSubmitRejection reason) noexcept {
    switch (reason) {
    case LumaSubmitRejection::source_authorization_rejected: return "source_authorization_rejected";
    case LumaSubmitRejection::capture_epoch_missing: return "capture_epoch_missing";
    case LumaSubmitRejection::presentation_owner_changed: return "presentation_owner_changed";
    case LumaSubmitRejection::producer_end_frame_failed: return "producer_end_frame_failed";
    case LumaSubmitRejection::queue_registration_rejected: return "queue_registration_rejected";
    default: return nullptr;
    }
}

void LogLumaOutputRoute(const HRESULT result) noexcept {
    const auto row = g_luma_present_route;
    g_luma_present_route = {};
    if (!row.frame) return;
    try {
        std::lock_guard lock(g_stereo.luma_mutex);
        if (g_luma_present_reset_epoch != g_stereo.luma_reset_epoch ||
            row.context.generation != g_stereo.device_generation.load()) return;
        const auto wrapper = [](const auto& eye) {
            return eye.wrapper_complete ? "complete" : eye.wrapper_seen ? "incomplete" : "unobserved";
        };
        std::ostringstream line;
        line << "native_stereo_luma_probe: status=output_route;present_kind=device_present"
             << ";sequence=" << row.frame << ";pose_sequence=" << row.pose
             << ";present_sequence=" << g_device_present_sequence
             << ";generation=" << row.context.generation << ";device=" << row.context.device
             << ";thread_id=" << row.context.thread
             << ";left_wrapper=" << wrapper(row.eyes[0])
             << ";right_wrapper=" << wrapper(row.eyes[1])
             << ";natural_complete=" << row.natural_complete
             << ";left_capture=" << LumaOutputResultName(row.eyes[0].capture)
             << ";right_capture=" << LumaOutputResultName(row.eyes[1].capture)
             << ";submit_callback=" << LumaOutputResultName(row.submit)
             << ";primary_backbuffer=" << g_luma_present_backbuffer
             << ";present_hr=0x" << std::hex << static_cast<unsigned long>(result)
             << ";coverage=observed_wrapper_and_present_callbacks"
             << ";sample_link=present_sequence";
        if (const char* reason = LumaSubmitRejectionName(row.submit_rejection))
            line << ";submit_rejection=" << reason;
        LogLine(line.str());
        g_stereo.luma_output.RememberPresented(row, g_device_present_sequence);
    } catch (...) {}
}

void BeforeDevicePresent(IDirect3DDevice9* device) noexcept {
    ++g_device_present_depth;
    if (g_device_present_depth == 1 && g_swapchain_present_depth == 0) {
        g_device_present_sequence =
            g_stereo.present_telemetry_sequence.fetch_add(1, std::memory_order_acq_rel) + 1;
        if (g_stereo.luma_enabled && !g_stereo.fixed_outputs.enabled) {
            std::lock_guard lock(g_stereo.luma_mutex);
            g_luma_present_route = g_stereo.luma_output.Present({
                reinterpret_cast<std::uintptr_t>(device), g_stereo.device_generation.load(),
                GetCurrentThreadId()});
            const auto& route = g_luma_present_route;
            if (route.frame) {
                for (std::size_t eye = 0; eye < route.eyes.size(); ++eye) {
                    if (route.eyes[eye].wrapper_complete)
                        g_stereo.luma_channels[eye].probe.MarkOutputRoute(
                            route.context, route.frame, route.pose, g_device_present_sequence);
                }
            }
            g_luma_present_backbuffer = 0;
            g_luma_present_reset_epoch = g_stereo.luma_reset_epoch;
        }
        if (g_device_present_sequence <= 8 || (g_device_present_sequence % 90) == 0) {
            try {
                std::ostringstream line;
                line << "native_stereo_startup_event: event=present_enter"
                     << ";thread_id=" << GetCurrentThreadId()
                     << ";device=0x" << std::hex
                     << reinterpret_cast<std::uintptr_t>(device) << std::dec
                     << ";generation="
                     << g_stereo.device_generation.load(std::memory_order_acquire)
                     << ";frame_sequence=" << g_device_present_sequence;
                LogLine(line.str());
            } catch (...) {
            }
        }
        BeforePresentBoundary(device, "device_present");
        PollFrameLumaProbes();
        if (g_stereo.luma_enabled) {
            Microsoft::WRL::ComPtr<IDirect3DSurface9> backbuffer;
            if (SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backbuffer))) {
                if (g_luma_present_route.frame &&
                    g_luma_present_route.context.generation == g_stereo.device_generation.load())
                    g_luma_present_backbuffer = reinterpret_cast<std::uintptr_t>(backbuffer.Get());
                QueueFrameLumaProbe(device, backbuffer.Get(), 2, g_device_present_sequence,
                                    &g_luma_present_route, g_luma_present_reset_epoch);
            }
        }
    }
}

void AfterDevicePresent(IDirect3DDevice9* device, const HRESULT result) noexcept {
    if (g_device_present_depth == 1 && g_swapchain_present_depth == 0 && g_luma_present_route.frame)
        LogLumaOutputRoute(result);
    if (g_device_present_depth == 1 &&
        (g_device_present_sequence <= 8 || (g_device_present_sequence % 90) == 0)) {
        try {
            std::ostringstream line;
            line << "native_stereo_startup_event: event=present_exit"
                 << ";thread_id=" << GetCurrentThreadId()
                 << ";device=0x" << std::hex
                 << reinterpret_cast<std::uintptr_t>(device) << std::dec
                 << ";generation="
                 << g_stereo.device_generation.load(std::memory_order_acquire)
                 << ";frame_sequence=" << g_device_present_sequence
                 << ";hr=0x" << std::hex << static_cast<unsigned long>(result) << std::dec;
            LogLine(line.str());
        } catch (...) {
        }
    }
    if (g_device_present_depth > 0) --g_device_present_depth;
}

void BeforeDeviceReset(
    IDirect3DDevice9* device,
    D3DPRESENT_PARAMETERS* parameters) noexcept {
    CancelResourceProbe();
    g_stereo.frame_pacer.Reset();
    const float refresh_hz = g_stereo.runtime_ready ? g_stereo.presenter.display_frequency_hz() : 0.0F;
    if (parameters) (void)g_stereo.present_policy.Begin(*parameters, refresh_hz, true);
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=reset_enter"
             << ";thread_id=" << GetCurrentThreadId()
             << ";device=0x" << std::hex << reinterpret_cast<std::uintptr_t>(device)
             << std::dec
             << ";generation="
             << g_stereo.device_generation.load(std::memory_order_acquire);
        if (parameters) {
            line << ";backbuffer=" << parameters->BackBufferWidth << 'x'
                 << parameters->BackBufferHeight
                 << ";format=" << static_cast<unsigned>(parameters->BackBufferFormat)
                 << ";windowed=" << (parameters->Windowed ? "true" : "false")
                 << ";swap_effect=" << static_cast<unsigned>(parameters->SwapEffect);
        }
        LogLine(line.str());
    } catch (...) {
    }
}

void AfterDeviceReset(
    IDirect3DDevice9* device,
    D3DPRESENT_PARAMETERS* parameters,
    const HRESULT result) noexcept {
    if (parameters) g_stereo.present_policy.Complete(SUCCEEDED(result), *parameters, g_stereo.frame_cadence);
    try {
        std::uint64_t generation =
            g_stereo.device_generation.load(std::memory_order_acquire);
        if (SUCCEEDED(result)) {
            g_stereo.desktop_vsync_disabled.store(parameters &&
                parameters->PresentationInterval == D3DPRESENT_INTERVAL_IMMEDIATE,
                std::memory_order_release);
            g_stereo.late_rate_reported = false;
            generation = g_stereo.device_generation.fetch_add(1, std::memory_order_acq_rel) + 1;
            g_stereo.flat_capture_active.store(false, std::memory_order_release);
            g_stereo.stereo_queue.Invalidate();
            g_stereo.capture_source_logged = {};
        }
        std::ostringstream line;
        line << "native_stereo_startup_event: event=reset_exit"
             << ";thread_id=" << GetCurrentThreadId()
             << ";device=0x" << std::hex << reinterpret_cast<std::uintptr_t>(device)
             << std::dec
             << ";generation=" << generation
             << ";hr=0x" << std::hex << static_cast<unsigned long>(result) << std::dec;
        LogLine(line.str());
        if (SUCCEEDED(result)) {
            std::ostringstream changed;
            changed << "native_stereo_startup_event: event=resource_generation_changed"
                    << ";thread_id=" << GetCurrentThreadId()
                    << ";device=0x" << std::hex
                    << reinterpret_cast<std::uintptr_t>(device) << std::dec
                    << ";generation=" << generation
                    << ";reason=reset_success";
            LogLine(changed.str());
        }
    } catch (...) {
    }
}

void BeforeSwapChainPresent(IDirect3DDevice9* device) noexcept {
    ++g_swapchain_present_depth;
    if (g_device_present_depth == 0 && g_swapchain_present_depth == 1) {
        if (g_stereo.luma_enabled && !g_stereo.fixed_outputs.enabled) {
            std::lock_guard lock(g_stereo.luma_mutex);
            // This callback has only a device, so it cannot identify the
            // presenting chain. Never carry a candidate past its Present.
            g_stereo.luma_output.Discard();
        }
        BeforePresentBoundary(device, "swapchain_present");
        PollFrameLumaProbes();
        if (g_stereo.luma_enabled && device) {
            Microsoft::WRL::ComPtr<IDirect3DSurface9> backbuffer;
            if (SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backbuffer)))
                QueueFrameLumaProbe(device, backbuffer.Get(), 2,
                    g_stereo.present_telemetry_sequence.fetch_add(1) + 1);
        }
    }
}

void AfterSwapChainPresent(IDirect3DDevice9*, HRESULT) noexcept {
    if (g_swapchain_present_depth) --g_swapchain_present_depth;
}

void MaintainDevicePresentHook(const std::stop_token stop_token) noexcept {
    using namespace std::chrono_literals;
    while (!stop_token.stop_requested()) {
        IDirect3DDevice9* device = RetainCurrentDevice();
        if (device) {
            const auto outcome =
                cojvr::backends::d3d9::ReacquireDeviceVtableHookDetailed(device);
            (void)cojvr::games::call_of_juarez::
                ReacquireD3D9ExLegacyTextureCompatibility(device);
            device->Release();
            if (outcome.result ==
                    cojvr::backends::d3d9::HookRegistryResult::Installed &&
                outcome.modified_slots > 0) {
                g_stereo.present_hook_conflict_logged.store(
                    false, std::memory_order_release);
                LogLine(
                    "native_stereo_device_present_hook: status=reacquired slots=" +
                    std::to_string(outcome.modified_slots));
            } else if (outcome.result ==
                           cojvr::backends::d3d9::HookRegistryResult::Conflict &&
                !g_stereo.present_hook_conflict_logged.exchange(
                    true, std::memory_order_acq_rel)) {
                LogLine(
                    "native_stereo_device_present_hook: status=foreign_owner_preserved");
            }
        }
        std::this_thread::sleep_for(100ms);
    }
}

void StartPresentHookWorker() noexcept {
    try {
        std::lock_guard lock(g_stereo.present_hook_worker_mutex);
        if (!g_stereo.present_hook_worker.joinable()) {
            g_stereo.present_hook_worker = std::jthread(MaintainDevicePresentHook);
        }
    } catch (...) {
        LogLine("native_stereo_device_present_hook: status=watchdog_start_failed");
    }
}

void StopPresentHookWorker() noexcept {
    try {
        std::lock_guard lock(g_stereo.present_hook_worker_mutex);
        if (g_stereo.present_hook_worker.joinable()) {
            g_stereo.present_hook_worker.request_stop();
            g_stereo.present_hook_worker.join();
        }
    } catch (...) {
        LogLine("native_stereo_device_present_hook: status=watchdog_stop_failed");
    }
}

void BeforeCreateDevice(
    IDirect3D9* factory,
    const UINT adapter,
    const D3DDEVTYPE device_type,
    HWND focus_window,
    const DWORD behavior_flags,
    D3DPRESENT_PARAMETERS* presentation_parameters) noexcept {
    const float refresh_hz = g_stereo.runtime_ready ? g_stereo.presenter.display_frequency_hz() : 0.0F;
    bool vr_paced = false;
    const DWORD requested_interval = presentation_parameters
        ? presentation_parameters->PresentationInterval : 0;
    if (presentation_parameters) {
        vr_paced = g_stereo.present_policy.Begin(*presentation_parameters, refresh_hz, false);
    }
    try {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=create_device_enter"
             << ";thread_id=" << GetCurrentThreadId()
             << ";factory=0x" << std::hex << reinterpret_cast<std::uintptr_t>(factory)
             << std::dec
             << ";adapter=" << adapter
             << ";device_type=" << static_cast<unsigned>(device_type)
             << ";focus_window=0x" << std::hex
             << reinterpret_cast<std::uintptr_t>(focus_window)
             << ";behavior_flags=0x" << behavior_flags << std::dec;
        if (presentation_parameters) {
            line << ";backbuffer=" << presentation_parameters->BackBufferWidth << 'x'
                 << presentation_parameters->BackBufferHeight
                 << ";format="
                 << static_cast<unsigned>(presentation_parameters->BackBufferFormat)
                 << ";windowed="
                 << (presentation_parameters->Windowed ? "true" : "false")
                 << ";swap_effect="
                 << static_cast<unsigned>(presentation_parameters->SwapEffect)
                 << ";requested_present_interval=" << requested_interval
                 << ";effective_present_interval=" << presentation_parameters->PresentationInterval
                 << ";vr_paced=" << (vr_paced ? "true" : "false");
        }
        LogLine(line.str());
    } catch (...) {
    }
}

void AfterCreateDevice(
    IDirect3D9* factory,
    UINT,
    D3DDEVTYPE,
    HWND focus_window,
    DWORD behavior_flags,
    D3DPRESENT_PARAMETERS* parameters,
    IDirect3DDevice9** returned_device,
    const HRESULT result) noexcept {
    IDirect3DDevice9* observed = returned_device ? *returned_device : nullptr;
    Microsoft::WRL::ComPtr<IDirect3DDevice9Ex> observed_ex;
    const bool returned_ex = observed &&
        SUCCEEDED(observed->QueryInterface(IID_PPV_ARGS(&observed_ex))) && observed_ex;
    try {
        std::ostringstream result_line;
        result_line << "native_stereo_startup_event: event=create_device_ex_result"
                    << ";thread_id=" << GetCurrentThreadId()
                    << ";device=0x" << std::hex
                    << reinterpret_cast<std::uintptr_t>(observed)
                    << ";hr=0x" << static_cast<unsigned long>(result)
                    << ";effective_behavior_flags=0x" << behavior_flags << std::dec
                    << ";device_api="
                    << (returned_ex ? "d3d9ex" : (observed ? "classic_d3d9" : "none"));
        D3DDEVICE_CREATION_PARAMETERS actual{};
        if (observed && SUCCEEDED(observed->GetCreationParameters(&actual)))
            result_line << ";actual_behavior_flags=0x" << std::hex << actual.BehaviorFlags << std::dec;
        LogLine(result_line.str());
    } catch (...) {
    }
    if (parameters) g_stereo.present_policy.Complete(SUCCEEDED(result) && observed, *parameters, g_stereo.frame_cadence);
    if (FAILED(result) || !observed) return;
    g_stereo.desktop_vsync_disabled.store(parameters &&
        parameters->PresentationInterval == D3DPRESENT_INTERVAL_IMMEDIATE,
        std::memory_order_release);
    try {
        const auto log_factory_identity = [factory, observed](const char* event) {
            Microsoft::WRL::ComPtr<IDirect3D9> recovered_factory;
            Microsoft::WRL::ComPtr<IUnknown> expected_identity;
            Microsoft::WRL::ComPtr<IUnknown> recovered_identity;
            const HRESULT recovered_result = observed->GetDirect3D(&recovered_factory);
            const bool matches = factory &&
                SUCCEEDED(factory->QueryInterface(IID_PPV_ARGS(&expected_identity))) &&
                SUCCEEDED(recovered_result) && recovered_factory &&
                SUCCEEDED(recovered_factory->QueryInterface(IID_PPV_ARGS(&recovered_identity))) &&
                expected_identity.Get() == recovered_identity.Get();
            std::ostringstream line;
            line << "native_stereo_startup_event: event=" << event
                 << ";thread_id=" << GetCurrentThreadId()
                 << ";factory=0x" << std::hex
                 << reinterpret_cast<std::uintptr_t>(factory)
                 << ";recovered=0x"
                 << reinterpret_cast<std::uintptr_t>(recovered_factory.Get())
                 << ";device=0x" << reinterpret_cast<std::uintptr_t>(observed)
                 << ";hr=0x" << static_cast<unsigned long>(recovered_result)
                 << std::dec << ";matches=" << (matches ? "true" : "false");
            LogLine(line.str());
        };
        log_factory_identity("factory_native_identity");
        IDirect3DDevice9* replacement = observed;
        g_stereo.render_work_epoch.fetch_add(1, std::memory_order_acq_rel);
        AbortHudBatch(hud::identity_changed); DrainHudBatch();
        ResetFrameLumaProbes();
        (void)RetireIndependentBank(g_stereo, "device_replacement");
        if(g_resource_probe_enabled.load(std::memory_order_acquire))
            g_resource_probe_resets.fetch_add(1,std::memory_order_acq_rel);
        HWND root = focus_window ? GetAncestor(focus_window, GA_ROOT) : nullptr;
        if (!root) root = focus_window;
        g_stereo.game_window.store(
            reinterpret_cast<std::uintptr_t>(root), std::memory_order_release);
        replacement->AddRef();
        IDirect3DDevice9* previous = nullptr;
        std::uint64_t generation = 0;
        {
            std::lock_guard lock(g_stereo.device_mutex);
            previous = g_stereo.device;
            g_stereo.device = replacement;
            generation = g_stereo.device_generation.fetch_add(1, std::memory_order_acq_rel) + 1;
        }
        const bool is_d3d9ex = returned_ex;
        g_stereo.flat_capture_active.store(false, std::memory_order_release);
        g_stereo.stereo_queue.Invalidate();
        if (previous) previous->Release();
        const bool legacy_compat = is_d3d9ex &&
            cojvr::games::call_of_juarez::InstallD3D9ExLegacyTextureCompatibility(
                replacement,
                cojvr::games::call_of_juarez::LegacyTextureCompatibilityCallbacks{
                    .event = &LegacyTextureEvent,
                    .resource_destroy = g_resource_probe_enabled.load(std::memory_order_acquire)
                        ? &ResourceDestroyEvent : nullptr,
                    .trace_successful_creates = g_resource_probe_enabled.load(std::memory_order_acquire),
                });
        LogLine(std::string("legacy_resource_diagnostics: successful_creates=")+
            (g_resource_probe_enabled.load()?"true":"false")+
            ";resource_destroy="+(g_resource_probe_enabled.load()?"true":"false")+
            ";allocation_failures=true;compatibility=unchanged");
        const cojvr::backends::d3d9::DeviceHookCallbacks device_callbacks{
            .before_present = &BeforeDevicePresent,
            .after_present = &AfterDevicePresent,
            .before_reset = &BeforeDeviceReset,
            .after_reset = &AfterDeviceReset,
            .com_trace = &DeviceComTrace,
            .method_trace = &DeviceMethodTrace,
            .get_direct3d_factory = factory,
            .get_direct3d_device = replacement,
            .resource_probe_event = (g_resource_probe_enabled.load() || g_stereo.fixed_outputs.enabled)
                ? &ResourceProbeEvent : nullptr,
            .resource_probe_call = g_resource_probe_enabled.load() ? &ResourceProbeCall : nullptr,
            .resource_probe_copy = (g_resource_probe_enabled.load() || g_sampled_depth_enabled) ? &ResourceProbeCopy : nullptr,
            .resource_probe_write = g_resource_probe_enabled.load() ? &ResourceProbeWrite : nullptr,
            .resource_probe_target_resource = g_resource_probe_enabled.load() ? &ResourceProbeTargetResource : nullptr,
            .hud_batch_draw = g_resource_probe_enabled.load() ? &HudBatchDraw : nullptr,
            .hud_batch_call = g_resource_probe_enabled.load() ? &HudBatchCall : nullptr,
            .allow_reset = &AllowDeviceReset,
            .after_reset_ex = &AfterDeviceReset,
            .map_depth = g_sampled_depth_enabled ? &MapSampledDepth : nullptr,
            .before_clear = g_sampled_depth_enabled ? &BeforeSampledDepthClear : nullptr,
            .after_clear = g_sampled_depth_enabled ? &AfterSampledDepthClear : nullptr,
        };
        const auto device_hook =
            cojvr::backends::d3d9::InstallDeviceVtableHookDetailed(
                replacement, device_callbacks);
        log_factory_identity("factory_identity");
        const cojvr::backends::d3d9::SwapChainHookCallbacks swapchain_callbacks{
            .before_present = &BeforeSwapChainPresent,
            .after_present = &AfterSwapChainPresent,
            .com_trace = &SwapChainComTrace,
            .method_trace = &SwapChainMethodTrace,
        };
        const auto swapchain_hook =
            cojvr::backends::d3d9::InstallSwapChainVtableHookDetailed(
                replacement, swapchain_callbacks);
        {
            std::ostringstream hook_line;
            hook_line << "native_stereo_startup_event: event=device_hook_installed"
                      << ";thread_id=" << GetCurrentThreadId()
                      << ";device=0x" << std::hex
                      << reinterpret_cast<std::uintptr_t>(replacement) << std::dec
                      << ";generation=" << generation
                      << ";result=" << static_cast<unsigned>(device_hook.result)
                      << ";modified_slots=" << device_hook.modified_slots;
            LogLine(hook_line.str());
        }
        {
            std::ostringstream hook_line;
            hook_line << "native_stereo_startup_event: event=swapchain_hook_installed"
                      << ";thread_id=" << GetCurrentThreadId()
                      << ";device=0x" << std::hex
                      << reinterpret_cast<std::uintptr_t>(replacement) << std::dec
                      << ";generation=" << generation
                      << ";result=" << static_cast<unsigned>(swapchain_hook.result)
                      << ";modified_slots=" << swapchain_hook.modified_slots;
            LogLine(hook_line.str());
        }
        {
            std::ostringstream observed_line;
            observed_line << "native_stereo_startup_event: event=device_observed"
                          << ";thread_id=" << GetCurrentThreadId()
                          << ";device=0x" << std::hex
                          << reinterpret_cast<std::uintptr_t>(replacement) << std::dec
                          << ";generation=" << generation
                          << ";device_api="
                          << (is_d3d9ex ? "d3d9ex" : "classic_d3d9_fallback")
                          << ";legacy_texture_compat="
                          << (legacy_compat ? "installed" : "unavailable");
            LogLine(observed_line.str());
        }
        std::ostringstream line;
        line << "native_stereo_device: status=observed device=0x" << std::hex
             << reinterpret_cast<std::uintptr_t>(replacement) << std::dec
             << " generation=" << generation
             << " device_api=" << (is_d3d9ex ? "d3d9ex" : "classic_d3d9_fallback")
             << " device_present_hook="
             << ((device_hook.result == cojvr::backends::d3d9::HookRegistryResult::Installed ||
                     device_hook.result == cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled)
                     ? "installed"
                     : "failed")
             << " swapchain_present_hook="
             << ((swapchain_hook.result == cojvr::backends::d3d9::HookRegistryResult::Installed ||
                     swapchain_hook.result == cojvr::backends::d3d9::HookRegistryResult::AlreadyInstalled)
                     ? "installed"
                     : "failed");
        LogLine(line.str());
        StartPresentHookWorker();
    } catch (...) {
    }
}

void InvalidateStereoFrame(void* context) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state) return;
    InvalidateSourceAuthority(*state);
    state->presenter.PublishGameplayFeedbackContext(false);
}

bool BeginStereoFrame(
    void* context,
    cojvr::games::call_of_juarez::CameraStereoFrameSample& sample) noexcept {
    sample = {};
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state) return false;
    state->source_capture_admission.BeginFrame();
    if (!state->runtime_ready ||
        g_finalization_started.load(std::memory_order_acquire) || !state->presenter.running() ||
        !PaceRenderFrame(state)) {
        InvalidateSourceAuthority(*state);
        state->presenter.PublishGameplayFeedbackContext(false);
        return false;
    }
    if (state->fixed_outputs.enabled) {
        const auto readiness = state->presenter.GetFixedOutputReadiness();
        cojvr::games::call_of_juarez::CoJIndependentResolutionRecipe recipe{};
        const bool eligible = readiness.state == cojvr::backends::openvr::FixedOutputState::ready &&
            readiness.theater_capture_initialized && !readiness.native_content_failed &&
            state->device_generation.load()>state->reset_suspended_generation.load() &&
            !state->independent_bank_faulted.load(std::memory_order_acquire) &&
            !state->independent_render.active() && !state->independent_render.restoration_pending() &&
            state->capture_readback_enabled.load(std::memory_order_acquire) &&
            cojvr::games::call_of_juarez::BuildCoJIndependentResolutionRecipe(
                cojvr::games::call_of_juarez::ObserveInstalledCoJPostprocessResources(),
                state->fixed_outputs.native_height, recipe);
        const bool previously_blocked = state->independent_admission_blocked.exchange(
            !eligible, std::memory_order_acq_rel);
        if (!eligible) {
            if (!previously_blocked) InvalidateSourceAuthority(*state);
            state->presenter.PublishGameplayFeedbackContext(false);
            return false; // Natural full wrapper supplies a fresh theater source.
        }
    }
    bool timer_frozen = false;
    std::string timer_error;
    const bool timer_valid = cojvr::games::call_of_juarez::ObserveCameraGameTimerFrozen(
        timer_frozen, &timer_error);
    cojvr::games::call_of_juarez::CoJPresentationOwner presentation{};
    const bool presentation_valid=cojvr::games::call_of_juarez::ObserveCameraGamePresentationOwner(
        presentation);
    const bool cinematic_immersive=presentation_valid && presentation.immersive_movie_allowed() &&
        cojvr::runtime::CurrentCinematicMode()==cojvr::runtime::CinematicsMode::immersive;
    const auto input_owner=PublishSettingsOwner(*state,presentation,presentation_valid);
    const bool settings_captured=cojvr::runtime::SettingsInputCaptured();
    if (!presentation_valid || (presentation.blocked() && !cinematic_immersive)) {
        ObserveStereoOwner(*state, presentation, presentation_valid, settings_captured, cinematic_immersive);
        state->presenter.PublishGameplayFeedbackContext(false);
        state->stereo_queue.Invalidate();
        return false;
    }
    cojvr::backends::openvr::OpenVrTrackingSample tracking{};
    if (!state->presenter.LatestTracking(tracking) ||
        !tracking.pose.orientation_valid || !tracking.pose.position_valid ||
        tracking.sequence == 0) {
        state->stereo_queue.Invalidate();
        state->presenter.PublishGameplayFeedbackContext(false);
        return false;
    }
    if (state->flat_ui_select_release_required) {
        if (tracking.ui_select_left || tracking.ui_select_right || tracking.ui_accept) {
            state->presenter.PublishGameplayFeedbackContext(false);
            state->stereo_queue.Invalidate();
            return false;
        }
        state->flat_ui_select_release_required = false;
        state->flat_loading_resume_pending = false;
        CameraEvent(
            "blocking_ui_resume",
            "observed",
            "game_timer_valid=true;game_timer_frozen=false;trigger_released=true;route=BeginStereoFrame");
    }

    const bool effective_settings = settings_captured || tracking.vr_settings_input_captured;
    state->frame_settings_captured.store(effective_settings, std::memory_order_release);
    const auto frame_epoch = ObserveStereoOwner(*state, presentation, presentation_valid,
        effective_settings, cinematic_immersive);
    state->frame_owner_epoch.store(frame_epoch, std::memory_order_release);
    state->presenter.PublishGameplayFeedbackContext(timer_valid && !timer_frozen &&
        !presentation.blocked() && !effective_settings);
    state->frame_feedback_context_token.store(
        state->presenter.GameplayFeedbackContextToken(), std::memory_order_release);
    // Passive routes retain only the successful queue's original 250 ms lease.
    state->stereo_queue.Admit(frame_epoch, GetTickCount64(), effective_settings, cinematic_immersive);
    cojvr::backends::d3d9::StereoCpuFrame completed{};
    const bool capture_enabled =
        state->capture_readback_enabled.load(std::memory_order_acquire);
    if (capture_enabled && state->capture.TryCollectReady(completed)) {
        const std::uint64_t sequence = completed.capture_sequence;
        const auto authorization = state->fixed_outputs.enabled ?
            FindSourceCapture(*state, sequence) : SourceCaptureAuthorization{};
        if ((!state->fixed_outputs.enabled || authorization.owner_epoch == frame_epoch) &&
            state->stereo_queue.Accept(sequence) && PublishCapturedFrame(
                *state, std::move(completed),
                cojvr::backends::d3d9::FramePresentationMode::native_stereo,
                "publish", authorization) && state->stereo_queue.Published(frame_epoch)) {
            if (state->flat_capture_active.exchange(false, std::memory_order_acq_rel))
                LogLine("native_stereo_flat_theater: status=leaving reason=native_stereo_active");
            if (ShouldLogStereoTiming(sequence)) {
                LogLine(
                    "native_stereo_producer_timing: status=published " +
                    std::string(state->capture.collect_description()));
            }
        }
    }
    sample.hmd_pose.pose = tracking.pose;
    sample.hmd_pose.sequence = tracking.sequence;
    state->luma_pose_sequence.store(tracking.sequence, std::memory_order_release);
    sample.native_gameplay_context_token =
        state->frame_feedback_context_token.load(std::memory_order_acquire);
    {
        std::scoped_lock lock(state->device_mutex);
        sample.render_device_identity=reinterpret_cast<std::uintptr_t>(state->device);
        sample.render_device_generation=state->device_generation.load(std::memory_order_acquire);
    }
    sample.left_controller = tracking.left_controller;
    sample.right_controller = tracking.right_controller;
    sample.left_aim = tracking.left_aim;
    sample.right_aim = tracking.right_aim;
    sample.cinematic_immersive = cinematic_immersive;
    sample.cinematic_movie_epoch=presentation.movie_input_epoch;
    sample.cinematic_skip_requested=cojvr::games::call_of_juarez::CoJMovieSkipRequested(
        cinematic_immersive,tracking.ui_actions_allowed,effective_settings,
        input_owner,tracking.ui_context_token,
        tracking.pause_pressed,tracking.ui_back_pressed,tracking.ui_accept_pressed,
        tracking.ui_select_left_pressed,tracking.ui_select_right_pressed);
    sample.settings_input_captured = effective_settings;
    sample.gameplay = (cinematic_immersive || effective_settings) ?
        cojvr::runtime::GameplayInputState{} : tracking.gameplay;
    sample.left_fingers = tracking.left_fingers;
    sample.right_fingers = tracking.right_fingers;
    sample.recenter_requested = tracking.recenter_requested;
    sample.objectives_requested = tracking.objectives_requested;
    sample.ui_select_left = tracking.ui_select_left;
    sample.ui_select_right = tracking.ui_select_right;
    sample.ui_select_left_pressed = tracking.ui_select_left_pressed;
    sample.ui_select_right_pressed = tracking.ui_select_right_pressed;
    sample.ui_accept = tracking.ui_accept;
    sample.ui_back = tracking.ui_back;
    sample.pause_pressed = tracking.pause_pressed;
    sample.ui_accept_pressed = tracking.ui_accept_pressed;
    sample.ui_back_pressed = tracking.ui_back_pressed;
    if (effective_settings || cinematic_immersive) {
        sample.objectives_requested = false;
        sample.ui_select_left = sample.ui_select_right = false;
        sample.ui_select_left_pressed = sample.ui_select_right_pressed = false;
        sample.ui_accept = sample.ui_back = false;
        sample.pause_pressed = sample.ui_accept_pressed = sample.ui_back_pressed = false;
        // Settings retain rigid tracked-hand visuals; cinematics retain only
        // the natural native visuals. Neither route receives gameplay input.
        if (cinematic_immersive) {
            sample.left_fingers = {}; sample.right_fingers = {};
        }
    }
    if (tracking.recenter_requested) {
        LogLine("openvr_input_event: action=recenter result=pressed source=global_action owner=presenter_thread");
    }
    sample.eyes = state->eyes;
    if (state->luma_enabled && !state->fixed_outputs.enabled) {
        std::lock_guard lock(state->luma_mutex);
        state->luma_output.Begin({sample.render_device_identity, sample.render_device_generation,
            GetCurrentThreadId()}, sample.hmd_pose.sequence);
    }
    return true;
}

bool BeginIndependentEyeRender(void* context, const cojvr::runtime::Eye eye,
    const std::uint64_t frame_sequence) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state || !state->fixed_outputs.enabled) return false;
    const auto readiness = state->presenter.GetFixedOutputReadiness();
    if (readiness.state != cojvr::backends::openvr::FixedOutputState::ready ||
        !readiness.theater_capture_initialized || readiness.native_content_failed ||
        state->device_generation.load()<=state->reset_suspended_generation.load() ||
        state->independent_bank_faulted.load(std::memory_order_acquire) ||
        state->independent_render.active() || state->independent_render.restoration_pending()) return false;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
    device.Attach(RetainCurrentDevice());
    if (!device) return false;
    const auto generation = state->device_generation.load(std::memory_order_acquire);
    if (!generation) return false;
    const auto owner_epoch = state->frame_owner_epoch.load(std::memory_order_acquire);
    SourceCaptureAuthorization authorization{};
    if (eye == cojvr::runtime::Eye::left) {
        if (!state->stereo_queue.BindCapture(owner_epoch, frame_sequence)) return false;
        authorization = AuthorizeSourceCapture(*state, frame_sequence, owner_epoch, generation,
            device.Get(), cojvr::backends::d3d9::FramePresentationMode::native_stereo);
    } else {
        authorization = FindSourceCapture(*state, frame_sequence);
        if (!owner_epoch || state->stereo_queue.CaptureEpoch(frame_sequence) != owner_epoch ||
            authorization.owner_epoch != owner_epoch || !SourceCaptureCurrent(*state, authorization)) return false;
    }
    if (state->independent_render.payload_bytes() &&
        state->independent_history_epoch != authorization.source_epoch &&
        !state->independent_render.ClearHistories()) {
        IndependentBankFault(*state, "clear_histories");
        return false;
    }
    state->native_render_thread.store(GetCurrentThreadId(), std::memory_order_release);
    state->independent_frame = frame_sequence;
    state->independent_eye = eye;
    state->independent_generation = generation;
    state->independent_source_epoch = authorization.source_epoch;
    // Installed observation is admitted by exact executable/engine SHA identity;
    // the adapter additionally checks the complete native resource family.
    if(!state->capture.PrepareSharedOnly(device.Get(),state->fixed_outputs.native_width,
        state->fixed_outputs.native_height,static_cast<D3DFORMAT>(state->fixed_outputs.native_d3d_format),generation)){
        IndependentBankFault(*state,"prepare_shared_capture");return false;
    }
    if (!state->independent_render.Begin(device.Get(), generation,
            cojvr::games::call_of_juarez::ObserveInstalledCoJPostprocessResources(),
            state->fixed_outputs.native_height, eye)) {
        if (state->independent_render.last_error() == "awaiting natural queue completion") {
            InvalidateSourceAuthority(*state);
            state->presenter.PublishGameplayFeedbackContext(false);
        } else {
            IndependentBankFault(*state, "begin");
        }
        return false;
    }
    state->independent_history_epoch = authorization.source_epoch;
    return true;
}

bool EndIndependentEyeRender(void* context, const cojvr::runtime::Eye eye,
    const std::uint64_t frame_sequence) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state) return false;
    // A rejected Begin may have made no mutation, or completed its own rollback.
    // There is no owned End transaction in that case and no new fault to latch.
    if (!state->independent_render.active() && !state->independent_render.restoration_pending())
        return true;
    const bool matching = state->independent_frame == frame_sequence && state->independent_eye == eye;
    // Never short-circuit End: capture/owner failure still owes native rollback.
    const bool ended = state->independent_render.End();
    if (!ended || !matching) IndependentBankFault(*state, "end");
    // Eye validity is independent from rollback safety. The optional pending
    // query lets the camera reject this eye yet safely replay the natural view.
    return ended && matching;
}

bool IndependentEyeRestorationPending(void* context) noexcept {
    const auto* state = static_cast<NativeStereoState*>(context);
    return state && state->independent_render.restoration_pending();
}

bool MirrorIndependentEyePair(void* context, const std::uint64_t frame_sequence) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state || state->independent_bank_faulted.load(std::memory_order_acquire) ||
        state->independent_render.active() || state->independent_render.restoration_pending() ||
        state->independent_frame != frame_sequence || state->independent_eye != cojvr::runtime::Eye::right ||
        !state->stereo_queue.CaptureEpoch(frame_sequence) ||
        !SourceCaptureCurrent(*state, FindSourceCapture(*state, frame_sequence))) return false;
    // The game adapter retains the ORIGINAL final desktop surface at Begin.
    // It owns the aspect-preserving mirror after native-field/COM restoration.
    if (!state->independent_render.Mirror()) {
        IndependentBankFault(*state, "mirror");
        // Mirror has its own saved COM state after the eye scope ended. Attempt
        // restoration here too. The caller must retain an End barrier if it
        // remains pending before admitting any natural fallback render.
        (void)EndIndependentEyeRender(context, cojvr::runtime::Eye::right, frame_sequence);
        return false;
    }
    return true;
}

bool CaptureStereoEye(
    void* context,
    const cojvr::runtime::Eye eye,
    const std::uint64_t frame_sequence,
    std::uint64_t* content_hash) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state || !content_hash) return false;
    state->native_render_thread.store(GetCurrentThreadId(), std::memory_order_release);
    *content_hash = 0;
    if (!state->capture_readback_enabled.load(std::memory_order_acquire)) return true;
    if (eye == cojvr::runtime::Eye::left && !state->fixed_outputs.enabled) {
        if (!state->stereo_queue.BindCapture(
                state->frame_owner_epoch.load(std::memory_order_acquire), frame_sequence)) return false;
    } else if (!state->stereo_queue.CaptureEpoch(frame_sequence)) {
        return false;
    }
    IDirect3DDevice9* device = RetainCurrentDevice();
    if (!device) {
        LogTransportFailure(frame_sequence, "capture", "D3D9 device unavailable");
        return false;
    }
    const std::uint64_t generation =
        state->device_generation.load(std::memory_order_acquire);
    if (state->fixed_outputs.enabled) {
        const auto authorization = FindSourceCapture(*state, frame_sequence);
        Microsoft::WRL::ComPtr<IDirect3DSurface9> target;
        D3DSURFACE_DESC description{};
        const bool valid = state->independent_render.active() &&
            state->independent_frame == frame_sequence && state->independent_eye == eye &&
            state->independent_generation == generation &&
            state->independent_source_epoch == authorization.source_epoch &&
            SourceCaptureCurrent(*state, authorization) &&
            SUCCEEDED(device->GetRenderTarget(0, &target)) && target &&
            SUCCEEDED(target->GetDesc(&description)) &&
            description.Width == state->fixed_outputs.native_width &&
            description.Height == state->fixed_outputs.native_height &&
            description.Format == state->fixed_outputs.native_d3d_format &&
            description.MultiSampleType == D3DMULTISAMPLE_NONE;
        if (!valid) {
            device->Release();
            IndependentBankFault(*state, "capture_source");
            return false;
        }
    }
    const std::uintptr_t device_id = reinterpret_cast<std::uintptr_t>(device);
    if (state->luma_enabled) {
        Microsoft::WRL::ComPtr<IDirect3DSurface9> source;
        if (SUCCEEDED(device->GetRenderTarget(0, &source)))
            QueueFrameLumaProbe(device, source.Get(), eye == cojvr::runtime::Eye::left ? 0 : 1, frame_sequence);
    }
    Microsoft::WRL::ComPtr<IDirect3DSurface9> sampled_source;
    if (g_sampled_depth_enabled &&
        state->sampled_final_color_frame.load(std::memory_order_acquire)==frame_sequence)
        (void)device->GetRenderTarget(0, &sampled_source);
    const bool captured = sampled_source
        ? state->capture.CaptureEyeSurface(device, sampled_source.Get(), eye, frame_sequence, generation)
        : state->capture.CaptureEye(device, eye, frame_sequence, generation);
    if (captured && sampled_source) {
        std::lock_guard lock(g_sampled_depth_mutex);
        const unsigned eye_index=eye==cojvr::runtime::Eye::left ? 0U : 1U;
        const auto pose=state->luma_pose_sequence.load(std::memory_order_acquire);
        const auto optics=cojvr::games::call_of_juarez::ObserveCoJNativeTemporalOptics(eye_index,frame_sequence,pose,
            cojvr::games::call_of_juarez::CoJTemporalOpticsBoundary::completed_eye);
        (void)g_sampled_depth.CaptureFinalColor(device, sampled_source.Get(), generation, frame_sequence,
            eye_index,pose,optics);
    }
    device->Release();
    if (captured && state->fixed_outputs.enabled && !state->capture.gpu_resident_active()) {
        IndependentBankFault(*state, "capture_requires_native_shared_transport");
        return false;
    }
    if (captured) {
        std::uint64_t previously_logged =
            state->capture_resources_generation_logged.load(std::memory_order_acquire);
        if (generation != 0 && previously_logged != generation &&
            state->capture_resources_generation_logged.compare_exchange_strong(
                previously_logged, generation,
                std::memory_order_acq_rel)) {
            try {
                std::ostringstream line;
                line << "native_stereo_startup_event: event=capture_resources_created"
                     << ";thread_id=" << GetCurrentThreadId()
                     << ";device=0x" << std::hex << device_id << std::dec
                     << ";generation=" << generation
                     << ";frame_sequence=" << frame_sequence
                     << ";slot=all"
                     << ";detail=" << state->capture.capture_description();
                LogLine(line.str());
            } catch (...) {
            }
        }
        const std::size_t eye_index = eye == cojvr::runtime::Eye::left ? 0U : 1U;
        if (!state->capture_source_logged[eye_index]) {
            state->capture_source_logged[eye_index] = true;
            LogLine(
                std::string("native_stereo_capture: status=source eye=") +
                (eye == cojvr::runtime::Eye::left ? "left " : "right ") +
                std::string(state->capture.capture_description()));
        }
        if (ShouldLogStereoTiming(frame_sequence)) {
            std::ostringstream line;
            line << "native_stereo_capture_timing: status=ok frame_sequence="
                 << frame_sequence << " eye="
                 << (eye == cojvr::runtime::Eye::left ? "left " : "right ")
                 << state->capture.capture_description();
            if (state->fixed_outputs.enabled) {
                const auto evidence = state->independent_render.evidence();
                MEMORYSTATUSEX memory{sizeof(memory)};
                PROCESS_MEMORY_COUNTERS_EX process{};
                process.cb=sizeof(process);
                (void)GlobalMemoryStatusEx(&memory);
                (void)GetProcessMemoryInfo(GetCurrentProcess(),
                    reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&process),sizeof(process));
                line << ";private_bank_payload_bytes=" << state->independent_render.payload_bytes()
                     << ";available_va_bytes=" << memory.ullAvailVirtual
                     << ";process_private_bytes=" << process.PrivateUsage;
                line << ";geometry_draws=" << evidence.draws
                     << ";full_extent_depth_draws=" << evidence.full_extent_depth_draws
                     << ";geometry_color_width=" << evidence.color_width
                     << ";geometry_color_height=" << evidence.color_height
                     << ";geometry_depth_width=" << evidence.depth_width
                     << ";geometry_depth_height=" << evidence.depth_height
                     << ";geometry_viewport_width=" << evidence.viewport_width
                     << ";geometry_viewport_height=" << evidence.viewport_height;
            }
            LogLine(line.str());
        }
    }
    if (!captured) {
        LogTransportFailure(frame_sequence, "capture", state->capture.last_error());
        if (state->fixed_outputs.enabled) InvalidateSourceAuthority(*state);
    }
    return captured;
}

void PublishReloadFeedbackOwner(void* context, std::uint64_t token) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (state) state->presenter.PublishReloadFeedbackOwner(token);
}
void PublishTutorialOwner(void* context, std::uint64_t token) noexcept {
    auto* state=static_cast<NativeStereoState*>(context);
    if(state)state->presenter.PublishTutorialOwner(token);
}

void PublishBowFeedbackOwner(void* context, std::uint64_t token) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (state) state->presenter.PublishBowFeedbackOwner(token);
}

void PublishFlourishFeedbackOwners(void* context, std::array<std::uint64_t,2> owners) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (state) state->presenter.PublishFlourishFeedbackOwners(owners);
}

void ObserveReloadDepth(void* context,cojvr::runtime::Eye eye,std::uint64_t frame_sequence) noexcept {
    auto* state=static_cast<NativeStereoState*>(context);
    if(!state)return;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
    device.Attach(RetainCurrentDevice());
    if(!device)return;
    const auto depth=cojvr::backends::d3d9::ObserveD3D9Depth(device.Get());
    try{
        std::ostringstream line;
        line<<"manual_reload_depth: frame_sequence="<<frame_sequence
            <<";eye="<<(eye==cojvr::runtime::Eye::left?"left":"right")
            <<";generation="<<state->device_generation.load(std::memory_order_acquire)
            <<";device=0x"<<std::hex<<reinterpret_cast<std::uintptr_t>(device.Get())
            <<";target=0x"<<depth.target_identity<<";depth=0x"<<depth.depth_identity<<std::dec
            <<";target_valid="<<depth.target_valid<<";depth_valid="<<depth.depth_valid
            <<";state_valid="<<depth.state_valid<<";layout_matches="<<depth.layout_matches
            <<";target_width="<<depth.target.Width<<";target_height="<<depth.target.Height
            <<";target_format="<<depth.target.Format<<";depth_width="<<depth.depth.Width
            <<";target_msaa="<<depth.target.MultiSampleType<<";target_quality="<<depth.target.MultiSampleQuality
            <<";depth_height="<<depth.depth.Height<<";depth_format="<<depth.depth.Format
            <<";depth_msaa="<<depth.depth.MultiSampleType<<";depth_quality="<<depth.depth.MultiSampleQuality
            <<";viewport="<<depth.viewport.X<<','<<depth.viewport.Y<<','<<depth.viewport.Width<<','<<depth.viewport.Height
            <<";min_z="<<depth.viewport.MinZ<<";max_z="<<depth.viewport.MaxZ
            <<";z_enable="<<depth.z_enable<<";z_write="<<depth.z_write<<";z_func="<<depth.z_function
            <<";transforms_valid="<<depth.transforms_valid;
        const auto matrix=[&](const char* name,const D3DMATRIX& value){
            line<<';'<<name<<'=';
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){
                if(r||c)line<<',';
                line<<value.m[r][c];
            }
        };
        matrix("view",depth.view);matrix("projection",depth.projection);
        line<<";phase=full_eye_complete;read_only=true;depth_content=unverified;occlusion_admission=false";
        LogLine(line.str());
    }catch(...){}
}

bool SubmitStereoFrameImpl(
    void* context,
    const std::uint64_t frame_sequence,
    const cojvr::runtime::PoseSample& render_hmd_pose,
    const cojvr::games::call_of_juarez::CameraStereoReticleOverlay& gameplay_reticle,
    const cojvr::runtime::StereoHudTextOverlay& hud_text,
    LumaSubmitRejection* rejection) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state) return false;
    if (!state->capture_readback_enabled.load(std::memory_order_acquire)) return true;
    const auto reject = [rejection](LumaSubmitRejection reason) noexcept {
        if (rejection) *rejection = reason;
        return false;
    };
    cojvr::backends::d3d9::StereoReticleOverlay capture_reticle{};
    capture_reticle.frame_sequence = gameplay_reticle.frame_sequence;
    capture_reticle.scope_view = gameplay_reticle.scope_view;
    capture_reticle.scope_lenses = gameplay_reticle.scope_lenses;
    for (std::size_t hand = 0; hand < capture_reticle.weapons.size(); ++hand) {
        auto& marker = capture_reticle.weapons[hand];
        const auto& source = gameplay_reticle.weapons[hand];
        marker.active = source.active;
        marker.no_shoot = source.no_shoot;
        for (std::size_t eye = 0; eye < marker.eyes.size(); ++eye) {
            marker.eyes[eye] = {
                .valid = source.eyes[eye].valid,
                .u = source.eyes[eye].u,
                .v = source.eyes[eye].v,
            };
        }
    }
    auto captured_hud_text = hud_text;
    captured_hud_text.feedback_context_token =
        state->frame_feedback_context_token.load(std::memory_order_acquire);
    const auto frame_epoch = state->stereo_queue.CaptureEpoch(frame_sequence);
    if (state->fixed_outputs.enabled) {
        const auto authorization = FindSourceCapture(*state, frame_sequence);
        if (state->independent_bank_faulted.load(std::memory_order_acquire) ||
            state->independent_render.active() || state->independent_render.restoration_pending() ||
            authorization.owner_epoch != frame_epoch || !SourceCaptureCurrent(*state, authorization)) {
            InvalidateSourceAuthority(*state);
            return reject(LumaSubmitRejection::source_authorization_rejected);
        }
    }
    cojvr::games::call_of_juarez::CoJPresentationOwner presentation{};
    const bool observed = cojvr::games::call_of_juarez::ObserveCameraGamePresentationOwner(presentation);
    const bool movie = observed && presentation.immersive_movie_allowed() &&
        cojvr::runtime::CurrentCinematicMode() == cojvr::runtime::CinematicsMode::immersive;
    const bool settings = cojvr::runtime::SettingsInputCaptured() ||
        state->frame_settings_captured.load(std::memory_order_acquire);
    if (!frame_epoch) return reject(LumaSubmitRejection::capture_epoch_missing);
    if (ObserveStereoOwner(*state, presentation, observed, settings, movie) != frame_epoch)
        return reject(LumaSubmitRejection::presentation_owner_changed);
    const bool accepted = state->capture.EndFrame(
        frame_sequence, render_hmd_pose.pose, render_hmd_pose.sequence, capture_reticle, captured_hud_text);
    if (accepted && !state->stereo_queue.Queued(
            frame_epoch, frame_sequence, GetTickCount64())) {
        if (state->fixed_outputs.enabled) InvalidateSourceAuthority(*state);
        return reject(LumaSubmitRejection::queue_registration_rejected);
    }
    if (accepted && state->fixed_outputs.enabled)
        state->source_capture_admission.Queued(frame_sequence);
    if (!accepted) {
        LogTransportFailure(frame_sequence, "fence", state->capture.last_error());
        if (state->fixed_outputs.enabled) InvalidateSourceAuthority(*state);
        return reject(LumaSubmitRejection::producer_end_frame_failed);
    } else if (ShouldLogStereoTiming(frame_sequence)) {
        std::ostringstream line;
        line << "native_stereo_frame_queue: status=ok frame_sequence="
             << frame_sequence << " transport="
             << (state->capture.gpu_resident_active()
                     ? "d3d9ex_shared_texture_ring"
                     : "classic_d3d9_locked_systemmem_fallback");
        LogLine(line.str());
    }
    return true;
}

bool SubmitStereoFrame(void* context, std::uint64_t frame,
    const cojvr::runtime::PoseSample& pose,
    const cojvr::games::call_of_juarez::CameraStereoReticleOverlay& reticle,
    const cojvr::runtime::StereoHudTextOverlay& hud_text) noexcept {
    return SubmitStereoFrameImpl(context, frame, pose, reticle, hud_text, nullptr);
}

bool CaptureStereoEyeWithLumaOutput(void* context, cojvr::runtime::Eye eye,
    std::uint64_t frame, std::uint64_t* content_hash) noexcept {
    auto& state = *static_cast<NativeStereoState*>(context);
    const bool enabled = state.capture_readback_enabled.load(std::memory_order_acquire);
    const bool captured = CaptureStereoEye(context, eye, frame, content_hash);
    std::lock_guard lock(state.luma_mutex);
    state.luma_output.Capture(GetCurrentThreadId(), frame, eye == cojvr::runtime::Eye::left ? 0U : 1U,
        !enabled ? LumaOutputResult::bypassed :
        captured ? LumaOutputResult::accepted : LumaOutputResult::rejected);
    return captured;
}

bool SubmitStereoFrameWithLumaOutput(void* context, std::uint64_t frame,
    const cojvr::runtime::PoseSample& pose,
    const cojvr::games::call_of_juarez::CameraStereoReticleOverlay& reticle,
    const cojvr::runtime::StereoHudTextOverlay& hud_text) noexcept {
    auto& state = *static_cast<NativeStereoState*>(context);
    const bool enabled = state.capture_readback_enabled.load(std::memory_order_acquire);
    auto rejection = LumaSubmitRejection::none;
    const bool submitted = SubmitStereoFrameImpl(context, frame, pose, reticle, hud_text, &rejection);
    std::lock_guard lock(state.luma_mutex);
    state.luma_output.Submit(GetCurrentThreadId(), frame, !enabled ? LumaOutputResult::bypassed :
        submitted ? LumaOutputResult::accepted : LumaOutputResult::rejected, rejection);
    return submitted;
}

void SetCaptureReadbackEnabled(void* context, const bool enabled) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state) return;
    const bool previous = state->capture_readback_enabled.exchange(
        enabled, std::memory_order_acq_rel);
    if (previous == enabled) return;
    if (state->fixed_outputs.enabled) InvalidateSourceAuthority(*state);
    LogLine(std::string("native_stereo_diagnostic_capture: status=") +
        (enabled ? "enabled" : "disabled") +
        ";readback=" + (enabled ? "active" : "bypassed") +
        ";presenter=repeat_last_frame");
}

bool QueryDiagnosticCounters(
    void* context,
    cojvr::games::call_of_juarez::CameraStereoDiagnosticCounters& counters) noexcept {
    counters = {};
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state) return false;
    try {
        const auto capture = state->capture.stats();
        const auto presenter = state->presenter.stats();
        counters.frames_fenced = capture.frames_fenced;
        counters.frames_collected = capture.frames_collected;
        counters.frames_uploaded = presenter.frames_uploaded;
        counters.new_submissions = presenter.new_frame_submissions;
        counters.repeat_submissions = presenter.repeated_frame_submissions;
        return true;
    } catch (...) {
        return false;
    }
}

bool StartStereoRuntime() noexcept {
    g_stereo.frame_feedback_context_token.store(0, std::memory_order_release);
    std::string manifest_path;
    try {
        const auto manifest = GameDirectory() / L"cojvr_openvr_input" / L"actions.json";
        const std::u8string manifest_utf8 = manifest.u8string();
        manifest_path.assign(
            reinterpret_cast<const char*>(manifest_utf8.data()), manifest_utf8.size());
    } catch (...) {
        LogLine("openvr_input: status=unavailable error=manifest_path_exception");
    }
    if (!g_stereo.presenter.Start(
            manifest_path, &PresenterLog, nullptr, &FlatUiPointer, nullptr,
            g_stereo.fixed_outputs)) {
        LogLine(
            "native_stereo_runtime: status=unavailable owner=presenter_thread error=" +
            g_stereo.presenter.last_error());
        return false;
    }
    if (!g_stereo.presenter.EyeViews(g_stereo.eyes)) {
        LogLine("native_stereo_runtime: status=eye_config_failed owner=presenter_thread");
        InvalidateSourceAuthority(g_stereo);
        g_stereo.presenter.Stop();
        return false;
    }
    g_stereo.runtime_ready = true;
    try {
        std::ostringstream line;
        line << "native_stereo_runtime: status=started backend=openvr owner=presenter_thread"
             << " recommended_eye=" << g_stereo.eyes[0].width << 'x'
             << g_stereo.eyes[0].height
             << " left_eye_x=" << g_stereo.eyes[0].eye_to_head.position.x
             << " right_eye_x=" << g_stereo.eyes[1].eye_to_head.position.x
             << " pose_semantics=eye_to_head";
        LogLine(line.str());
    } catch (...) {
    }
    return true;
}

void Finalize() noexcept {
    if (g_finalization_started.exchange(true, std::memory_order_acq_rel)) return;
    AbortHudBatch(hud::unterminated); DrainHudBatch();
    InvalidateSourceAuthority(g_stereo);
    g_stereo.presenter.PublishGameplayFeedbackContext(false);
    g_stereo.frame_feedback_context_token.store(0, std::memory_order_release);
    LogLine("native_stereo_pre_exit: stage=begin boundary=CoJ.exe!DestroyGame");
    g_stereo.runtime_ready = false;
    StopPresentHookWorker();
    cojvr::games::call_of_juarez::ShutdownCameraProbe();
    ReportRenderWork();
    if (g_sampled_depth_enabled) {
        std::lock_guard lock(g_sampled_depth_mutex);
        const bool worker_retired=g_stereo.sampled_worker.Retire();
        const auto worker_status=g_stereo.sampled_worker.status();
        LogLine(std::string("native_sampled_worker_shutdown: status=")+(worker_retired?"retired":"quarantined")+
            ";submitted="+std::to_string(worker_status.submitted)+";completed="+std::to_string(worker_status.completed)+
            ";source_pairs_retired="+std::to_string(worker_status.source_pairs_retired)+
            ";neural_active=false;temporal_admitted=false");
        if (!g_sampled_depth.Retire()) LogLine("native_sampled_depth: status=retirement_pending");
    }
    (void)RetireIndependentBank(g_stereo, "pre_destroy_game");
    const bool legacy_texture_restored =
        cojvr::games::call_of_juarez::RestoreD3D9ExLegacyTextureCompatibility();
    LogLine(std::string("native_stereo_legacy_texture_hook: status=") +
        (legacy_texture_restored ? "restored" : "incomplete"));
    const bool device_restored =
        cojvr::backends::d3d9::RestoreAllDeviceVtableHooks();
    LogLine(std::string("native_stereo_device_hook: status=") +
        (device_restored ? "restored" : "incomplete"));
    const bool swapchain_restored =
        cojvr::backends::d3d9::RestoreAllSwapChainVtableHooks();
    LogLine(std::string("native_stereo_swapchain_hook: status=") +
        (swapchain_restored ? "restored" : "incomplete"));
    if (g_stereo.factory) {
        std::array<cojvr::backends::d3d9::HookSlotRestoreOutcome, 4> receipts{};
        const bool restored =
            cojvr::backends::d3d9::RestoreFactoryVtableHook(g_stereo.factory, receipts);
        for (const auto& receipt : receipts) {
            if (!receipt.attempted) continue;
            try {
                using Result = cojvr::backends::d3d9::VtablePatchResult;
                const char* result = "invalid_argument";
                switch (receipt.patch.result) {
                case Result::NoModification: result = "no_modification"; break;
                case Result::Applied: result = "applied"; break;
                case Result::ProtectionFailure: result = "protection_failure"; break;
                case Result::Conflict: result = "conflict"; break;
                case Result::RollbackIncomplete: result = "rollback_incomplete"; break;
                case Result::InvalidArgument: break;
                }
                std::ostringstream line;
                line << "native_stereo_factory_restore_slot: index=" << receipt.index
                     << ";result=" << result
                     << ";complete=" << std::boolalpha << receipt.complete
                     << ";modified=" << receipt.patch.modified
                     << ";owns_entry=" << receipt.patch.owns_entry
                     << ";protection_restored=" << receipt.patch.protection_restored
                     << ";original=0x" << std::hex << reinterpret_cast<std::uintptr_t>(receipt.original)
                     << ";replacement=0x" << reinterpret_cast<std::uintptr_t>(receipt.replacement)
                     << ";observed=0x" << reinterpret_cast<std::uintptr_t>(receipt.patch.observed_target);
                LogLine(line.str());
            } catch (...) {}
        }
        LogLine(std::string("native_stereo_factory_hook: status=") +
            (restored ? "restored" : "incomplete"));
    }
    LogLine("native_stereo_shutdown: stage=presenter_begin");
    g_stereo.presenter.Stop();
    NeutralizeFlatUiPointer("presenter_stopped");
    g_stereo.flat_ui_select_retry = {};
    const auto presenter_stop_stats = g_stereo.presenter.stats();
    LogLine(std::string("native_stereo_presenter_stop: shutdown_complete=") +
        (presenter_stop_stats.shutdown_complete ? "true" : "false"));
    LogLine("native_stereo_shutdown: stage=presenter_end");
    LogLine("native_stereo_shutdown: stage=capture_begin");
    g_stereo.capture.Shutdown();
    g_stereo.flat_capture.Shutdown();
    if (g_stereo.luma_enabled) {
        std::lock_guard lock(g_stereo.luma_mutex);
        for (std::size_t stream=0;stream<g_stereo.luma_channels.size();++stream) {
            const auto& channel=g_stereo.luma_channels[stream];
            try {
                std::ostringstream line;
                line << "native_stereo_luma_probe: status=summary;stream=" << stream
                     << ";queued=" << channel.probe.queued << ";completed=" << channel.probe.completed
                     << ";dropped=" << channel.probe.dropped << ";failures=" << channel.probe.failures
                     << ";disabled=" << (channel.disabled ? "true" : "false");
                LogLine(line.str());
            } catch (...) {}
        }
    }
    ResetFrameLumaProbes();
    LogLine("native_stereo_shutdown: stage=capture_end");
    if(g_stereo.fixed_outputs.enabled)LogLine(std::string("independent_eye_shutdown: restored=")+
        (g_stereo.independent_render.Shutdown()?"true":"false"));
    try {
        const auto capture_stats = g_stereo.capture.stats();
        const auto presenter_stats = g_stereo.presenter.stats();
        std::ostringstream line;
        line << "native_stereo_transport_summary: frames_fenced="
             << capture_stats.frames_fenced
             << ";frames_collected=" << capture_stats.frames_collected
             << ";capture_ring_drops=" << capture_stats.frames_dropped_no_slot
             << ";capture_query_not_ready=" << capture_stats.query_not_ready
             << ";capture_query_flushes=" << capture_stats.query_flushes
             << ";shared_frames_published=" << capture_stats.shared_frames_published
             << ";cpu_fallback_frames=" << capture_stats.cpu_fallback_frames
             << ";fallback_activations=" << capture_stats.fallback_activations
             << ";consumer_releases=" << capture_stats.consumer_releases
             << ";capture_ring_depth=" << capture_stats.ring_depth
             << ";capture_ring_depth_peak=" << capture_stats.ring_depth_peak
             << ";mailbox_published=" << presenter_stats.mailbox.published
             << ";mailbox_replaced=" << presenter_stats.mailbox.replaced_pending
             << ";frames_uploaded=" << presenter_stats.frames_uploaded
             << ";new_submissions=" << presenter_stats.new_frame_submissions
             << ";repeat_submissions=" << presenter_stats.repeated_frame_submissions
             << ";shared_frames_copied=" << presenter_stats.shared_frames_copied
             << ";shared_resources_opened=" << presenter_stats.shared_resources_opened
             << ";shared_copy_fences_completed="
             << presenter_stats.shared_copy_fences_completed
             << ";shared_pending_copy_fences="
             << presenter_stats.shared_pending_copy_fences
             << ";shared_pending_copy_fences_peak="
             << presenter_stats.shared_pending_copy_fences_peak
             << ";shared_open_failures=" << presenter_stats.shared_open_failures
             << ";shared_copy_failures=" << presenter_stats.shared_copy_failures
             << ";submit_failures=" << presenter_stats.submit_failures;
        LogLine(line.str());
    } catch (...) {
    }
    LogLine("native_stereo_runtime: status=stopped");
    // These extra factory/device references remain deliberately process-lifetime.
    // Capture resources and consumer leases were released above while their owners
    // were alive. Windows reclaims only the retained roots at process exit.
    {
        std::lock_guard lock(g_stereo.device_mutex);
        g_stereo.device = nullptr;
    }
    g_stereo.factory = nullptr;
    LogLine("native_stereo_d3d9_refs: status=process_lifetime_released_by_os");
    const bool exit_hook_restored = cojvr::games::call_of_juarez::RestoreGameShutdownHook();
    LogLine(std::string("native_stereo_pre_exit_hook: status=") +
        (exit_hook_restored ? "restored" : "incomplete"));
    LogLine("native_stereo_pre_exit: stage=end boundary=CoJ.exe!DestroyGame");
    LogLine("run_end: run_id=" + g_run_id);
    g_finalization_completed.store(true, std::memory_order_release);
}

void BeforeGameDestroy(void*) noexcept { Finalize(); }

void ReportIncompletePreExitShutdown() noexcept {
    if (g_finalization_completed.load(std::memory_order_acquire)) return;
    // Do not use the shared logger mutex: a terminated presenter may own it.
    // Report failure without joining threads, COM calls or promoting run_end.
    constexpr char message[] =
        "native_stereo_shutdown: status=incomplete reason=pre_exit_boundary_not_completed\r\n";
    HANDLE log = CreateFileW(g_process_exit_log_path, FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE) return;
    DWORD written{};
    (void)WriteFile(log, message, sizeof(message) - 1, &written, nullptr);
    CloseHandle(log);
}

void ObserveHudBoundary(void* context,
    const cojvr::games::call_of_juarez::CoJHudBoundaryEvent& event,
    const std::uint64_t frame_sequence) noexcept {
    auto* state = static_cast<NativeStereoState*>(context);
    if (!state || !g_resource_probe_enabled.load(std::memory_order_acquire)) return;
    const DWORD saved_error = GetLastError();
    struct RestoreError { DWORD value; ~RestoreError() { SetLastError(value); } } restore_error{saved_error};
    try {
        ObserveHudBatch(event, frame_sequence);
        if (!event.sample_selected) return;
        std::ostringstream line;
        line << "native_hud_boundary: stage="
             << cojvr::games::call_of_juarez::CoJHudBoundaryStageName(event.stage)
             << ";pass_sequence=" << event.pass_sequence
             << ";frame_sequence=" << frame_sequence
             << ";present_sequence=" << state->present_telemetry_sequence.load()
             << ";thread_id=" << GetCurrentThreadId()
             << ";owner=0x" << std::hex << reinterpret_cast<std::uintptr_t>(event.owner)
             << std::dec << ";option=" << event.option;
        // Query only on the observed native eye-render thread. Never wait for
        // the device owner, redirect a target, or replay native sprite traversal.
        std::unique_lock lock(state->device_mutex, std::try_to_lock);
        if (!lock.owns_lock() || !state->device || GetCurrentThreadId() !=
            state->native_render_thread.load(std::memory_order_acquire)) {
            line << ";target_observation=unavailable";
        } else {
            Microsoft::WRL::ComPtr<IDirect3DSurface9> target;
            D3DSURFACE_DESC desc{};
            D3DVIEWPORT9 viewport{};
            const HRESULT rt_result = state->device->GetRenderTarget(0, &target);
            const HRESULT desc_result = target ? target->GetDesc(&desc) : E_FAIL;
            const HRESULT viewport_result = state->device->GetViewport(&viewport);
            line << ";device=0x" << std::hex << reinterpret_cast<std::uintptr_t>(state->device)
                 << ";rt=0x" << reinterpret_cast<std::uintptr_t>(target.Get())
                 << ";rt_hr=0x" << static_cast<unsigned long>(rt_result)
                 << ";desc_hr=0x" << static_cast<unsigned long>(desc_result)
                 << ";viewport_hr=0x" << static_cast<unsigned long>(viewport_result)
                 << std::dec << ";generation=" << state->device_generation.load()
                 << ";size=" << desc.Width << ',' << desc.Height << ";format=" << desc.Format
                 << ";viewport=" << viewport.X << ',' << viewport.Y << ','
                 << viewport.Width << ',' << viewport.Height;
            const std::array<std::pair<D3DRENDERSTATETYPE, const char*>, 6> states{{
                {D3DRS_ALPHABLENDENABLE, "alpha_blend"}, {D3DRS_SRCBLEND, "src_blend"},
                {D3DRS_DESTBLEND, "dst_blend"}, {D3DRS_COLORWRITEENABLE, "color_write"},
                {D3DRS_SEPARATEALPHABLENDENABLE, "separate_alpha"}, {D3DRS_ZENABLE, "depth"}}};
            for (const auto& [key, name] : states) {
                DWORD value = 0;
                if (SUCCEEDED(state->device->GetRenderState(key, &value)))
                    line << ';' << name << '=' << value;
                else line << ';' << name << "=unavailable";
            }
        }
        if (lock.owns_lock()) lock.unlock();
        LogLine(line.str());
    } catch (...) { LogLine("native_hud_boundary: status=observation_exception"); }
}

void EnsureStarted() noexcept {
    try {
        std::call_once(g_start_once, [] {
            const std::string run_id = ReadRunManifestField("runId");
            const std::string build_manifest_id = ReadRunManifestField("buildManifestId");
            if (!run_id.empty()) g_run_id = run_id;
            std::ostringstream start;
            start << "run_start: run_id=" << g_run_id
                  << " build_manifest_id="
                  << (build_manifest_id.empty() ? "unbound" : build_manifest_id)
                  << " pid=" << GetCurrentProcessId();
            LogLine(start.str());
            (void)cojvr::runtime::ConfigureNativeRenderFaultReporter(
                GameDirectory()/(L"cojvr-render-fault-"+std::to_wstring(GetCurrentProcessId())+L".txt"),
                g_run_id,build_manifest_id);

            lstrcpynW(g_process_exit_log_path, LogPath().c_str(), 32768);
            std::atexit(ReportIncompletePreExitShutdown);
            const auto exit_hook = cojvr::games::call_of_juarez::InstallCurrentGameShutdownHook(
                &BeforeGameDestroy, nullptr);
            LogLine(std::string("native_stereo_pre_exit_hook: status=") +
                cojvr::games::call_of_juarez::GameShutdownHookStatusName(exit_hook));
            const bool exit_boundary_ready = exit_hook ==
                cojvr::games::call_of_juarez::GameShutdownHookStatus::installed;

            // Startup-only opt-in; runtime control edits cannot change the hook set.
            {
                std::ifstream input(GameDirectory()/L"cojvr-camera-control.json",std::ios::binary);
                std::string control(65537,'\0'); input.read(control.data(),static_cast<std::streamsize>(control.size()));
                control.resize(static_cast<std::size_t>(input.gcount()));
                cojvr::games::call_of_juarez::CameraProbeCommand command{};
                if(control.size()<=65536&&cojvr::games::call_of_juarez::ParseCameraProbeCommand(control,command,nullptr)) {
                    g_resource_probe_enabled.store(command.render_resource_probe_enabled);
                    g_sampled_depth_enabled = command.sampled_scene_depth_enabled && command.independent_eye_height == 0 &&
                        !command.render_resource_probe_enabled;
                    if(g_sampled_depth_enabled&&!g_sampled_depth.ConfigureFullSizeColor(
                        !command.sampled_temporal_sequence_enabled))
                        g_sampled_depth_enabled=false;
                    g_sampled_temporal_sequence_enabled=command.sampled_temporal_sequence_enabled&&g_sampled_depth_enabled;
                    g_stereo.luma_enabled = command.frame_luma_probe_enabled;
                    if (command.independent_eye_height == 1440 || command.independent_eye_height == 1920) {
                        g_stereo.fixed_outputs = {
                            .enabled = true,
                            .native_width = 2560,
                            .native_height = command.independent_eye_height,
                            .desktop_width = 2560,
                            .desktop_height = 1440,
                            .native_d3d_format = 21,
                            .max_output_bytes = 128ULL * 1024 * 1024,
                        };
                    }
                }
                LogLine(std::string("native_stereo_luma_probe_config: startup_enabled=") +
                    (g_stereo.luma_enabled ? "true" : "false") +
                    ";grid=16x16;ring_slots_per_stream=3;query_poll=no_flush;effects_unchanged=true;coverage=native_source_points");
                if (g_stereo.luma_enabled && !g_stereo.fixed_outputs.enabled) {
                    LogLine("native_stereo_output_route_config: present_kind=device_present;max_rows_per_outcome=" +
                        std::to_string(cojvr::backends::d3d9::FrameLumaOutputWitness::limit_per_outcome));
                }
                if(g_sampled_depth_enabled)
                    LogLine(std::string("native_sampled_depth_config: mode=")+
                        (g_sampled_temporal_sequence_enabled?"temporal_sequence":"copy_audit")+
                        ";full_size_color="+(g_sampled_temporal_sequence_enabled?"false":"true")+
                        ";max_frames=8;temporal_admitted=false");
                LogLine(std::string("independent_eye_config: startup_enabled=") +
                    (g_stereo.fixed_outputs.enabled ? "true" : "false") +
                    ";native_width=" + std::to_string(g_stereo.fixed_outputs.native_width) +
                    ";native_height=" + std::to_string(g_stereo.fixed_outputs.native_height) +
                    ";desktop=2560x1440;format=21;max_output_bytes=134217728;runtime_edits=ignored");
                LogLine(std::string("render_resource_probe_config: startup_enabled=")+
                    (g_resource_probe_enabled.load()?"true":"false")+" coverage=binding_state_only max_pairs=6 pairs_per_route=2 max_records_per_eye=4096 cpu_buffer_bytes_per_thread="+
                    std::to_string(sizeof(cojvr::backends::d3d9::D3D9RenderResourceRecord)*ResourceProbe::max_records)+
                    ";native_snapshot_bytes="+std::to_string(sizeof(cojvr::games::call_of_juarez::CoJPostprocessResourceSnapshot)));
            }
            cojvr::games::call_of_juarez::CameraStereoRuntimeCallbacks stereo_callbacks{};
            if (exit_boundary_ready && StartStereoRuntime()) {
                stereo_callbacks.context = &g_stereo;
                stereo_callbacks.begin_frame = &BeginStereoFrame;
                stereo_callbacks.capture_eye = &CaptureStereoEye;
                stereo_callbacks.invalidate_frame = &InvalidateStereoFrame;
                stereo_callbacks.submit_frame = &SubmitStereoFrame;
                stereo_callbacks.set_capture_readback_enabled = &SetCaptureReadbackEnabled;
                stereo_callbacks.diagnostic_counters = &QueryDiagnosticCounters;
                stereo_callbacks.publish_reload_feedback_owner = &PublishReloadFeedbackOwner;
                stereo_callbacks.publish_tutorial_owner = &PublishTutorialOwner;
                stereo_callbacks.publish_bow_feedback_owner = &PublishBowFeedbackOwner;
                stereo_callbacks.publish_flourish_feedback_owners = &PublishFlourishFeedbackOwners;
                stereo_callbacks.observe_reload_depth = &ObserveReloadDepth;
                g_stereo.render_work_enabled = !g_resource_probe_enabled.load() &&
                    !g_sampled_depth_enabled.load() && !g_stereo.fixed_outputs.enabled;
                stereo_callbacks.observe_render_pass = &ObserveRenderPass;
                LogLine(std::string("native_render_work: event=config;schema=1;measurement=cpu_wall_ns;enabled=") +
                    (g_stereo.render_work_enabled ? "true" : "false") +
                    ";boundary=full_wrapper_callback;max_pairs=64;max_attempts=128;frame_stride=90"
                    ";non_gameplay_max_pairs_per_route=16;non_gameplay_max_attempts_per_route=32"
                    ";clock_reads=sampled_scopes_only;max_clock_reads=512"
                    ";draw_counts=unavailable;gpu_timing=false;fps=false;capture_submit_excluded=true"
                    ";callback_edge_and_right_guard_included=true;heavy_probe_modes_excluded=true;output=shutdown_only");
                if (g_stereo.fixed_outputs.enabled) {
                    stereo_callbacks.begin_eye_render = &BeginIndependentEyeRender;
                    stereo_callbacks.end_eye_render = &EndIndependentEyeRender;
                    stereo_callbacks.mirror_eye_pair = &MirrorIndependentEyePair;
                    stereo_callbacks.eye_render_restoration_pending = &IndependentEyeRestorationPending;
                    stereo_callbacks.observe_natural_render = &ObserveNaturalFrame;
                } else if (g_stereo.luma_enabled) {
                    stereo_callbacks.capture_eye = &CaptureStereoEyeWithLumaOutput;
                    stereo_callbacks.submit_frame = &SubmitStereoFrameWithLumaOutput;
                    stereo_callbacks.observe_natural_render = &ObserveLumaNaturalFrame;
                }
                // HUD boundary hooks exist only for resource diagnostics. In a
                // normal release session do not install their sampled D3D reads
                // and log bursts alongside the already-disabled binding probe.
                if(g_resource_probe_enabled.load()) {
                    stereo_callbacks.observe_hud_boundary = &ObserveHudBoundary;
                }
                if (g_sampled_depth_enabled) {
                    stereo_callbacks.begin_eye_render = &RetrySampledDepthRestore;
                    stereo_callbacks.end_eye_render = &RetrySampledDepthRestore;
                    stereo_callbacks.eye_render_restoration_pending = &SampledDepthRestorationPending;
                }
            }

            const auto control_path = GameDirectory() / L"cojvr-camera-control.json";
            const auto status = cojvr::games::call_of_juarez::InitializeCameraProbe(
                control_path, &CameraEvent, nullptr, stereo_callbacks);
            LogLine(
                std::string("camera_probe_bootstrap: status=") +
                cojvr::games::call_of_juarez::CameraProbeInstallStatusName(status) +
                " system_d3d9=" +
                (cojvr::backends::d3d9::IsExpectedSystemD3D9Module()
                    ? "expected" : "unexpected"));
        });
    } catch (...) {
        LogLine("native_stereo_bootstrap: status=exception");
    }
}

void ObserveFactory(IDirect3D9* factory) noexcept {
    if (!factory) return;
    try {
        if (!g_stereo.factory) {
            factory->AddRef();
            g_stereo.factory = factory;
        }
        const cojvr::backends::d3d9::FactoryHookCallbacks callbacks{
            .prefer_ex_device = [&] {
                IDirect3D9Ex* ex = nullptr;
                const bool available = SUCCEEDED(factory->QueryInterface(
                    IID_IDirect3D9Ex, reinterpret_cast<void**>(&ex))) && ex;
                if (ex) ex->Release();
                return available;
            }(),
            .before_create_device = &BeforeCreateDevice,
            .after_create_device = &AfterCreateDevice,
            .com_trace = &FactoryComTrace,
            .require_state_queries = g_sampled_depth_enabled.load(std::memory_order_acquire) ||
                g_resource_probe_enabled.load(std::memory_order_acquire),
        };
        const bool installed =
            cojvr::backends::d3d9::InstallFactoryVtableHook(factory, callbacks);
        LogLine(std::string("native_stereo_factory_hook: status=") +
            (installed ? "installed" : "failed"));
    } catch (...) {
        LogLine("native_stereo_factory_hook: status=exception");
    }
}

} // namespace

extern "C" IDirect3D9* WINAPI Direct3DCreate9(const UINT sdk_version) {
    EnsureStarted();
    const auto create = cojvr::backends::d3d9::SystemDirect3DCreate9();
    IDirect3D9* classic_factory = create ? create(sdk_version) : nullptr;

    const auto create_ex = cojvr::backends::d3d9::SystemDirect3DCreate9Ex();
    IDirect3D9Ex* ex_factory = nullptr;
    const HRESULT ex_result = create_ex
        ? create_ex(sdk_version, &ex_factory)
        : E_NOINTERFACE;
    {
        std::ostringstream line;
        line << "native_stereo_startup_event: event=factory_ex_created"
             << ";thread_id=" << GetCurrentThreadId()
             << ";factory=0x" << std::hex
             << reinterpret_cast<std::uintptr_t>(ex_factory)
             << ";hr=0x" << static_cast<unsigned long>(ex_result) << std::dec;
        LogLine(line.str());
    }
    if (SUCCEEDED(ex_result) && ex_factory) {
        if (classic_factory) classic_factory->Release();
        LogLine(
            "native_stereo_d3d9_factory: status=d3d9ex_primary "
            "fallback=classic_create_device transport=d3d9ex_shared_texture_ring");
        ObserveFactory(ex_factory);
        return ex_factory;
    } else {
        LogLine(
            "native_stereo_d3d9_factory: status=classic_fallback "
            "reason=Direct3DCreate9Ex_unavailable_or_failed");
    }

    ObserveFactory(classic_factory);
    return classic_factory;
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}
