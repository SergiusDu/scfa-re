include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1113
#
# scfa_fsr3_shaders: a header with the shaders of dependencies/fsr3, AMD's for ren_Upscaler, for
# src/scfa/gal/upscale/Fsr3Sources.cpp. CMake writes it, as the oldest compilers of cmake/settings/tools.cmake have no #embed.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# The target scfa_fsr3_shaders, made once.
function(scfa_add_fsr3_shaders)
  if(TARGET scfa_fsr3_shaders)
    return()
  endif()
  set(folder "${PROJECT_SOURCE_DIR}/dependencies/fsr3")
  set(files
    ffx_common_types.h
    ffx_core.h
    ffx_core_gpu_common.h
    ffx_core_hlsl.h
    ffx_core_portability.h
    fsr3upscaler/ffx_fsr3upscaler_accumulate.h
    fsr3upscaler/ffx_fsr3upscaler_callbacks_hlsl.h
    fsr3upscaler/ffx_fsr3upscaler_common.h
    fsr3upscaler/ffx_fsr3upscaler_luma_instability.h
    fsr3upscaler/ffx_fsr3upscaler_luma_pyramid.h
    fsr3upscaler/ffx_fsr3upscaler_prepare_inputs.h
    fsr3upscaler/ffx_fsr3upscaler_prepare_reactivity.h
    fsr3upscaler/ffx_fsr3upscaler_reproject.h
    fsr3upscaler/ffx_fsr3upscaler_resources.h
    fsr3upscaler/ffx_fsr3upscaler_sample.h
    fsr3upscaler/ffx_fsr3upscaler_shading_change.h
    fsr3upscaler/ffx_fsr3upscaler_shading_change_pyramid.h
    fsr3upscaler/ffx_fsr3upscaler_upsample.h
    passes/ffx_fsr3upscaler_accumulate_pass.hlsl
    passes/ffx_fsr3upscaler_luma_instability_pass.hlsl
    passes/ffx_fsr3upscaler_luma_pyramid_pass.hlsl
    passes/ffx_fsr3upscaler_prepare_inputs_pass.hlsl
    passes/ffx_fsr3upscaler_prepare_reactivity_pass.hlsl
    passes/ffx_fsr3upscaler_shading_change_pass.hlsl
    passes/ffx_fsr3upscaler_shading_change_pyramid_pass.hlsl
    spd/ffx_spd.h)
  set(shaders "")
  foreach(file IN LISTS files)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${folder}/${file}")
    file(READ "${folder}/${file}" text)
    string(APPEND shaders "{\"${file}\", R\"fsr3(${text})fsr3\"},\n")
  endforeach()
  scfa_write("${PROJECT_BINARY_DIR}/fsr3-generated/fsr3-shaders.inc" CONTENT "${shaders}"
    WHY "the program carries the shaders of the upscaler, and the oldest compilers have no #embed")
  scfa_target(scfa_fsr3_shaders KIND INTERFACE FOR "the shaders of AMD's upscaler, as a header")
  target_include_directories(scfa_fsr3_shaders INTERFACE "${PROJECT_BINARY_DIR}/fsr3-generated")
endfunction()
