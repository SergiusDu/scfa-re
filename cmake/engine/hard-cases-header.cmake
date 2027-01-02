include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The inputs that are hard to round, with the outputs of an Intel processor, as a header for the tests of the math: the
# compiler reads it, so a test needs no path of the checkout.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")

# Sets <out> to the folder that has x87-hard-cases.inc, made from tests/x87_reference/hard-cases.txt at each configure.
function(scfa_x87_hard_cases_header out)
  set(cases "${PROJECT_SOURCE_DIR}/tests/x87_reference/hard-cases.txt")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${cases}")
  file(READ "${cases}" text)
  set(folder "${PROJECT_BINARY_DIR}/x87-generated")
  scfa_write("${folder}/x87-hard-cases.inc" CONTENT "R\"x87(${text})x87\"\n"
    WHY "a test of the math compiles the hard cases in, so it needs no path of the checkout")
  set(${out} "${folder}" PARENT_SCOPE)
endfunction()
