include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# What a file in cmake/launch/checks may call. `scfa check` includes such a file for each part and has set for it:
# SCFA_CHECK_PART, its name; SCFA_CHECK_JOB, the one job that was asked for, or ""; SCFA_CHECK_JOBS, how many programs run at
# once; SCFA_CHECK_TEXT, the file with the text of the pull request, or "".
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
# GUARDED(checks): a part says what it needs through scfa_check_needs and runs through scfa_check_run, scfa_check_step,
# scfa_check_command, scfa_check_lint or scfa_check_games, so that nothing is left out without a word.
#   Why: "passed" has to mean that GitHub passes too. A part that skips itself makes that untrue.
#   Evidence: https://github.com/Draiget/scfa-re/issues/610
#   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/launch/check-files.cmake,
#     which .github/workflows/check-files.yml runs
#   To change it: https://github.com/Draiget/scfa-re/blob/master/CONTRIBUTING.md#how-to-connect-a-check
include("${CMAKE_CURRENT_LIST_DIR}/../base/text/matched.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/skipped.cmake")

# Notes that <what> failed in the part that runs, SCFA_CHECK_PART.
function(scfa_check_failed what)
  set_property(GLOBAL APPEND PROPERTY SCFA_CHECK_AGAIN "${SCFA_CHECK_PART}")
  set_property(GLOBAL APPEND_STRING PROPERTY SCFA_CHECK_FAILED "\n  ${SCFA_CHECK_PART}: ${what}")
endfunction()

# Notes why the rest of the part does not run here. The caller sets SCFA_CHECK_LACKS.
function(scfa_check_left_out why)
  if(SCFA_CHECK_JOB) # somebody asked for just this, and GitHub would show it green
    scfa_check_failed("the job ${SCFA_CHECK_JOB} ${why}")
    return()
  endif()
  get_property(runs GLOBAL PROPERTY SCFA_CHECK_RUNS)
  set(rest "")
  if("${runs}" GREATER 0)
    set(rest "the rest ")
  endif()
  set_property(GLOBAL APPEND_STRING PROPERTY SCFA_CHECK_LEFT_OUT "\n  ${SCFA_CHECK_PART}: ${rest}${why}")
endfunction()

# The commands after it are those of the job <job> of the workflow, up to the next such line. A job begins anew: it has a
# computer of its own on GitHub, so what an earlier one lacked or built does not count.
function(scfa_check_job job)
  set(SCFA_CHECK_BUILD "" PARENT_SCOPE)
  set(SCFA_CHECK_FOLDER "build/check-${SCFA_CHECK_PART}-${job}" PARENT_SCOPE)
  if(SCFA_CHECK_JOB AND NOT SCFA_CHECK_JOB STREQUAL "${job}")
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
  else()
    set(SCFA_CHECK_LACKS OFF PARENT_SCOPE)
  endif()
endfunction()

# What the commands after it need. Without one of them they do not run, and the end of `check` says why:
#   SYSTEM <system>...    macos, linux or windows: one of these
#   MACHINE <processor>   arm64 or x64
#   PROGRAMS <name>...    each of these
#   ANDROID               an NDK that is new enough
#   TEXT                  the text of the pull request, whose file is SCFA_CHECK_TEXT
#   TOOLCHAIN             a compiler and a C library that are new enough, where the system's file knows them
function(scfa_check_needs)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  cmake_parse_arguments(needs "ANDROID;TEXT;TOOLCHAIN" "MACHINE" "SYSTEM;PROGRAMS" ${ARGV})
  string(REGEX MATCH "^([a-z]+)-(.*)$" host "${SCFA_HOST}")
  set(system "${CMAKE_MATCH_1}")
  scfa_matched(machine 2)
  set(why "")
  if(needs_SYSTEM AND NOT system IN_LIST needs_SYSTEM)
    list(JOIN needs_SYSTEM " or " systems)
    set(why "needs the system ${systems}")
  endif()
  if(needs_MACHINE AND NOT machine STREQUAL needs_MACHINE)
    string(APPEND why "\nneeds a computer with ${needs_MACHINE}")
  endif()
  foreach(program IN LISTS needs_PROGRAMS)
    scfa_program("${program}" name)
    find_program(found "${name}" NO_CACHE OPTIONAL)
    if(NOT found)
      scfa_install_command("${program}" install)
      string(APPEND why "\nneeds ${program}. To install it: ${install}")
    elseif(program STREQUAL "python3")
      scfa_install_command(python install)
      scfa_python_lacks(lacks "${found}" "${install}")
      if(lacks)
        string(APPEND why "\nneeds ${lacks}")
      endif()
    endif()
    unset(found)
  endforeach()
  if(needs_ANDROID)
    scfa_find_android_ndk(ndk)
    set(revision "")
    if(ndk)
      scfa_android_ndk_revision(revision "${ndk}")
    endif()
    scfa_too_old(lacks ANDROID ndk "${revision}" "the Android NDK" "${SCFA_ANDROID_INSTALLS}")
    if(lacks)
      string(APPEND why "\nneeds ${lacks}")
    endif()
  endif()
  if(needs_TEXT AND NOT SCFA_CHECK_TEXT)
    string(APPEND why "\nneeds the text of the pull request: ${SCFA_COMMAND} check ${SCFA_CHECK_PART} --body <file>")
  endif()
  if(needs_TOOLCHAIN AND NOT why AND COMMAND scfa_toolchain_lacks)
    scfa_toolchain_lacks(lacks)
    if(lacks)
      string(APPEND why "\nneeds ${lacks}")
    endif()
  endif()
  string(REGEX REPLACE "^\n" "" why "${why}")
  string(REPLACE "\n" ", and it " why "${why}")
  if(why)
    scfa_check_left_out("${why}")
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
    return()
  endif()
