cmake_minimum_required(VERSION 3.25)

project(CallOfJuarezVR VERSION 1.0.0 LANGUAGES CXX)

# Source files are UTF-8. Apply identically to production and host fixtures;
# a test-only setting hid corrupted authored UTF-16 labels in the shipped DLL.
if(MSVC)
    add_compile_options(/utf-8)
endif()

if(NOT WIN32)
    message(FATAL_ERROR "Call of Juarez VR currently targets Windows only")
endif()

option(COJVR_BUILD_TESTS "Build host-side validation tests" ON)
option(COJVR_ENABLE_OPENVR "Build the OpenVR runtime/backend and probes" ON)
option(COJVR_ENABLE_OPENXR "Build the experimental OpenXR runtime/backend and probes" ON)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "Call of Juarez integration artifacts require an x86/Win32 build. "
        "Configure the Visual Studio generator with -A Win32 or use the win32-debug preset.")
endif()

if(COJVR_ENABLE_OPENVR)
    set(
        COJVR_OPENVR_ROOT
        "${CMAKE_SOURCE_DIR}/.cache/deps/openvr-2.15.6"
        CACHE PATH
        "Extracted root of the pinned Valve OpenVR 2.15.6 SDK"
    )

    set(COJVR_OPENVR_INCLUDE_DIR "${COJVR_OPENVR_ROOT}/headers")
    set(COJVR_OPENVR_IMPLIB "${COJVR_OPENVR_ROOT}/lib/win32/openvr_api.lib")
    set(COJVR_OPENVR_DLL "${COJVR_OPENVR_ROOT}/bin/win32/openvr_api.dll")

    foreach(required_path COJVR_OPENVR_INCLUDE_DIR COJVR_OPENVR_IMPLIB COJVR_OPENVR_DLL)
        if(NOT EXISTS "${${required_path}}")
            message(FATAL_ERROR
                "Pinned OpenVR 2.15.6 dependency is missing: ${${required_path}}\n"
                "Run tools/bootstrap_openvr.ps1 before configuring the project.")
        endif()
    endforeach()

    add_library(openvr_api SHARED IMPORTED GLOBAL)
    set_target_properties(openvr_api PROPERTIES
        IMPORTED_IMPLIB "${COJVR_OPENVR_IMPLIB}"
        IMPORTED_LOCATION "${COJVR_OPENVR_DLL}"
        INTERFACE_INCLUDE_DIRECTORIES "${COJVR_OPENVR_INCLUDE_DIR}"
    )
endif()

if(COJVR_ENABLE_OPENXR)
    set(
        COJVR_OPENXR_ROOT
        "${CMAKE_SOURCE_DIR}/.cache/deps/OpenXR.Loader.1.1.63"
        CACHE PATH
        "Extracted root of the pinned Khronos OpenXR.Loader 1.1.63 package"
    )

    set(COJVR_OPENXR_INCLUDE_DIR "${COJVR_OPENXR_ROOT}/include")
    set(COJVR_OPENXR_IMPLIB "${COJVR_OPENXR_ROOT}/native/Win32/release/lib/openxr_loader.lib")
    set(COJVR_OPENXR_DLL "${COJVR_OPENXR_ROOT}/native/Win32/release/bin/openxr_loader.dll")

    foreach(required_path COJVR_OPENXR_INCLUDE_DIR COJVR_OPENXR_IMPLIB COJVR_OPENXR_DLL)
        if(NOT EXISTS "${${required_path}}")
            message(FATAL_ERROR
                "Pinned OpenXR.Loader 1.1.63 dependency is missing: ${${required_path}}\n"
                "Run tools/bootstrap_openxr.ps1 before configuring the project.")
        endif()
    endforeach()

    add_library(openxr_loader SHARED IMPORTED GLOBAL)
    set_target_properties(openxr_loader PROPERTIES
        IMPORTED_IMPLIB "${COJVR_OPENXR_IMPLIB}"
        IMPORTED_LOCATION "${COJVR_OPENXR_DLL}"
        INTERFACE_INCLUDE_DIRECTORIES "${COJVR_OPENXR_INCLUDE_DIR}"
    )
endif()

add_library(cojvr_runtime STATIC
    src/runtime/action_prompts.cpp
    src/runtime/vr_settings.cpp
    src/runtime/graphics_settings.cpp
    src/runtime/gameplay_utility.cpp
    src/runtime/body_ik.cpp
    src/runtime/body_tracking.cpp
    src/runtime/pose_source.cpp
    src/runtime/vr_math.cpp
)

# Optional reconstruction backend has no NGX dependency in the x86 process.
# Its x64 SDK host is built separately from tools/dlss_host.
add_library(cojvr_dlss_client STATIC
    src/backends/openvr/current_color_resolve.cpp
    src/backends/openvr/dlss_client.cpp
    src/backends/openvr/dlss_pair_session.cpp
    src/backends/openvr/scene_depth_transfer.cpp
    src/backends/openvr/scene_depth_worker.cpp
    src/backends/openvr/temporal_guides.cpp
    src/backends/openvr/depth_history_mask.cpp
    src/backends/openvr/depth_mask_history.cpp)
