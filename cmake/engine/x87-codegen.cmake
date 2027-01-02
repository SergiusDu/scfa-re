# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Which files are the software x87 math (legacy/math/X87Soft.h), how they are compiled, and what keeps it so. It is the
# one place for these settings: each has a row with its measurement in
# https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings
#
#   scfa_x87_soft_sources(<out>)     the software routines.
#   scfa_x87_testing_sources(<out>)  what the tests and tools add to them: fa::x87::testing.
#   scfa_x87_codegen_options()   sets the options, once, for every target of the directory that compiles these files.
#   scfa_x87_codegen_guards()    adds their tests, and the same checks to the builds of the simulation and the engine.

# The software routines, with the fast paths once more on an x86-64 processor with a fused multiply-add (ARM64 always
# has one, so the four above are all it needs there).
function(scfa_x87_soft_sources out)
  set(${out}
    "${PROJECT_SOURCE_DIR}/src/legacy/math/x87/X87SoftAngles.cpp"
    "${PROJECT_SOURCE_DIR}/src/legacy/math/x87/X87SoftArithmetic.cpp"
    "${PROJECT_SOURCE_DIR}/src/legacy/math/x87/X87SoftLogExp.cpp"
    "${PROJECT_SOURCE_DIR}/src/legacy/math/x87/X87SoftTrig.cpp")
  if(SCFA_ARCH_X64)
    list(APPEND ${out} "${PROJECT_SOURCE_DIR}/src/legacy/math/x87/X87SoftFma.cpp")
  endif()
  set(${out} "${${out}}" PARENT_SCOPE)
endfunction()

function(scfa_x87_testing_sources out)
  set(${out} "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87SoftTesting.cpp" PARENT_SCOPE)
endfunction()

# The options are the rows FOR x87 of cmake/settings/x87.cmake.
function(scfa_x87_codegen_options)
  scfa_options_for(_options compile x87 FOR_ANOTHER_BUILD) # one word each: a source file's options know no SHELL:
  list(JOIN _options " " _options)
  separate_arguments(_options NATIVE_COMMAND "${_options}")
  # For cmake/engine/gates/check-x87-commands.cmake, which allows these files no other option than those above and
  # cmake/options/codegen.cmake's. Not for a multi-configuration generator: the file would differ between configurations.
  get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  if(NOT _multi_config)
    file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/codegen-x87.txt" CONTENT "$<JOIN:${_options},\n>\n")
  endif()
  scfa_x87_soft_sources(_soft)
  scfa_x87_testing_sources(_testing)
  set(_sources ${_soft} ${_testing})
  set_property(SOURCE ${_sources} APPEND PROPERTY COMPILE_OPTIONS ${_options})
  # A precompiled header is built with the target's options and is refused by a file with others.
  set_property(SOURCE ${_sources} PROPERTY SKIP_PRECOMPILE_HEADERS ON)
endfunction()

