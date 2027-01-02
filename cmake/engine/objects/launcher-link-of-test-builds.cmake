include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether a program outside the game may start it: only in builds for the test rigs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# The game starts only from inside itself: `/gpgnet` on the real command line is refused, so no outside program can
# start it and drive its lobby (moho/misc/StartupHelpers.cpp). Test builds for the multiplayer test rigs turn it on
# (build.ps1 -Name). Only that one file sees the define, so switching it rebuilds one object.
function(scfa_apply_external_launch_link)
  option(SCFA_EXTERNAL_LAUNCH_LINK "Test builds only: take the launcher link (/gpgnet) from the command line" OFF)
  if(SCFA_EXTERNAL_LAUNCH_LINK)
    set_property(SOURCE "${PROJECT_SOURCE_DIR}/src/moho/misc/StartupHelpers.cpp"
      APPEND PROPERTY COMPILE_DEFINITIONS SCFA_EXTERNAL_LAUNCH_LINK=1)
  endif()
endfunction()
