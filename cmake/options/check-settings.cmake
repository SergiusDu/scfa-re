# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# Fails when a source of the engine is compiled, or a program of it linked, without an option of cmake/settings, or with
# one that takes it back or must never be there. It reads the commands that the build is about to run, so it does not
# matter which preset, toolchain file, variable or line of CMake changed them. Every build of the engine runs it first
# (cmake/options/judge-settings.cmake); it takes about a second.
#
#   cmake -DBUILD=<folder> -DPLACE=<system>+<architecture>+<processor>+<compiler>+<mode> -DON=<switch>+<switch>..
#         -DPROGRAM_NAMES=<registered targets joined by |> -DCONFIGURATION=<Ninja configuration> -DPROFILE=<file> -DSOURCE=<checkout>
#         [-DOPTION_OVERRIDE=<question>] -P cmake/options/check-settings.cmake
#
# Without any of them it looks at the rows of cmake/settings alone.
#
# GUARDED(sim-parity): this check.
#   Why: another rounding, contraction or instruction set gives another bit on one player's computer, and the game of
#     all players ends in a desync.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/CONTRIBUTING.md#sim-parity-the-rule-that-decides-most-reviews
#   Guard: this file. It plants each fault in a command of its own at every run and fails when one is not found.
#   To change it: a setting changes in cmake/settings alone; docs/development/BUILDING.md, "Settings", says how.

include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/needed-options.cmake")
set(SCFA_LOOK_AT_PAGES ON) # each file that a row names has to be there
include("${CMAKE_CURRENT_LIST_DIR}/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/prove-switch-uniqueness.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/prove-stored-profiles.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/check-interpreter-commands.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/linked-programs.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/compiler-option-in-commands.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/x87-options-in-commands.cmake")


# ---- The reader, first: a wrong row in cmake/settings is found, in each dimension ----

# Reads a row with <rows>, and stops when the reader does not say <says> about it.
function(scfa_plant says)
  set(SCFA_PLANTING ON)
  _scfa_start_plant()
  get_property(number GLOBAL PROPERTY SCFA_PLANTS)
  math(EXPR number "${number} + 1")
  set_property(GLOBAL PROPERTY SCFA_PLANTS "${number}")
  _scfa_keep_answers("plant ${number}" ${ARGN})
  _scfa_look_at_answers("plant ${number}")
  get_property(said GLOBAL PROPERTY SCFA_PLANTED)
  if(says STREQUAL "" AND NOT "${said}" STREQUAL "")
    scfa_fault(option-row FOUND "cmake/options/settings.cmake refuses a right row, ${ARGN}: ${said}"
      NEEDED "a right row to pass the reader" NEXT "Correct the row or the reader, so they agree")
  elseif(NOT "${said}" MATCHES "${says}")
    scfa_fault(option-row FOUND "cmake/options/settings.cmake does not say \"${says}\" about ${ARGN}, but: ${said}"
      NEEDED "the reader to say \"${says}\" about ${ARGN}" NEXT "Correct the row or the reader, so they agree")
  endif()
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/check-rows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/unknown-arguments.cmake")
scfa_plant_rows()
set_property(GLOBAL PROPERTY SCFA_PLANTS 0)
scfa_plant("" WINDOWS -a LINUX -b MACOS -c ANDROID -d WINDOWS+X86 -e WINDOWS+X64+x86-64-v3 -f WINDOWS+X86+RACES -g)
scfa_plant("" CLANG -b NDK -c)
# an answer is missing
scfa_plant("says nothing about WINDOWS" LINUX -a MACOS -a ANDROID -a)
scfa_plant("says nothing about WINDOWS X86" X64 -a ARM64 -a)
scfa_plant("says nothing about ANDROID [A-Z0-9]+ NDK" CLANG -a)
scfa_plant("says nothing about LINUX X64 CLANG x86-64-v2" WINDOWS -a MACOS -a ANDROID -a x86-64 -a x86-64-v3 -a)
scfa_plant("says nothing about LINUX X64 CLANG x RACES" WINDOWS -a MACOS -a ANDROID -a LINUX+PLAY -a)
# two answers are as good as each other
scfa_plant("both fit WINDOWS X64" WINDOWS -a LINUX -a MACOS -a ANDROID -a X64 -b)
scfa_plant("both fit ANDROID" WINDOWS -a LINUX -a MACOS -a ANDROID -a NDK -b)
scfa_plant("both fit LINUX X64 CLANG x86-64-v3" WINDOWS -a LINUX -a MACOS -a ANDROID -a x86-64-v3 -b)
scfa_plant("both fit WINDOWS X86 CLANG x DEV" WINDOWS -a LINUX -a MACOS -a ANDROID -a DEV -b)
# a value that no dimension has, two of one, a condition or an option too few, a reason that is none
scfa_plant("LINUXX.* is no value" WINDOWS -a LINUXX -a MACOS -a ANDROID -a)
scfa_plant("ARM65.* is no value" WINDOWS -a LINUX -a MACOS -a ANDROID -a WINDOWS+ARM65 -b)
scfa_plant("two values of SYSTEM" WINDOWS -a LINUX -a MACOS+ANDROID -a)
scfa_plant("is there twice" WINDOWS -a LINUX -a MACOS -a ANDROID -a WINDOWS+X86 -b X86+WINDOWS -c)
scfa_plant("stands behind no condition" -a WINDOWS -a LINUX -a MACOS -a ANDROID -a)
scfa_plant("nothing stands behind LINUX" WINDOWS -a LINUX MACOS -a ANDROID -a)
scfa_plant("is no reason" WINDOWS "-- no" LINUX -a MACOS -a ANDROID -a)
# people get a game with a switch whose games nobody played, for one pair of a system that has them for another
function(scfa_plant_played says pair games)
  set(SCFA_PLANTING ON)
  _scfa_start_plant()
  get_property(played GLOBAL PROPERTY "SCFA_PLAYED_THINLTO_WINDOWS+X64")
  get_property(switches GLOBAL PROPERTY SCFA_PLAYED)
  get_property(unplayed GLOBAL PROPERTY SCFA_UNPLAYED)
  get_property(unplayed_x64 GLOBAL PROPERTY "SCFA_UNPLAYED_WINDOWS+X64")
  _scfa_store_replay(THINLTO WINDOWS+X64 "")
  if(pair)
    scfa_played(THINLTO "${pair}" "${games}")
  else()
    scfa_look_at_played()
  endif()
  _scfa_store_replay(THINLTO WINDOWS+X64 "${played}")
  _scfa_replay_lists("${switches}" "${unplayed}")
  _scfa_store_unplayed(WINDOWS+X64 "${unplayed_x64}")
  get_property(said GLOBAL PROPERTY SCFA_PLANTED)
  if(NOT "${said}" MATCHES "${says}" OR (says STREQUAL "^$" AND NOT "${said}" STREQUAL ""))
    scfa_fault(option-row FOUND "cmake/options/settings.cmake does not say \"${says}\" about ${pair} ${games}, but: ${said}"
      NEEDED "the reader to say \"${says}\" about ${pair} ${games}" NEXT "Correct the row or the reader, so they agree")
  endif()
