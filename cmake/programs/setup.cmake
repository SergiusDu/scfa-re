include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# scfa-re-setup, which installs and updates the game (issue #648), and the program that signs a release.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_add_setup)
  if(NOT TARGET scfa_update)
    return() # without the libraries for the net: cmake/engine/objects/net.cmake
  endif()
  add_subdirectory("${PROJECT_SOURCE_DIR}/tools/setup" "${PROJECT_BINARY_DIR}/setup")
  add_subdirectory("${PROJECT_SOURCE_DIR}/tools/release-sign" "${PROJECT_BINARY_DIR}/release-sign")
endfunction()