endfunction()

# Sets <out> to the elements of the list named <list>, each packed, so that one with a semicolon in it stays one on its way
# through ${ARGV}. The caller takes its arguments with PARSE_ARGV, which keeps them apart.
function(scfa_check_words out list)
  set(words "")
  foreach(word IN LISTS ${list})
    scfa_pack(word "${word}")
    list(APPEND words "${word}")
  endforeach()
  set(${out} "${words}" PARENT_SCOPE)
endfunction()

# Says which of <names>, the tests that a command of the part skipped, no row of tests/may-skip.tsv allows here. In a job of
# GitHub that is a failure: else its page would show them as passed. tools/testwatch/TestEnd.cpp judges the GoogleTest
# programs themselves by the same list; this looks at what it does not start (see cmake/launch/skipped.cmake).
function(scfa_look_at_skipped)
  if(NOT ARGN)
    return()
  endif()
  file(READ "${SCFA_ROOT}/tests/may-skip.tsv" list)
  string(REGEX REPLACE "-.*$" "" system "${SCFA_HOST}")
  set(systems all "${SCFA_HOST}" "${system}") # the words of TestEnd.cpp's place, from this computer's host name
  # What a part builds for another system runs here, and has the reasons of that one: the part's name begins with it.
  string(REGEX MATCH "^[a-z0-9]+" of_part "${SCFA_CHECK_PART}")
  if(list MATCHES "\n[^#\n][^\n]*\t${of_part}(-(x64|x86|arm64))?\t")
    list(APPEND systems "${of_part}")
    set(system "${of_part}")
  endif()
  set(github OFF)
  if(DEFINED ENV{GITHUB_ACTIONS})
    set(github ON)
  endif()
  scfa_skipped_without_reason(names "${list}" "${systems}" "${github}" ${ARGN})
  if(names)
    list(JOIN names ", " names)
    if(SCFA_CHECK_JOB)
      scfa_check_failed("skipped, and no row of tests/may-skip.tsv allows it on ${system}: ${names}")
    else()
      set_property(GLOBAL APPEND_STRING PROPERTY SCFA_CHECK_LEFT_OUT "\n  ${SCFA_CHECK_PART}: skipped ${names}")
    endif()
  endif()
endfunction()

