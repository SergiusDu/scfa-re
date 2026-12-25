# Added in our engine implementation (issue #255, milestone "Linux client"): the game client on
# Linux.
#
# Included by cmake/programs/posix.cmake when SCFA_POSIX_CLIENT is ON (default OFF while the client
# doesn't build yet; the headless and server targets are unchanged either way):
#
#   cmake --preset linux-clang-x64-release-plain -DSCFA_POSIX_CLIENT=ON
#   cmake --build --preset linux-clang-x64-release-plain --target scfa_client_objs -- -k 0
#
# The client's translation units are scfa_engine's sources that scfa_sim leaves out
# (src/sim_sources.cmake: _scfa_client_only_patterns and not _scfa_sim_patterns), compiled with
# scfa_sim's settings, minus the Windows-only render backends: Direct3D 9/10/11/12, DXGI and
# Effects 11. Vulkan is the only renderer on Linux.
#
# On Android (the android-*-release presets, configured on a Linux or macOS host) scfa_client is a
# shared library, libscfa_client.so, which an app's SDL activity loads and starts
# (src/platform/posix/ClientMainPosix.cpp). DXC and FFmpeg are cross-built from their sources there,
# and the Lua archive's packer is built for the host (cmake/assets/lua-archive.cmake).

include("${PROJECT_SOURCE_DIR}/cmake/engine/objects/client.cmake")
scfa_add_client_objects()

