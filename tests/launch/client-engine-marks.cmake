include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Checks that rendering tests require the game client even when the current machine can configure it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
function(define_property)
endfunction()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")
scfa_engine_for_tests(none options)
scfa_engine_for_tests(client options)
scfa_build_has(client OFF)
if(CASE STREQUAL "right")
  scfa_test(walls SOURCES a.cpp ENGINE client BREAKS "units walk through walls" ONLY client)
elseif(CASE STREQUAL "unguarded")
  scfa_test(walls SOURCES a.cpp ENGINE client BREAKS "units walk through walls")
elseif(CASE STREQUAL "override")
  scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls"
    ON android ENGINE client BECAUSE "the test fixture selects an engine on Android")
elseif(CASE MATCHES "^(.+) behind ON$")
  scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls"
    ONLY client ON client "${CMAKE_MATCH_1}" client)
endif()
message("it went on")