# Runs a command of the part, in the checkout's folder.
function(scfa_check_run program)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  if(NOT program MATCHES "/" AND NOT SCFA_DRY_RUN) # else a file that the part has built
    scfa_program("${program}" name)
    find_program(found "${name}" NO_CACHE OPTIONAL)
    if(NOT found)
      scfa_install_command("${program}" install)
      scfa_check_failed("did not run without ${program}. To install it: ${install}")
      set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
      return()
    endif()
    if(program STREQUAL "python3")
      scfa_install_command(python install)
      scfa_python_lacks(lacks "${found}" "${install}")
      if(lacks)
        scfa_check_failed("did not run, as it needs ${lacks}")
        set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
        return()
      endif()
    endif()
  endif()
  get_property(number GLOBAL PROPERTY SCFA_CHECK_RUNS)
  math(EXPR number "0${number} + 1")
  set_property(GLOBAL PROPERTY SCFA_CHECK_RUNS ${number})
  cmake_parse_arguments(PARSE_ARGV 0 given "" "" "")
  scfa_check_words(words given_UNPARSED_ARGUMENTS)
  set(said "")
  set(built "") # the name of the variable for what a program of this build says
  if(SCFA_CHECK_BUILD AND program MATCHES "^(.*/)?${SCFA_CHECK_BUILD}/")
    set(built said)
  endif()
  scfa_try_logged(status "check-${SCFA_CHECK_PART}-${number}" "${built}" ${words})
  if(SCFA_CHECK_DOWNLOADS AND NOT status EQUAL 0)
    scfa_print("It downloads, and a server may have refused it: the same once more in a minute")
    if(NOT SCFA_DRY_RUN)
      scfa_run(WHY "the server refused for the moment" COMMAND "${CMAKE_COMMAND}" -E sleep 60)
    endif()
    scfa_try_logged(status "check-${SCFA_CHECK_PART}-${number}-again" "" ${words})
  endif()
  if(NOT status EQUAL 0)
    scfa_command_line(line ${words})
    string(REGEX REPLACE "\n.*" " ..." line "${line}")
    scfa_check_failed("${line} (${status})")
  endif()
  set(skipped "")
  if(program STREQUAL "ctest" AND SCFA_CHECK_BUILD AND NOT SCFA_DRY_RUN)
    cmake_path(ABSOLUTE_PATH SCFA_CHECK_BUILD BASE_DIRECTORY "${SCFA_ROOT}" OUTPUT_VARIABLE build)
    scfa_skipped_tests(skipped "${build}/Testing/Temporary/LastTest.log")
  elseif(built)
    scfa_skipped_in(skipped "${said}")
  endif()
  scfa_look_at_skipped(${skipped})
  set(SCFA_CHECK_STATUS "${status}" PARENT_SCOPE)
endfunction()

# The same for a command without which the next ones mean nothing, such as a build before its tests.
function(scfa_check_step)
  set(SCFA_CHECK_STATUS 0)
  cmake_parse_arguments(PARSE_ARGV 0 given "" "" "")
  scfa_check_words(words given_UNPARSED_ARGUMENTS)
  scfa_check_run(${words})
  if(SCFA_CHECK_LACKS OR NOT SCFA_CHECK_STATUS EQUAL 0)
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
  endif()
endfunction()

# The same for a command that downloads by itself, as Gradle does: a server that refuses it once (429 Too Many Requests)
# does not fail the part.
function(scfa_check_step_that_downloads)
  set(SCFA_CHECK_DOWNLOADS ON)
  cmake_parse_arguments(PARSE_ARGV 0 given "" "" "")
  scfa_check_words(words given_UNPARSED_ARGUMENTS)
  scfa_check_step(${words})
  if(SCFA_CHECK_LACKS)
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
  endif()
endfunction()

# Configures the preset <preset> with the other arguments, as `cmake --preset` does, but in a build folder of the part:
# SCFA_CHECK_BUILD. In the preset's own folder the settings of another part, or yours, would count too. A second preset of
# the part or job gets a folder of its own beside it, named after the preset: a folder keeps the system that it was made
# for. SCFA_CHECK_SETTINGS in the environment is a file for -C, which .github/actions/compiled names: where GitHub's
# computer finds what master compiled.
function(scfa_check_configure preset)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  if(SCFA_CHECK_BUILD)
    string(APPEND SCFA_CHECK_FOLDER "-${preset}")
  endif()
  set(settings "")
  if(DEFINED ENV{SCFA_CHECK_SETTINGS})
    set(settings -C "$ENV{SCFA_CHECK_SETTINGS}")
  endif()
  scfa_lock("${SCFA_CHECK_FOLDER}")
  scfa_check_step(cmake --preset "${preset}" -B "${SCFA_CHECK_FOLDER}" ${settings} ${ARGN})
  set(SCFA_CHECK_BUILD "${SCFA_CHECK_FOLDER}" PARENT_SCOPE)
  set(SCFA_CHECK_LACKS "${SCFA_CHECK_LACKS}" PARENT_SCOPE)
endfunction()

# Builds there what `cmake --build --preset <preset>` with the other arguments builds.
function(scfa_check_build preset)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  set(targets ${ARGN})
  if(NOT targets)
    scfa_preset_targets(targets "${preset}")
  endif()
  scfa_check_step(cmake --build "${SCFA_CHECK_BUILD}" ${targets})
  set(SCFA_CHECK_LACKS "${SCFA_CHECK_LACKS}" PARENT_SCOPE)
endfunction()

# Sets <out> to "--target" and the targets that the build preset <preset> names, "" when it names none.
function(scfa_preset_targets out preset)
  file(READ "${SCFA_ROOT}/CMakePresets.json" json)
  string(JSON last LENGTH "${json}" buildPresets)
  math(EXPR last "${last} - 1")
  set(targets "")
  foreach(index RANGE ${last})
    string(JSON name GET "${json}" buildPresets ${index} name)
    string(JSON count ERROR_VARIABLE none LENGTH "${json}" buildPresets ${index} targets)
    if(name STREQUAL preset AND NOT none)
      math(EXPR count "${count} - 1")
      foreach(number RANGE ${count})
        string(JSON target GET "${json}" buildPresets ${index} targets ${number})
        list(APPEND targets "${target}")
      endforeach()
    endif()
  endforeach()
  if(targets)
    list(PREPEND targets --target)
  endif()
  set(${out} "${targets}" PARENT_SCOPE)
