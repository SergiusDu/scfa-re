include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md
#
# benchmark <baseline> [<candidate>] [--differs <kind>...] | --option <row>[=<value>] | --report <folder>: compares two builds
#
# Group:     Make it faster
# For:       Knowing whether a commit, a branch or one build option makes the
#            game faster, or its build, and by how much.
# Runs:      Two builds in the released form, with every optimization. It reads
#            what the compilers and the linker of each really get and stops when
#            more differs than you asked about. Then both do the same work in
#            turns, in an order by chance. A recorded game has to be the same
#            game in both, beat by beat.
#            With --subject build nothing is played: each version is built by its
#            own build files. The defaults are a full build without a cache
#            and a build with one changed source.
# Arguments: <baseline>, <candidate>  a commit, a branch, a pull request (#123),
#                        a branch of a fork (<owner>:<branch>) or a link to one
#                        on GitHub. For the game and the library its sources are
#                        built by the build of this checkout, so an older commit
#                        gets today's options too; when that cannot be, it fails.
#                        With --subject build each one uses its own build files.
#                        Without <candidate>: this checkout as it is now
#            --differs <kind>...  two states using their own build recipes.
#                        Names allowed differences for the build subject, which
#                        is implicit when no subject is given. Kinds: sources,
#                        compiler, linker, cxx-library, c-runtime, sdk,
#                        dependencies, build-tools, build-files, settings,
#                        profile. Toolchain groups the compiler, linker,
#                        cxx-library, c-runtime and sdk. Dependencies and
#                        settings take optional scopes such as settings:optimize.
#                        The measuring host must prove the build inputs before an observation can start.
#            --option <row>[=<value>]  this checkout twice, the second time with
#                        one row of cmake/settings changed: left out when it is
#                        taken, taken when it was refused, or with <value>.
#                        Several with a space between them, in quotes, are
#                        one question about the set
#            --same      this checkout twice, with nothing changed: how large a
#                        difference the way of measuring makes by itself
#            --runner <where>  local or github (twelve machines in your fork).
#                        GitHub pushes a branch to your fork. Game and library default to local. Build defaults
#                        to github and needs explicit --runner local here.
#            --subject <what>  game, a recorded one, which is the default, or
#                        library, the parts of the C and C++ library that the
#                        game calls most, or build, which builds the product
#                        on each machine and starts no game or test
#            --form <word>  build subject only, dev by default. Each revision
#                        selects its own configure and build presets.
#            --cases <list>  comma-separated build cases: configure, reconfigure,
#                        uncached, empty, full, unchanged, source, header, link.
#            --game <number>  the recorded game, one of `test replays` that
#                        no profile of the compiler was recorded from
#            --pairs <number>  how often both play it on each machine: an even
#                        number, as each build comes first in half of them
#            --sheet-only  configures the products and prints their tool, target
#                        and command differences. It may build the report helper.
#            --build-only <folder>  measures nothing: leaves the two programs
#                        and what they are in this new folder, for several
#                        machines
#            --measure <folder> measures the programs that --build-only has
#                        left there and records one separate build pair on this
#                        machine, and writes result.txt beside them
#            --asked-by-commit  takes the question from the message of the
#                        newest commit, where --runner github has put it
#            --report <folder or file>  joins the receipts and gives the answer.
#                        It may build the report helper.
#            --resume-run <id>  observes an existing benchmark run in your fork,
#                        then collects its result when GitHub confirms its end.
#            --admit-runner  checks the fork runner before preparing a build.
# Systems:   Game and library package on supported Windows, Linux and macOS presets.
#            Build uses a Linux, macOS or native Windows host. The fork has build
#            jobs on Linux and Windows, and library jobs on Linux.
# Example:   scfa benchmark master --subject game
#            scfa benchmark --same --subject library
#            scfa benchmark master --subject build
#            scfa benchmark master --subject build --sheet-only
# Time:      Game and library prepare two programs, then measure their work. Build measures
#            multiple cases per version locally or on GitHub.
# Results:   tmp/benchmark/<date and time>-<letters>: a receipt for each
#            machine, and the options of both builds. The last lines are the
#            answer. One machine alone never decides it.
# Exit:      0 when it was measured or judged, else the status of the step that
#            failed.