# Its tests (pictures, the glass behind panels), built from the two sources they cover; the Linux client job runs them
# through scfa_tests and ctest, the only CI job that does.
add_executable(scfa_ui_art_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/ui/UiArtTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiArt.cpp" "${PROJECT_SOURCE_DIR}/src/moho/ui/UiArtSvg.cpp")
target_include_directories(scfa_ui_art_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_options(scfa_ui_art_tests PRIVATE "SHELL:-include platform/PlatformDefines.h")
target_link_libraries(scfa_ui_art_tests PRIVATE scfa_lunasvg scfa_zlib gtest_main)
add_test(NAME ui_art COMMAND scfa_ui_art_tests)
# The coarser triangle lists (moho/mesh/MeshAutoLod.h), from the two sources they cover.
add_executable(scfa_mesh_auto_lod_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/mesh/MeshAutoLodTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/mesh/MeshAutoLod.cpp" "${PROJECT_SOURCE_DIR}/src/moho/mesh/MeshBatchKey.cpp")
target_include_directories(scfa_mesh_auto_lod_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_options(scfa_mesh_auto_lod_tests PRIVATE "SHELL:-include platform/PlatformDefines.h")
target_link_libraries(scfa_mesh_auto_lod_tests PRIVATE scfa_meshoptimizer gtest_main)
add_test(NAME mesh_auto_lod COMMAND scfa_mesh_auto_lod_tests)
# The mesh.fx patch for the bone palette texture (moho/mesh/MeshBoneEffectPatch.h): pure text.
add_executable(scfa_mesh_bone_patch_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/mesh/MeshBoneEffectPatchTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/mesh/MeshBoneEffectPatch.cpp")
target_include_directories(scfa_mesh_bone_patch_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_options(scfa_mesh_bone_patch_tests PRIVATE "SHELL:-include platform/PlatformDefines.h")
target_link_libraries(scfa_mesh_bone_patch_tests PRIVATE gtest_main)
add_test(NAME mesh_bone_patch COMMAND scfa_mesh_bone_patch_tests)
# The geometry debug view's panel text (moho/render/GeometryDebug.h): pure text.
add_executable(scfa_geometry_debug_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/render/GeometryDebugTextTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/render/GeometryDebugText.cpp")
target_include_directories(scfa_geometry_debug_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_options(scfa_geometry_debug_tests PRIVATE "SHELL:-include platform/PlatformDefines.h")
target_link_libraries(scfa_geometry_debug_tests PRIVATE gtest_main)
add_test(NAME geometry_debug_text COMMAND scfa_geometry_debug_tests)
# The interface's vector shapes (moho/ui/UiShape.h): their arithmetic alone, as the GPU repeats it; when the busy
# spinner shows (moho/ui/UiBusy.h); which units show bars (moho/ui/UnitBars.h); and the list of interface images
# prefetched while a game loads (moho/render/textures/UiTexturePrefetch.h); the range rings' grid
# (moho/render/RangeField.h); and the draw passes' kept blocks (moho/ui/UiKeptBlocks.h).
add_executable(scfa_ui_shape_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/ui/UiShapeTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiShape.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiVecPackTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiVecPack.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiRasterCacheTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiVecSvg.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiVecSvgTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiVecLuaPictures.cpp" "${PROJECT_SOURCE_DIR}/src/moho/ui/UiVecRaster.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiRasterCache.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiBusyTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiBusy.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiTexturePrefetchTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/render/textures/UiTexturePrefetchList.cpp"
  "${PROJECT_SOURCE_DIR}/tests/ui/UnitBarsTests.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/RangeFieldTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/render/RangeField.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiKeptBlocksTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiKeptBlocks.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiQuietFramesTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiQuietFrames.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiFrameListTests.cpp")
target_include_directories(scfa_ui_shape_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_options(scfa_ui_shape_tests PRIVATE "SHELL:-include platform/PlatformDefines.h")
target_link_libraries(scfa_ui_shape_tests PRIVATE gtest_main)
add_test(NAME ui_shape COMMAND scfa_ui_shape_tests)
# The tables Lua passes to Bitmap:SetShapes and Control:Transition, the transitions' easing curves, and when a set of
# a layout value changes nothing (moho/ui/UiLazyVar.h), read with the Lua VM from scfa_sim.
add_executable(scfa_ui_lua_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/ui/UiTransitionTests.cpp"
  "${PROJECT_SOURCE_DIR}/tests/ui/UiShapeLuaTests.cpp" "${PROJECT_SOURCE_DIR}/src/moho/ui/UiTransitionSpec.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiShapeLua.cpp" "${PROJECT_SOURCE_DIR}/tests/ui/UiLazyVarTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/moho/ui/UiLazyVar.cpp")
target_link_libraries(scfa_ui_lua_tests PRIVATE scfa_sim gtest_main)
add_test(NAME ui_lua COMMAND scfa_ui_lua_tests)

# BC1 to BC3 decoded on the CPU for a Vulkan device without BC textures (BlockCompression.cpp), as Windows
# runs it in scfa_image_codec_tests: the decode alone, on the DXGI format numbers of DirectX-Headers.
add_executable(scfa_block_compression_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/image_codec/BlockCompressionTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/scfa/gal/backends/common/BlockCompression.cpp")
target_include_directories(scfa_block_compression_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")
target_link_libraries(scfa_block_compression_tests PRIVATE gtest_main)
add_test(NAME block_compression COMMAND scfa_block_compression_tests)

# What a failed call a Vulkan frame stands on leads to (VulkanFrameFailure.h), as Windows runs it
# (tests/vulkan): header-only, on the Vulkan headers alone.
add_executable(scfa_vulkan_frame_failure_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/vulkan/FrameFailureTests.cpp")
target_include_directories(scfa_vulkan_frame_failure_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include")
target_link_libraries(scfa_vulkan_frame_failure_tests PRIVATE gtest_main)
add_test(NAME vulkan_frame_failure COMMAND scfa_vulkan_frame_failure_tests)

# Which window sizes a profile may hold (src/moho/app/WindowSize.h), as Windows runs it (tests/app): header-only.
add_executable(scfa_display_rule_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/app/WindowSizeTests.cpp")
target_include_directories(scfa_display_rule_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_display_rule_tests PRIVATE gtest_main)
set_target_properties(scfa_display_rule_tests PROPERTIES FOLDER "Tests/Shell")
add_test(NAME display_rules COMMAND scfa_display_rule_tests)
set_tests_properties(display_rules PROPERTIES LABELS "Shell")

# The mouse buttons each queued SDL event carries (src/platform/sdl/MouseButtonState.h), as Windows runs it
# (tests/shell): header-only, no window.
add_executable(scfa_mouse_button_state_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/shell/MouseButtonStateTests.cpp")
target_include_directories(scfa_mouse_button_state_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_mouse_button_state_tests PRIVATE SDL3::Headers gtest_main)
set_target_properties(scfa_mouse_button_state_tests PROPERTIES FOLDER "Tests/Shell")
add_test(NAME mouse_button_state COMMAND scfa_mouse_button_state_tests)
set_tests_properties(mouse_button_state PROPERTIES LABELS "Shell")

# What the Vulkan backend checks against a device's limits (VulkanLimits.h), as Windows runs it
# (tests/vulkan): header-only, on the Vulkan headers alone.
add_executable(scfa_vulkan_limits_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/vulkan/LimitsTests.cpp")
target_include_directories(scfa_vulkan_limits_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include")
target_link_libraries(scfa_vulkan_limits_tests PRIVATE gtest_main)
add_test(NAME vulkan_limits COMMAND scfa_vulkan_limits_tests)

# How the Vulkan backend's passes begin (VulkanPassClear.h, VulkanAttachmentBarrier.h), as Windows runs it (tests/vulkan):
# header-only, on the Vulkan headers alone.
add_executable(scfa_vulkan_attachment_tests EXCLUDE_FROM_ALL
  "${PROJECT_SOURCE_DIR}/tests/vulkan/AttachmentBarrierTests.cpp" "${PROJECT_SOURCE_DIR}/tests/vulkan/PassClearTests.cpp"
  "${PROJECT_SOURCE_DIR}/tests/vulkan/WorkOrderTests.cpp")
target_include_directories(scfa_vulkan_attachment_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include")
target_link_libraries(scfa_vulkan_attachment_tests PRIVATE gtest_main)
add_test(NAME vulkan_attachment_barriers COMMAND scfa_vulkan_attachment_tests)

include("${PROJECT_SOURCE_DIR}/cmake/programs/client.cmake")
scfa_add_client()

if(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID) # glibc's symbol versions
  add_executable(scfa_glibc_hypot_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/linux/GlibcHypotTests.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/posix/GlibcHypot.cpp")
  target_include_directories(scfa_glibc_hypot_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_glibc_hypot_tests PRIVATE gtest_main)
  add_test(NAME glibc_hypot COMMAND scfa_glibc_hypot_tests)
endif()
# The interface's 32-bit picture atlas (moho/render/d3d/CD3DTextureBatcher.cpp, ren_UiRgbaAtlas), linked as the client is,
# with no device: its pixels and UV rectangles on the CPU.
add_executable(scfa_ui_atlas_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/ui/UiRgbaAtlasTests.cpp")
include("${PROJECT_SOURCE_DIR}/src/headless/sources.cmake")
foreach(_src IN LISTS SCFA_HEADLESS_SOURCES)
  if(NOT _src STREQUAL "headless/HeadlessEntry.cpp")
    target_sources(scfa_ui_atlas_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/${_src}")
  endif()
endforeach()
target_link_libraries(scfa_ui_atlas_tests PRIVATE scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging
  scfa_directxtex_linux gtest_main)
add_test(NAME ui_atlas COMMAND scfa_ui_atlas_tests)

# The interface's clipping of quads, glyphs and lines to a scrolled list (moho/render/d3d/PrimClip.h), header only.
add_executable(scfa_prim_clip_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/render/PrimClipTests.cpp")
target_link_libraries(scfa_prim_clip_tests PRIVATE scfa_sim gtest_main)
add_test(NAME prim_clip COMMAND scfa_prim_clip_tests)

# Whether the POSIX SetFocus raises a window and records it (src/platform/sdl/SetFocusRaise.h, issue #594): the Win32
# shim's window calls, no window.
add_executable(scfa_set_focus_raise_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/shell/SetFocusRaiseTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/platform/posix/Win32WindowPosix.cpp")
target_link_libraries(scfa_set_focus_raise_tests PRIVATE scfa_sim gtest_main)
set_target_properties(scfa_set_focus_raise_tests PROPERTIES FOLDER "Tests/Shell")
add_test(NAME set_focus_raise COMMAND scfa_set_focus_raise_tests)
set_tests_properties(set_focus_raise PROPERTIES LABELS "Shell")

# A unit's command queue as the UI reads it while a game server releases commands (tests/sim, as Windows runs it):
# the client's own objects, so CI's Linux job runs it. The headless sources and their replay entry stay out.
add_executable(scfa_user_command_queue_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/sim/UserCommandQueueTests.cpp")
target_include_directories(scfa_user_command_queue_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_user_command_queue_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
add_test(NAME user_command_queue COMMAND scfa_user_command_queue_tests)
# Where a building may be placed over another unit (tests/sim, as Windows runs it): the client's own objects, so CI's
# Linux job runs it.
add_executable(scfa_build_placement_tests EXCLUDE_FROM_ALL
  "${PROJECT_SOURCE_DIR}/tests/sim/BuildPlacementTests.cpp"
  "${PROJECT_SOURCE_DIR}/tests/sim/BuildSnapTests.cpp")
target_include_directories(scfa_build_placement_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_build_placement_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
set_target_properties(scfa_build_placement_tests PROPERTIES FOLDER "Tests/Sim")
add_test(NAME build_placement COMMAND scfa_build_placement_tests)
set_tests_properties(build_placement PROPERTIES LABELS "Sim")
# Allied intel range-ring profile classification and unit-mode filtering (moho/render/RangeRenderer.h).
add_executable(scfa_allied_range_filter_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/render/AlliedRangeFilterTests.cpp")
target_include_directories(scfa_allied_range_filter_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_allied_range_filter_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
add_test(NAME allied_range_filter COMMAND scfa_allied_range_filter_tests)
# Script sound handles whose cue has finished (tests/audio, as Windows runs it in scfa_audio_tests): the
# client's sound manager, so CI's Linux job runs it.
add_executable(scfa_script_sound_reap_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/audio/ScriptSoundReapTests.cpp")
target_include_directories(scfa_script_sound_reap_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_script_sound_reap_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
set_target_properties(scfa_script_sound_reap_tests PROPERTIES FOLDER "Tests/Audio")
add_test(NAME script_sound_reap COMMAND scfa_script_sound_reap_tests)
set_tests_properties(script_sound_reap PROPERTIES LABELS "Audio")
# The Options > Video feature registry as the client registers it (tests/render, as Windows runs it), so CI's Linux job
# checks every feature's states, defaults and presets.
add_executable(scfa_visual_preset_registry_tests EXCLUDE_FROM_ALL
  "${PROJECT_SOURCE_DIR}/tests/render/VisualPresetRegistryTests.cpp")
target_include_directories(scfa_visual_preset_registry_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_visual_preset_registry_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
set_target_properties(scfa_visual_preset_registry_tests PROPERTIES FOLDER "Tests/Render")
add_test(NAME visual_preset_registry COMMAND scfa_visual_preset_registry_tests)
set_tests_properties(visual_preset_registry PROPERTIES LABELS "Render")
# The wave simulation's patch of the detailed water on the shipped water_hd.fx (tests/water, as Windows runs it):
# the client's water objects, so CI's Linux job runs it.
add_executable(scfa_water_detail_patch_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/water/WaterDetailPatchTests.cpp")
target_include_directories(scfa_water_detail_patch_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(scfa_water_detail_patch_tests PRIVATE
  SCFA_WATER_HD_FX="${PROJECT_SOURCE_DIR}/data/scfa/effects/water_hd.fx")
target_link_libraries(scfa_water_detail_patch_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
set_target_properties(scfa_water_detail_patch_tests PROPERTIES FOLDER "Tests/Render")
add_test(NAME water_detail_patch COMMAND scfa_water_detail_patch_tests)
set_tests_properties(water_detail_patch PROPERTIES LABELS "Render")
# The body tracker and the hull wake weighting of the wave simulation (src/moho/terrain/water/HullDisplacement.h):
# pure C++, so CI's Linux job runs it as Windows does.
add_executable(scfa_water_body_tracker_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/water/WaterBodyTrackerTests.cpp")
target_include_directories(scfa_water_body_tracker_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_features(scfa_water_body_tracker_tests PRIVATE cxx_std_20)
target_link_libraries(scfa_water_body_tracker_tests PRIVATE gtest_main)
set_target_properties(scfa_water_body_tracker_tests PROPERTIES FOLDER "Tests/Render")
add_test(NAME water_body_tracker COMMAND scfa_water_body_tracker_tests)
set_tests_properties(water_body_tracker PROPERTIES LABELS "Render")
# What a Vulkan swap chain is made with on a surface (VulkanSwapChain.h), as Windows runs it (tests/vulkan):
# header-only, on the Vulkan headers alone.
add_executable(scfa_vulkan_swapchain_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/vulkan/SwapChainTests.cpp")
target_include_directories(scfa_vulkan_swapchain_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include")
target_link_libraries(scfa_vulkan_swapchain_tests PRIVATE gtest_main)
add_test(NAME vulkan_swap_chain COMMAND scfa_vulkan_swapchain_tests)

# What stands in for Vulkan 1.3 on an older device (Vulkan11.h), which Android takes (tests/vulkan): Vulkan11.cpp over
# a table of noting functions, with the Win32 stand-ins VulkanLoader.h includes and the DXGI numbers VulkanCore.h does.
add_executable(scfa_vulkan_11_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/vulkan/Vulkan11Tests.cpp"
  "${PROJECT_SOURCE_DIR}/src/scfa/gal/backends/vulkan/Vulkan11.cpp")
target_include_directories(scfa_vulkan_11_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  "${PROJECT_SOURCE_DIR}/src/platform/posix/win32" "${PROJECT_BINARY_DIR}/win32-alias"
  "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")
target_link_libraries(scfa_vulkan_11_tests PRIVATE gtest_main)
add_test(NAME vulkan_11 COMMAND scfa_vulkan_11_tests)

# Vulkan's memory allocator (VulkanMemoryAllocator.cpp), as Windows runs it (tests/vulkan): over functions of the test's
# own, no driver.
add_executable(scfa_vulkan_allocator_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/vulkan/MemoryAllocatorTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/scfa/gal/backends/vulkan/VulkanMemoryAllocator.cpp")
target_include_directories(scfa_vulkan_allocator_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  "${PROJECT_SOURCE_DIR}/src/platform/posix/win32" "${PROJECT_BINARY_DIR}/win32-alias"
  "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")
target_link_libraries(scfa_vulkan_allocator_tests PRIVATE gtest_main)
add_test(NAME vulkan_allocator COMMAND scfa_vulkan_allocator_tests)

# A developer window takes its owner only when shown (src/platform/sdl/ToolWindow.cpp, issue #593); it makes real
# windows, so it skips where the window system can't start.
add_executable(scfa_tool_window_owner_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/shell/ToolWindowOwnerTests.cpp")
target_include_directories(scfa_tool_window_owner_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(scfa_tool_window_owner_tests PRIVATE
  scfa_sim scfa_client_objs scfa_client_dxc scfa_client_imaging scfa_directxtex_linux gtest_main)
set_target_properties(scfa_tool_window_owner_tests PROPERTIES FOLDER "Tests/Shell")
add_test(NAME tool_window_owner COMMAND scfa_tool_window_owner_tests)
set_tests_properties(tool_window_owner PROPERTIES LABELS "Shell")

if(SCFA_PLATFORM_MACOS) # MoltenVK comes with the client
  # The engine and SDL load the same Vulkan library, wherever the client is started (tests/vulkan). Only the start of
  # the window layer, the loader and what these two call, so that a workflow builds it in minutes. What they name of the
  # renderer the linker drops, as no code of this program reaches it.
  set(_scfa_library_sources platform/posix/FpEnvPosix.cpp platform/posix/SystemPosix.cpp platform/posix/Win32Shim.cpp
    platform/posix/Win32WindowPosix.cpp platform/posix/WindowSdlPosix.cpp platform/sdl/TestInput.cpp
    platform/sdl/TouchSdl.cpp platform/sdl/WindowSdl.cpp scfa/core/containers/String.cpp scfa/core/utils/Global.cpp
    scfa/core/utils/Logging.cpp scfa/gal/backends/vulkan/Vulkan11.cpp scfa/gal/backends/vulkan/VulkanLoader.cpp
    legacy/containers/SlabAllocator.cpp legacy/containers/String.cpp)
  list(TRANSFORM _scfa_library_sources PREPEND "${PROJECT_SOURCE_DIR}/src/")
  add_executable(scfa_vulkan_library_tests EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/vulkan/LibraryTests.cpp"
    ${_scfa_library_sources})
  target_include_directories(scfa_vulkan_library_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
    "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")
  target_compile_options(scfa_vulkan_library_tests PRIVATE -Wno-nonportable-include-path)
  target_link_libraries(scfa_vulkan_library_tests PRIVATE scfa_sim_settings SDL3::SDL3-static gtest_main)
  add_dependencies(scfa_vulkan_library_tests scfa_moltenvk)
  set_target_properties(scfa_vulkan_library_tests PROPERTIES FOLDER "Tests/Vulkan")
  add_test(NAME vulkan_library COMMAND scfa_vulkan_library_tests)
  # macOS takes a library of the same name from there first, such as a Vulkan SDK's.
  set_tests_properties(vulkan_library PROPERTIES
    LABELS "Vulkan" ENVIRONMENT_MODIFICATION "DYLD_LIBRARY_PATH=unset:")
  # The same with one that only this variable leads to: the file that the build copies from.
  get_target_property(_scfa_moltenvk_folder scfa_moltenvk SCFA_FROM)
  cmake_path(GET _scfa_moltenvk_folder PARENT_PATH _scfa_moltenvk_folder)
  add_test(NAME vulkan_library_of_the_variable
    COMMAND scfa_vulkan_library_tests "--gtest_filter=*OneOfTheVariableOfMacosDoesNotPartThem*")
  set_tests_properties(vulkan_library_of_the_variable PROPERTIES
    LABELS "Vulkan" ENVIRONMENT "DYLD_LIBRARY_PATH=${_scfa_moltenvk_folder}")
endif()
