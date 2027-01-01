include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Holds the Apple processors of cmake/settings/processors.cmake against those that the compiler knows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# <rows> are the processors that have a row for this system. A build for release stops at a difference: one that the
# compiler alone knows would get no game, and the compiler refuses the option of one that the rows alone know.
function(scfa_compare_apple_processors rows)
  scfa_ask(known WHY "which processors the compiler knows" ENDS 0
    COMMAND "${CMAKE_CXX_COMPILER}" --print-supported-cpus ERROR_VARIABLE known_too)
  string(REGEX MATCHALL "apple-m[0-9]+" known "${known} ${known_too}")
  list(REMOVE_DUPLICATES known)
  set(refused ${rows})
  list(FILTER refused INCLUDE REGEX "^apple-m[0-9]+$")
  list(REMOVE_ITEM refused ${known})
  if(refused AND SCFA_RELEASED)
    scfa_fault(option-row FOUND "the compiler does not know ${refused}" NEEDED "a row for MACOS whose option it takes"
      NEXT "Say \"-- <reason>\" for MACOS in cmake/settings/processors.cmake, without RELEASE_MACOS, until it does")
  endif()
  list(REMOVE_ITEM known ${rows})
  if(NOT known)
    return()
  endif()
  if(SCFA_RELEASED)
    scfa_fault(option-row FOUND "the compiler knows ${known}, which have no row" NEEDED "a row for each processor"
      NEXT "Give it a row for MACOS in cmake/settings/processors.cmake (docs/development/BUILDING.md, \"Processors\")")
  endif()
  message(NOTICE "NOTE: The compiler knows ${known}: give it a row for MACOS in cmake/settings/processors.cmake "
    "(docs/development/BUILDING.md, \"Processors\").")
endfunction()