include("${SCFA_ROOT}/cmake/launch/benchmark/two-builds.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/folder-for-two-builds.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/pairs.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/github-runner.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/question-in-a-commit.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/build-subject.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/admit-sources.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/command-arguments.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/admit-runner.cmake")
include("${SCFA_ROOT}/cmake/launch/benchmark/compare-frozen-build-inputs.cmake")

# Sets <folder> to the whole path of the folder that it names; stops when no list can hold that name.
function(_scfa_benchmark_whole_path folder)
  scfa_unpack(given "${${folder}}") # the line has signs of its own for a backslash and for brackets
  scfa_whole_path_of_folder(whole fault "${given}" "${SCFA_ROOT}")
  if(fault)
    scfa_refuse(benchmark "${fault}")
  endif()
  set(${folder} "${whole}" PARENT_SCOPE)
endfunction()

# Stops when a profile of ours was recorded from <game>: the compiler has made both programs for that very game, so its time says too
# much about each of them, and nothing about another game.
function(_scfa_benchmark_refuse_game_of_a_profile game)
  scfa_glob_pattern(pattern "${SCFA_ROOT}")
  file(GLOB profiles "${pattern}/cmake/options/pgo/*.matches")
  foreach(profile IN LISTS profiles)
    file(STRINGS "${profile}" head REGEX "^#.*[ ]${game}([ .]|$)")
    if(head)
      cmake_path(GET profile FILENAME name)
      scfa_fault(benchmark-question FOUND "the game ${game}, from which the profile of ${name} was recorded"
        NEEDED "a game that no profile knows" NEXT "Give another one with --game: docs/development/PR_REPLAY_CHECK.md has them all")
    endif()
  endforeach()
endfunction()