endfunction()
scfa_plant_played("WINDOWS X64 with THINLTO, and no recorded" "" "")
scfa_plant_played("^$" WINDOWS+X64 "28013263 28016454 28063699 (https://example.org/x)")
scfa_plant_played("^$" WINDOWS+X64 "GAP (https://example.org/x)")
scfa_plant_played("does not name three replays" WINDOWS+X64 "GAP")
scfa_plant_played("is no pair" WINDOWS "28013263 28016454 28063699 (https://example.org/x)")
scfa_plant_played("does not name three replays" WINDOWS+X64 "28013263 28016454 (https://example.org/x)")
scfa_plant_played("does not name three replays" WINDOWS+X64 "28013263 28016454 28063699")
scfa_plant_duplicate_switch()
set(_file fast) # there a reason says where it was seen
scfa_plant("does not say" WINDOWS "-- nobody has tried it" LINUX -a MACOS -a ANDROID -a)
scfa_plant("does not say" WINDOWS "-- it is slower (docs/NoSuchPage.md)" LINUX -a MACOS -a ANDROID -a)
scfa_plant("" WINDOWS "-- it is slower (docs/development/BUILDING.md)" LINUX "-- it is slower (https://example.org/x)" MACOS -a ANDROID -a)
set(_file "")
# the condition that names the most decides, wherever it stands
foreach(_pair "WINDOWS;X86;x86-sse2;CLANG;PLAY;-e" "WINDOWS;X64;x86-64-v3;CLANG;PLAY;-f" "WINDOWS;X64;x86-64;CLANG;PLAY;-a"
    "WINDOWS;X86;x86-sse2;CLANG;RACES;-g")
  list(POP_BACK _pair _should)
  scfa_answer(_is "plant 1" "${_pair}")
  if(NOT _is STREQUAL _should)
    scfa_fault(option-row FOUND "cmake/options/settings.cmake gives ${_is} for ${_pair}, not ${_should}"
      NEEDED "${_should} for ${_pair}" NEXT "Correct the condition that decides, in cmake/settings")
  endif()