add_executable(cojvr_graphics_startup tools/graphics_startup.cpp)
target_link_libraries(cojvr_graphics_startup PRIVATE cojvr_runtime)
target_include_directories(cojvr_dlss_client PUBLIC src)
target_compile_features(cojvr_dlss_client PUBLIC cxx_std_20)
target_compile_definitions(cojvr_dlss_client PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(cojvr_dlss_client PRIVATE d3d11 dxgi d3dcompiler)

add_library(cojvr_neural_lab STATIC src/backends/openvr/neural_session.cpp src/backends/openvr/neural_candidate.cpp)
target_include_directories(cojvr_neural_lab PUBLIC src)
target_compile_features(cojvr_neural_lab PUBLIC cxx_std_20)
target_compile_definitions(cojvr_neural_lab PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)

add_library(cojvr_build_identity STATIC
    src/runtime/build_catalog.cpp
    src/runtime/build_identity.cpp
    src/runtime/game_id.cpp
    src/runtime/host_identity.cpp
)

add_library(cojvr_diagnostics STATIC
    src/runtime/log.cpp
    src/runtime/structured_telemetry.cpp
    src/runtime/native_render_fault.cpp
)

add_library(cojvr_d3d9_hooks STATIC
    src/backends/d3d9/diagnostic_context.cpp
    src/backends/d3d9/render_resource_probe.cpp
    src/backends/d3d9/hud_batch_probe.cpp
    src/backends/d3d9/device_vtable_hook.cpp
    src/backends/d3d9/factory_vtable_hook.cpp
    src/backends/d3d9/hook_registry.cpp
    src/backends/d3d9/swapchain_vtable_hook.cpp
    src/backends/d3d9/vtable_patch.cpp
)

add_library(cojvr_coj_ppfx_observation STATIC
    src/games/call_of_juarez/ppfx_resource_observation.cpp
    src/games/call_of_juarez/ppfx_resource_telemetry.cpp)
target_include_directories(cojvr_coj_ppfx_observation PUBLIC src)
target_compile_features(cojvr_coj_ppfx_observation PUBLIC cxx_std_20)

add_library(cojvr_d3d9_independent_targets STATIC src/backends/d3d9/independent_eye_targets.cpp)
target_include_directories(cojvr_d3d9_independent_targets PUBLIC src)
target_compile_features(cojvr_d3d9_independent_targets PUBLIC cxx_std_20)
target_compile_definitions(cojvr_d3d9_independent_targets PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(cojvr_d3d9_independent_targets PUBLIC dxguid)

add_library(cojvr_coj_camera_probe STATIC
    src/games/call_of_juarez/hud_boundary_probe.cpp
    src/games/call_of_juarez/hud_text_reader.cpp
    src/games/call_of_juarez/gameplay_ui_reader.cpp
    src/games/call_of_juarez/ui_language.cpp
    src/games/call_of_juarez/gameplay_ui_adapter.cpp
    src/games/call_of_juarez/focus_zoom.cpp
    src/games/call_of_juarez/motion_reload_owner.cpp
    src/games/call_of_juarez/camera_probe.cpp
    src/games/call_of_juarez/game_shutdown_hook.cpp
    src/games/call_of_juarez/body_adapter.cpp
    src/games/call_of_juarez/java_player_bridge.cpp
    src/games/call_of_juarez/native_fx_probe.cpp
)

target_include_directories(cojvr_runtime PUBLIC src)
target_compile_features(cojvr_runtime PUBLIC cxx_std_20)
target_compile_definitions(cojvr_runtime PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_include_directories(cojvr_build_identity PUBLIC src)
target_compile_features(cojvr_build_identity PUBLIC cxx_std_20)
target_compile_definitions(cojvr_build_identity PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(cojvr_build_identity PUBLIC bcrypt)
target_include_directories(cojvr_diagnostics PUBLIC src)
target_compile_features(cojvr_diagnostics PUBLIC cxx_std_20)
target_compile_definitions(cojvr_diagnostics PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_include_directories(cojvr_d3d9_hooks PUBLIC src)
target_compile_features(cojvr_d3d9_hooks PUBLIC cxx_std_20)
target_compile_definitions(cojvr_d3d9_hooks PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(cojvr_d3d9_hooks PUBLIC dxguid)
target_include_directories(cojvr_coj_camera_probe PUBLIC src)
target_compile_features(cojvr_coj_camera_probe PUBLIC cxx_std_20)
target_compile_definitions(cojvr_coj_camera_probe PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(cojvr_coj_camera_probe PUBLIC cojvr_build_identity cojvr_d3d9_hooks cojvr_runtime cojvr_diagnostics cojvr_coj_ppfx_observation)

if(COJVR_ENABLE_OPENVR)
    add_library(cojvr_openvr_runtime STATIC
        src/runtime/openvr_runtime.cpp
    )
    target_include_directories(cojvr_openvr_runtime PUBLIC src)
    target_compile_features(cojvr_openvr_runtime PUBLIC cxx_std_20)
    target_compile_definitions(cojvr_openvr_runtime PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(cojvr_openvr_runtime PUBLIC cojvr_runtime PRIVATE openvr_api)

    add_library(cojvr_openvr_d3d11_backend STATIC
        src/backends/openvr/d3d11_compositor.cpp
        src/backends/openvr/d3d9_shared_texture_bridge.cpp
        src/backends/openvr/d3d11_sync.cpp
        src/backends/openvr/d3d11_session.cpp
        src/backends/openvr/stereo_presenter.cpp
        src/backends/openvr/spatial_image_processor.cpp
        src/backends/openvr/neural_image_processor.cpp
        src/backends/openvr/neural_presenter.cpp
        src/backends/openvr/hud_text_overlay.cpp
        src/backends/openvr/gameplay_ui_raster.cpp
        src/backends/d3d9/frame_mailbox.cpp
    )
    target_include_directories(cojvr_openvr_d3d11_backend PUBLIC src)
    target_compile_features(cojvr_openvr_d3d11_backend PUBLIC cxx_std_20)
    target_compile_definitions(cojvr_openvr_d3d11_backend PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(cojvr_openvr_d3d11_backend PUBLIC cojvr_openvr_runtime PRIVATE cojvr_neural_lab cojvr_dlss_client d3d11 dxgi openvr_api gdi32 d3dcompiler)

    add_executable(cojvr_openvr_probe tools/openvr_probe.cpp)
    target_link_libraries(cojvr_openvr_probe PRIVATE cojvr_openvr_d3d11_backend)
    target_compile_features(cojvr_openvr_probe PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_openvr_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_custom_command(TARGET cojvr_openvr_probe POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${COJVR_OPENVR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_openvr_probe>/openvr_api.dll"
    )
    add_executable(cojvr_d3d9_resolution_limits tools/d3d9_resolution_limits.cpp src/backends/d3d9/system_d3d9.cpp)
    target_include_directories(cojvr_d3d9_resolution_limits PRIVATE src)
    target_compile_features(cojvr_d3d9_resolution_limits PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_resolution_limits PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_executable(cojvr_openvr_resolution_query tools/openvr_resolution_query.cpp)
    target_link_libraries(cojvr_openvr_resolution_query PRIVATE openvr_api)
    target_compile_features(cojvr_openvr_resolution_query PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_openvr_resolution_query PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_custom_command(TARGET cojvr_openvr_resolution_query POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${COJVR_OPENVR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_openvr_resolution_query>/openvr_api.dll")
endif()

if(COJVR_ENABLE_OPENXR)
    add_library(cojvr_openxr_runtime STATIC
        src/runtime/openxr_runtime.cpp
    )
    target_include_directories(cojvr_openxr_runtime PUBLIC src)
    target_compile_features(cojvr_openxr_runtime PUBLIC cxx_std_20)
    target_compile_definitions(cojvr_openxr_runtime PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(cojvr_openxr_runtime PUBLIC cojvr_runtime openxr_loader)

    add_executable(cojvr_openxr_probe tools/openxr_probe.cpp)
    target_link_libraries(cojvr_openxr_probe PRIVATE cojvr_openxr_runtime)
    target_compile_features(cojvr_openxr_probe PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_openxr_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_custom_command(TARGET cojvr_openxr_probe POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${COJVR_OPENXR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_openxr_probe>/openxr_loader.dll"
    )

    add_library(cojvr_openxr_d3d11_backend STATIC
        src/backends/openxr/d3d11_session.cpp
        src/backends/openxr/d3d11_swapchains.cpp
    )
    target_include_directories(cojvr_openxr_d3d11_backend PUBLIC src)
    target_link_libraries(cojvr_openxr_d3d11_backend PUBLIC cojvr_openxr_runtime d3d11 dxgi)
    target_compile_features(cojvr_openxr_d3d11_backend PUBLIC cxx_std_20)
    target_compile_definitions(cojvr_openxr_d3d11_backend PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)

    add_executable(cojvr_openxr_d3d11_probe tools/openxr_d3d11_probe.cpp)
    target_link_libraries(cojvr_openxr_d3d11_probe PRIVATE cojvr_openxr_d3d11_backend)
    target_compile_features(cojvr_openxr_d3d11_probe PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_openxr_d3d11_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_custom_command(TARGET cojvr_openxr_d3d11_probe POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${COJVR_OPENXR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_openxr_d3d11_probe>/openxr_loader.dll"
    )
endif()

add_executable(
    cojvr_d3d9_probe
    tools/d3d9_probe.cpp
    src/backends/d3d9/system_d3d9.cpp
)
target_include_directories(cojvr_d3d9_probe PRIVATE src)
target_compile_features(cojvr_d3d9_probe PRIVATE cxx_std_20)
target_compile_definitions(cojvr_d3d9_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)

add_library(cojvr_d3d9_proxy SHARED
    src/backends/d3d9/classic_readback_bridge.cpp
    src/backends/d3d9/d3d9_proxy.cpp
    src/backends/d3d9/d3d9_proxy.def
    src/backends/d3d9/system_d3d9.cpp
)
target_include_directories(cojvr_d3d9_proxy PRIVATE src)
target_compile_features(cojvr_d3d9_proxy PRIVATE cxx_std_20)
target_compile_definitions(cojvr_d3d9_proxy PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(cojvr_d3d9_proxy PRIVATE cojvr_build_identity cojvr_diagnostics cojvr_d3d9_hooks d3d11 dxgi dxguid)
set_target_properties(cojvr_d3d9_proxy PROPERTIES OUTPUT_NAME d3d9)

add_library(cojvr_d3d9_pool_probe SHARED
    src/backends/d3d9/d3d9_pool_probe.cpp
    src/backends/d3d9/d3d9_pool_probe.def
)
target_include_directories(cojvr_d3d9_pool_probe PRIVATE src)
target_compile_features(cojvr_d3d9_pool_probe PRIVATE cxx_std_20)
target_compile_definitions(cojvr_d3d9_pool_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(cojvr_d3d9_pool_probe PRIVATE cojvr_d3d9_hooks)
set_target_properties(cojvr_d3d9_pool_probe PROPERTIES OUTPUT_NAME d3d9_pool_probe)

add_library(cojvr_d3d9_readback_proxy SHARED
    src/backends/d3d9/classic_readback_bridge.cpp
    src/backends/d3d9/d3d9_proxy.cpp
    src/backends/d3d9/d3d9_readback_proxy.def
    src/backends/d3d9/system_d3d9.cpp
)
target_include_directories(cojvr_d3d9_readback_proxy PRIVATE src)
target_compile_features(cojvr_d3d9_readback_proxy PRIVATE cxx_std_20)
target_compile_definitions(
    cojvr_d3d9_readback_proxy
    PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE COJVR_D3D9_READBACK_ALWAYS_ON
)
target_link_libraries(cojvr_d3d9_readback_proxy PRIVATE cojvr_build_identity cojvr_diagnostics cojvr_d3d9_hooks d3d11 dxgi dxguid)
set_target_properties(cojvr_d3d9_readback_proxy PROPERTIES OUTPUT_NAME d3d9_readback)

add_library(cojvr_d3d9_camera_probe_proxy SHARED
    src/games/call_of_juarez/camera_probe_proxy.cpp
    src/games/call_of_juarez/d3d9_camera_probe_proxy.def
    src/backends/d3d9/system_d3d9.cpp
)
target_include_directories(cojvr_d3d9_camera_probe_proxy PRIVATE src)
target_compile_features(cojvr_d3d9_camera_probe_proxy PRIVATE cxx_std_20)
target_compile_definitions(
    cojvr_d3d9_camera_probe_proxy
    PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE
)
target_link_libraries(
    cojvr_d3d9_camera_probe_proxy
    PRIVATE cojvr_coj_camera_probe cojvr_diagnostics
)
set_target_properties(cojvr_d3d9_camera_probe_proxy PROPERTIES OUTPUT_NAME d3d9_camera_probe)

if(COJVR_ENABLE_OPENVR)
    add_library(cojvr_d3d9_hmd_camera_proxy SHARED
        src/games/call_of_juarez/camera_probe_proxy.cpp
        src/games/call_of_juarez/d3d9_hmd_camera_proxy.def
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_hmd_camera_proxy PRIVATE src)
    target_compile_features(cojvr_d3d9_hmd_camera_proxy PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_hmd_camera_proxy
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE COJVR_CAMERA_HMD_OPENVR
    )
    target_link_libraries(
        cojvr_d3d9_hmd_camera_proxy
        PRIVATE cojvr_coj_camera_probe cojvr_diagnostics cojvr_openvr_runtime
    )
    set_target_properties(cojvr_d3d9_hmd_camera_proxy PROPERTIES OUTPUT_NAME d3d9_hmd_camera)
    add_custom_command(TARGET cojvr_d3d9_hmd_camera_proxy POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${COJVR_OPENVR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_d3d9_hmd_camera_proxy>/openvr_api.dll"
    )

    add_library(cojvr_d3d9_native_stereo_proxy SHARED
        src/games/call_of_juarez/native_stereo_proxy.cpp
        src/backends/d3d9/sampled_depth_capture.cpp
        src/games/call_of_juarez/independent_render_scope.cpp
        src/games/call_of_juarez/native_render_queue_witness.cpp
        src/games/call_of_juarez/d3d9ex_legacy_resource_compat.cpp
        src/games/call_of_juarez/d3d9_native_stereo_proxy.def
        src/backends/d3d9/d3d9_stereo_capture.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_native_stereo_proxy PRIVATE src)
    target_compile_features(cojvr_d3d9_native_stereo_proxy PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_native_stereo_proxy
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE
    )
    target_link_libraries(
        cojvr_d3d9_native_stereo_proxy
        PRIVATE
            cojvr_coj_camera_probe
            cojvr_diagnostics
            cojvr_d3d9_hooks
            cojvr_d3d9_independent_targets
            cojvr_openvr_d3d11_backend
            d3d11
            d3dcompiler
            dxgi
            dxguid
    )
    set_target_properties(
        cojvr_d3d9_native_stereo_proxy PROPERTIES OUTPUT_NAME d3d9_native_stereo)
    add_custom_command(TARGET cojvr_d3d9_native_stereo_proxy POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${COJVR_OPENVR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_d3d9_native_stereo_proxy>/openvr_api.dll"
    )
    # Input assets must refresh even when no C++ file needs relinking.
    add_custom_target(cojvr_openvr_input ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/openvr"
            "$<TARGET_FILE_DIR:cojvr_d3d9_native_stereo_proxy>/cojvr_openvr_input"
    )
    add_dependencies(cojvr_d3d9_native_stereo_proxy cojvr_openvr_input)

    add_library(cojvr_d3d9_openvr_flat_proxy SHARED
        src/backends/d3d9/classic_readback_bridge.cpp
        src/backends/d3d9/d3d9_proxy.cpp
        src/backends/d3d9/d3d9_openvr_flat_proxy.def
        src/backends/d3d9/openvr_flat_bridge.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_openvr_flat_proxy PRIVATE src)
    target_compile_features(cojvr_d3d9_openvr_flat_proxy PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_openvr_flat_proxy
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE COJVR_D3D9_OPENVR_FLAT_ALWAYS_ON
    )
    target_link_libraries(
        cojvr_d3d9_openvr_flat_proxy
        PRIVATE cojvr_build_identity cojvr_diagnostics cojvr_d3d9_hooks cojvr_openvr_d3d11_backend d3d11 dxgi dxguid
    )
    set_target_properties(cojvr_d3d9_openvr_flat_proxy PROPERTIES OUTPUT_NAME d3d9_openvr_flat)
    add_custom_command(TARGET cojvr_d3d9_openvr_flat_proxy POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${COJVR_OPENVR_DLL}"
            "$<TARGET_FILE_DIR:cojvr_d3d9_openvr_flat_proxy>/openvr_api.dll"
    )
endif()

if(MSVC)
    set(cojvr_warning_targets
        cojvr_runtime
        cojvr_build_identity
        cojvr_diagnostics
        cojvr_d3d9_hooks
        cojvr_coj_camera_probe
        cojvr_d3d9_probe
        cojvr_d3d9_proxy
        cojvr_d3d9_readback_proxy
        cojvr_d3d9_camera_probe_proxy
    )
    if(COJVR_ENABLE_OPENVR)
        list(APPEND cojvr_warning_targets
            cojvr_openvr_runtime
            cojvr_openvr_d3d11_backend
            cojvr_openvr_probe
            cojvr_d3d9_hmd_camera_proxy
            cojvr_d3d9_native_stereo_proxy
            cojvr_d3d9_openvr_flat_proxy
        )
    endif()
    if(COJVR_ENABLE_OPENXR)
        list(APPEND cojvr_warning_targets
            cojvr_openxr_runtime
            cojvr_openxr_probe
            cojvr_openxr_d3d11_backend
            cojvr_openxr_d3d11_probe
        )
    endif()
    foreach(target IN LISTS cojvr_warning_targets)
        target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc)
    endforeach()
endif()

if(COJVR_BUILD_TESTS)
    enable_testing()
    add_executable(cojvr_native_render_fault_test tests/native_render_fault.cpp)
    target_link_libraries(cojvr_native_render_fault_test PRIVATE cojvr_diagnostics)
    add_test(NAME native_render_fault COMMAND cojvr_native_render_fault_test)
    add_executable(cojvr_d3d9_pool_probe_smoke tests/d3d9_pool_probe_smoke.cpp
        src/backends/d3d9/system_d3d9.cpp)
    target_include_directories(cojvr_d3d9_pool_probe_smoke PRIVATE src)
    target_compile_features(cojvr_d3d9_pool_probe_smoke PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_pool_probe_smoke PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME d3d9_pool_probe_smoke COMMAND cojvr_d3d9_pool_probe_smoke $<TARGET_FILE:cojvr_d3d9_pool_probe>)
    set_tests_properties(d3d9_pool_probe_smoke PROPERTIES SKIP_RETURN_CODE 77)

    find_program(COJVR_POWERSHELL_EXECUTABLE NAMES pwsh powershell REQUIRED)
    find_program(COJVR_PYTHON_EXECUTABLE NAMES python REQUIRED)
    add_test(
        NAME deployment_recovery
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}" -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/deployment_recovery.ps1"
            -SourceDirectory "${CMAKE_SOURCE_DIR}"
            -BinaryDirectory "${CMAKE_BINARY_DIR}"
    )
    if(COJVR_ENABLE_OPENVR)
        add_test(
            NAME bootstrap_openvr
            COMMAND "${COJVR_POWERSHELL_EXECUTABLE}" -NoProfile
                -File "${CMAKE_SOURCE_DIR}/tests/bootstrap_openvr.ps1"
                -SourceDirectory "${CMAKE_SOURCE_DIR}"
                -BinaryDirectory "${CMAKE_BINARY_DIR}"
        )
    endif()
    add_test(
        NAME vr_video_profile
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/vr_video_profile.ps1"
            -SourceDirectory "${CMAKE_SOURCE_DIR}"
            -BinaryDirectory "${CMAKE_BINARY_DIR}"
    )
    add_test(NAME weapon_consumers COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/weapon_consumers.py")
    add_test(NAME dynamite_trace COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/dynamite_trace.py")
    add_executable(cojvr_dynamite_motion_test tests/dynamite_motion.cpp)
    target_link_libraries(cojvr_dynamite_motion_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_dynamite_motion_test PRIVATE src)
    target_compile_features(cojvr_dynamite_motion_test PRIVATE cxx_std_20)
    add_test(NAME dynamite_motion COMMAND cojvr_dynamite_motion_test)
    add_executable(cojvr_revolver_flourish_test tests/revolver_flourish.cpp)
    target_link_libraries(cojvr_revolver_flourish_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_revolver_flourish_test PRIVATE src)
    target_compile_features(cojvr_revolver_flourish_test PRIVATE cxx_std_20)
    add_test(NAME revolver_flourish COMMAND cojvr_revolver_flourish_test)
    add_test(NAME pause_previews COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/pause_previews.py")
    add_test(NAME loading_continue COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/loading_continue.py")
    add_test(NAME scoped_rifle_native COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/scoped_rifle_native.py")
    add_test(NAME fx_definition_pointers COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/fx_definition_pointers.py")
    add_test(NAME temporal_source_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/temporal_source_analysis.py")
    add_test(NAME hdr_ownership_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/hdr_ownership_analysis.py")
    add_test(NAME graphics_startup COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/graphics_startup.py" "$<TARGET_FILE:cojvr_graphics_startup>")
    add_test(NAME physical_punch_native COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/physical_punch_native.py")
    add_test(NAME bow_native_dispatch COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/bow_native_dispatch.py")
    add_test(NAME bow_draw_patch COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/bow_draw_patch.py")
    add_test(NAME reload_wait_probe COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/reload_wait_probe.py")
    add_test(NAME manual_reload_native COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/manual_reload_native.py")
    add_test(NAME offline_manual_reload COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/offline_manual_reload.py")
    add_test(NAME clip_manual_reload COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/clip_manual_reload.py")
    add_test(NAME runtime_manual_reload COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/runtime_manual_reload.py")
    add_test(NAME runtime_manual_families COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/runtime_manual_families.py")
    add_test(NAME reload_animation_inventory COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/reload_animation_inventory.py")
    foreach(offline_test IN ITEMS java_exception_tables manual_reload_cycle animation_channels
            lower_body_profiles lower_body_render_analysis equipment_geometry tutorial_hints tutorial_archive
            indexed_manual_reload weapon_presentation_inventory)
        add_test(NAME ${offline_test} COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B
            "${CMAKE_SOURCE_DIR}/tests/${offline_test}.py")
    endforeach()
    foreach(indexed_session_test IN ITEMS class_edit_constants indexed_reload_session)
        add_test(NAME ${indexed_session_test} COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B
            "${CMAKE_SOURCE_DIR}/tests/${indexed_session_test}.py")
    endforeach()
    add_test(NAME native_stereo_summary COMMAND "${COJVR_POWERSHELL_EXECUTABLE}" -NoProfile
        -File "${CMAKE_SOURCE_DIR}/tests/native_stereo_summary.ps1")

    add_executable(cojvr_equipment_geometry_test tests/equipment_geometry.cpp)
    target_link_libraries(cojvr_equipment_geometry_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_equipment_geometry_test PRIVATE cxx_std_20)
    add_test(NAME equipment_geometry_native COMMAND cojvr_equipment_geometry_test)

    add_executable(cojvr_input_dispatch_diagnostics_test tests/input_dispatch_diagnostics.cpp)
    target_link_libraries(cojvr_input_dispatch_diagnostics_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_input_dispatch_diagnostics_test PRIVATE cxx_std_20)
    add_test(NAME input_dispatch_diagnostics COMMAND cojvr_input_dispatch_diagnostics_test)
    add_test(NAME manual_reload_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/manual_reload_analysis.py")
    add_test(NAME dynamite_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/dynamite_analysis.py")
    add_test(NAME mounted_motion_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/mounted_motion_analysis.py")
    add_test(NAME render_resource_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/render_resource_analysis.py")
    add_test(NAME native_resolution_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/native_resolution_analysis.py")
    add_test(NAME resolution_profiles COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/resolution_profiles.py")
    add_test(NAME resolution_profile_workflow COMMAND "${COJVR_POWERSHELL_EXECUTABLE}" -NoProfile
        -File "${CMAKE_SOURCE_DIR}/tests/resolution_profile_workflow.ps1"
        -SourceDirectory "${CMAKE_SOURCE_DIR}" -BinaryDirectory "${CMAKE_BINARY_DIR}")
    foreach(resolution_test IN ITEMS resolution_settings resolution_session release_resolution_video)
        add_test(NAME ${resolution_test} COMMAND powershell -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_SOURCE_DIR}/tests/${resolution_test}.ps1" -SourceDirectory "${CMAKE_SOURCE_DIR}")
    endforeach()
    if(COJVR_ENABLE_OPENVR)
        add_test(NAME d3d9_resolution_limits_cli COMMAND "${COJVR_PYTHON_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/d3d9_resolution_limits.py" "$<TARGET_FILE:cojvr_d3d9_resolution_limits>")
        add_test(NAME openvr_resolution_query_cli COMMAND "${COJVR_PYTHON_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/openvr_resolution_query.py" "$<TARGET_FILE:cojvr_openvr_resolution_query>")
    endif()
    add_test(NAME frame_luma_analysis COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/frame_luma_analysis.py")
    add_test(NAME render_resource_controls COMMAND pwsh -NoProfile -File "${CMAKE_SOURCE_DIR}/tests/render_resource_controls.ps1" -SourceDirectory "${CMAKE_SOURCE_DIR}" -BinaryDirectory "${CMAKE_BINARY_DIR}")
    add_test(NAME reload_cartridge_import COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/import_reload_cartridge.py" --check)
    add_test(NAME textured_cartridge_import COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/import_textured_cartridge.py" --check)
    add_test(NAME openvr_action_assets COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/openvr_action_assets.py")
    add_test(NAME release_frontend COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/tests/release_frontend.ps1"
        -SourceDirectory "${CMAKE_SOURCE_DIR}")
    add_test(NAME release_discovery COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/tests/release_discovery.ps1"
        -SourceDirectory "${CMAKE_SOURCE_DIR}")
    add_test(NAME release_gui COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/tests/release_gui.ps1"
        -SourceDirectory "${CMAKE_SOURCE_DIR}")
    add_test(NAME release_paths COMMAND powershell -NoProfile -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/tests/release_paths.ps1"
        -SourceDirectory "${CMAKE_SOURCE_DIR}")
    add_test(NAME player_mesh_split COMMAND "${COJVR_PYTHON_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/player_mesh_split.py")
    add_test(
        NAME validation_result_tools
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/validation_result_tools.ps1"
            -SourceDirectory "${CMAKE_SOURCE_DIR}"
            -BinaryDirectory "${CMAKE_BINARY_DIR}"
    )

    add_test(
        NAME provenance_tools
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/provenance_tools.ps1"
            -SourceDirectory "${CMAKE_SOURCE_DIR}"
            -BinaryDirectory "${CMAKE_BINARY_DIR}"
    )
    # This fixture temporarily starts a synthetic CoJ-named process. Global
    # active-game guards in other host tests must not observe that sentinel.
    set_tests_properties(provenance_tools PROPERTIES RUN_SERIAL TRUE)

    add_test(
        NAME render_telemetry_tools
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/render_telemetry_tools.ps1"
            -SourceDirectory "${CMAKE_SOURCE_DIR}"
            -BinaryDirectory "${CMAKE_BINARY_DIR}"
    )

    add_test(
        NAME movement_diagnostic_tools
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/movement_diagnostic_tools.ps1"
            -SourceDirectory "${CMAKE_SOURCE_DIR}"
            -BinaryDirectory "${CMAKE_BINARY_DIR}"
    )

    add_executable(cojvr_build_identity_tests tests/runtime_tests.cpp)
    target_link_libraries(cojvr_build_identity_tests PRIVATE cojvr_build_identity)
    target_compile_features(cojvr_build_identity_tests PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_build_identity_tests PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME build_identity_tests COMMAND cojvr_build_identity_tests)

    add_executable(cojvr_large_address_space_fixture tests/large_address_space.cpp)
    target_compile_features(cojvr_large_address_space_fixture PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_large_address_space_fixture PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        target_link_options(cojvr_large_address_space_fixture PRIVATE /LARGEADDRESSAWARE:NO)
    endif()
    add_test(NAME large_address_space COMMAND pwsh -NoProfile -File
        "${CMAKE_SOURCE_DIR}/tests/large_address_space.ps1"
        -FixturePath "$<TARGET_FILE:cojvr_large_address_space_fixture>")
    set_tests_properties(large_address_space PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)
    add_test(NAME coj_large_address COMMAND python "${CMAKE_SOURCE_DIR}/tests/coj_large_address.py")
    add_test(NAME coj_executable_identity COMMAND pwsh -NoProfile -File
        "${CMAKE_SOURCE_DIR}/tests/coj_executable_identity.ps1")

    add_test(NAME d3d9_probe COMMAND cojvr_d3d9_probe)
    set_tests_properties(d3d9_probe PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_d3d9_proxy_smoke tests/d3d9_proxy_smoke.cpp)
    target_compile_features(cojvr_d3d9_proxy_smoke PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_proxy_smoke PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    if(MSVC)
        target_compile_options(cojvr_d3d9_proxy_smoke PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(
        NAME d3d9_proxy_smoke
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/run_proxy_smoke.ps1"
            -TestExecutable $<TARGET_FILE:cojvr_d3d9_proxy_smoke>
            -ProxyPath $<TARGET_FILE:cojvr_d3d9_proxy>
            -WorkingRoot "${CMAKE_BINARY_DIR}/test-work"
    )

    add_test(
        NAME d3d9_readback_proxy_smoke
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/run_proxy_smoke.ps1"
            -TestExecutable $<TARGET_FILE:cojvr_d3d9_proxy_smoke>
            -ProxyPath $<TARGET_FILE:cojvr_d3d9_readback_proxy>
            -SmokeArgument "--expect-readback"
            -WorkingRoot "${CMAKE_BINARY_DIR}/test-work"
    )

    add_executable(cojvr_d3d9_proxy_ex_smoke tests/d3d9_proxy_ex_smoke.cpp)
    target_compile_features(cojvr_d3d9_proxy_ex_smoke PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_proxy_ex_smoke PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(cojvr_d3d9_proxy_ex_smoke PRIVATE dxguid)
    if(MSVC)
        target_compile_options(cojvr_d3d9_proxy_ex_smoke PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(
        NAME d3d9_proxy_ex_smoke
        COMMAND "${COJVR_POWERSHELL_EXECUTABLE}"
            -NoProfile
            -File "${CMAKE_SOURCE_DIR}/tests/run_proxy_smoke.ps1"
            -TestExecutable $<TARGET_FILE:cojvr_d3d9_proxy_ex_smoke>
            -ProxyPath $<TARGET_FILE:cojvr_d3d9_proxy>
            -WorkingRoot "${CMAKE_BINARY_DIR}/test-work"
    )
    set_tests_properties(
        d3d9_proxy_smoke
        d3d9_readback_proxy_smoke
        d3d9_proxy_ex_smoke
        PROPERTIES SKIP_RETURN_CODE 77
    )
    set_tests_properties(d3d9_proxy_ex_smoke PROPERTIES ENVIRONMENT "COJVR_D3D9_EX_BRIDGE=1")

    add_executable(cojvr_d3d9_vtable_layout_test tests/d3d9_vtable_layout.cpp)
    target_compile_features(cojvr_d3d9_vtable_layout_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_vtable_layout_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        target_compile_options(cojvr_d3d9_vtable_layout_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d9_vtable_layout COMMAND cojvr_d3d9_vtable_layout_test)

    add_executable(cojvr_hook_registry_test tests/hook_registry.cpp)
    target_link_libraries(cojvr_hook_registry_test PRIVATE cojvr_d3d9_hooks)
    target_compile_features(cojvr_hook_registry_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_hook_registry_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME hook_registry COMMAND cojvr_hook_registry_test)

    add_executable(cojvr_structured_telemetry_test tests/structured_telemetry.cpp)
    target_link_libraries(cojvr_structured_telemetry_test PRIVATE cojvr_diagnostics)
    target_compile_features(cojvr_structured_telemetry_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_structured_telemetry_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME structured_telemetry COMMAND cojvr_structured_telemetry_test)

    add_executable(cojvr_camera_probe_test tests/camera_probe.cpp)
    target_link_libraries(cojvr_camera_probe_test PRIVATE cojvr_coj_camera_probe)
    target_compile_features(cojvr_camera_probe_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_camera_probe_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME camera_probe COMMAND cojvr_camera_probe_test)
    add_executable(cojvr_camera_natural_replay_test tests/camera_natural_replay.cpp)
    target_link_libraries(cojvr_camera_natural_replay_test PRIVATE cojvr_coj_camera_probe)
    target_compile_features(cojvr_camera_natural_replay_test PRIVATE cxx_std_20)
    add_test(NAME camera_natural_replay COMMAND cojvr_camera_natural_replay_test)
    add_executable(cojvr_movie_camera_only_test tests/movie_camera_only.cpp)
    target_link_libraries(cojvr_movie_camera_only_test PRIVATE cojvr_coj_camera_probe)
    target_compile_features(cojvr_movie_camera_only_test PRIVATE cxx_std_20)
    add_test(NAME movie_camera_only COMMAND cojvr_movie_camera_only_test)

    add_executable(cojvr_body_adapter_test tests/body_adapter.cpp)
    add_executable(cojvr_hud_boundary_probe_test tests/hud_boundary_probe.cpp)
    add_executable(cojvr_hud_text_reader_test tests/hud_text_reader.cpp src/games/call_of_juarez/hud_text_reader.cpp)
    target_link_libraries(cojvr_hud_text_reader_test PRIVATE cojvr_runtime)
    if(MSVC)
        target_compile_options(cojvr_hud_text_reader_test PRIVATE /utf-8)
    endif()
    add_test(NAME hud_text_reader COMMAND cojvr_hud_text_reader_test)
    add_executable(cojvr_hud_text_overlay_test tests/hud_text_overlay.cpp src/backends/openvr/hud_text_overlay.cpp src/backends/openvr/gameplay_ui_raster.cpp)
    target_link_libraries(cojvr_hud_text_overlay_test PRIVATE cojvr_runtime gdi32 d3d11 d3dcompiler)
    if(MSVC)
        target_compile_options(cojvr_hud_text_overlay_test PRIVATE /utf-8)
    endif()
    add_test(NAME hud_text_overlay COMMAND cojvr_hud_text_overlay_test)
    add_executable(cojvr_gameplay_ui_raster_test tests/gameplay_ui_raster.cpp src/backends/openvr/gameplay_ui_raster.cpp)
    target_link_libraries(cojvr_gameplay_ui_raster_test PRIVATE cojvr_runtime gdi32)
    if(MSVC)
        target_compile_options(cojvr_gameplay_ui_raster_test PRIVATE /utf-8)
    endif()
    add_test(NAME gameplay_ui_raster COMMAND cojvr_gameplay_ui_raster_test)
    add_executable(cojvr_gameplay_ui_adapter_test tests/gameplay_ui_adapter.cpp src/games/call_of_juarez/gameplay_ui_adapter.cpp)
    target_link_libraries(cojvr_gameplay_ui_adapter_test PRIVATE cojvr_runtime)
    add_test(NAME gameplay_ui_adapter COMMAND cojvr_gameplay_ui_adapter_test)
    add_executable(cojvr_ui_language_test tests/ui_language.cpp src/games/call_of_juarez/ui_language.cpp)
    target_link_libraries(cojvr_ui_language_test PRIVATE cojvr_runtime)
    add_test(NAME ui_language COMMAND cojvr_ui_language_test)
    add_executable(cojvr_gameplay_ui_reader_test tests/gameplay_ui_reader.cpp src/games/call_of_juarez/gameplay_ui_reader.cpp)
    target_link_libraries(cojvr_gameplay_ui_reader_test PRIVATE cojvr_runtime)
    if(MSVC)
        target_compile_options(cojvr_gameplay_ui_reader_test PRIVATE /utf-8)
    endif()
    add_test(NAME gameplay_ui_reader COMMAND cojvr_gameplay_ui_reader_test)

    add_executable(cojvr_focus_zoom_test tests/focus_zoom.cpp src/games/call_of_juarez/focus_zoom.cpp)
    target_link_libraries(cojvr_focus_zoom_test PRIVATE cojvr_runtime)
    add_test(NAME focus_zoom COMMAND cojvr_focus_zoom_test)
    target_link_libraries(cojvr_hud_boundary_probe_test PRIVATE cojvr_coj_camera_probe)
    add_test(NAME hud_boundary_probe COMMAND cojvr_hud_boundary_probe_test)
    add_executable(cojvr_gameplay_utility_test tests/gameplay_utility.cpp)
    target_link_libraries(cojvr_gameplay_utility_test PRIVATE cojvr_runtime)
    add_test(NAME gameplay_utility COMMAND cojvr_gameplay_utility_test)
    add_executable(cojvr_ui_haptics_test tests/ui_haptics.cpp)
    target_include_directories(cojvr_ui_haptics_test PRIVATE src)
    target_compile_features(cojvr_ui_haptics_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_ui_haptics_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME ui_haptics COMMAND cojvr_ui_haptics_test)

    add_executable(cojvr_reload_haptics_test tests/reload_haptics.cpp)
    target_include_directories(cojvr_reload_haptics_test PRIVATE src)
    target_compile_features(cojvr_reload_haptics_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_reload_haptics_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME reload_haptics COMMAND cojvr_reload_haptics_test)
    add_executable(cojvr_reload_gesture_test tests/reload_gesture.cpp)
    target_link_libraries(cojvr_reload_gesture_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_reload_gesture_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_reload_gesture_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME reload_gesture COMMAND cojvr_reload_gesture_test)
    add_executable(cojvr_punch_gesture_test tests/punch_gesture.cpp)
    target_link_libraries(cojvr_punch_gesture_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_punch_gesture_test PRIVATE cxx_std_20)
    add_test(NAME punch_gesture COMMAND cojvr_punch_gesture_test)
    add_executable(cojvr_punch_contact_test tests/punch_contact.cpp)
    target_link_libraries(cojvr_punch_contact_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_punch_contact_test PRIVATE cxx_std_20)
    add_test(NAME punch_contact COMMAND cojvr_punch_contact_test)
    add_executable(cojvr_fist_contact_geometry_test tests/fist_contact_geometry.cpp)
    target_link_libraries(cojvr_fist_contact_geometry_test PRIVATE cojvr_coj_camera_probe)
    target_compile_features(cojvr_fist_contact_geometry_test PRIVATE cxx_std_20)
    add_test(NAME fist_contact_geometry COMMAND cojvr_fist_contact_geometry_test)
    add_executable(cojvr_fist_contact_sweep_test tests/fist_contact_sweep.cpp)
    target_include_directories(cojvr_fist_contact_sweep_test PRIVATE src)
    target_compile_features(cojvr_fist_contact_sweep_test PRIVATE cxx_std_20)
    add_test(NAME fist_contact_sweep COMMAND cojvr_fist_contact_sweep_test)
    add_executable(cojvr_reload_visual_test tests/reload_visual.cpp
        src/backends/openvr/hud_text_overlay.cpp src/backends/openvr/gameplay_ui_raster.cpp)
    target_link_libraries(cojvr_reload_visual_test PRIVATE cojvr_runtime d3d11 d3dcompiler gdi32)
    target_compile_features(cojvr_reload_visual_test PRIVATE cxx_std_20)
    add_test(NAME reload_visual COMMAND cojvr_reload_visual_test)
    add_executable(cojvr_interaction_gaze_test tests/interaction_gaze.cpp
        src/backends/openvr/hud_text_overlay.cpp src/backends/openvr/gameplay_ui_raster.cpp)
    target_link_libraries(cojvr_interaction_gaze_test PRIVATE cojvr_runtime d3d11 d3dcompiler gdi32)
    target_compile_features(cojvr_interaction_gaze_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_interaction_gaze_test PRIVATE /W4 /permissive- /EHsc /utf-8)
    endif()
    add_test(NAME interaction_gaze COMMAND cojvr_interaction_gaze_test)
    add_executable(cojvr_motion_reload_owner_test tests/motion_reload_owner.cpp src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_motion_reload_owner_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_motion_reload_owner_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_motion_reload_owner_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME motion_reload_owner COMMAND cojvr_motion_reload_owner_test)
    add_executable(cojvr_reload_trace_test tests/reload_trace.cpp src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_reload_trace_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_reload_trace_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_reload_trace_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME reload_trace COMMAND cojvr_reload_trace_test)
    add_executable(cojvr_motion_reload_adapter_test tests/motion_reload_adapter.cpp)
    target_link_libraries(cojvr_motion_reload_adapter_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_motion_reload_adapter_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_motion_reload_adapter_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME motion_reload_adapter COMMAND cojvr_motion_reload_adapter_test)
    add_executable(cojvr_manual_reload_session_test tests/manual_reload_session.cpp)
    target_link_libraries(cojvr_manual_reload_session_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_manual_reload_session_test PRIVATE cxx_std_20)
    add_test(NAME manual_reload_session COMMAND cojvr_manual_reload_session_test)
    add_executable(cojvr_manual_reload_feedback_test tests/manual_reload_feedback.cpp)
    target_link_libraries(cojvr_manual_reload_feedback_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_manual_reload_feedback_test PRIVATE cxx_std_20)
    add_test(NAME manual_reload_feedback COMMAND cojvr_manual_reload_feedback_test)
    add_executable(cojvr_reload_geometry_test tests/reload_geometry.cpp)
    target_link_libraries(cojvr_reload_geometry_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_reload_geometry_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_reload_geometry_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME reload_geometry COMMAND cojvr_reload_geometry_test)
    add_executable(cojvr_remington_loading_probe_test tests/remington_loading_probe.cpp)
    target_link_libraries(cojvr_remington_loading_probe_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_remington_loading_probe_test PRIVATE cxx_std_20)
    add_test(NAME remington_loading_probe COMMAND cojvr_remington_loading_probe_test)
    add_executable(cojvr_winchester_loading_probe_test tests/winchester_loading_probe.cpp)
    target_link_libraries(cojvr_winchester_loading_probe_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_winchester_loading_probe_test PRIVATE cxx_std_20)
    add_test(NAME winchester_loading_probe COMMAND cojvr_winchester_loading_probe_test)
    add_executable(cojvr_winchester_loading_geometry_test tests/winchester_loading_geometry.cpp)
    target_link_libraries(cojvr_winchester_loading_geometry_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_winchester_loading_geometry_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_winchester_loading_geometry_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME winchester_loading_geometry COMMAND cojvr_winchester_loading_geometry_test)
    add_executable(cojvr_presentation_owner_test tests/presentation_owner.cpp)
    target_link_libraries(cojvr_presentation_owner_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_presentation_owner_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_presentation_owner_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME presentation_owner COMMAND cojvr_presentation_owner_test)

    add_executable(cojvr_theater_fallback_reason_test tests/theater_fallback_reason.cpp)
    target_include_directories(cojvr_theater_fallback_reason_test PRIVATE src)
    target_compile_features(cojvr_theater_fallback_reason_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_theater_fallback_reason_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME theater_fallback_reason COMMAND cojvr_theater_fallback_reason_test)

    add_executable(cojvr_vr_settings_test tests/vr_settings.cpp)
    target_link_libraries(cojvr_vr_settings_test PRIVATE cojvr_runtime)
    add_executable(cojvr_ui_release_gate_test tests/ui_release_gate.cpp)
    target_link_libraries(cojvr_ui_release_gate_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_ui_release_gate_test PRIVATE cxx_std_20)
    add_test(NAME ui_release_gate COMMAND cojvr_ui_release_gate_test)
    add_executable(cojvr_movie_input_test tests/movie_input.cpp)
    target_include_directories(cojvr_movie_input_test PRIVATE src)
    target_compile_features(cojvr_movie_input_test PRIVATE cxx_std_20)
    add_test(NAME movie_input COMMAND cojvr_movie_input_test)
    add_executable(cojvr_movie_skip_test tests/movie_skip.cpp)
    target_include_directories(cojvr_movie_skip_test PRIVATE src)
    target_compile_features(cojvr_movie_skip_test PRIVATE cxx_std_20)
    add_test(NAME movie_skip COMMAND cojvr_movie_skip_test)
    add_executable(cojvr_movie_input_owner_test tests/movie_input_owner.cpp)
    target_include_directories(cojvr_movie_input_owner_test PRIVATE src)
    target_compile_features(cojvr_movie_input_owner_test PRIVATE cxx_std_20)
    add_test(NAME movie_input_owner COMMAND cojvr_movie_input_owner_test)
    add_executable(cojvr_indexed_reload_observer_test tests/indexed_reload_observer.cpp)
    target_include_directories(cojvr_indexed_reload_observer_test PRIVATE src)
    target_compile_features(cojvr_indexed_reload_observer_test PRIVATE cxx_std_20)
    add_test(NAME indexed_reload_observer COMMAND cojvr_indexed_reload_observer_test)
    add_executable(cojvr_indexed_reload_delta_test tests/indexed_reload_delta.cpp)
    target_include_directories(cojvr_indexed_reload_delta_test PRIVATE src)
    target_compile_features(cojvr_indexed_reload_delta_test PRIVATE cxx_std_20)
    add_test(NAME indexed_reload_delta COMMAND cojvr_indexed_reload_delta_test)
    target_compile_features(cojvr_vr_settings_test PRIVATE cxx_std_20)
    add_test(NAME vr_settings COMMAND cojvr_vr_settings_test)
    add_executable(cojvr_vr_preferences_test tests/vr_preferences.cpp)
    target_link_libraries(cojvr_vr_preferences_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_vr_preferences_test PRIVATE cxx_std_20)
    add_test(NAME vr_preferences COMMAND cojvr_vr_preferences_test)
    add_test(NAME native_settings_patch COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/native_settings_patch.py")
    add_test(NAME native_settings_archives COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/native_settings_archives.py")
    add_test(NAME native_settings_jvm COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/native_settings_jvm.py")
    add_test(NAME movie_subtitles_patch COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/movie_subtitles_patch.py")
    add_test(NAME movie_subtitles_jvm COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/movie_subtitles_jvm.py")
    add_executable(cojvr_native_settings_bridge_test tests/native_settings_bridge.cpp)
    target_link_libraries(cojvr_native_settings_bridge_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_native_settings_bridge_test PRIVATE cxx_std_20)
    add_test(NAME native_settings_bridge COMMAND cojvr_native_settings_bridge_test)
    add_executable(cojvr_turn_preference_test tests/turn_preference.cpp)
    target_link_libraries(cojvr_turn_preference_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_turn_preference_test PRIVATE cxx_std_20)
    add_test(NAME turn_preference COMMAND cojvr_turn_preference_test)
    add_executable(cojvr_interaction_selection_test tests/interaction_selection.cpp)
    target_include_directories(cojvr_interaction_selection_test PRIVATE src)
    target_compile_features(cojvr_interaction_selection_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_interaction_selection_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME interaction_selection COMMAND cojvr_interaction_selection_test)
    target_link_libraries(cojvr_body_adapter_test PRIVATE cojvr_coj_camera_probe)
    target_compile_features(cojvr_body_adapter_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_body_adapter_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME body_adapter COMMAND cojvr_body_adapter_test)

    add_executable(cojvr_body_restore_ownership_test tests/body_restore_ownership.cpp)
    target_link_libraries(cojvr_body_restore_ownership_test PRIVATE cojvr_coj_camera_probe user32 gdi32)
    if(MSVC)
        target_compile_options(cojvr_body_restore_ownership_test PRIVATE /utf-8 /Gy /EHsc)
        target_link_options(cojvr_body_restore_ownership_test PRIVATE /OPT:REF)
    endif()
    add_test(NAME body_restore_pelvis COMMAND cojvr_body_restore_ownership_test)
    add_test(NAME body_restore_arm COMMAND cojvr_body_restore_ownership_test arm)
    add_test(NAME body_lower_render_probe COMMAND cojvr_body_restore_ownership_test lower_body)
    add_test(NAME body_lower_restore COMMAND cojvr_body_restore_ownership_test lower_body_restore)
    add_test(NAME body_physical_walk_phase COMMAND cojvr_body_restore_ownership_test physical_walk)
    add_test(NAME body_physical_walk_pose COMMAND cojvr_body_restore_ownership_test physical_walk_pose)
    add_test(NAME mounted_body_yaw COMMAND cojvr_body_restore_ownership_test yaw)
    add_test(NAME mounted_player_reference COMMAND cojvr_body_restore_ownership_test reference)
    add_test(NAME mounted_trace_entry COMMAND cojvr_body_restore_ownership_test trace)

    add_executable(cojvr_independent_hand_test tests/independent_hand.cpp)
    target_link_libraries(cojvr_independent_hand_test PRIVATE cojvr_coj_camera_probe)
    target_compile_features(cojvr_independent_hand_test PRIVATE cxx_std_20)
    add_test(NAME independent_hand COMMAND cojvr_independent_hand_test)

    add_executable(cojvr_reload_pinch_pose_test tests/reload_pinch_pose.cpp)
    target_include_directories(cojvr_reload_pinch_pose_test PRIVATE src)
    target_compile_features(cojvr_reload_pinch_pose_test PRIVATE cxx_std_20)
    add_test(NAME reload_pinch_pose COMMAND cojvr_reload_pinch_pose_test)

    add_executable(
        cojvr_d3d9_factory_hook_test
        tests/d3d9_factory_hook.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_factory_hook_test PRIVATE src)
    target_link_libraries(cojvr_d3d9_factory_hook_test PRIVATE cojvr_d3d9_hooks)
    target_compile_features(cojvr_d3d9_factory_hook_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_d3d9_factory_hook_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d9_factory_hook COMMAND cojvr_d3d9_factory_hook_test)
    set_tests_properties(d3d9_factory_hook PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_d3d9ex_startup_contract_test
        tests/d3d9ex_startup_contract.cpp
        src/backends/d3d9/system_d3d9.cpp)
    target_include_directories(cojvr_d3d9ex_startup_contract_test PRIVATE src)
    target_link_libraries(cojvr_d3d9ex_startup_contract_test PRIVATE cojvr_d3d9_hooks)
    target_compile_features(cojvr_d3d9ex_startup_contract_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9ex_startup_contract_test
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    if(MSVC)
        target_compile_options(cojvr_d3d9ex_startup_contract_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d9ex_startup_contract COMMAND cojvr_d3d9ex_startup_contract_test)
    set_tests_properties(d3d9ex_startup_contract PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(
        cojvr_d3d9_device_hook_test
        tests/d3d9_device_hook.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_device_hook_test PRIVATE src)
    target_compile_features(cojvr_d3d9_device_hook_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_device_hook_test
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE
    )
    target_link_libraries(cojvr_d3d9_device_hook_test PRIVATE cojvr_d3d9_hooks)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9_device_hook_test
            PRIVATE /W4 /permissive- /EHsc
        )
    endif()
    add_test(NAME d3d9_device_hook COMMAND cojvr_d3d9_device_hook_test)
    set_tests_properties(d3d9_device_hook PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_render_resource_probe_test tests/render_resource_probe.cpp
        src/backends/d3d9/system_d3d9.cpp)
    target_link_libraries(cojvr_render_resource_probe_test PRIVATE cojvr_d3d9_hooks)
    target_compile_features(cojvr_render_resource_probe_test PRIVATE cxx_std_20)
    add_test(NAME render_resource_probe COMMAND cojvr_render_resource_probe_test)
    add_test(NAME render_resource_probe_ex COMMAND cojvr_render_resource_probe_test --ex)
    set_tests_properties(render_resource_probe_ex PROPERTIES SKIP_RETURN_CODE 77)
    set_tests_properties(render_resource_probe PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_hud_batch_probe_test tests/hud_batch_probe.cpp)
    target_link_libraries(cojvr_hud_batch_probe_test PRIVATE cojvr_d3d9_hooks)
    target_compile_features(cojvr_hud_batch_probe_test PRIVATE cxx_std_20)
    if(MSVC)
        # Debug retains several large fixed-buffer pass collectors in main.
        target_link_options(cojvr_hud_batch_probe_test PRIVATE /STACK:8388608)
    endif()
    add_test(NAME hud_batch_probe COMMAND cojvr_hud_batch_probe_test)

    add_executable(cojvr_frame_luma_probe_test tests/frame_luma_probe.cpp
        src/backends/d3d9/system_d3d9.cpp)
    target_include_directories(cojvr_frame_luma_probe_test PRIVATE src)
    target_compile_features(cojvr_frame_luma_probe_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_frame_luma_probe_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    add_test(NAME frame_luma_probe COMMAND cojvr_frame_luma_probe_test)
    add_test(NAME frame_luma_probe_ex COMMAND cojvr_frame_luma_probe_test --ex)
    set_tests_properties(frame_luma_probe frame_luma_probe_ex PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_ppfx_resource_observation_test tests/ppfx_resource_observation.cpp)
    target_link_libraries(cojvr_ppfx_resource_observation_test PRIVATE cojvr_coj_ppfx_observation)
    if(MSVC)
        # Debug retains large snapshot return temporaries in this fixture.
        # Reserve enough stack only for the synthetic executable.
        target_link_options(cojvr_ppfx_resource_observation_test PRIVATE /STACK:8388608)
    endif()
    add_test(NAME ppfx_resource_observation COMMAND cojvr_ppfx_resource_observation_test)
    add_executable(cojvr_native_render_transaction_test tests/native_render_transaction.cpp)
    target_include_directories(cojvr_native_render_transaction_test PRIVATE src)
    target_compile_features(cojvr_native_render_transaction_test PRIVATE cxx_std_20)
    add_test(NAME native_render_transaction COMMAND cojvr_native_render_transaction_test)
    add_executable(cojvr_render_work_observation_test tests/render_work_observation.cpp)
    target_include_directories(cojvr_render_work_observation_test PRIVATE src)
    target_compile_features(cojvr_render_work_observation_test PRIVATE cxx_std_20)
    add_test(NAME render_work_observation COMMAND cojvr_render_work_observation_test)
    add_executable(cojvr_independent_resolution_recipe_test tests/independent_resolution_recipe.cpp)
    target_include_directories(cojvr_independent_resolution_recipe_test PRIVATE src)
    target_compile_features(cojvr_independent_resolution_recipe_test PRIVATE cxx_std_20)
    add_test(NAME independent_resolution_recipe COMMAND cojvr_independent_resolution_recipe_test)
    add_executable(cojvr_independent_render_fields_test tests/independent_render_fields.cpp)
    target_include_directories(cojvr_independent_render_fields_test PRIVATE src)
    target_compile_features(cojvr_independent_render_fields_test PRIVATE cxx_std_20)
    add_test(NAME independent_render_fields COMMAND cojvr_independent_render_fields_test)
    add_executable(cojvr_independent_eye_targets_test tests/independent_eye_targets.cpp
        src/backends/d3d9/independent_eye_targets.cpp src/backends/d3d9/system_d3d9.cpp)
    target_include_directories(cojvr_independent_eye_targets_test PRIVATE src)
    target_compile_features(cojvr_independent_eye_targets_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_independent_eye_targets_test PRIVATE
        COJVR_INDEPENDENT_EYE_FAULT_TESTING NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_independent_eye_targets_test PRIVATE d3d9 dxguid user32)
    add_test(NAME independent_eye_targets COMMAND cojvr_independent_eye_targets_test)
    set_tests_properties(independent_eye_targets PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(cojvr_independent_render_scope_test tests/independent_render_scope.cpp
        src/games/call_of_juarez/independent_render_scope.cpp
        src/games/call_of_juarez/native_render_queue_witness.cpp src/backends/d3d9/system_d3d9.cpp)
    target_include_directories(cojvr_independent_render_scope_test PRIVATE src)
    target_compile_features(cojvr_independent_render_scope_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_independent_render_scope_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_independent_render_scope_test PRIVATE cojvr_d3d9_independent_targets
        cojvr_d3d9_hooks d3d9 dxguid user32)
    if(MSVC)
        target_link_options(cojvr_independent_render_scope_test PRIVATE /LARGEADDRESSAWARE)
    endif()
    add_test(NAME independent_render_scope COMMAND cojvr_independent_render_scope_test)
    set_tests_properties(independent_render_scope PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(cojvr_native_render_queue_witness_test tests/native_render_queue_witness.cpp)
    target_include_directories(cojvr_native_render_queue_witness_test PRIVATE src)
    target_compile_features(cojvr_native_render_queue_witness_test PRIVATE cxx_std_20)
    add_test(NAME native_render_queue_witness COMMAND cojvr_native_render_queue_witness_test)
    add_executable(cojvr_source_capture_admission_test tests/source_capture_admission.cpp)
    target_include_directories(cojvr_source_capture_admission_test PRIVATE src)
    target_compile_features(cojvr_source_capture_admission_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_source_capture_admission_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    add_test(NAME source_capture_admission COMMAND cojvr_source_capture_admission_test)
    if(COJVR_ENABLE_OPENVR)
        add_executable(cojvr_fixed_output_authority_test tests/fixed_output_authority.cpp
            src/backends/d3d9/frame_mailbox.cpp)
        target_include_directories(cojvr_fixed_output_authority_test PRIVATE src)
        target_compile_features(cojvr_fixed_output_authority_test PRIVATE cxx_std_20)
        add_test(NAME fixed_output_authority COMMAND cojvr_fixed_output_authority_test)
        add_executable(cojvr_fixed_output_bank_test tests/fixed_output_bank.cpp)
        target_include_directories(cojvr_fixed_output_bank_test PRIVATE src)
        target_compile_features(cojvr_fixed_output_bank_test PRIVATE cxx_std_20)
        target_compile_definitions(cojvr_fixed_output_bank_test PRIVATE
            COJVR_FIXED_OUTPUT_FAULT_TESTING NOMINMAX WIN32_LEAN_AND_MEAN)
        target_link_libraries(cojvr_fixed_output_bank_test PRIVATE d3d11 dxgi dxguid)
        foreach(FIXED_OUTPUT_CASE RANGE 0 19)
            add_test(NAME fixed_output_${FIXED_OUTPUT_CASE} COMMAND cojvr_fixed_output_bank_test ${FIXED_OUTPUT_CASE})
        endforeach()
    endif()
    add_executable(cojvr_ppfx_resource_telemetry_fixture tests/ppfx_resource_telemetry.cpp)
    target_link_libraries(cojvr_ppfx_resource_telemetry_fixture PRIVATE cojvr_coj_ppfx_observation)
    add_test(NAME ppfx_resource_telemetry COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/ppfx_resource_telemetry.py" "$<TARGET_FILE:cojvr_ppfx_resource_telemetry_fixture>"
        "$<TARGET_FILE:cojvr_ppfx_resource_observation_test>")

    add_executable(
        cojvr_d3d9_swapchain_hook_test
        tests/d3d9_swapchain_hook.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_swapchain_hook_test PRIVATE src)
    target_compile_features(cojvr_d3d9_swapchain_hook_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_swapchain_hook_test
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE
    )
    target_link_libraries(cojvr_d3d9_swapchain_hook_test PRIVATE cojvr_d3d9_hooks)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9_swapchain_hook_test
            PRIVATE /W4 /permissive- /EHsc
        )
    endif()
    add_test(NAME d3d9_swapchain_hook COMMAND cojvr_d3d9_swapchain_hook_test)
    set_tests_properties(d3d9_swapchain_hook PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_vr_math_test tests/vr_math.cpp)
    target_link_libraries(cojvr_vr_math_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_vr_math_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_vr_math_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME vr_math COMMAND cojvr_vr_math_test)
    add_executable(cojvr_flat_menu_composition_test tests/flat_menu_composition.cpp)
    target_include_directories(cojvr_flat_menu_composition_test PRIVATE src)
    target_compile_features(cojvr_flat_menu_composition_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_flat_menu_composition_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_flat_menu_composition_test PRIVATE d3d11 d3dcompiler)
    add_test(NAME flat_menu_composition COMMAND cojvr_flat_menu_composition_test)

    add_executable(cojvr_spatial_image_processor_test tests/spatial_image_processor.cpp
        src/backends/openvr/spatial_image_processor.cpp)
    target_link_libraries(cojvr_spatial_image_processor_test PRIVATE cojvr_runtime d3d11 d3dcompiler)
    target_compile_features(cojvr_spatial_image_processor_test PRIVATE cxx_std_20)
    add_test(NAME spatial_image_processor COMMAND cojvr_spatial_image_processor_test)

    add_executable(cojvr_graphics_settings_test tests/graphics_settings.cpp)
    target_link_libraries(cojvr_graphics_settings_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_graphics_settings_test PRIVATE cxx_std_20)
    add_test(NAME graphics_settings COMMAND cojvr_graphics_settings_test)
    add_test(NAME graphics_settings_example COMMAND cojvr_graphics_settings_test "${CMAKE_SOURCE_DIR}/assets/graphics.ini.example")

    add_executable(cojvr_neural_session_test tests/neural_session.cpp)
    add_executable(cojvr_neural_candidate_test tests/neural_candidate.cpp)
    target_link_libraries(cojvr_neural_candidate_test PRIVATE cojvr_neural_lab)
    add_test(NAME neural_candidate_policy COMMAND cojvr_neural_candidate_test)
    if(COJVR_ENABLE_OPENVR)
        add_executable(cojvr_neural_presenter_candidate_test tests/neural_presenter_candidate.cpp)
        target_link_libraries(cojvr_neural_presenter_candidate_test PRIVATE cojvr_openvr_d3d11_backend)
        add_test(NAME neural_presenter_default_off COMMAND cojvr_neural_presenter_candidate_test)
        add_test(NAME neural_deployment COMMAND "${COJVR_POWERSHELL_EXECUTABLE}" -NoProfile -File "${CMAKE_SOURCE_DIR}/tests/neural_deployment.ps1" -SourceDirectory "${CMAKE_SOURCE_DIR}" -BinaryDirectory "${CMAKE_BINARY_DIR}/neural-deployment" -UnstageCompatibility)
        add_executable(cojvr_neural_image_processor_test tests/neural_image_processor.cpp src/backends/openvr/neural_image_processor.cpp)
        target_include_directories(cojvr_neural_image_processor_test PRIVATE src)
        target_compile_features(cojvr_neural_image_processor_test PRIVATE cxx_std_20)
        target_compile_definitions(cojvr_neural_image_processor_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
        target_link_libraries(cojvr_neural_image_processor_test PRIVATE d3d11 d3dcompiler)
        # Hardware image and actual-model sustained probes are explicit opt-ins.
    endif()
    target_link_libraries(cojvr_neural_session_test PRIVATE cojvr_neural_lab)
    add_test(NAME neural_protocol_dependencies COMMAND cojvr_neural_session_test)
    add_executable(cojvr_neural_gpu_roundtrip_test tests/neural_gpu_roundtrip.cpp)
    target_link_libraries(cojvr_neural_gpu_roundtrip_test PRIVATE cojvr_neural_lab d3d11 d3dcompiler)
    # GPU and cross-process cases are explicit lab invocations, not unconditional
    # CTests. No model/runtime download or game presentation dependency follows.

    add_executable(cojvr_dlss_protocol_test tests/dlss_protocol.cpp)
    target_link_libraries(cojvr_dlss_protocol_test PRIVATE cojvr_dlss_client)
    add_test(NAME dlss_protocol COMMAND cojvr_dlss_protocol_test)
    add_executable(cojvr_dlss_interop_test tests/dlss_interop.cpp)
    target_link_libraries(cojvr_dlss_interop_test PRIVATE cojvr_dlss_client)
    add_test(NAME dlss_missing_dependencies COMMAND cojvr_dlss_interop_test)
    add_executable(cojvr_dlss_pair_session_test tests/dlss_pair_session.cpp)
    target_link_libraries(cojvr_dlss_pair_session_test PRIVATE cojvr_dlss_client)
    add_test(NAME dlss_pair_session COMMAND cojvr_dlss_pair_session_test)
    add_executable(cojvr_sampled_depth_capture_test tests/sampled_depth_capture.cpp
        src/backends/d3d9/sampled_depth_capture.cpp src/backends/d3d9/system_d3d9.cpp
        src/backends/openvr/d3d9_shared_texture_bridge.cpp src/backends/openvr/d3d11_sync.cpp)
    target_include_directories(cojvr_sampled_depth_capture_test PRIVATE src)
    target_compile_features(cojvr_sampled_depth_capture_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_sampled_depth_capture_test PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN COJVR_SAMPLED_DEPTH_FAULT_TESTING COJVR_GPU_COPY_FAULT_TESTING)
    target_link_libraries(cojvr_sampled_depth_capture_test PRIVATE cojvr_dlss_client cojvr_d3d9_hooks d3d9 d3d11 dxgi d3dcompiler dxguid)
    add_test(NAME sampled_depth_capture COMMAND cojvr_sampled_depth_capture_test)
    set_tests_properties(sampled_depth_capture PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 45)
    add_executable(cojvr_scene_depth_worker_test tests/scene_depth_worker.cpp
        src/backends/d3d9/sampled_depth_capture.cpp src/backends/d3d9/system_d3d9.cpp
        src/backends/openvr/d3d9_shared_texture_bridge.cpp src/backends/openvr/d3d11_sync.cpp)
    target_link_libraries(cojvr_scene_depth_worker_test PRIVATE cojvr_dlss_client d3d9 d3d11 dxgi d3dcompiler dxguid)
    add_test(NAME scene_depth_worker COMMAND cojvr_scene_depth_worker_test)
    set_tests_properties(scene_depth_worker PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 90)
    add_executable(cojvr_scene_depth_scratch_test tests/scene_depth_scratch.cpp)
    target_link_libraries(cojvr_scene_depth_scratch_test PRIVATE cojvr_dlss_client)
    add_test(NAME scene_depth_scratch COMMAND cojvr_scene_depth_scratch_test)
    add_test(NAME sampled_worker_analysis COMMAND python "${CMAKE_SOURCE_DIR}/tests/sampled_worker_analysis.py")
    add_executable(cojvr_temporal_guides_test tests/temporal_guides.cpp)
    target_link_libraries(cojvr_temporal_guides_test PRIVATE cojvr_dlss_client)
    add_test(NAME temporal_guides COMMAND cojvr_temporal_guides_test)
    add_executable(cojvr_depth_history_mask_test tests/depth_history_mask.cpp)
    target_link_libraries(cojvr_depth_history_mask_test PRIVATE cojvr_dlss_client)
    add_test(NAME depth_history_mask COMMAND cojvr_depth_history_mask_test)
    add_executable(cojvr_depth_mask_history_test tests/depth_mask_history.cpp)
    target_link_libraries(cojvr_depth_mask_history_test PRIVATE cojvr_dlss_client)
    add_test(NAME depth_mask_history COMMAND cojvr_depth_mask_history_test)
    add_executable(cojvr_temporal_reconstruction_test tests/temporal_reconstruction.cpp)
    target_link_libraries(cojvr_temporal_reconstruction_test PRIVATE cojvr_runtime)
    add_test(NAME temporal_reconstruction COMMAND cojvr_temporal_reconstruction_test)
    add_executable(cojvr_hdr_alpha_probe_test tests/hdr_alpha_probe.cpp src/backends/d3d9/system_d3d9.cpp)
    target_link_libraries(cojvr_hdr_alpha_probe_test PRIVATE cojvr_runtime d3d9)
    add_test(NAME hdr_alpha_probe COMMAND cojvr_hdr_alpha_probe_test)
    add_executable(cojvr_hdr_vertex_programs_test tests/hdr_vertex_programs.cpp src/backends/d3d9/system_d3d9.cpp)
    target_link_libraries(cojvr_hdr_vertex_programs_test PRIVATE cojvr_runtime cojvr_d3d9_hooks d3d9 d3dcompiler)
    add_test(NAME hdr_vertex_programs COMMAND python "${CMAKE_SOURCE_DIR}/tests/hdr_vertex_programs.py" $<TARGET_FILE:cojvr_hdr_vertex_programs_test>)
    set_tests_properties(hdr_vertex_programs PROPERTIES SKIP_RETURN_CODE 77)
    set_tests_properties(hdr_alpha_probe PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(
        cojvr_frame_mailbox_test
        tests/frame_mailbox.cpp
        src/backends/d3d9/frame_mailbox.cpp
    )

    target_include_directories(cojvr_frame_mailbox_test PRIVATE src)
    target_compile_features(cojvr_frame_mailbox_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_frame_mailbox_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME frame_mailbox COMMAND cojvr_frame_mailbox_test)

    add_executable(
        cojvr_presentation_cadence_test
        tests/presentation_cadence.cpp
    )
    target_include_directories(cojvr_presentation_cadence_test PRIVATE src)
    target_compile_features(cojvr_presentation_cadence_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_presentation_cadence_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME presentation_cadence COMMAND cojvr_presentation_cadence_test)

    add_executable(cojvr_hmd_frame_pacing_test tests/hmd_frame_pacing.cpp)
    target_include_directories(cojvr_hmd_frame_pacing_test PRIVATE src)
    target_compile_features(cojvr_hmd_frame_pacing_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_hmd_frame_pacing_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    add_test(NAME hmd_frame_pacing COMMAND cojvr_hmd_frame_pacing_test)

    add_executable(cojvr_ui_pointer_ownership_test tests/ui_pointer_ownership.cpp)
    target_link_libraries(cojvr_ui_pointer_ownership_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_ui_pointer_ownership_test PRIVATE src)
    target_compile_features(cojvr_ui_pointer_ownership_test PRIVATE cxx_std_20)
    add_test(NAME ui_pointer_ownership COMMAND cojvr_ui_pointer_ownership_test)

    add_executable(cojvr_ui_cursor_jni_test tests/ui_cursor_jni.cpp src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_ui_cursor_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_ui_cursor_jni_test PRIVATE src)
    target_compile_features(cojvr_ui_cursor_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_ui_cursor_jni_test PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME ui_cursor_jni COMMAND cojvr_ui_cursor_jni_test)
    add_executable(cojvr_gameplay_input_jni_test tests/gameplay_input_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_gameplay_input_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_gameplay_input_jni_test PRIVATE src)
    target_compile_features(cojvr_gameplay_input_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_gameplay_input_jni_test PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME gameplay_input_jni COMMAND cojvr_gameplay_input_jni_test)
    add_executable(cojvr_presentation_bridge_jni_test tests/presentation_bridge_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_presentation_bridge_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_presentation_bridge_jni_test PRIVATE src)
    target_compile_features(cojvr_presentation_bridge_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_presentation_bridge_jni_test PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME presentation_bridge_jni COMMAND cojvr_presentation_bridge_jni_test)
    add_executable(cojvr_whip_tracking_jni_test tests/whip_tracking_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_whip_tracking_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_whip_tracking_jni_test PRIVATE src)
    target_compile_features(cojvr_whip_tracking_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_whip_tracking_jni_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME whip_tracking_jni COMMAND cojvr_whip_tracking_jni_test)
    add_executable(cojvr_hand_finger_eligibility_jni_test tests/hand_finger_eligibility_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_hand_finger_eligibility_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_hand_finger_eligibility_jni_test PRIVATE src)
    target_compile_features(cojvr_hand_finger_eligibility_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_hand_finger_eligibility_jni_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME hand_finger_eligibility_jni COMMAND cojvr_hand_finger_eligibility_jni_test)
    add_executable(cojvr_single_round_reload_jni_test tests/single_round_reload_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_single_round_reload_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_single_round_reload_jni_test PRIVATE src)
    target_compile_features(cojvr_single_round_reload_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_single_round_reload_jni_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    if(MSVC)
        target_compile_options(cojvr_single_round_reload_jni_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME single_round_reload_jni COMMAND cojvr_single_round_reload_jni_test)
    add_executable(cojvr_physical_punch_jni_test tests/physical_punch_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_physical_punch_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_physical_punch_jni_test PRIVATE src)
    target_compile_features(cojvr_physical_punch_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_physical_punch_jni_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME physical_punch_jni COMMAND cojvr_physical_punch_jni_test)

    add_executable(cojvr_native_fx_probe_test tests/native_fx_probe.cpp
        src/games/call_of_juarez/native_fx_probe.cpp)
    target_include_directories(cojvr_native_fx_probe_test PRIVATE src)
    target_compile_features(cojvr_native_fx_probe_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_native_fx_probe_test PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME native_fx_probe COMMAND cojvr_native_fx_probe_test)

    if(TARGET cojvr_d3d9_native_stereo_proxy)
        add_executable(cojvr_flat_ui_delivery_test
            tests/flat_ui_delivery.cpp
            src/games/call_of_juarez/independent_render_scope.cpp
            src/games/call_of_juarez/native_render_queue_witness.cpp
            src/games/call_of_juarez/d3d9ex_legacy_resource_compat.cpp
            src/backends/d3d9/d3d9_stereo_capture.cpp
            src/backends/d3d9/sampled_depth_capture.cpp
            src/backends/d3d9/system_d3d9.cpp)
        target_include_directories(cojvr_flat_ui_delivery_test PRIVATE src)
        target_compile_features(cojvr_flat_ui_delivery_test PRIVATE cxx_std_20)
        target_compile_definitions(cojvr_flat_ui_delivery_test PRIVATE
            NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
        target_link_libraries(cojvr_flat_ui_delivery_test PRIVATE
            cojvr_coj_camera_probe cojvr_diagnostics cojvr_d3d9_hooks
            cojvr_d3d9_independent_targets
            cojvr_openvr_d3d11_backend d3d11 d3dcompiler dxgi dxguid)
        add_test(NAME flat_ui_delivery COMMAND cojvr_flat_ui_delivery_test)
    endif()

    add_executable(cojvr_openvr_state_test tests/openvr_state.cpp)
    target_include_directories(cojvr_openvr_state_test PRIVATE src)
    target_compile_features(cojvr_openvr_state_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_openvr_state_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME openvr_state COMMAND cojvr_openvr_state_test)

    add_executable(
        cojvr_d3d11_sync_test
        tests/d3d11_sync.cpp
        src/backends/openvr/d3d11_sync.cpp
    )
    target_include_directories(cojvr_d3d11_sync_test PRIVATE src)
    target_compile_features(cojvr_d3d11_sync_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d11_sync_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(cojvr_d3d11_sync_test PRIVATE d3d11)
    if(MSVC)
        target_compile_options(cojvr_d3d11_sync_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d11_sync COMMAND cojvr_d3d11_sync_test)

    add_executable(
        cojvr_d3d9_stereo_capture_test
        tests/d3d9_stereo_capture.cpp
        src/backends/d3d9/d3d9_stereo_capture.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_stereo_capture_test PRIVATE src)
    target_compile_features(cojvr_d3d9_stereo_capture_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_stereo_capture_test
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE
    )
    if(MSVC)
        target_compile_options(cojvr_d3d9_stereo_capture_test PRIVATE /W4 /permissive- /EHsc)
        # This fixture retains multiple large HUD/frame values and reset
        # temporaries in one function. MSVC Debug cannot reuse their stack
        # slots; the default 1 MiB stack overflows before the GPU assertions.
        # This applies only to the synthetic executable, never the game DLL.
        target_link_options(cojvr_d3d9_stereo_capture_test PRIVATE /STACK:8388608)
    endif()
    add_test(NAME d3d9_stereo_capture COMMAND cojvr_d3d9_stereo_capture_test)
    set_tests_properties(d3d9_stereo_capture PROPERTIES SKIP_RETURN_CODE 77)

    if(COJVR_ENABLE_OPENVR)
        add_executable(cojvr_openvr_runtime_test tests/openvr_runtime.cpp)
        target_link_libraries(cojvr_openvr_runtime_test PRIVATE cojvr_openvr_runtime openvr_api)
        target_compile_features(cojvr_openvr_runtime_test PRIVATE cxx_std_20)
        if(MSVC)
            target_compile_options(cojvr_openvr_runtime_test PRIVATE /W4 /permissive- /EHsc)
        endif()
        add_test(NAME openvr_runtime COMMAND cojvr_openvr_runtime_test)
    endif()

    add_executable(
        cojvr_d3d9_d3d11_shared_texture_test
        tests/d3d9_d3d11_shared_texture.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_d3d11_shared_texture_test PRIVATE src)
    target_compile_features(cojvr_d3d9_d3d11_shared_texture_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9_d3d11_shared_texture_test
        PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN
    )
    target_link_libraries(cojvr_d3d9_d3d11_shared_texture_test PRIVATE d3d11 dxgi)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9_d3d11_shared_texture_test
            PRIVATE /W4 /permissive- /EHsc
        )
    endif()
    add_test(NAME d3d9_d3d11_shared_texture COMMAND cojvr_d3d9_d3d11_shared_texture_test)
    set_tests_properties(d3d9_d3d11_shared_texture PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(
        cojvr_d3d9ex_gpu_transport_test
        tests/d3d9ex_gpu_transport.cpp
        src/backends/d3d9/d3d9_stereo_capture.cpp
        src/backends/d3d9/system_d3d9.cpp
        src/backends/openvr/d3d11_sync.cpp
        src/backends/openvr/d3d9_shared_texture_bridge.cpp
    )
    target_include_directories(cojvr_d3d9ex_gpu_transport_test PRIVATE src)
    target_compile_features(cojvr_d3d9ex_gpu_transport_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9ex_gpu_transport_test PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN COJVR_GPU_COPY_FAULT_TESTING)
    target_link_libraries(cojvr_d3d9ex_gpu_transport_test PRIVATE d3d11 dxgi)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9ex_gpu_transport_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d9ex_gpu_transport COMMAND cojvr_d3d9ex_gpu_transport_test)
    set_tests_properties(d3d9ex_gpu_transport PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_d3d9_classic_d3d11_shared_texture_test
        tests/d3d9_classic_d3d11_shared_texture.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_classic_d3d11_shared_texture_test PRIVATE src)
    target_compile_features(cojvr_d3d9_classic_d3d11_shared_texture_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_classic_d3d11_shared_texture_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_d3d9_classic_d3d11_shared_texture_test PRIVATE d3d11 dxgi)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9_classic_d3d11_shared_texture_test
            PRIVATE /W4 /permissive- /EHsc
        )
    endif()
    add_test(NAME d3d9_classic_d3d11_shared_texture COMMAND cojvr_d3d9_classic_d3d11_shared_texture_test)
    set_tests_properties(d3d9_classic_d3d11_shared_texture PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_d3d9ex_legacy_resource_contract_test
        tests/d3d9ex_legacy_resource_contract.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9ex_legacy_resource_contract_test PRIVATE src)
    target_compile_features(cojvr_d3d9ex_legacy_resource_contract_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9ex_legacy_resource_contract_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9ex_legacy_resource_contract_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d9ex_legacy_resource_contract COMMAND cojvr_d3d9ex_legacy_resource_contract_test)
    set_tests_properties(d3d9ex_legacy_resource_contract PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_d3d9ex_legacy_resource_compat_test
        tests/d3d9ex_legacy_resource_compat.cpp
        src/games/call_of_juarez/d3d9ex_legacy_resource_compat.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9ex_legacy_resource_compat_test PRIVATE src)
    target_compile_features(cojvr_d3d9ex_legacy_resource_compat_test PRIVATE cxx_std_20)
    target_compile_definitions(
        cojvr_d3d9ex_legacy_resource_compat_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(
        cojvr_d3d9ex_legacy_resource_compat_test PRIVATE cojvr_d3d9_hooks dxguid)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9ex_legacy_resource_compat_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME d3d9ex_legacy_resource_compat COMMAND cojvr_d3d9ex_legacy_resource_compat_test)
    set_tests_properties(d3d9ex_legacy_resource_compat PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME d3d9ex_legacy_resource_compat_quiet COMMAND cojvr_d3d9ex_legacy_resource_compat_test quiet)
    set_tests_properties(d3d9ex_legacy_resource_compat_quiet PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(cojvr_game_shutdown_hook_test
        tests/game_shutdown_hook.cpp
        src/games/call_of_juarez/game_shutdown_hook.cpp
    )
    target_include_directories(cojvr_game_shutdown_hook_test PRIVATE src)
    target_compile_features(cojvr_game_shutdown_hook_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_game_shutdown_hook_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_game_shutdown_hook_test PRIVATE cojvr_build_identity cojvr_d3d9_hooks)
    add_test(NAME game_shutdown_hook COMMAND cojvr_game_shutdown_hook_test)
    if(MSVC)
        target_compile_options(cojvr_game_shutdown_hook_test PRIVATE /W4 /permissive- /EHsc)
    endif()

    add_library(cojvr_game_shutdown_fixture SHARED
        tests/game_shutdown_dll.cpp
        src/games/call_of_juarez/game_shutdown_hook.cpp
    )
    target_include_directories(cojvr_game_shutdown_fixture PRIVATE src)
    target_compile_features(cojvr_game_shutdown_fixture PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_game_shutdown_fixture PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_game_shutdown_fixture PRIVATE cojvr_build_identity cojvr_d3d9_hooks)
    add_executable(cojvr_game_shutdown_host tests/game_shutdown_host.cpp)
    add_test(NAME game_shutdown_dll_lifecycle COMMAND pwsh -NoProfile -File
        "${CMAKE_SOURCE_DIR}/tests/run_game_shutdown_lifecycle.ps1"
        -HostPath "$<TARGET_FILE:cojvr_game_shutdown_host>"
        -FixturePath "$<TARGET_FILE:cojvr_game_shutdown_fixture>"
    )
    set_tests_properties(game_shutdown_dll_lifecycle PROPERTIES TIMEOUT 30)

    add_executable(cojvr_d3d9_classic_readback_d3d11_test
        tests/d3d9_classic_readback_d3d11.cpp
        src/backends/d3d9/classic_readback_bridge.cpp
        src/backends/d3d9/system_d3d9.cpp
    )
    target_include_directories(cojvr_d3d9_classic_readback_d3d11_test PRIVATE src)
    target_compile_features(cojvr_d3d9_classic_readback_d3d11_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_d3d9_classic_readback_d3d11_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(cojvr_d3d9_classic_readback_d3d11_test PRIVATE d3d11 dxgi)
    if(MSVC)
        target_compile_options(
            cojvr_d3d9_classic_readback_d3d11_test
            PRIVATE /W4 /permissive- /EHsc
        )
    endif()
    add_test(NAME d3d9_classic_readback_d3d11 COMMAND cojvr_d3d9_classic_readback_d3d11_test)
    set_tests_properties(d3d9_classic_readback_d3d11 PROPERTIES SKIP_RETURN_CODE 77)
endif()

# Isolated exact-game duel input checks; no game or VR runtime is started.
if(COJVR_BUILD_TESTS)
    add_executable(cojvr_two_hand_grip_test tests/two_hand_grip.cpp)
    target_link_libraries(cojvr_two_hand_grip_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_two_hand_grip_test PRIVATE cxx_std_20)
    add_test(NAME two_hand_grip COMMAND cojvr_two_hand_grip_test)
    add_executable(cojvr_long_gun_grip_test tests/long_gun_grip.cpp
        src/games/call_of_juarez/body_adapter.cpp)
    target_link_libraries(cojvr_long_gun_grip_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_long_gun_grip_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_long_gun_grip_test PRIVATE /W4 /permissive- /EHsc /utf-8)
    endif()
    add_test(NAME long_gun_grip COMMAND cojvr_long_gun_grip_test)
    add_executable(cojvr_long_gun_grip_jni_test tests/long_gun_grip_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp
        src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp
        src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_long_gun_grip_jni_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_long_gun_grip_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_long_gun_grip_jni_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        target_compile_options(cojvr_long_gun_grip_jni_test PRIVATE /W4 /permissive- /EHsc /utf-8)
    endif()
    add_test(NAME long_gun_grip_jni COMMAND cojvr_long_gun_grip_jni_test)
    add_test(NAME long_gun_grip_replace_commit COMMAND cojvr_long_gun_grip_jni_test commit)
    add_test(NAME long_gun_grip_replace_ray COMMAND cojvr_long_gun_grip_jni_test replace)
    add_test(NAME long_gun_grip_replace_between_frames COMMAND cojvr_long_gun_grip_jni_test cross-frame)
    add_test(NAME long_gun_grip_root_holder COMMAND cojvr_long_gun_grip_jni_test root-holder)
    add_test(NAME scoped_rifle_grip COMMAND cojvr_long_gun_grip_jni_test normal scoped)
    add_test(NAME scoped_rifle_grip_alternate COMMAND cojvr_long_gun_grip_jni_test normal scoped alternate)
    add_test(NAME scoped_rifle_grip_replace COMMAND cojvr_long_gun_grip_jni_test cross-frame scoped)
    add_test(NAME scoped_rifle_grip_restore COMMAND cojvr_long_gun_grip_jni_test commit scoped alternate)
    add_executable(cojvr_scoped_rifle_fire_test tests/scoped_rifle_fire.cpp)
    target_link_libraries(cojvr_scoped_rifle_fire_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_scoped_rifle_fire_test PRIVATE cxx_std_20)
    add_test(NAME scoped_rifle_fire COMMAND cojvr_scoped_rifle_fire_test)
    add_executable(cojvr_long_gun_observer_test tests/long_gun_observer.cpp)
    target_link_libraries(cojvr_long_gun_observer_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_long_gun_observer_test PRIVATE cxx_std_20)
    add_test(NAME long_gun_observer COMMAND cojvr_long_gun_observer_test)

    add_executable(cojvr_stationary_weapon_test tests/stationary_weapon.cpp)
    target_link_libraries(cojvr_stationary_weapon_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_stationary_weapon_test PRIVATE cxx_std_20)
    add_test(NAME stationary_weapon COMMAND cojvr_stationary_weapon_test)

    add_executable(cojvr_mounted_motion_observer_test tests/mounted_motion_observer.cpp)
    target_link_libraries(cojvr_mounted_motion_observer_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_mounted_motion_observer_test PRIVATE cxx_std_20)
    add_test(NAME mounted_motion_observer COMMAND cojvr_mounted_motion_observer_test)

    add_executable(cojvr_winchester_reload_observer_test tests/winchester_reload_observer.cpp)
    target_link_libraries(cojvr_winchester_reload_observer_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_winchester_reload_observer_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_winchester_reload_observer_test PRIVATE /W4 /permissive- /EHsc /utf-8)
    endif()
    add_test(NAME winchester_reload_observer COMMAND cojvr_winchester_reload_observer_test)

    add_executable(cojvr_winchester_reload_probe_test tests/winchester_reload_probe.cpp)
    target_include_directories(cojvr_winchester_reload_probe_test PRIVATE src)
    target_compile_features(cojvr_winchester_reload_probe_test PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(cojvr_winchester_reload_probe_test PRIVATE /W4 /permissive- /EHsc /utf-8)
    endif()
    add_test(NAME winchester_reload_probe COMMAND cojvr_winchester_reload_probe_test)

    add_executable(cojvr_virtual_holster_test tests/virtual_holster.cpp)
    target_link_libraries(cojvr_virtual_holster_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_virtual_holster_test PRIVATE cxx_std_20)
    add_test(NAME virtual_holster COMMAND cojvr_virtual_holster_test)
    add_executable(cojvr_holster_guides_test tests/holster_guides.cpp)
    target_link_libraries(cojvr_holster_guides_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_holster_guides_test PRIVATE cxx_std_20)
    add_test(NAME holster_guides COMMAND cojvr_holster_guides_test)
    add_executable(cojvr_ammunition_pickup_guide_test tests/ammunition_pickup_guide.cpp)
    target_link_libraries(cojvr_ammunition_pickup_guide_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_ammunition_pickup_guide_test PRIVATE cxx_std_20)
    add_test(NAME ammunition_pickup_guide COMMAND cojvr_ammunition_pickup_guide_test)
    add_executable(cojvr_bow_string_guide_test tests/bow_string_guide.cpp)
    target_link_libraries(cojvr_bow_string_guide_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_bow_string_guide_test PRIVATE cxx_std_20)
    add_test(NAME bow_string_guide COMMAND cojvr_bow_string_guide_test)
    add_executable(cojvr_loading_mouth_guide_test tests/loading_mouth_guide.cpp)
    target_link_libraries(cojvr_loading_mouth_guide_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_loading_mouth_guide_test PRIVATE cxx_std_20)
    add_test(NAME loading_mouth_guide COMMAND cojvr_loading_mouth_guide_test)
    add_executable(cojvr_duel_tutorial_test tests/duel_tutorial.cpp)
    target_link_libraries(cojvr_duel_tutorial_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_duel_tutorial_test PRIVATE cxx_std_20)
    add_test(NAME duel_tutorial COMMAND cojvr_duel_tutorial_test)
    add_executable(cojvr_action_prompts_test tests/action_prompts.cpp)
    target_link_libraries(cojvr_action_prompts_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_action_prompts_test PRIVATE cxx_std_20)
    add_test(NAME action_prompts COMMAND cojvr_action_prompts_test)
    add_executable(cojvr_action_prompt_source_test tests/action_prompt_source.cpp)
    target_link_libraries(cojvr_action_prompt_source_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_action_prompt_source_test PRIVATE cxx_std_20)
    add_test(NAME action_prompt_source COMMAND cojvr_action_prompt_source_test)
    add_executable(cojvr_reload_context_hints_test tests/reload_context_hints.cpp)
    target_link_libraries(cojvr_reload_context_hints_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_reload_context_hints_test PRIVATE cxx_std_20)
    if(MSVC)
        # Debug keeps large stereo HUD snapshots and their return temporaries on the stack.
        target_link_options(cojvr_reload_context_hints_test PRIVATE /STACK:8388608)
    endif()
    add_test(NAME reload_context_hints COMMAND cojvr_reload_context_hints_test)

    add_executable(cojvr_body_haptics_test tests/body_haptics.cpp)
    target_link_libraries(cojvr_body_haptics_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_body_haptics_test PRIVATE cxx_std_20)
    add_test(NAME body_haptics COMMAND cojvr_body_haptics_test)

    add_executable(cojvr_bow_draw_test tests/bow_draw.cpp)
    target_link_libraries(cojvr_bow_draw_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_bow_draw_test PRIVATE cxx_std_20)
    add_test(NAME bow_draw COMMAND cojvr_bow_draw_test)

    add_executable(cojvr_bow_draw_input_test tests/bow_draw_input.cpp)
    target_link_libraries(cojvr_bow_draw_input_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_bow_draw_input_test PRIVATE cxx_std_20)
    add_test(NAME bow_draw_input COMMAND cojvr_bow_draw_input_test)

    add_executable(cojvr_bow_draw_native_test tests/bow_draw_native.cpp)
    target_link_libraries(cojvr_bow_draw_native_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_bow_draw_native_test PRIVATE cxx_std_20)
    add_test(NAME bow_draw_native COMMAND cojvr_bow_draw_native_test)

    add_executable(cojvr_bow_draw_haptics_test tests/bow_draw_haptics.cpp)
    target_link_libraries(cojvr_bow_draw_haptics_test PRIVATE cojvr_runtime)
    target_compile_features(cojvr_bow_draw_haptics_test PRIVATE cxx_std_20)
    add_test(NAME bow_draw_haptics COMMAND cojvr_bow_draw_haptics_test)

    add_executable(cojvr_bow_aim_test tests/bow_aim.cpp
        src/games/call_of_juarez/body_adapter.cpp
        src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp
        src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_bow_aim_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_bow_aim_test PRIVATE src)
    target_compile_features(cojvr_bow_aim_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_bow_aim_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    if(MSVC)
        target_compile_options(cojvr_bow_aim_test PRIVATE /W4 /permissive- /EHsc)
    endif()
    add_test(NAME bow_aim COMMAND cojvr_bow_aim_test)
    add_test(NAME bible_tracked_pose COMMAND cojvr_bow_aim_test --bible)
    add_executable(cojvr_duel_input_test tests/duel_input.cpp)
    target_include_directories(cojvr_duel_input_test PRIVATE src)
    target_compile_features(cojvr_duel_input_test PRIVATE cxx_std_20)
    add_test(NAME duel_input COMMAND cojvr_duel_input_test)
    add_executable(cojvr_duel_input_jni_test tests/duel_input_jni.cpp
        src/games/call_of_juarez/body_adapter.cpp src/games/call_of_juarez/hud_text_reader.cpp
        src/games/call_of_juarez/gameplay_ui_reader.cpp src/games/call_of_juarez/focus_zoom.cpp
        src/games/call_of_juarez/motion_reload_owner.cpp)
    target_link_libraries(cojvr_duel_input_jni_test PRIVATE cojvr_runtime)
    target_include_directories(cojvr_duel_input_jni_test PRIVATE src)
    target_compile_features(cojvr_duel_input_jni_test PRIVATE cxx_std_20)
    target_compile_definitions(cojvr_duel_input_jni_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_test(NAME duel_input_jni COMMAND cojvr_duel_input_jni_test)
    add_test(NAME duel_input_native COMMAND "${COJVR_PYTHON_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/duel_input_native.py"
        --mapping-executable "$<TARGET_FILE:cojvr_duel_input_test>")
    add_test(NAME mounted_native_gait COMMAND "${COJVR_PYTHON_EXECUTABLE}" -B
        "${CMAKE_SOURCE_DIR}/tests/mounted_native_gait.py")
endif()
