# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Plants a fault into each field of a row of cmake/settings, and an old proof under a changed option, and stops when the
# reader (cmake/options/row-fields.cmake) does not name it. For cmake/options/check-settings.cmake, at every run.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row
include_guard(GLOBAL)

# Reads a row of scfa_setting or scfa_never with <words> behind its name, and stops when the reader does not say <says>
# about it, or says anything when <says> is "". The row is forgotten again.
include("${CMAKE_CURRENT_LIST_DIR}/../base/rows/owners.cmake")
function(_scfa_plant_row command says)
  set(SCFA_PLANTING ON)
  _scfa_start_plant()
  get_property(number GLOBAL PROPERTY SCFA_PLANTED_ROWS)
  math(EXPR number "${number} + 1")
  set_property(GLOBAL PROPERTY SCFA_PLANTED_ROWS "${number}")
  foreach(list IN ITEMS ROWS SETTINGS NEVERS GIVENS ONLY_BY_ROWS DIMENSION_PROCESSOR)
    get_property(SCFA_${list} GLOBAL PROPERTY "SCFA_${list}")
  endforeach()
  scfa_allow_dispatch("${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${command}")
  cmake_language(CALL ${command} "planted-${number}" ${ARGN})
  _scfa_restore_option_lists("${SCFA_ROWS}" "${SCFA_SETTINGS}" "${SCFA_DIMENSION_PROCESSOR}")
  _scfa_restore_expression_lists("${SCFA_NEVERS}" "${SCFA_GIVENS}" "${SCFA_ONLY_BY_ROWS}")
  get_property(said GLOBAL PROPERTY SCFA_PLANTED)
  if(says STREQUAL "" AND NOT "${said}" STREQUAL "")
    scfa_fault(option-row FOUND "cmake/options/row-fields.cmake refuses a right row, ${ARGN}: ${said}"
      NEEDED "a reader that lets a right row pass" NEXT "Correct the reader, or the right row here")
  elseif(NOT "${said}" MATCHES "${says}")
    scfa_fault(option-row FOUND "cmake/options/row-fields.cmake does not say \"${says}\" about ${ARGN}, but: ${said}"
      NEEDED "a reader that finds each planted fault" NEXT "Give the reader its look back")
  endif()
endfunction()

# Plants the right row with <new> in the place of <old>, words that follow each other in it, separated by semicolons.
function(_scfa_plant_change says old new)
  get_property(right GLOBAL PROPERTY SCFA_RIGHT_ROW)
  string(FIND ";${right};" ";${old};" at)
  if(at EQUAL -1)
    scfa_fault(option-row FOUND "\"${old}\" is not in the right row: ${right}" NEEDED "a fault that changes the row"
      NEXT "Plant it into words that the right row has")
  endif()
  if(NOT new STREQUAL "")
    string(PREPEND new ";")
  endif()
  string(REPLACE ";${old};" "${new};" words ";${right};")
  string(REGEX REPLACE "^;|;$" "" words "${words}")
  _scfa_plant_row(scfa_setting "${says}" ${words})
endfunction()

# scfa_only_by_a_row, whose first word is an expression and not the name of a row.
function(_scfa_only_planted name)
  scfa_only_by_a_row("${name}" ${ARGN})
endfunction()

# A row and a manual whose name is there already.
function(_scfa_setting_again name)
  _scfa_note_row("${name}")
  scfa_setting("${name}" ${ARGN})
endfunction()
function(_scfa_never_again name)
  _scfa_note_row("${name}")
  scfa_never("${name}" ${ARGN})
endfunction()
function(_scfa_never_with_a_plus name)
  scfa_never("${name}+" ${ARGN})
endfunction()
function(_scfa_manual_again name)
  scfa_manual(clang ${ARGN})
endfunction()