endforeach()
# a computer is recognised by what its system says, and a newer one than all rows takes the newest row
foreach(_told "MACOS;ARM64;apple-m1;Apple M1 Pro" "MACOS;ARM64;apple-m4;Apple M4 Max" "MACOS;ARM64;apple-m5;Apple M11"
    "MACOS;ARM64;apple-m1;VirtualApple @ 2.50GHz processor" "WINDOWS;X64;x86-64;0 2 3 6 10" "WINDOWS;X64;x86-64-v2;10 36 37 38"
    "WINDOWS;X64;x86-64-v3;10 36 37 38 40" "WINDOWS;X64;x86-64;10 40" "WINDOWS;X86;x86-sse2;10 36 37 38 40"
    "LINUX;X64;x86-64;fpu sse sse2 avx2"
    "LINUX;X64;x86-64-v3;cx16 lahf_lm popcnt sse4_1 sse4_2 ssse3 abm avx avx2 bmi1 bmi2 f16c fma movbe xsave")
  list(GET _told 0 _system)
  list(GET _told 1 _arch)
  list(GET _told 2 _should)
  list(GET _told 3 SCFA_PROCESSOR_FACTS)
  scfa_processor_here(_is "${_system}" "${_arch}")
  if(NOT _is STREQUAL _should)
    scfa_fault(option-row FOUND "cmake/options/settings.cmake takes ${_system} \"${SCFA_PROCESSOR_FACTS}\" for ${_is}, not ${_should}"
      NEEDED "${_should} for ${_system}" NEXT "Correct the processor row that matches these facts")
  endif()
endforeach()
unset(SCFA_PROCESSOR_FACTS)
# the cache of a folder from before the switches stood in cmake/settings: only what somebody chose stays in it
scfa_prove_stored_profiles()

function(scfa_plant_cache variable type value text should)
  set(${variable} "${value}" CACHE ${type} "${text}")
  scfa_forget_old_defaults(/stored)
  get_property(left CACHE ${variable} PROPERTY VALUE) # "" when it is gone
  if(NOT "${left}" STREQUAL should)
    scfa_fault(option-row FOUND "scfa_forget_old_defaults leaves ${variable}=\"${left}\" of ${value} (${text}), not \"${should}\""
      NEEDED "${variable} to become \"${should}\"" NEXT "Correct scfa_forget_old_defaults, in cmake/options/stored-profiles.cmake")
  endif()
  unset(${variable} CACHE)
endfunction()
set(_told "No help, variable specified on the command line.")
scfa_plant_cache(SCFA_THINLTO BOOL ON "ThinLTO as well" "")
scfa_plant_cache(SCFA_WHOLE_PROGRAM_VTABLES BOOL ON "Devirtualize calls" "")
scfa_plant_cache(SCFA_ASAN BOOL OFF "Build with AddressSanitizer" "")
scfa_plant_cache(SCFA_ASAN BOOL ON "Build with AddressSanitizer" ON)
scfa_plant_cache(SCFA_THINLTO BOOL OFF "ThinLTO as well" OFF)
scfa_plant_cache(SCFA_THINLTO BOOL ON "${_told}" ON)
scfa_plant_cache(SCFA_THINLTO STRING ON "Optimize across files" ON)
scfa_plant_cache(SCFA_PGO_PROFILE FILEPATH /stored/a.profdata "" /stored/a.profdata) # no mode: the folder stays as it was
set(SCFA_MODE RELEASE)
set(_then "Merged LLVM profile to optimise with")
scfa_plant_cache(SCFA_PGO_PROFILE FILEPATH /stored/a.profdata "${_then}" "")
scfa_plant_cache(SCFA_PGO_PROFILE FILEPATH /mine/a.profdata "${_then}" /mine/a.profdata)
scfa_plant_cache(SCFA_PGO_PROFILE FILEPATH /stored/a.profdata "${_told}" /stored/a.profdata)
scfa_plant_cache(SCFA_PGO_PROFILE FILEPATH /stored/a.profdata "A profile of your own" /stored/a.profdata)
unset(SCFA_MODE)

# Sets <out> to a regular expression that matches <text> alone.
if(NOT DEFINED PLACE)
  message(STATUS "cmake/settings is right, and its reader finds each fault that was planted")
  return()
endif()

# ---- What the build is ----

string(REPLACE "+" ";" PLACE "${PLACE}")
string(REPLACE "+" ";" ON "${ON}")
list(LENGTH PLACE _count)
if(NOT _count EQUAL 5)
  scfa_fault(option-row FOUND "PLACE is \"${PLACE}\", not a system, an architecture, a processor, a compiler and a mode"
    NEEDED "five parts: system, architecture, processor, compiler, mode" NEXT "Give PLACE in that form, as the head of this file says")
endif()
list(GET PLACE 0 SYSTEM)
list(GET PLACE 1 ARCH)
list(GET PLACE 2 PROCESSOR)
get_property(OF_PROCESSOR GLOBAL PROPERTY "SCFA_PROCESSOR_${PROCESSOR}_${SYSTEM}")
if("${OF_PROCESSOR}" STREQUAL "")
  scfa_fault(option-row FOUND "cmake/settings/processors.cmake has no \"${PROCESSOR}\" for ${SYSTEM}"
    NEEDED "a row for ${PROCESSOR} on ${SYSTEM}" NEXT "Write it in cmake/settings/processors.cmake")
