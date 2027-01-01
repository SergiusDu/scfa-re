include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What single files of the engine need on Windows beside the options of all: the headers of a library that no other file sees,
# or the options of a library whose own sources are compiled with the engine.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/event-table-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/lua-interpreter-options.cmake")

# Gives the files <ARGN>, below src, of <target> the folder <headers>.
function(_scfa_give_sources_headers target headers)
  list(TRANSFORM ARGN PREPEND "${PROJECT_SOURCE_DIR}/src/" OUTPUT_VARIABLE sources)
  set_property(SOURCE ${sources} TARGET_DIRECTORY ${target} APPEND PROPERTY INCLUDE_DIRECTORIES "${headers}")
endfunction()

# Effects 11 is compiled into the engine as its own project would build it: C++17, permissive, no two-phase lookup, warnings
# off. The standard stands as a property of its sources, so CMake's word for the target cannot come after the row's word
# and take C++23 instead, as clang-cl alone puts it last.
function(_scfa_set_effects11_options target)
  set(effects11 "${SCFA_DEPENDENCIES_DIR}/FX11")
  _scfa_give_sources_headers(${target} "${effects11}/inc"
    scfa/gal/backends/d3d11/D3D11Effects.cpp
    scfa/gal/backends/d3d11/D3D11Resources.cpp
    scfa/gal/backends/d3d11/D3D11VertexLayouts.cpp
    scfa/gal/backends/d3d11/DeviceD3D11.cpp)
  set(sources "${effects11}/d3dxGlobal.cpp" "${effects11}/EffectAPI.cpp" "${effects11}/EffectLoad.cpp"
    "${effects11}/EffectNonRuntime.cpp" "${effects11}/EffectReflection.cpp" "${effects11}/EffectRuntime.cpp")
  set_property(SOURCE ${sources} TARGET_DIRECTORY ${target}
    APPEND PROPERTY INCLUDE_DIRECTORIES "${effects11}" "${effects11}/inc" "${effects11}/Binary")
  set_property(SOURCE ${sources} TARGET_DIRECTORY ${target} PROPERTY CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  scfa_options_for(options compile effects11)
  set_property(SOURCE ${sources} TARGET_DIRECTORY ${target} APPEND PROPERTY COMPILE_OPTIONS ${options})
endfunction()

# Gives each such file of <target> its own. Before scfa_precompile, which leaves out what has options of its own.
function(scfa_set_single_source_options target)
  set_property(SOURCE "${PROJECT_SOURCE_DIR}/src/platform/windows/SquareRoot.cpp" TARGET_DIRECTORY ${target}
    PROPERTY SKIP_PRECOMPILE_HEADERS ON)
  _scfa_set_effects11_options(${target})
  scfa_set_event_table_options(${target})
  scfa_set_lua_interpreter_options(${target})
  _scfa_give_sources_headers(${target} "${SCFA_DEPENDENCIES_DIR}/dxc/inc" scfa/gal/effects/ShaderCompiler.cpp)
  _scfa_give_sources_headers(${target} "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
    scfa/gal/Device.cpp
    scfa/gal/backends/vulkan/Vulkan11.cpp
    scfa/gal/backends/vulkan/SubmissionTracker.cpp
    scfa/gal/backends/vulkan/VulkanLoader.cpp
    scfa/gal/backends/vulkan/VulkanSurface.cpp
    scfa/gal/backends/vulkan/VulkanCore.cpp
    scfa/gal/backends/vulkan/VulkanMemoryAllocator.cpp
    scfa/gal/backends/vulkan/ResourcesVulkan.cpp
    scfa/gal/backends/vulkan/DeviceVulkan.cpp
    scfa/gal/backends/vulkan/GpuDrivenVulkan.cpp
    scfa/gal/backends/vulkan/RayTracingVulkan.cpp
    scfa/gal/backends/vulkan/PipelineCacheVulkan.cpp)
  scfa_named_options(options compile decoder-warnings)
  set_property(SOURCE "${PROJECT_SOURCE_DIR}/src/moho/movie/sfd/FfmpegSfdDecoder.cpp" TARGET_DIRECTORY ${target}
    APPEND PROPERTY COMPILE_OPTIONS ${options})
endfunction()
