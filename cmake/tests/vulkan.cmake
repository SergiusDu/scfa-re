# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the Vulkan backend: one row for each program, read on every system. cmake/base/marks/test.cmake says
# what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(vulkan_limits LABEL Vulkan ENGINE none
  BREAKS "the Vulkan renderer asks a device for more than it can do, and crashes"
  SOURCES tests/vulkan/LimitsTests.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY client)

scfa_test(vulkan_allocator LABEL Vulkan ENGINE none
  BREAKS "the Vulkan renderer's memory overlaps, leaks or runs out too early"
  SOURCES tests/vulkan/MemoryAllocatorTests.cpp src/scfa/gal/backends/vulkan/VulkanMemoryAllocator.cpp
    src/scfa/core/memory/MemoryRefusal.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include" "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx"
  ONLY client
  ON others INCLUDES src/platform/posix/win32 BECAUSE
    "the shared code includes <windows.h>, which has a stand-in there")

scfa_test(vulkan_11 LABEL Vulkan ENGINE none
  BREAKS "the game does not start on a device with an older Vulkan, such as many phones"
  SOURCES tests/vulkan/Vulkan11Tests.cpp src/scfa/gal/backends/vulkan/Vulkan11.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include" "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx"
  ONLY client
  ON others INCLUDES src/platform/posix/win32 BECAUSE
    "the shared code includes <windows.h>, which has a stand-in there")

scfa_test(vulkan_frame_failure LABEL Vulkan ENGINE none
  BREAKS "one failed call of a frame ends the game where it could go on"
  SOURCES tests/vulkan/FrameFailureTests.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY client)

scfa_test(vulkan_attachment_barriers PROGRAM scfa_vulkan_attachment_tests LABEL Vulkan ENGINE none
  BREAKS "a Vulkan pass begins with what was left of another one, seen as flickering"
  SOURCES tests/vulkan/AttachmentBarrierTests.cpp tests/vulkan/PassClearTests.cpp tests/vulkan/WorkOrderTests.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY client)

scfa_test(vulkan_swap_chain PROGRAM scfa_vulkan_swapchain_tests LABEL Vulkan ENGINE none
  BREAKS "the window stays black, or tears, as its images were made with wrong settings"
  SOURCES tests/vulkan/SwapChainTests.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY client)

scfa_test(vulkan_pipeline_cache PROGRAM scfa_vulkan_cache_tests LABEL Vulkan ENGINE client
  BREAKS "a stored shader cache of another driver is loaded, and the game crashes"
  SOURCES tests/vulkan/PipelineCacheFileTests.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY client)

scfa_test(vulkan_pipeline_cache_schedule PROGRAM scfa_vulkan_cache_schedule_tests LABEL Vulkan ENGINE none
  BREAKS "the shader cache is not kept, or written so often that the game stutters"
  SOURCES tests/vulkan/PipelineCacheScheduleTests.cpp tests/vulkan/SnapshotFileTests.cpp
    src/scfa/core/memory/MemoryRefusal.cpp)

scfa_test(vulkan_submissions PROGRAM scfa_vulkan_submission_tests LABEL Vulkan ENGINE none
  BREAKS "a buffer is used again while the graphics card still reads it, or never becomes free"
  SOURCES tests/vulkan/SubmissionTrackerTests.cpp src/scfa/gal/backends/vulkan/SubmissionTracker.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY client
  ON others INCLUDES src/platform/posix/win32 BECAUSE
    "the shared code includes <windows.h>, which has a stand-in there")

scfa_test(vulkan_surface_lifecycle LABEL Vulkan ENGINE none
  BREAKS "an app that comes back from the background draws on a window that is gone"
  SOURCES tests/vulkan/SurfaceLifecycleTests.cpp)

scfa_test(vulkan_library LABEL Vulkan ENGINE none
  BREAKS "the window and the renderer load two different Vulkan libraries, and the game crashes at its start"
  EACH_RUN "it asks the system for its graphics library"
  SOURCES tests/vulkan/LibraryTests.cpp src/platform/posix/FpEnvPosix.cpp src/platform/posix/SystemPosix.cpp
    src/platform/posix/Win32Shim.cpp src/platform/posix/Win32WindowPosix.cpp src/platform/posix/WindowSdlPosix.cpp
    ${_scfa_vulkan_scripted_input_sources} src/platform/sdl/TouchSdl.cpp src/platform/sdl/WindowSdl.cpp
    src/scfa/core/containers/String.cpp src/scfa/core/utils/Global.cpp src/scfa/core/utils/Logging.cpp
    src/scfa/gal/backends/vulkan/Vulkan11.cpp src/scfa/gal/backends/vulkan/VulkanLoader.cpp
    src/legacy/containers/SlabAllocator.cpp src/legacy/containers/String.cpp
    src/scfa/core/memory/LargePageRegion.cpp src/scfa/core/memory/MemoryRefusal.cpp
  LIBRARIES scfa_sim_settings scfa_mac_quit scfa_scripted_mouse_source SDL3::SDL3-static
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include" "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx"
  NEEDS scfa_moltenvk
  ENVIRONMENT DYLD_LIBRARY_PATH=unset:
  ONLY macos client BECAUSE "MoltenVK comes with the client there")

scfa_test_again(vulkan_library_of_the_variable OF vulkan_library LABEL Vulkan
  BREAKS "a Vulkan library that a variable of macOS leads to parts the window and the renderer"
  ARGUMENTS --gtest_filter=*OneOfTheVariableOfMacosDoesNotPartThem* ENVIRONMENT
    "DYLD_LIBRARY_PATH=set:${SCFA_DEPENDENCIES_DIR}/MoltenVK/MoltenVK/dynamic/dylib/macOS")
