include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The jobs of cmake/launch/checks against those that the workflows ask for, for check-files.cmake beside it. It reads what
# that one has collected: WORKFLOWS with WORKFLOW_<name>, and the global properties JOBS, BUILT_BY and ASKED of the part that
# was read last. A finding goes to its function wrong().
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

# Sets <out> to <text> with a line for each job of `--job ${{ <condition> && '<job>' || '<other job>' }}`: as "*" it would
# stand for every job, also for one that no workflow runs.
function(a_line_for_each_choice out text)
  while(text MATCHES "(\n[^\n]* --job )[$]{{[^\n}]*&& '([a-z0-9-]+)' [|][|] '([a-z0-9-]+)' }}([^\n]*)")
    scfa_matched(rest 4)
    string(REPLACE "${CMAKE_MATCH_0}" "${CMAKE_MATCH_1}${CMAKE_MATCH_2}${rest}${CMAKE_MATCH_1}${CMAKE_MATCH_3}${rest}"
      text "${text}")
  endwhile()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets <out> to ON when the workflow <name> runs `scfa check <name>`, so the very lines of its part. What it does besides
# still has to stand in the part. <jobs> are the jobs that any workflow asks this part for, a value of the matrix as "*".
function(runs_itself out jobs name)
  set(${out} OFF PARENT_SCOPE)
  set(asked "")
  foreach(workflow IN LISTS WORKFLOWS)
    a_line_for_each_choice(text "${WORKFLOW_${workflow}}")
    string(REGEX REPLACE "[$]{{[^}]*}}" "*" text "${text}")
    string(REGEX MATCHALL "[.]/scfa([.]cmd)? check ${name}( --job [^ \n]+)?( &&)? *\n" calls "${text}")
    foreach(call IN LISTS calls)
      if(workflow STREQUAL name)
        set(${out} ON PARENT_SCOPE)
      endif()
      if(call MATCHES " --job \"[$](env:)?JOB\"") # one of the matrix, which a command may take from its environment alone
        string(REGEX MATCHALL "\n *JOB: [^ \n]+" values "${text}")
        list(TRANSFORM values REPLACE "^\n *JOB: " "")
        list(APPEND asked ${values})
      elseif(call MATCHES " --job ([^ \n]+)")
        list(APPEND asked "${CMAKE_MATCH_1}")
      endif()
    endforeach()
  endforeach()
  list(REMOVE_DUPLICATES asked)
  set(${jobs} "${asked}" PARENT_SCOPE)
endfunction()

# What is wrong between the jobs of the part <name> and those that workflows ask it for, <asked>.
function(look_at_jobs name)
  set(file "cmake/launch/checks/${name}.cmake")
  get_property(jobs GLOBAL PROPERTY SCFA_CHECK_WORD_JOBS)
  get_property(built GLOBAL PROPERTY SCFA_CHECK_WORD_BUILT_BY)
  set(started "")
  foreach(ask IN LISTS ARGN)
    string(REPLACE "*" ".+" pattern "${ask}")
    set(fits "${jobs}")
    list(FILTER fits INCLUDE REGEX "^${pattern}$")
    if(NOT fits)
      wrong("A workflow runs `scfa check ${name} --job ${ask}`, and ${file} has no such job. Its jobs: ${jobs}.")
    endif()
    list(APPEND started ${fits})
  endforeach()
  foreach(job IN LISTS jobs)
    if(NOT job IN_LIST started)
      wrong("${file}: no workflow runs its job ${job}. Add `./scfa check ${name} --job ${job}` to one, or delete the job.")
    endif()
  endforeach()
  foreach(job IN LISTS built)
    if(NOT job IN_LIST jobs)
      wrong("${file} takes what the job ${job} built, and has no such job. Its jobs: ${jobs}.")
    endif()
  endforeach()
  list(LENGTH jobs count)
  list(REMOVE_DUPLICATES jobs)
  list(LENGTH jobs left)
  if(NOT count EQUAL left)
    wrong("${file} has two jobs of one name, so both would run for it.")
  endif()
endfunction()

# What is wrong with the jobs of the part <name> that `check` leaves out without a word. <ours> says whether a pull request
# starts the workflow.
function(look_at_silent_jobs name ours)
  set(file "cmake/launch/checks/${name}.cmake")
  # Jobs of workflows that a pull request starts, which do not run for it: `check` may leave them out and say nothing.
  set(rows
    "android-sim build-x64"  # only pushes to master have x64 in the matrix
    "replay-check build-[a-z0-9-]+")  # a maintainer starts them with a label, and `check` plays the games by scfa_check_games
  get_property(silent GLOBAL PROPERTY SCFA_CHECK_WORD_ASKED)
  foreach(job IN LISTS silent)
    set(known OFF)
    foreach(row IN LISTS rows)
      if("${name} ${job}" MATCHES "^${row}$")
        set(known ON)
      endif()
    endforeach()
    if(ours AND NOT known)
      wrong("${file} leaves out its job ${job} without a word, by scfa_check_only_asked, and a pull request starts the \
workflow ${name}. Take that line out, or, when the job never runs for a pull request, add it with the reason to \
the rows of this function in cmake/launch/check-jobs.cmake.")
    endif()
  endforeach()
endfunction()

# The words that say who may start a check stand in one place, scfa_check_condition, and here once more: that place and every
# job can change together, so that they agree is not enough to keep the guards running.
function(look_at_the_condition)
  set(expected_condition "github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'")
  if(NOT CHECK_CONDITION STREQUAL expected_condition)
    wrong("scfa_check_condition must say `${expected_condition}` so each pull request can start the guards. \
CONTRIBUTING.md, \"How to connect a check\", says how to change this on purpose.")
  endif()
endfunction()

# The proof of it: the shared words and all jobs say something else at once.
function(prove_the_condition)
  foreach(condition "false" "github.repository == 'Draiget/scfa-re'"
      "github.repository == 'Other/scfa-re' || github.event_name == 'workflow_dispatch'")
    block()
      foreach(name IN LISTS WORKFLOWS)
        string(REPLACE "${CHECK_CONDITION}" "${condition}" WORKFLOW_${name} "${WORKFLOW_${name}}")
      endforeach()
      set(CHECK_CONDITION "${condition}")
      expect("shared condition and all its jobs say ${condition}" look_at_the_whole "scfa_check_condition must say")
    endblock()
  endforeach()
endfunction()