function(scfa_x87_codegen_guards)
  if(APPLE)
    set(_platform Apple)
  elseif(ANDROID)
    set(_platform Android)
  else()
    set(_platform Linux)
  endif()
  if(SCFA_ARCH_ARM64)
    set(_arch arm64)
  else()
    set(_arch x86_64)
  endif()

  # The options of every command that compiles the kernels.
  get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  set(_commands "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DBUILD=${PROJECT_BINARY_DIR}"
    "-DPLATFORM=${_platform}" "-DARCH=${_arch}" "-DCONFIG=$<CONFIG>" "-DMULTI_CONFIG=${_multi_config}"
    -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-commands.cmake")
  file(STRINGS "${PROJECT_BINARY_DIR}/x87-inputs.txt" _settings ENCODING UTF-8 REGEX "\\.cmake$")
  set(_commands_from "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-commands.cmake" "${SCFA_COMPILE_COMMANDS}"
    "${PROJECT_BINARY_DIR}/codegen-CXX.txt" "${PROJECT_BINARY_DIR}/codegen-x87.txt" "${PROJECT_BINARY_DIR}/x87-inputs.txt"
    ${_settings})
  scfa_test_cmake(x87_compile_commands
    BREAKS "the software x87 is compiled without the settings its kernels need"
    READS cmake
    NEEDS ${_commands_from}
    COMMAND "-DROOT=${PROJECT_SOURCE_DIR}" "-DBUILD=${PROJECT_BINARY_DIR}"
      "-DPLATFORM=${_platform}" "-DARCH=${_arch}" "-DCONFIG=$<CONFIG>" "-DMULTI_CONFIG=${_multi_config}"
      -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-commands.cmake")
  # The marks in the sources.
  set(_layers "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
    -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-layers.cmake")
  scfa_glob_pattern(_root "${PROJECT_SOURCE_DIR}")
  file(GLOB_RECURSE _x87 CONFIGURE_DEPENDS "${_root}/src/legacy/math/x87/*.h" "${_root}/src/legacy/math/x87/*.cpp")
  set(_layers_from "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-layers.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/base/files/glob.cmake" ${_x87} "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Math.h"
    "${PROJECT_SOURCE_DIR}/src/legacy/math/X87MathSoft.h" "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Soft.h"
    "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Math.cpp" "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Fma.h")
  scfa_test_cmake(x87_layers
    BREAKS "a header of the software x87 is included from a layer that may not take it"
    READS cmake
    NEEDS ${_layers_from}
    COMMAND "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-layers.cmake")
  # Which files may include which: every source counts.
  # One pattern for each folder: a build walks through the folder once more for each.
  file(GLOB_RECURSE _sources CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}"
    "${_root}/src/*.[hicm]*" "${_root}/tests/*.[hicm]*" "${_root}/tools/*.[hicm]*")
  list(FILTER _sources INCLUDE REGEX "\\.(h|hpp|inl|inc|cpp|mm)$")
  set(_list "${PROJECT_BINARY_DIR}/gates/sources.txt")
  list(JOIN _sources "\n" _lines)
  file(CONFIGURE OUTPUT "${_list}" CONTENT "${_lines}\nend\n" @ONLY)
  set(_includes "${SCFA_GATES_PROGRAM}" x87-includes "root=${PROJECT_SOURCE_DIR}" "files=${_list}")
  add_test(NAME x87_includes COMMAND ${_includes} WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
  scfa_test_reads(x87_includes src tests tools)

  # Before the simulation and the software compile, so every program that contains one is checked, whichever is built.
  scfa_gate(scfa_x87_commands_gate
    COMMENT "Checking the settings of the software x87"
    COMMAND ${_commands}
    DEPENDS ${_commands_from})
  scfa_gate(scfa_x87_layers_gate
    COMMENT "Checking the marks in the software x87"
    COMMAND ${_layers}
    DEPENDS ${_layers_from})
  list(TRANSFORM _sources PREPEND "${PROJECT_SOURCE_DIR}/")
  scfa_gate(scfa_x87_includes_gate
    COMMENT "Checking who includes the software x87"
    COMMAND ${_includes}
    DEPENDS ${SCFA_GATES_NEEDS} "${_list}" ${_sources})
  add_custom_target(scfa_x87_settings_gate
    DEPENDS scfa_x87_commands_gate scfa_x87_layers_gate scfa_x87_includes_gate)
  add_dependencies(scfa_sim scfa_x87_settings_gate)
  add_dependencies(scfa_x87_soft scfa_x87_settings_gate)

  # Each header of legacy/math/x87 compiles alone, so a file includes what it uses and no order of includes matters.
  scfa_glob_pattern(_root "${PROJECT_SOURCE_DIR}")
  file(GLOB _headers CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}/src" "${_root}/src/legacy/math/x87/*/*.h")
  foreach(_header IN LISTS _headers)
    string(REGEX REPLACE "^legacy/math/x87/(.*)\\.h$" "${PROJECT_BINARY_DIR}/x87_headers/\\1.cpp" _alone "${_header}")
    file(CONFIGURE OUTPUT "${_alone}" CONTENT "#include \"${_header}\"\n")
    target_sources(scfa_x87_fast_tests PRIVATE "${_alone}")
  endforeach()

  # The machine code. Only an optimized build has the shape, and only ARM64 always has the fast paths.
  set(_shape "")
  # Not for a multi-configuration generator, whose Debug objects have no shape.
  string(TOUPPER "${CMAKE_BUILD_TYPE}" _config)
  scfa_of_every_target(_directory_options COMPILE_OPTIONS)
  if(SCFA_ARCH_ARM64 AND CMAKE_OBJDUMP AND NOT _multi_config AND NOT _config STREQUAL "DEBUG"
      AND NOT "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${_config}} ${_directory_options}" MATCHES
        "-fsanitize|-f(cs-)?profile-generate|-fprofile-instr|-fcoverage")
    set(_shape_target "")
    if(DEFINED CMAKE_CXX_COMPILER_TARGET)
      set(_shape_target "${CMAKE_CXX_COMPILER_TARGET}")
    endif()
    set(_shape "${CMAKE_COMMAND}" "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DNM=${CMAKE_NM}" "-DAPPLE_NAMES=$<PLATFORM_ID:Darwin>"
      "-DCOMPILER=${CMAKE_CXX_COMPILER}" "-DTARGET=${_shape_target}"
      "-DPROFILE=$<BOOL:${SCFA_PGO_PROFILE_USED}>")
    set(_shape_script -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-shape.cmake")
    set(_shape_from "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-shape.cmake" "${CMAKE_OBJDUMP}" "${CMAKE_NM}"
      "${CMAKE_CXX_COMPILER}")
    set(_shape_arguments
      "-DOBJECTS=$<JOIN:$<TARGET_OBJECTS:scfa_x87_soft>,|>" ${_shape_script})
    scfa_test_cmake(x87_codegen_shape
      BREAKS "the shape of the software x87 in machine code drifts from the kernels it must be"
      READS cmake/engine/gates/check-x87-shape.cmake
      COMMAND "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DNM=${CMAKE_NM}" "-DAPPLE_NAMES=$<PLATFORM_ID:Darwin>"
        "-DCOMPILER=${CMAKE_CXX_COMPILER}" "-DTARGET=${_shape_target}" "-DPROFILE=$<BOOL:${SCFA_PGO_PROFILE_USED}>"
        ${_shape_arguments})
    set_tests_properties(x87_codegen_shape PROPERTIES SCFA_EACH_RUN "it reads objects, which add_test cannot name as its files")
    scfa_gate(scfa_x87_codegen_gate
      COMMENT "Checking the machine code of the software x87"
      COMMAND ${_shape} ${_shape_arguments}
      DEPENDS ${_shape_from} "$<TARGET_OBJECTS:scfa_x87_soft>")
    foreach(program IN LISTS ARGN)
      if(TARGET "${program}")
        add_dependencies("${program}" scfa_x87_codegen_gate)
      endif()
    endforeach()
  endif()

  # The routines where the compiler sees their bodies and constant operands, as with link-time optimization.
  set(_visible "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87VisibleTests.cpp")
  add_executable(scfa_x87_visible_tests EXCLUDE_FROM_ALL "${_visible}")
  target_compile_definitions(scfa_x87_visible_tests PRIVATE SCFA_X87_VISIBLE_SOURCE=1)
  scfa_test_binary(x87_visible PROGRAM scfa_x87_visible_tests LABEL Sim
    BREAKS "the software x87 gives other bits where the compiler sees its body and a constant operand")
  set(_targets scfa_x87_visible_tests)
  set(_names "") # the tests of the machine code, where this build has them
  # The same through the linker, where it can.
  include(CheckCXXSourceCompiles)
  scfa_setting_options(_thin thinlto "${SCFA_SETTINGS_PLACE}") # the row's own, whether this build is one across files
  set(CMAKE_REQUIRED_FLAGS "${_thin}")
  set(CMAKE_REQUIRED_LINK_OPTIONS "${_thin}")
  check_cxx_source_compiles("int main() { return 0; }" SCFA_X87_LINKS_THINLTO)
  if(SCFA_X87_LINKS_THINLTO)
    scfa_x87_soft_sources(_soft)
    scfa_x87_testing_sources(_testing)
    add_executable(scfa_x87_thinlto_tests EXCLUDE_FROM_ALL "${_visible}" ${_soft} ${_testing})
    target_compile_options(scfa_x87_thinlto_tests PRIVATE ${_thin})
    target_link_options(scfa_x87_thinlto_tests PRIVATE ${_thin})
    scfa_test_binary(x87_thinlto PROGRAM scfa_x87_thinlto_tests LABEL Sim
      BREAKS "the software x87 gives other bits once the linker optimizes it together with its callers")
    list(APPEND _targets scfa_x87_thinlto_tests)
    if(_shape)
      # The bitcode of the routines keeps the shape in the machine code the linker makes of it.
      scfa_test_cmake(x87_codegen_shape_thinlto
        BREAKS "the shape of the software x87 in machine code drifts from the kernels it must be"
        READS cmake/engine/gates/check-x87-shape.cmake
        COMMAND "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DNM=${CMAKE_NM}" "-DAPPLE_NAMES=$<PLATFORM_ID:Darwin>"
          "-DCOMPILER=${CMAKE_CXX_COMPILER}" "-DTARGET=${_shape_target}" "-DPROFILE=$<BOOL:${SCFA_PGO_PROFILE_USED}>"
          "-DOBJECTS=$<JOIN:$<FILTER:$<TARGET_OBJECTS:scfa_x87_thinlto_tests>,INCLUDE,legacy/math/x87/>,|>"
          ${_shape_script})
      set_tests_properties(x87_codegen_shape_thinlto PROPERTIES SCFA_EACH_RUN "it reads objects, which add_test cannot name as its files")
      list(APPEND _names x87_codegen_shape_thinlto)
    endif()
  endif()
  foreach(_target IN LISTS _targets)
    target_include_directories(${_target} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    scfa_target_takes(${_target} PRIVATE compile platform-header)
    target_link_libraries(${_target} PRIVATE scfa_codegen gtest_main)
    set_target_properties(${_target} PROPERTIES FOLDER "Tests/Sim")
  endforeach()

  if(_shape)
    list(APPEND _names x87_codegen_shape)
  endif()
  set_tests_properties(x87_compile_commands x87_layers ${_names} PROPERTIES LABELS "Sim")
endfunction()
