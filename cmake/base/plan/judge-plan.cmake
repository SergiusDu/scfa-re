# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Refuses a plan of a configure that is not the last one, or that has warned, whoever started it: `scfa`, CMake or Ninja. A step of the build and the first of all tests.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#phases
#
#   cmake -DNUMBER=<number of the plan> -DBUILD=<build folder> [-DTOLD=<what CMake has written down>] -P judge-plan.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

file(STRINGS "${BUILD}/plan-wanted" wanted LIMIT_COUNT 1)
if(NOT wanted STREQUAL NUMBER)
  scfa_fault(plan-old FOUND "the last configure of ${BUILD} did not come to its end, and this plan is of one before it"
    NEEDED "a configure that ends without a fault" NEXT "Cure what the configure names: cmake ${BUILD}")
endif()

# Sets <out> to the warnings that CMake has written down in <file>: each with its place and its text.
function(_scfa_warnings_of out file)
  file(READ "${file}" told)
  string(JSON count LENGTH "${told}" runs 0 results)
  set(warnings "")
  set(index 0)
  while(index LESS count)
    string(JSON level GET "${told}" runs 0 results ${index} level)
    if(level STREQUAL "warning")
      string(JSON text GET "${told}" runs 0 results ${index} message text)
      string(JSON place ERROR_VARIABLE none GET "${told}" runs 0 results ${index} locations 0 physicalLocation artifactLocation uri)
      if(none) # CMake's own, about no file
        set(place CMake)
      endif()
      string(APPEND warnings "\n  ${place}: ${text}")
    endif()
    math(EXPR index "${index} + 1")
  endwhile()
  set(${out} "${warnings}" PARENT_SCOPE)
endfunction()

if(NOT DEFINED TOLD)
  set(TOLD "${BUILD}/.cmake/sarif/cmake.sarif")
endif()
if(NOT EXISTS "${TOLD}")
  scfa_fault(plan-warned FOUND "the last configure of ${BUILD} has not written down there what it warned of"
    NEEDED "a configure that writes .cmake/sarif/cmake.sarif" NEXT "Configure without --sarif-output: cmake ${BUILD}")
endif()
_scfa_warnings_of(warnings "${TOLD}")
if(NOT warnings STREQUAL "")
  scfa_fault(plan-warned FOUND "the configure warned:${warnings}" NEEDED "a configure without a warning" NEXT "Cure what it names")
endif()
if(TARGET_LAYERS)
  scfa_ask(found WHY "whether the generated targets keep their layers" ENDS 0 1 2
    COMMAND "${RULES_PROGRAM}" --target-reply "${BUILD}")
  if(NOT found_END EQUAL 0)
    if(found STREQUAL "")
      set(found "the generated-target check ended with ${found_END}")
    endif()
    scfa_fault(target-upwards FOUND "${found}"
      NEEDED "a target uses targets and made files from its own layer or below"
      NEXT "Move shared requirements down or move this use up. See docs/rules/architecture-comes-before-code.md")
  endif()
endif()
scfa_write("${BUILD}/plan-good" CONTENT "${NUMBER}\n" WHY "the steps of the build wait for it")
