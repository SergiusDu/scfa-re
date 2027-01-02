include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1070
#
# Stops the configure when LLVM cannot read the stored profile of the game, with the way to a new one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Not in cmake/options/pgo-names.cmake, whose text counts in the command of every object.
function(scfa_stop_unless_profile_is_readable profile llvm_profdata)
  scfa_ask(shown WHY "whether LLVM can read the stored profile" EACH_END_BECAUSE "the fault below says what to do"
    COMMAND "${llvm_profdata}" show "${profile}" ERROR_VARIABLE said)
  if(NOT shown_END EQUAL 0)
    scfa_fault(program-end FOUND "${llvm_profdata} cannot read ${profile}: ${said}"
      NEEDED "a whole profile that no newer LLVM wrote"
      NEXT "Record a new one: scfa profile. A -plain preset builds without a profile")
  endif()
endfunction()
