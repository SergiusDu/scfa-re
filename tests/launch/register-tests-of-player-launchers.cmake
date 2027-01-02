include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The scripts through which FAF's Java client starts the Mac app and the Linux download. Neither test needs a Mac or game
# files; Windows has no shell of this kind.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")

function(scfa_register_tests_of_player_launchers)
  if(SCFA_PLATFORM_WINDOWS)
    return()
  endif()
  scfa_test_cmake(macos_launcher LABEL Launch
    BREAKS "FAF's client starts the Mac app, and the game gets wrong words or none"
    READS tests/launch/macos-launcher.cmake tools/release/macos
    COMMAND "-DWORK=${PROJECT_BINARY_DIR}/macos-launcher-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/macos-launcher.cmake")
  scfa_test_cmake(faf_client_linux LABEL Launch
    BREAKS "FAF's client starts the Linux download, and the game gets wrong words, wrong files or none"
    READS tests/launch/faf-client-linux.cmake tools/release/linux data
    COMMAND "-DWORK=${PROJECT_BINARY_DIR}/faf-client-linux-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/faf-client-linux.cmake")
endfunction()