endfunction()

# Runs another command of scfa-re as the part, in a process of its own: it may end its script. FOR <words> are
# those of the workflow's step that it takes the place of.
function(scfa_check_command)
  if(SCFA_CHECK_LACKS) # what the part needed before it did not run here: the graph of a build that was not made
    return()
  endif()
  cmake_parse_arguments(PARSE_ARGV 0 of "" FOR "")
  set(ARGV ${of_UNPARSED_ARGUMENTS})
  string(JOIN " " name ${ARGV})
  scfa_try_part(status "${name}" ${ARGV})
  if(NOT status EQUAL 0)
    string(JOIN " " line ${ARGV})
    scfa_check_failed("${SCFA_COMMAND} ${line} (${status}); its last lines above say what failed")
  endif()
endfunction()

# GitHub supplies the pull request's two revisions even when its checkout is on the base branch.
function(scfa_check_change_bounds base head)
  if(DEFINED ENV{BASE_SHA} AND DEFINED ENV{HEAD_SHA})
    set(${base} "$ENV{BASE_SHA}" PARENT_SCOPE)
    set(${head} "$ENV{HEAD_SHA}" PARENT_SCOPE)
    return()
  endif()
  if(SCFA_CHANGE_BASE)
    set(before "${SCFA_CHANGE_BASE}")
  else()
    scfa_change_base(before)
  endif()
  scfa_change_head(after)
  set(${base} "${before}" PARENT_SCOPE)
  set(${head} "${after}" PARENT_SCOPE)
endfunction()

# Runs the linters and formatters that the changed files ask for.
function(scfa_check_lint)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  scfa_lint(right left_out)
  if(NOT right)
    scfa_check_failed("the lines above name each finding; `${SCFA_COMMAND_ALONE} format` corrects the layout")
  endif()
  if(left_out)
    scfa_check_left_out("${left_out}")
  endif()
endfunction()

# Plays the recorded games. A part that does so runs after a change to what they show, not to what its workflow names.
function(scfa_check_games)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  scfa_changed_for_extended_replays(file)
  if(file)
    scfa_print("The extended set, because ${file} changed.")
    scfa_check_command(test release replays extended)
  else()
    scfa_check_command(test release replays)
  endif()
endfunction()

# Runs a command that only GitHub's computer may run, because of <why>. It runs when the workflow asks for the job.
function(scfa_check_run_on_github why)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  if(SCFA_CHECK_JOB AND (SCFA_DRY_RUN OR DEFINED ENV{GITHUB_ACTIONS}))
    cmake_parse_arguments(PARSE_ARGV 1 given "" "" "")
    scfa_check_words(words given_UNPARSED_ARGUMENTS)
    scfa_check_run(${words})
    set(SCFA_CHECK_LACKS "${SCFA_CHECK_LACKS}" PARENT_SCOPE)
  else()
    scfa_check_left_out("runs only on GitHub: ${why}")
  endif()
endfunction()

# The commands after it, up to the next job, are none that GitHub runs for a pull request, because of <why>. They run when
# somebody asks for their job by name. Nothing is said of them otherwise: "passed" is about pull requests.
function(scfa_check_only_asked why)
  if(NOT SCFA_CHECK_LACKS AND NOT SCFA_CHECK_JOB)
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
  endif()
endfunction()

# What the job <job> of the part has built with its only preset is where the commands after this look for it. On GitHub
# the workflow brings it to the same folder, as each job has a computer of its own there.
function(scfa_check_built_by job)
  set(SCFA_CHECK_BUILD "build/check-${SCFA_CHECK_PART}-${job}" PARENT_SCOPE)
endfunction()

# Names the commands of the workflow that only make GitHub's computer ready, by words of theirs. A contributor's is
# ready, or scfa_check_needs says what it lacks.
function(scfa_check_setup)
endfunction()

# For the commands of the workflow that have <words>... in them, or without words for all of it: they run nowhere else.
function(scfa_check_only_on_github why)
  if(SCFA_CHECK_JOB) # the workflow does that itself, beside this
    return()
  endif()
  scfa_check_left_out("runs only on GitHub: ${why}")
endfunction()

# Each requested part starts numbering its logs at one.
function(scfa_reset_check_runs)
  set_property(GLOBAL PROPERTY SCFA_CHECK_RUNS 0)
endfunction()