function(scfa_benchmark)
  _scfa_benchmark_words(it ${ARGV})
  foreach(folder IN ITEMS --build-only --measure --report) # the one place that makes a path of what was given
    if(NOT "${it_${folder}}" STREQUAL "") # a folder may be called OFF
      _scfa_benchmark_whole_path(it_${folder})
    endif()
  endforeach()
  if(it_--report)
    scfa_benchmark_report("${it_--report}")
    return()
  endif()
  if(it_--resume-run)
    if(NOT SCFA_DRY_RUN)
      scfa_benchmark_resume_github_run("${it_--resume-run}")
      scfa_show_answer()
    else()
      scfa_did("planned resuming the benchmark run")
    endif()
    return()
  endif()
  if(it_--admit-runner)
    if(NOT SCFA_DRY_RUN)
      scfa_benchmark_admit_fork_runner()
      scfa_show_answer()
    else()
      scfa_did("planned benchmark runner admission")
    endif()
    return()
  endif()
  if(it_--asked-by-commit)
    scfa_ask(message WHY "what `scfa benchmark --runner github` has asked for" ENDS 0
      COMMAND git log -1 --format=%B WORKING_DIRECTORY "${SCFA_ROOT}")
    scfa_read_benchmark_question("${message}" it_--pairs it_--option it_--same it_builds it_--differs)
    set(it_--subject "${benchmark_subject}")
    set(it_--form "${benchmark_form}")
    set(it_--runner local)
  endif()
  if(NOT it_--asked-by-commit)
    set(benchmark_cases "${it_--cases}")
  endif()
  if(it_--subject STREQUAL "build")
    if(it_--runner STREQUAL "" AND NOT it_--sheet-only)
      set(it_--runner github)
    endif()
    if(it_--measure)
      scfa_refuse(benchmark "--measure uses packaged game or library programs. Use --runner to measure a build.")
    endif()
  elseif(NOT it_--form STREQUAL "")
    scfa_refuse(benchmark "--form belongs to --subject build.")
  endif()
  foreach(default IN ITEMS "--runner=local" "--subject=game" "--game=28172409" "--pairs=4")
    string(REGEX MATCH "^([^=]+)=(.*)$" _ "${default}")
    if("${it_${CMAKE_MATCH_1}}" STREQUAL "")
      set(it_${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
    endif()
  endforeach()
  if(it_--asked-by-commit)
    _scfa_benchmark_state_fault(state_fault "${it_--option}" "${it_--same}" "${it_builds}" "${it_--differs}")
    if(NOT state_fault STREQUAL "")
      scfa_refuse(benchmark "${state_fault}")
    endif()
    separate_arguments(options UNIX_COMMAND "${it_--option}")
    foreach(option IN LISTS options)
      scfa_split_question(_ _ "${option}")
    endforeach()
  endif()
  if(it_--subject STREQUAL "game")
    _scfa_benchmark_refuse_game_of_a_profile("${it_--game}")
  endif()
  set(builds ${it_builds})
  set(frozen_input_sheet "")
  set(declaration "")
  if("${builds}" STREQUAL "here" AND (it_--same OR NOT it_--option STREQUAL ""))
    set(builds "")
  endif()
  if(NOT it_--measure)
    scfa_benchmark_admit_sources(proof "${it_--runner}" "${it_--subject}" "${it_--asked-by-commit}"
      "${it_--option}" "${it_--same}" ${builds})
    if(proof_fault_count)
      scfa_benchmark_show_phase(P0 0 "${proof_programs}" "${proof_faults}")
    endif()
    if(it_--subject STREQUAL "build")
      scfa_benchmark_select_form(it_--form "${it_--form}" "${it_--differs}" "${proof_changes}")
      scfa_note("Build benchmark form ${it_--form}")
    endif()
    if(NOT proof_changes STREQUAL "")
      message("Paths differing between the two committed states:\n${proof_changes}")
    endif()
  endif()
  scfa_own_folder(tmp/benchmark)
  scfa_lock(tmp/benchmark)
  if(NOT it_--measure AND NOT SCFA_DRY_RUN)
    if(it_--same)
      set(declaration --same)
    elseif(NOT it_--option STREQUAL "")
      separate_arguments(option_rows UNIX_COMMAND "${it_--option}")
      set(declaration --option ${option_rows})
    elseif(NOT it_--differs STREQUAL "")
      set(declaration --differs ${it_--differs})
    endif()
    if(NOT it_--subject STREQUAL "build")
      list(PREPEND declaration --shared-recipe)
    endif()
    scfa_make_benchmark_report(benchmark_report_program)
    scfa_compare_frozen_build_inputs(frozen_input_sheet "${benchmark_report_program}" "${SCFA_ROOT}"
      "${SCFA_ROOT}/tmp/benchmark" "${proof_baseline}" "${proof_candidate}" ${declaration})
    math(EXPR proof_programs "${proof_programs} + 1")
    if(NOT frozen_input_sheet_END EQUAL 0)
      scfa_benchmark_show_phase(P0 0 "${proof_programs}" "STOP P0 frozen-input comparison refused. See the named differences above.")
    endif()
  endif()
  if(NOT it_--measure)
    scfa_benchmark_show_phase(P0 0 "${proof_programs}" "")
  endif()
  if(it_--build-only) # behind the lock: of two that ask for one folder the second finds it used
    scfa_fault_of_folder_for_two_builds(fault "${it_--build-only}" "${SCFA_ROOT}")
    if(fault)
      scfa_refuse(benchmark "${fault}")
    endif()
  endif()
  if(it_--measure)
    # No answer here: one machine decides nothing, and the program that judges needs a compiler, which this one may lack.
    scfa_run_in_pairs("${it_--measure}" "${it_--pairs}")
    scfa_did("measured both programs. The answer: ./scfa benchmark --report <folder with the result.txt of each machine>")
    return()
  endif()
  set(dispatch_to_fork OFF)
  if(it_--runner STREQUAL "github" AND NOT it_--sheet-only)
    scfa_benchmark_fork_prefix(fork_prefix fork_fault "${it_--subject}" "${it_--form}")
    if(NOT fork_fault STREQUAL "")
      scfa_refuse(benchmark "${fork_fault}")
    endif()
    if(SCFA_DRY_RUN)
      scfa_did("planned a benchmark in the fork")
      return()
    endif()
    set(dispatch_to_fork ON)
    scfa_benchmark_admit_fork(fork_admission "${proof_frozen}")
    scfa_benchmark_show_phase(P1 "${fork_admission_reads}" "${fork_admission_programs}" "${fork_admission_faults}")
    message("${fork_admission_fork}: ${fork_admission_queue} queued workflow runs")
    set(benchmark_subject "${it_--subject}")
    set(benchmark_form "${it_--form}")
    set(it_--sheet-only ON)
  endif()
  if(it_--subject STREQUAL "build")
    scfa_benchmark_preset_host_requirement(required_preset_host "${it_--form}")
    if(NOT dispatch_to_fork OR required_preset_host STREQUAL "")
      scfa_benchmark_build_subject("${it_--build-only}" "${it_--form}" "${it_--pairs}" "${it_--option}"
        "${it_--sheet-only}" "${it_--asked-by-commit}" "${proof_baseline}" "${proof_candidate}" "${frozen_input_sheet}" ${declaration})
    endif()
    if(dispatch_to_fork)
      scfa_benchmark_on_github("${fork_admission_fork}" "${fork_prefix}" "${it_--pairs}" "${it_--option}" "${it_--same}"
        "${proof_frozen}" "${proof_baseline}" "${proof_candidate}" "${it_--differs}")
    endif()
    return()
  endif()

  scfa_space_in_path(why)
  if(why)
    message("${why}")
    scfa_exit(1)
  endif()
  set(results "${it_--build-only}")
  if(NOT results)
    string(TIMESTAMP start "%Y-%m-%d_%H-%M-%S")
    string(RANDOM LENGTH 4 letters) # for two that start in the same second
    set(results "${SCFA_ROOT}/tmp/benchmark/${start}-${letters}")
  endif()
  scfa_run_shown("" cmake -E make_directory "${results}")
  if(NOT SCFA_DRY_RUN)
    scfa_keep_folder_for_two_builds(fault "${results}" "${SCFA_COMMAND_LINE}")
    if(NOT fault AND it_--build-only) # another checkout may have filled it since it was looked at
      scfa_fault_of_folder_for_two_builds(fault "${results}" "${SCFA_ROOT}")
    endif()
    if(fault)
      scfa_refuse(benchmark "${fault}")
    endif()
  endif()
  scfa_make_two_builds("${results}" "${it_--subject}" "${it_--game}" "${it_--option}" "${it_--same}" "${it_--sheet-only}"
    "${proof_frozen}" "${proof_baseline}" "${proof_candidate}" ${builds})
  if(dispatch_to_fork)
    scfa_benchmark_on_github("${fork_admission_fork}" "${fork_prefix}" "${it_--pairs}" "${it_--option}" "${it_--same}"
      "${proof_frozen}" "${proof_baseline}" "${proof_candidate}" "${it_--differs}")
    return()
  endif()
  if(it_--sheet-only)
    return()
  endif()
  if(it_--build-only)
    scfa_show_answer("${results}")
    return()
  endif()
  if(NOT SCFA_DRY_RUN) # there would be no program to start
    scfa_run_in_pairs("${results}" "${it_--pairs}")
  endif()
  scfa_benchmark_report("${results}")
endfunction()