elseif("${OF_PROCESSOR}" MATCHES "^-- ")
  set(OF_PROCESSOR "")
endif()

# ---- What a command has to have ----

# Leaves the end of the command in <name>, where the program and its file stand.
function(_scfa_end_of name)
  string(LENGTH "${${name}}" length)
  if(length GREATER 300)
    math(EXPR from "${length} - 300")
    string(SUBSTRING "${${name}}" ${from} -1 end)
    set(${name} "..${end}" PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to what is wrong with <lines>, commands of one <kind>: a text for people, "" when all is right.
function(scfa_wrong_settings out kind lines options opposite)
  # NOT_ITS_SPEED: a project of others can have a level of its own. EACH_ARGUMENT: a target of ours, which has only what a row knows.
  cmake_parse_arguments(PARSE_ARGV 5 s "NOT_ITS_SPEED;EACH_ARGUMENT" "" "")
  # A path with spaces is one word in quotes, and what follows a space in it is no option: `/games -mine/include`. Only its
  # beginning stays. In compile_commands.json a quote has a backslash, and one without begins a whole command.
  set(quote "\"")
  if(kind STREQUAL "compile")
    set(quote "\\\\\"")
  endif()
  string(REGEX REPLACE "(${quote}(/[^ :=\"]*|[A-Za-z]:[^ \"]*)) [^\"]*(${quote})" "\\1\\3" lines "${lines}")
  if(kind STREQUAL "compile")
    string(REPLACE "\\\"" "\"" lines "${lines}") # an option whose path has a space stands in quotes too
  endif()
  set(wrong "")
  if(s_EACH_ARGUMENT)
    scfa_unknown_arguments(wrong ${kind} "${lines}" "${ON}" "${PLACE}" "${OF_PROCESSOR}")
  endif()
  foreach(option IN LISTS options OF_PROCESSOR)
    scfa_literal(literal "${option}")
    set(without "${lines}")
    list(FILTER without EXCLUDE REGEX "[ \"]${literal}[ \"]")
    list(LENGTH without count)
    if(count)
      list(GET without 0 first)
      get_property(row GLOBAL PROPERTY "WHAT_${option}")
      get_property(what GLOBAL PROPERTY "SCFA_SETTING_${row}_WHAT")
      _scfa_end_of(first)
      string(APPEND wrong "\n  ${option} is missing in ${count} kinds of commands (${row}: ${what}), first:\n    ${first}")
    endif()
  endforeach()
  get_property(named GLOBAL PROPERTY NAMED_BY_A_ROW)
  foreach(option IN LISTS OF_PROCESSOR named) # the ones that somebody chose
    string(REPLACE " ${option} " " " lines "${lines}")
  endforeach()
  string(REGEX REPLACE " --target=((x86_64|i686)-w64-windows-gnu|(aarch64|x86_64)-none-linux-android[0-9]+) " " " lines "${lines}") # that of the toolchain file
  get_property(nevers GLOBAL PROPERTY SCFA_NEVERS)
  foreach(number IN LISTS nevers ITEMS opposite order)
    set(judged "${lines}")
    if(number STREQUAL "opposite")
      if(opposite STREQUAL "") # none of the options has one
        continue()
      endif()
      set(expression "${opposite}")
      set(what "it takes back an option of cmake/settings")
    elseif(number STREQUAL "order")
      set(expression "(/clang:)?-ffp-contract=off[ \"].*[ \"](/clang:)?(-ffp-model=[a-z]+|/fp:[a-z]+)")
      set(what "a model of floating point behind -ffp-contract=off allows the fused operation again")
    else()
      get_property(expression GLOBAL PROPERTY SCFA_NEVER_${number}_EXPRESSION)
      get_property(what GLOBAL PROPERTY SCFA_NEVER_${number}_WHAT)
      get_property(when GLOBAL PROPERTY SCFA_NEVER_${number}_WHEN)
      if(when AND (s_NOT_ITS_SPEED OR NOT "${when}" IN_LIST ON))
        continue()
      endif()
      scfa_lines_for_never(judged ${number} ${kind} "${lines}")
    endif()
    set(with "${judged}")
    list(FILTER with INCLUDE REGEX "[ \"]${expression}[ \"]")
    list(LENGTH with count)
    if(count)
      list(GET with 0 first)
      string(REGEX MATCH "[ \"]${expression}[ \"]" found "${first}")
      _scfa_end_of(first)
      string(APPEND wrong "\n  ${found} must not be there (${what}), but is in ${count} kinds of commands, first:\n    ${first}")
    endif()
  endforeach()
  get_property(in_a_row GLOBAL PROPERTY IN_A_ROW)
  get_property(only GLOBAL PROPERTY SCFA_ONLY_BY_ROWS)
  foreach(number IN LISTS only)
    get_property(expression GLOBAL PROPERTY SCFA_ONLY_BY_ROW_${number}_EXPRESSION)
    get_property(what GLOBAL PROPERTY SCFA_ONLY_BY_ROW_${number}_WHAT)
    get_property(unless GLOBAL PROPERTY SCFA_ONLY_BY_ROW_${number}_UNLESS)
    string(REGEX MATCHALL "[ \"]${expression}[^ \";]*" found "${lines}")
    list(REMOVE_DUPLICATES found)
    foreach(option IN LISTS found)
      string(SUBSTRING "${option}" 1 -1 option)
      if(option IN_LIST in_a_row OR (unless AND option MATCHES "^(${unless})"))
        continue()
      endif()
      scfa_literal(literal "${option}")
      set(with "${lines}")
      list(FILTER with INCLUDE REGEX "[ \"]${literal}[ \"]")
      list(LENGTH with count)
      list(GET with 0 first)
      _scfa_end_of(first)
      string(APPEND wrong "\n  ${option} is in no row of cmake/settings (${what}), but in ${count} kinds of commands, first:\n    ${first}")
    endforeach()
  endforeach()
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()

# ---- A released game ----

get_property(OBLIGATORY GLOBAL PROPERTY SCFA_RELEASED_SWITCHES)

# Sets <out> to what a released game of this system would lack with <switches> and <processor>.
function(scfa_released_without out switches processor)
  set(lacks "")
  foreach(switch IN LISTS OBLIGATORY)
    scfa_answer(needed "released-${switch}" "${PLACE}")
    get_property(what GLOBAL PROPERTY "SCFA_RELEASED_${switch}_WHAT")
    if(needed STREQUAL "yes" AND NOT switch IN_LIST switches)
      string(APPEND lacks "\n  ${switch}: ${what}")
    endif()
  endforeach()
  scfa_processor_release(state reason "${processor}" ${SYSTEM})
  if(NOT state STREQUAL "released")
    string(APPEND lacks "\n  a processor whose games people get: ${processor} is ${state}, ${reason}")
  endif()
  set(${out} "${lacks}" PARENT_SCOPE)
endfunction()

if("RELEASED" IN_LIST ON)
  foreach(switch IN LISTS OBLIGATORY)
    scfa_answer(needed "released-${switch}" "${PLACE}")
    set(planted ${OBLIGATORY})
    list(REMOVE_ITEM planted ${switch})
    scfa_released_without(lacks "${planted}" "${PROCESSOR}")
    if(needed STREQUAL "yes" AND NOT lacks MATCHES "\n  ${switch}: ")
      scfa_fault(option-effect FOUND "cmake/options/check-settings.cmake does not see that a released game is built without ${switch}"
        NEEDED "the lacks to name ${switch}" NEXT "Correct scfa_released_without, in cmake/options/released.cmake")
    endif()
  endforeach()
  scfa_released_without(lacks "${ON}" "${PROCESSOR}")
  if(lacks)
    scfa_fault(option-effect FOUND "This game is for people to download (SCFA_RELEASED) and is built without:${lacks}"
      NEEDED "every switch that a released game takes, or a said reason in cmake/settings/released.cmake"
      NEXT "Take the preset for released games, or say there why ${SYSTEM} ${ARCH} does without (docs/rules/every-possible-optimization-is-on-by-default.md)")
  endif()
endif()

# ---- The check itself, first: a command with every option passes, and without any one of them, or with a wrong one, not ----

foreach(kind IN ITEMS compile link)
  scfa_read_what_is_needed(${kind})
  list(JOIN ${kind}_options " " whole)
  list(JOIN OF_PROCESSOR " " processor)
  set(whole " ${whole} ${processor} ")
  scfa_wrong_settings(wrong ${kind} "${whole}" "${${kind}_options}" "${${kind}_opposite}")
  if(wrong)
    scfa_fault(option-row FOUND "cmake/options/check-settings.cmake refuses a right command:${wrong}"
      NEEDED "a right command to pass" NEXT "Correct the rows or _scfa_words_of_rows, so they agree")
  endif()
  scfa_wrong_settings(wrong ${kind} "${whole}" "" "" EACH_ARGUMENT)
  if(wrong)
    scfa_fault(option-row FOUND "the gate does not know an option of a row:${wrong}"
        NEEDED "a look at every argument" NEXT "Correct _scfa_words_of_rows, in cmake/options/unknown-arguments.cmake")
  endif()
  # A checkout may stand in a folder whose name has a space. CMake then writes -I"/a b/c".
  set(quote "\"")
  if(kind STREQUAL "compile")
    set(quote "\\\"") # as it stands in the file
  endif()
  scfa_wrong_settings(wrong ${kind} "${whole}-I${quote}/a b/c${quote} -I${quote}C:/a b${quote} " "" "" EACH_ARGUMENT)
  if(wrong)
    scfa_fault(option-row FOUND "the gate takes the beginning of an option whose path has a space for an option:${wrong}"
      NEEDED "the option with its path" NEXT "Correct scfa_unknown_arguments, in cmake/options/unknown-arguments.cmake")
  endif()
  foreach(plant IN ITEMS "-finvented" "\"-finvented\"" "-Wl,--invented" "--invented=1" "-finvented${quote}/a b${quote}")
    scfa_wrong_settings(wrong ${kind} "${whole}${plant} " "" "" EACH_ARGUMENT)
    if(NOT wrong MATCHES "invented(=1|/a)? is in no row of cmake/settings")
      scfa_fault(option-row FOUND "the gate lets ${plant} pass, which no row knows:${wrong}"
        NEEDED "a look at every argument" NEXT "Give scfa_unknown_arguments its look back, in cmake/options/unknown-arguments.cmake")
    endif()
  endforeach()
  set(paths "-I${quote}/a -mine b/c${quote} -x ${quote}C:/a -mine${quote} ")
  scfa_wrong_settings(wrong ${kind} "${whole}${paths}" "${${kind}_options}" "${${kind}_opposite}")
  if(wrong)
    scfa_fault(option-row FOUND "cmake/options/check-settings.cmake takes a part of a path for an option:${wrong}"
      NEEDED "a path with a space to stay one word" NEXT "Correct the word-splitting of commands, in cmake/options/check-settings.cmake")
  endif()
  scfa_wrong_settings(wrong ${kind} " ${quote}-x=C:/a b/c${quote} ${processor} " "-x=C:/a b/c" "")
  if(wrong)
    scfa_fault(option-row FOUND "cmake/options/check-settings.cmake does not find an option whose path has a space:${wrong}"
      NEEDED "the option of a path with a space to be found" NEXT "Correct the word-splitting of commands, in cmake/options/check-settings.cmake")
  endif()
  foreach(between IN ITEMS "-ffast-math" "${quote}-ffast-math${quote}")
    scfa_wrong_settings(wrong ${kind} "${whole}${paths}${between} ${paths}" "" "${${kind}_opposite}")
    if(NOT wrong)
      scfa_fault(option-row FOUND "cmake/options/check-settings.cmake does not see ${between} between two paths with spaces"
        NEEDED "${between} to be seen between the paths" NEXT "Correct the word-splitting of commands, in cmake/options/check-settings.cmake")
    endif()
  endforeach()
  foreach(option IN LISTS ${kind}_options)
    string(REPLACE " ${option} " " " planted "${whole}")
    scfa_wrong_settings(wrong ${kind} "${planted}" "${option}" "${${kind}_opposite}")
    if(NOT wrong)
      scfa_fault(option-row FOUND "cmake/options/check-settings.cmake does not see that ${option} is missing"
        NEEDED "a command without ${option} to be refused" NEXT "Correct scfa_wrong_settings, in cmake/options/check-settings.cmake")
    endif()
  endforeach()
  set(plants "")
  get_property(nevers GLOBAL PROPERTY SCFA_NEVERS)
  foreach(number IN LISTS nevers)
    get_property(like GLOBAL PROPERTY SCFA_NEVER_${number}_LIKE)
    get_property(when GLOBAL PROPERTY SCFA_NEVER_${number}_WHEN)
    if(NOT when OR "${when}" IN_LIST ON)
      list(APPEND plants ${like})
    endif()
  endforeach()
  get_property(only GLOBAL PROPERTY SCFA_ONLY_BY_ROWS)
  foreach(number IN LISTS only)
    get_property(like GLOBAL PROPERTY SCFA_ONLY_BY_ROW_${number}_LIKE)
    list(APPEND plants ${like})
  endforeach()
  if(kind STREQUAL "compile")
    list(APPEND plants -fstrict-aliasing /clang:-fbuiltin-sin -ffp-model=precise)
  endif()
  foreach(plant IN LISTS plants)
    scfa_wrong_settings(wrong ${kind} "${whole}${plant} " "" "${${kind}_opposite}")
    if(NOT wrong)
      scfa_fault(option-row FOUND "cmake/options/check-settings.cmake lets ${plant} pass"
        NEEDED "a command with ${plant} to be refused" NEXT "Correct scfa_wrong_settings, in cmake/options/check-settings.cmake")
    endif()
  endforeach()
endforeach()

scfa_unknown_arguments(wrong link " -Wl,-mllvm,-use-source-filename-for-promoted-locals " "PROFILE_NAMES;THINLTO"
  "LINUX;X64;x86-64;CLANG;PLAY" "")
if(NOT wrong MATCHES "was tried and REFUSED \\(the row names-by-source")
  scfa_fault(option-row FOUND "the gate does not name the row that has refused an option:${wrong}"
        NEEDED "a look at every argument" NEXT "Give scfa_refused_options its look back, in cmake/options/unknown-arguments.cmake")
endif()

# What the NDK writes is known on Android alone.
foreach(system IN ITEMS LINUX ANDROID)
  scfa_unknown_arguments(wrong_${system} compile " -no-canonical-prefixes " "" "${system};X64;x86-64;CLANG;PLAY" "")
endforeach()
if(wrong_ANDROID OR NOT wrong_LINUX)
  scfa_fault(option-row FOUND "a row of cmake/settings/given.cmake for Android counts so: ${wrong_ANDROID}; and on Linux: ${wrong_LINUX}"
    NEEDED "a row that counts for the systems that it names" NEXT "Correct _scfa_given_places, in cmake/options/unknown-arguments.cmake")
endif()

# ---- The commands ----

# What can stand behind the name of the source at the end of a line: a path with spaces is in quotes.
set(END "[\\ \"',]*$")

# Leaves of the commands in the list <name> those whose source is in src or tools of the checkout <source>.
function(scfa_own_sources name source)
  scfa_literal(here "${source}")
  string(REPLACE "/" "[/\\]+" here "${here}")
  set(lines "${${name}}")
  list(FILTER lines INCLUDE REGEX "[ \"']${here}[/\\]+(src|tools)[/\\][^ ]*\\.(c|cc|cpp|cxx)${END}")
  set(${name} "${lines}" PARENT_SCOPE)
endfunction()
set(_quote "\\\"") # as it stands in the file
foreach(plant IN ITEMS "/a b;-c ${_quote}/a b/src/x.cpp${_quote}\"," "/a;-c /a/tools/b/x.c\","
    "C:/a b;-c -- ${_quote}C:\\\\a b\\\\src\\\\x.cpp${_quote}\",")
  list(GET plant 0 source)
  list(GET plant 1 others)
  set(ours "${others}")
  scfa_own_sources(ours "${source}")
  scfa_own_sources(others "${source}/other")
  if(NOT ours OR others)
    scfa_fault(option-row FOUND "cmake/options/check-settings.cmake does not know which sources are in ${source}"
      NEEDED "the sources of ${source} to be known" NEXT "Correct scfa_own_sources, in cmake/options/check-settings.cmake")
  endif()
endforeach()

# Leaves one of the commands in the list <name> that differ in nothing but their file: a few dozen of some thousands. Only
# the names of the object and of the source go. An option between or behind them stays, and is judged like any other.
function(scfa_one_of_each name)
  string(REGEX REPLACE " (-o |/Fo)([^ ;]*\\.dir)[^ ;]*" " \\1\\2 " lines "${${name}}")
  string(REGEX REPLACE " -c( --)? (\\\\\"[^;\"]*\\\\\"|[^ ;\"]+)" " -c " lines "${lines}")
  list(REMOVE_DUPLICATES lines)
  set(${name} "${lines}" PARENT_SCOPE)
endfunction()
set(lines "x -a -o x.dir/a.o -c /a.c\"," "x -a -o x.dir/b.o -c ${_quote}/b c/b.c${_quote}\"," "x -a -o x.dir/b.o -b -c /b.c\","
  "x -a /Fox.dir/a.o -c -- C:/a.c\"," "x -a /Fox.dir/b.o -c -- ${_quote}C:/b c/b.c${_quote}\"," "x -a /Fox.dir/b.o -b -c -- C:/b.c\",")
scfa_one_of_each(lines)
if(NOT lines STREQUAL "x -a -o x.dir  -c \",;x -a -o x.dir  -b -c \",;x -a /Fox.dir  -c \",;x -a /Fox.dir  -b -c \",")
  scfa_fault(option-row FOUND "cmake/options/check-settings.cmake no longer keeps what stands behind the name of an object: ${lines}"
    NEEDED "what stands behind the name of an object to stay" NEXT "Correct scfa_one_of_each, in cmake/options/check-settings.cmake")
endif()

# The plants above try the rows as they are. The build that is judged now may override one of them.
include("${CMAKE_CURRENT_LIST_DIR}/option-override.cmake")
scfa_override_options("${OPTION_OVERRIDE}" "${PLACE}")
foreach(kind IN ITEMS compile link) # they were read above, before a row had its other words
  scfa_read_what_is_needed(${kind})
endforeach()

scfa_prove_interpreter_commands("${END}")

# A command that ends in another word than its source is in none of the lists below, so nothing would judge it. The one
# for a resource of Windows ends in its object, as windres takes it.
file(STRINGS "${BUILD}/compile_commands.json" unread ENCODING UTF-8 REGEX "\"command\": ")
list(FILTER unread EXCLUDE REGEX "\\.(c|cc|cpp|cxx|m|mm|s|S|rc[.]res)${END}")
if(unread)
  list(GET unread 0 first)
  _scfa_end_of(first)
  scfa_fault(option-row FOUND "cmake/options/check-settings.cmake cannot read a command that does not end in the name of its source:\n  ${first}"
    NEEDED "every command to end in the name of its source" NEXT "Name the source at the end of the command, or teach this check its ending")
endif()

scfa_look_for_a_file_of_options("${BUILD}" "${END}")

# The engine's own sources. A list takes each line as one entry only without `;` and square brackets.
file(STRINGS "${BUILD}/compile_commands.json" compile ENCODING UTF-8 REGEX "\"command\": .*[/\\]scfa_(sim|engine|client_objs)\\.dir[/\\].*\\.(c|cc|cpp|cxx)${END}")
list(LENGTH compile sources)
if(sources LESS 500)
  scfa_fault(option-row FOUND "Only ${sources} commands of the engine are in ${BUILD}/compile_commands.json: its targets have other names now."
    NEEDED "the engine's commands under their targets' names" NEXT "Name them in cmake/options/check-settings.cmake")
endif()
set(compile_c "${compile}")
list(FILTER compile_c INCLUDE REGEX "\\.c${END}")
list(FILTER compile EXCLUDE REGEX "\\.c${END}")
scfa_interpreter_commands(wrong_interpreter compile "${END}")
scfa_x87_commands(compile "${BUILD}" "${END}" EACH)
scfa_one_of_each(compile)
scfa_one_of_each(compile_c)
scfa_wrong_settings(wrong compile "${compile}" "${compile_options}" "${compile_opposite}" EACH_ARGUMENT)
scfa_wrong_settings(wrong_c compile "${compile_c}" "${compile_options_c}" "${compile_opposite_c}" EACH_ARGUMENT)

# Third-party code and the engine's small libraries. All of it takes the rows FOR everything, and none of it what must never
# be there. What the simulation computes with takes the rows FOR engine as well: that is each library but those that are
# named here, which draw, play sound, test or work on the build's own files.
set(NO_NUMBERS_OF_THE_SIMULATION
  "SDL3-static|FAudio-static|gtest(_main)?|scfa_(directxtex|imgui|client_(imaging|dxc)|server_control|pack_zip|call_hash_hooks|plan|x87_registers|fake_steam|fontfuzz)[a-z_]*|[a-z0-9_]+_tests?")
file(STRINGS "${BUILD}/compile_commands.json" others ENCODING UTF-8 REGEX "\"command\": .*\\.(c|cc|cpp|cxx)${END}")
list(FILTER others EXCLUDE REGEX "[/\\]scfa_(sim|engine|client_objs)\\.dir[/\\]")
scfa_x87_commands(others "${BUILD}" "${END}")
list(LENGTH others count)
math(EXPR sources "${sources} + ${count}")
# The sources of this repository, whatever program they are compiled into. A test may go without.
set(ours "${others}")
scfa_own_sources(ours "${SOURCE}")
list(FILTER ours EXCLUDE REGEX "[/\\\\]([a-z0-9_]+_tests?|scfa_fontfuzz|scfa_x87_[a-z_]+)\\.dir[/\\\\]")
scfa_one_of_each(ours)
scfa_needed(strict opposite_strict compile OFF everything ours)
scfa_wrong_settings(wrong_others compile "${ours}" "${strict}" "${opposite_strict}" NOT_ITS_SPEED)
string(APPEND wrong "${wrong_interpreter}")
string(APPEND wrong "${wrong_others}")
scfa_one_of_each(others)
scfa_needed(everything opposite_everything compile OFF everything)
scfa_wrong_settings(wrong_others compile "${others}" "${everything}" "${opposite_everything}" NOT_ITS_SPEED)
string(APPEND wrong "${wrong_others}")
list(FILTER others EXCLUDE REGEX "[/\\](${NO_NUMBERS_OF_THE_SIMULATION})\\.dir ")
scfa_needed(engine opposite_engine compile OFF everything engine)
scfa_wrong_settings(wrong_others compile "${others}" "${engine}" "${opposite_engine}" NOT_ITS_SPEED)
string(APPEND wrong "${wrong_others}")

scfa_recorded_program_link_commands(link "${BUILD}" "${PROGRAM_NAMES}" "${CONFIGURATION}")
string(REGEX REPLACE " -Xlinker ([^ ]+)" " -Wl,\\1" link "${link}") # CMake writes those of a property so, for the same word
scfa_wrong_settings(wrong_link link "${link}" "${link_options}" "${link_opposite}" EACH_ARGUMENT)

if(wrong OR wrong_c OR wrong_link)
  scfa_fault(option-row FOUND "The engine is not built with its settings (${SYSTEM} ${ARCH}):${wrong}${wrong_c}${wrong_link}"
    NEEDED "every command built with its settings, which stand in cmake/settings, the one place for them"
    NEXT "Correct the command, or the row in cmake/settings (docs/rules/every-build-setting-stands-in-cmake-settings.md, docs/rules/no-compiler-option-may-change-simulation-results.md, docs/rules/a-warning-stops-the-build.md)")
endif()
list(LENGTH link programs)
message(STATUS "Settings of the engine: ${sources} sources and ${programs} programs are right (${SYSTEM} ${ARCH}, ${PROCESSOR})")