function(scfa_plant_rows)
  set_property(GLOBAL PROPERTY SCFA_PLANTED_ROWS 0)
  set(proof PROOF LINUX OF 000000000000 WITH "maker 1.2.3" ON 2026-01-31 GIVES "something that was seen" NOT
    "something that was not seen" SEEN "docs/README.md#start")
  set(row TAKEN compile "it does a thing" FOR everything WHY "it has a good reason" MANUAL "clang/Page.html#section" GUARD
    cmake/options/check-rows.cmake ${proof} UNPROVED WINDOWS MACOS ANDROID BECAUSE "nobody has tried it"
    WINDOWS -a LINUX -b LINUX+ARM64 "-- it has none there" MACOS -c ANDROID -d)
  # The digest of the right row is asked of the reader: the row with a wrong one is the first fault.
  _scfa_plant_row(scfa_setting "no longer those that the PROOF" ${row})
  scfa_digest_of(digest planted-1 LINUX)
  list(TRANSFORM row REPLACE "^000000000000$" "${digest}")
  set_property(GLOBAL PROPERTY SCFA_RIGHT_ROW "${row}")
  _scfa_plant_row(scfa_setting "" ${row})
  _scfa_plant_row(_scfa_setting_again "it is there twice" ${row})
  _scfa_plant_row(_scfa_manual_again "it is there twice" https://example.org LINUX llvm "a manual of planted words")

  # an option that changed, came, or is for others, under the old proof
  set(old "no longer those that the PROOF of 2026-01-31")
  _scfa_plant_change("${old}" "LINUX;-b" "LINUX;-bb")
  _scfa_plant_change("${old}" "LINUX;-b" "LINUX;-b;-e")
  _scfa_plant_change("${old}" "-- it has none there" "-e")
  _scfa_plant_change("${old}" "ANDROID;-d" "ANDROID;-d;LINUX+DEBUG;-e")
  _scfa_plant_change("${old}" "FOR;everything" "FOR;engine")
  _scfa_plant_change("${old}" "FOR;everything" "FOR;everything;WHEN;OPTIMIZED")
  _scfa_plant_change("${old}" "FOR;everything" "FOR;everything;UNLESS;ASAN")
  _scfa_plant_change("${old}" "FOR;everything" "FOR;everything;LANGUAGES;CXX")
  _scfa_plant_change("${old}" "FOR;everything" "FOR;everything;BY;COMPILE_WARNING_AS_ERROR")
  # an option of another system, and other words, leave it as it is
  _scfa_plant_change("" "MACOS;-c" "MACOS;-cc")
  _scfa_plant_change("" "-- it has none there" "-- it has none in that place")
  _scfa_plant_change("" "it has a good reason" "it has another good reason")

  # each field, missing or without a meaning
  _scfa_plant_change("its verdict is \"\"" "TAKEN" "\"\"")
  _scfa_plant_change("its verdict is \"MAYBE\"" "TAKEN" "MAYBE")
  _scfa_plant_change("none of compile, link" "compile" "compiler")
  _scfa_plant_change("tells a reader nothing" "it does a thing" "thing")
  _scfa_plant_change("FOR says who gets it" "FOR;everything" "")
  _scfa_plant_change("WHY is \"\"" "WHY;it has a good reason" "")
  _scfa_plant_change("WHY is \"tbd: ask" "it has a good reason" "tbd: ask somebody else")
  _scfa_plant_change("WHY says again what it does" "it has a good reason" "it does a thing")
  _scfa_plant_change("it has no MANUAL" "MANUAL;clang/Page.html#section" "")
  _scfa_plant_change("no <manual>/<page>#<section>" "clang/Page.html#section" "clang/Page.html")
  _scfa_plant_change("no <manual>/<page>#<section>" "clang/Page.html#section" "nomanual/Page.html#section")
  _scfa_plant_change("no <manual>/<page>#<section>" "clang/Page.html#section" "https://example.org/page#section")
  _scfa_plant_change("GUARD is \"cmake/no-such.cmake\"" "cmake/options/check-rows.cmake" "cmake/no-such.cmake")
  _scfa_plant_change("a semicolon or a bar" "it has a good reason" "it has a | in it")
  _scfa_plant_change("WHY is there twice" "WHY" "WHY;it is so;WHY")
  # each part of a proof
  foreach(part IN ITEMS OF WITH ON GIVES NOT SEEN)
    list(FIND row ${part} at)
    math(EXPR at "${at} + 1")
    list(GET row ${at} word)
    _scfa_plant_change("its PROOF does not say ${part}" "${part};${word}" "")
  endforeach()
  _scfa_plant_change("follows GIVES of a proof" "GIVES;something that was seen" "GIVES;something that was seen;more of it")
  list(FIND row SEEN at)
  list(SUBLIST row 0 ${at} words)
  _scfa_plant_row(scfa_setting "its last PROOF does not end" ${words})
  _scfa_plant_change("its PROOF does not say PLACES" "PROOF;LINUX" "PROOF")
  _scfa_plant_change("\"HERE\" behind PROOF is no place" "PROOF;LINUX" "PROOF;LINUX;HERE")
  _scfa_plant_change("no tool with its release" "maker 1.2.3" "maker")
  _scfa_plant_change("no day, as" "2026-01-31" "yesterday")
  _scfa_plant_change("GIVES is \"yes\"" "something that was seen" "yes")
  _scfa_plant_change("NOT is \"none yet\"" "something that was not seen" "none yet")
  _scfa_plant_change("neither a link nor a file" "docs/README.md#start" "docs/NoSuchPage.md#start")
  _scfa_plant_change("SEEN is a run" "docs/README.md#start" "https://github.com/a/b/actions/runs/1")
  _scfa_plant_change("BECAUSE is \"tbd\"" "nobody has tried it" "tbd")
  # a place without an answer, one with two, and what a verdict asks for
  _scfa_plant_change("neither PROOF nor UNPROVED for MACOS" "UNPROVED;WINDOWS;MACOS" "UNPROVED;WINDOWS")
  _scfa_plant_change("LINUX.X64 has a PROOF and is UNPROVED" "UNPROVED;WINDOWS" "UNPROVED;WINDOWS;LINUX+X64")
  _scfa_plant_change("AGAIN is for what is not taken" "GUARD" "AGAIN;when there is something new;GUARD")
  foreach(verdict IN ITEMS REFUSED UNDECIDED)
    _scfa_plant_change("AGAIN, what has to change" "TAKEN" "${verdict}")
  endforeach()
  set(words WHY "it has a good reason" MANUAL "clang/Page.html#section" AGAIN "when there is something new")
  _scfa_plant_row(scfa_setting "it is REFUSED without a PROOF" REFUSED compile "it does a thing" FOR everything ${words}
    UNPROVED LINUX BECAUSE "nobody has tried it" LINUX -b)

  # the rows of scfa_never
  set(never -planted "it would do harm" MANUAL "clang/Page.html#section" UNPROVED LINUX BECAUSE "nobody has tried it")
  _scfa_plant_row(scfa_never "" ${never} LIKE -planted)
  _scfa_plant_row(_scfa_never_again "it is there twice" ${never} LIKE -planted)
  _scfa_plant_row(_scfa_never_with_a_plus "so that no link finds its section" ${never} LIKE -planted)
  _scfa_plant_row(scfa_never "no example behind LIKE" ${never})
  list(SUBLIST never 0 4 words)
  _scfa_plant_row(scfa_never "neither PROOF nor UNPROVED" ${words} LIKE -planted)
  list(SUBLIST never 4 4 words)
  _scfa_plant_row(scfa_never "it has no MANUAL" -planted "it would do harm" ${words} LIKE -planted)
  _scfa_plant_row(scfa_written_by_others "" ${never} LIKE -planted)
  _scfa_plant_row(scfa_written_by_others "does not fit -other" ${never} LIKE -planted -other)
  _scfa_plant_row(_scfa_only_planted "no example behind LIKE" "a thing")

  # the processors
  set(systems "")
  get_property(all GLOBAL PROPERTY SCFA_DIMENSION_SYSTEM)
  foreach(system IN LISTS all)
    list(APPEND systems ${system} "-- nobody has one")
  endforeach()
  set(processor ARCH X64 WHAT "a processor" PROVED yes)
  _scfa_plant_row(scfa_processor "" ${processor} ${systems})
  _scfa_plant_row(scfa_processor "ARCH or WHAT is missing" ARCH X64 PROVED yes ${systems})
  _scfa_plant_row(scfa_processor "which has no row above it" ${processor} INCLUDES planted-other ${systems})
  _scfa_plant_row(scfa_processor "PROVED has neither yes" ARCH X64 WHAT "a processor" PROVED perhaps ${systems})
  _scfa_plant_row(scfa_processor "it says nothing about WINDOWS" ${processor})
endfunction()
