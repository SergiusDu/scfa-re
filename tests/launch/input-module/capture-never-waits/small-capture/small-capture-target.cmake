include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The target of the small capture.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven

include("${SCFA_ROOT}/cmake/base/marks/target.cmake")

function(scfa_add_small_capture)
  option(USE_NATIVE_CURSOR "Take the planted way that may wait" OFF)
  scfa_target(input_capture KIND OBJECT FOR "shows whether the compiler lets the reading of the mouse wait"
    SOURCES Capture.cpp)
  target_compile_features(input_capture PRIVATE cxx_std_23)
  target_compile_definitions(input_capture PRIVATE "USE_NATIVE_CURSOR=$<BOOL:${USE_NATIVE_CURSOR}>")
  target_compile_options(input_capture PRIVATE -Werror=function-effects)
endfunction()
