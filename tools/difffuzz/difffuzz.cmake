include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# scfa_difffuzz compares the engine's mathematics with the original game's, whose image it maps into itself, so it is a
# 32-bit Windows program (README.md). It takes the sources it compares alone, with the engine's own compiler and
# options, and no engine library. .github/workflows/windows-commands.yml builds it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/target.cmake")

function(scfa_add_difffuzz)
  if(NOT SCFA_ARCH_X86)
    return() # the original is a program for x86
  endif()
  set(own "${PROJECT_SOURCE_DIR}/tools/difffuzz/src")
  set(engine "${PROJECT_SOURCE_DIR}/src")
  scfa_target(scfa_difffuzz KIND EXECUTABLE EXCLUDE_FROM_ALL
    FOR "compares the engine's mathematics with the original game's" SOURCES
    "${own}/main.cpp"
    "${own}/pe_image.cpp"
    "${own}/retail_thunks.cpp"
    "${own}/targets_math.cpp"
    "${own}/targets_sim.cpp"
    "${own}/gen.cpp"
    "${own}/sdk_mirror.cpp"
    "${own}/engine_absent.cpp"
    "${own}/spec_rows.cpp"
    "${own}/spec_stub.cpp"
    "${own}/spec_run.cpp"
    "${engine}/moho/math/QuaternionMath.cpp"
    "${engine}/moho/math/Vector2f.cpp"
    "${engine}/moho/math/Vector3f.cpp"
    "${engine}/moho/math/Vector4f.cpp"
    "${engine}/moho/math/GridPos.cpp"
    "${engine}/moho/math/Segment3.cpp"
    "${engine}/moho/math/AxisAlignedBounds.cpp"
    "${engine}/moho/math/GeomQueries.cpp"
    "${engine}/moho/collision/CColPrimitiveBase.cpp"
    "${engine}/legacy/math/X87Math.cpp"
    "${engine}/legacy/math/Libm.cpp"
    "${engine}/scfa/core/containers/BitArray2D.cpp")
  target_include_directories(scfa_difffuzz PRIVATE "${engine}" "${own}")
  target_compile_definitions(scfa_difffuzz PRIVATE _CONSOLE)
  target_link_libraries(scfa_difffuzz PRIVATE scfa_codegen)
  scfa_ours(scfa_difffuzz)
  if(MSVC) # the GNU driver takes /EHsc for a file
    target_compile_options(scfa_difffuzz PRIVATE /EHsc) # the containers' headers throw
  endif()
  # The original's image has no relocations: it goes to its own base, 0x00400000, so this program stays away from there.
  target_link_options(scfa_difffuzz PRIVATE /SUBSYSTEM:CONSOLE /BASE:0x10000000 /FIXED:NO /DYNAMICBASE:NO
    /INCREMENTAL:NO)
  set_target_properties(scfa_difffuzz PROPERTIES FOLDER "Tests/Existing")
endfunction()
