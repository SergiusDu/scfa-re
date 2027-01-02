include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Proves the settings reader refuses a second declaration of a build switch.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/settings.cmake")

function(scfa_plant_duplicate_switch)
  set(SCFA_PLANTING ON)
  _scfa_start_plant()
  scfa_switch(ORDER_CHECK SCFA_OTHER_ORDER_CHECK "a second definition changes the same setting")
  get_property(said GLOBAL PROPERTY SCFA_PLANTED)
  if(NOT "${said}" MATCHES "switch is already declared")
    scfa_fault(option-row FOUND "the settings reader accepted two declarations of ORDER_CHECK"
      NEEDED "one declaration for each build switch" NEXT "Refuse the duplicate in scfa_switch")
  endif()
endfunction()
