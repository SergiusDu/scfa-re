include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Proves that a row which names a stored profile that is not there is refused.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/settings.cmake")

function(_scfa_plant_stored_profile says)
  set(SCFA_PLANTING ON)
  _scfa_start_plant()
  _scfa_look_at_profiles(${ARGN})
  get_property(said GLOBAL PROPERTY SCFA_PLANTED)
  if(NOT "${said}" MATCHES "${says}")
    scfa_fault(option-row FOUND "the settings reader does not say \"${says}\" about ${ARGN}, but: ${said}"
      NEEDED "a fault for a profile that is not in cmake/options/pgo" NEXT "Look at _scfa_look_at_profiles")
  endif()
endfunction()

function(scfa_prove_stored_profiles)
  _scfa_plant_stored_profile("^$" MACOS headless-macos-arm64.profdata WINDOWS+X86 "-- none is recorded")
  _scfa_plant_stored_profile("has no headless-linux-x65.profdata"
    MACOS headless-macos-arm64.profdata LINUX headless-linux-x65.profdata)
endfunction()
