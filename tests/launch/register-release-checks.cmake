include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Registers the standalone release checks with CTest, independently of the engine build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_register_release_checks)
  scfa_test_cmake(release_files LABEL Launch
    BREAKS "the release check omits a program or the data it carries"
    READS tests/launch/release-files.cmake tools/release
    COMMAND "-DWORK=${PROJECT_BINARY_DIR}/release-files-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/release-files.cmake")
  scfa_test_cmake(release_notes LABEL Launch
    BREAKS "the release notes omit a commit or select a different release range"
    READS tests/launch/release-notes.cmake tools/release
    COMMAND "-DWORK=${PROJECT_BINARY_DIR}/release-notes-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/release-notes.cmake")
endfunction()
