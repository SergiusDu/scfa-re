# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Refuses a plan of a configure that is not the last one. A step of the build and the first of all tests.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#phases
#
#   cmake -DNUMBER=<number of the plan> -DBUILD=<build folder> -P judge-plan.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/write.cmake")

file(STRINGS "${BUILD}/plan-wanted" wanted LIMIT_COUNT 1)
if(NOT wanted STREQUAL NUMBER)
  scfa_fault(plan-old FOUND "the last configure of ${BUILD} did not come to its end, and this plan is of one before it"
    NEEDED "a configure that ends without a fault" NEXT "Cure what the configure names: cmake ${BUILD}")
endif()
scfa_write("${BUILD}/plan-good" CONTENT "${NUMBER}\n" WHY "the steps of the build wait for it")
