# check [part...] [--body <file>]: runs GitHub's checks here, before you push
#
# Group:     Change the engine
# For:       Before a push or a pull request, in place of the checks one by one.
#            It looks at every commit that upstream's master does not have, and
#            at what is not committed yet.
# Runs:      `test`, and for each workflow of a pull request on GitHub the part
#            of its name, when the change starts that workflow. Parts that build
#            or play recorded games come last. Every part runs, also after one
#            that failed. The last lines name what failed and the command that
#            repeats only that, and what did not run here, with the reason.
# Arguments: The names of parts, to run only those, whatever changed. The
#            command with --dry-run lists them, with the programs each runs.
#            --job <job>    of the one part named, only the commands of this
#                           job of its workflow. What the job lacks here is a
#                           failure then. The workflows run it so.
#            --body <file>  the text of the pull request, which one part reads
#            --kinds        runs nothing and prints the kinds of files that the
#                           change has and script-lint looks at, for GitHub
#            --plan         runs nothing and prints what the change can reach:
#                           the programs and tests in each configuration with
#                           the files that lead to them, the recorded games it
#                           asks for, and the parts above that it starts. It
#                           reads the build folders of this checkout as they are
#                           and says "everything" where they do not bound the
#                           change, with the reason. With it:
#                           --json           the plan as JSON, and nothing else
#                           --base <commit>  the change starts where it left
#                                            that commit's line, not upstream's
#                                            master
#                           --head <commit>  and ends there, not at the files as
#                                            they are now
#                           --graph <configuration>=<build folder>
#                                            plans nothing and writes what that
#                                            folder knows into build/plan/graphs,
#                                            for the commit that the checkout
#                                            holds: a workflow keeps it for the
#                                            plans of later changes
#                           --same <build folder>=<build folder>
#                                            plans nothing and compares what the
#                                            programs that play recorded games
#                                            are made of in two build folders of
#                                            one commit: the objects they link
#                                            and their order, each command, what
#                                            the simulation registers, what the
#                                            program without a window imports.
#                                            For a build option that must change
#                                            none of it (SCFA_SIM_ALONE)
#            --quick        while you work: the short parts, and the tests that
#                           the plan names, in the dev build, without those that
#                           took more than a minute a run here. No proof for a
#                           merge: its last lines name what it left out
#            --full         every part, whatever changed
# Example:   scfa check
# Time:      The first parts take seconds; then as long as `test`, the builds
#            for the other systems that this one can make, and the recorded
#            games.
# Results:   On the screen, in tmp/logs, and where `test` and the recorded games
#            leave theirs. A part that builds uses folders
#            build/check-<part>-<job>, which `clean` deletes.
# Exit:      0 when everything that ran passed, else 1.
# New check: CONTRIBUTING.md, "How to connect a check".

include("${CMAKE_CURRENT_LIST_DIR}/../../base/text/matched.cmake")
include("${SCFA_ROOT}/cmake/base/toolchains/ndk.cmake")
include("${SCFA_ROOT}/cmake/launch/change.cmake")
include("${SCFA_ROOT}/cmake/launch/lint.cmake")
include("${SCFA_ROOT}/cmake/launch/plan.cmake")
include("${SCFA_ROOT}/cmake/launch/check-part.cmake")
include("${SCFA_ROOT}/cmake/launch/check-recipe.cmake")

set(SCFA_NEEDS python3 node)
set(SCFA_CHECKS "${SCFA_ROOT}/cmake/launch/checks")

# ---- The command ----

# Keeps the three fields distinct even if a result contains a semicolon or a line break.
function(_scfa_check_state out)
  set(state "")
  foreach(property IN ITEMS DONE CHECK_FAILED CHECK_LEFT_OUT)
    get_property(value GLOBAL PROPERTY "SCFA_${property}")
    string(LENGTH "${value}" size)
    string(APPEND state "${size}:${value}")
  endforeach()
  set(${out} "${state}" PARENT_SCOPE)
endfunction()

# Runs the part <part>.
function(scfa_check_part part)
  set(SCFA_CHECK_PART "${part}")
  set(SCFA_CHECK_LACKS "${SCFA_CHECK_JOB}") # until scfa_check_job names the one that was asked for
  set(SCFA_CHECK_BUILD "")
  set(SCFA_CHECK_FOLDER "build/check-${part}")
  scfa_reset_check_runs() # names the logs of the part, the same ones each time
  _scfa_check_state(before) # what a part that has done something changes
  if(part STREQUAL "test" AND SCFA_CHECK_QUICK)
    scfa_check_command(test dev changed --plan)
  elseif(part STREQUAL "test")
    scfa_check_command(test dev changed)
  else()
    include("${SCFA_CHECKS}/${part}.cmake")
    scfa_run_check_recipe()
  endif()
  get_property(runs GLOBAL PROPERTY SCFA_CHECK_RUNS)
  get_property(failed GLOBAL PROPERTY SCFA_CHECK_FAILED)
  if(SCFA_CHECK_JOB AND "${runs}" EQUAL 0 AND NOT failed)
    scfa_check_failed("the job ${SCFA_CHECK_JOB} ran nothing") # green on GitHub, it would say that all is well
  endif()
  _scfa_check_state(after)
  if(after STREQUAL before)
    scfa_did("${part} ran nothing here")
  endif()
  scfa_unlock() # or two checks whose parts have another order would wait for each other for good
endfunction()

function(scfa_check)
  scfa_glob_pattern(pattern "${SCFA_CHECKS}")
  file(GLOB parts RELATIVE "${SCFA_CHECKS}" "${pattern}/*.cmake")
  if(NOT parts) # "passed" would be about nothing
    message("No check was found in ${SCFA_CHECKS}.")
    scfa_exit(1)
  endif()
  string(REPLACE ".cmake" "" parts "${parts}")
  set(long "")
  set(games "")
  set(by_name "")
  set(linting "")
  foreach(part IN LISTS parts)
    file(READ "${SCFA_CHECKS}/${part}.cmake" text)
    scfa_check_recipe_body(text fault "${part}" "${text}")
    if(fault)
      scfa_refuse(check "${fault}")
    endif()
    if(text MATCHES "scfa_check_lint")
      list(APPEND linting "${part}")
    endif()
    string(REGEX MATCHALL "\n[ \t]*scfa_check_job[(]" jobs "\n${text}")
    string(REGEX MATCHALL "\n[ \t]*scfa_check_only_asked[(]" silent "\n${text}")
    list(LENGTH jobs jobs)
    list(LENGTH silent silent)
    if(text MATCHES "scfa_check_games")
      list(APPEND games "${part}")
    elseif(silent GREATER 0 AND silent EQUAL jobs) # nothing of it is for a pull request
      list(APPEND by_name "${part}")
    elseif(text MATCHES "scfa_check_step")
      list(APPEND long "${part}")
    endif()
  endforeach()
  list(REMOVE_ITEM parts ${long} ${games} ${by_name} "")
  set(all ${parts} test ${long} ${games})

  set(asked "")
  set(SCFA_CHECK_TEXT "")
  set(SCFA_CHECK_JOB "")
  set(plan OFF)
  set(json OFF)
  set(quick OFF)
  set(full OFF)
  set(of_change "")
  set(graph "")
  set(same "")
  set(arguments ${ARGV})
  while(NOT "${arguments}" STREQUAL "") # `while(arguments)` ends at a word like OFF
    list(POP_FRONT arguments word)
    if(word STREQUAL "--body")
      list(POP_FRONT arguments file)
      scfa_unpack(file "${file}")
      cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY "${SCFA_ROOT}" NORMALIZE OUTPUT_VARIABLE SCFA_CHECK_TEXT)
      if(NOT EXISTS "${SCFA_CHECK_TEXT}" OR IS_DIRECTORY "${SCFA_CHECK_TEXT}")
        scfa_refuse(check "There is no file ${SCFA_CHECK_TEXT} for --body. Its path starts at the checkout's folder, \
or is complete.")
      endif()
    elseif(word STREQUAL "--job")
      list(POP_FRONT arguments SCFA_CHECK_JOB)
      if(SCFA_CHECK_JOB STREQUAL "")
        scfa_refuse(check "--job needs the name of a job behind it.")
      endif()
    elseif(word STREQUAL "--kinds")
      scfa_lint_kinds(kinds)
      scfa_show_answer("${kinds}")
      return()
    elseif(word MATCHES "^--(plan|json|quick|full)$")
      set(${CMAKE_MATCH_1} ON)
    elseif(word MATCHES "^--(base|head)$")
      string(TOUPPER "${CMAKE_MATCH_1}" name)
      list(POP_FRONT arguments commit)
      scfa_unpack(SCFA_PLAN_${name} "${commit}") # scfa_plan_make reads them; a commit may be named HEAD
      set(of_change ON)
    elseif(word MATCHES "^--(graph|same)$")
      list(POP_FRONT arguments ${CMAKE_MATCH_1})
    elseif(word IN_LIST all OR word IN_LIST by_name)
      list(APPEND asked "${word}")
    else()
      string(JOIN ", " all ${all})
      scfa_refuse(check "check has no part ${word}. Its parts: ${all}.")
    endif()
  endwhile()
  if(plan)
    if(asked OR quick OR full)
      scfa_refuse(check "--plan prints what the change asks for and runs nothing, so it takes no part, --quick or --full.")
    endif()
    if(graph OR same)
      if(json OR of_change OR (graph AND same))
        scfa_refuse(check "--graph writes a snapshot and --same compares two build folders. Neither plans, so each \
stands alone behind --plan.")
      endif()
      if(graph)
        scfa_plan_keep("${graph}")
      else()
        scfa_plan_same("${same}")
      endif()
      return()
    endif()
    scfa_plan_show("${json}")
    return()
  elseif(json OR of_change OR graph OR same)
    scfa_refuse(check "--json, --base, --head, --graph and --same belong to --plan.")
  elseif(quick AND (full OR asked))
    scfa_refuse(check "--quick chooses by itself, so it takes no part and no --full.")
  endif()
  list(LENGTH asked count)
  if(SCFA_CHECK_JOB AND (NOT count EQUAL 1 OR quick OR full))
    scfa_refuse(check "--job is a job of the one part before it: ${SCFA_COMMAND} check <part> --job <job>.")
  endif()
  foreach(part IN LISTS asked)
    set(jobs "")
    if(NOT part STREQUAL "test")
      file(STRINGS "${SCFA_CHECKS}/${part}.cmake" jobs REGEX "^[ \t]*scfa_check_job\\(")
      list(TRANSFORM jobs REPLACE "^[ \t]*scfa_check_job\\(([A-Za-z0-9_-]+)\\).*$" "\\1")
    endif()
    list(JOIN jobs ", " names)
    if(SCFA_CHECK_JOB AND NOT SCFA_CHECK_JOB IN_LIST jobs)
      scfa_refuse(check "${part} has no job ${SCFA_CHECK_JOB}. Its jobs: ${names}.")
    elseif(NOT SCFA_CHECK_JOB AND part IN_LIST by_name)
      scfa_refuse(check "No pull request runs ${part}, so name what you want of it: ${SCFA_COMMAND} check ${part} \
--job <job>. Its jobs: ${names}.")
    endif()
  endforeach()
  if(NOT SCFA_CHECK_JOB) # a job runs whatever changed, and most checkouts of GitHub have no master to compare with
    scfa_change_base(SCFA_CHANGE_BASE)
  endif()
  scfa_jobs(build SCFA_CHECK_JOBS)
  set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} "${SCFA_CHECK_JOBS}")

  if(asked)
    set(all ${asked})
  endif()
  foreach(part IN LISTS linting)
    if(part IN_LIST all)
      set(ENV{SCFA_PARTS_FOLLOW} scripts) # `test` leaves this part to it
    endif()
  endforeach()
  set(SCFA_CHECK_QUICK "${quick}")
  set(not_quick "")
  if(quick)
    set(ENV{SCFA_TEST_QUICK} 1) # `test` leaves the runs for memory errors and races to the whole check
  endif()
  foreach(part IN LISTS all)
    set(asks ON)
    if(quick AND (part IN_LIST long OR part IN_LIST games))
      list(APPEND not_quick "${part}")
      continue()
    elseif(asked OR part STREQUAL "test")
      scfa_print("${part}:")
    elseif(full)
      scfa_print("${part}: runs, because --full runs every part")
    else()
      scfa_check_finder(finder "${part}")
      scfa_asks_for("${part}" asks ${finder})
    endif()
    if(asks)
      scfa_check_part("${part}")
    endif()
  endforeach()

  get_property(left_out GLOBAL PROPERTY SCFA_CHECK_LEFT_OUT)
  if(left_out)
    scfa_print("\nNot run here, GitHub will:${left_out}")
  endif()
  get_property(failed GLOBAL PROPERTY SCFA_CHECK_FAILED)
  if(failed)
    get_property(again GLOBAL PROPERTY SCFA_CHECK_AGAIN)
    list(REMOVE_DUPLICATES again)
    if(SCFA_CHECK_JOB)
      list(APPEND again --job "${SCFA_CHECK_JOB}")
    endif()
    if(SCFA_CHECK_TEXT)
      list(APPEND again --body "${SCFA_CHECK_TEXT}")
    endif()
    scfa_command_line(again ${again})
    message("\nFailed:${failed}\nOnly these again: ${SCFA_COMMAND} check ${again}")
    scfa_exit(1)
  endif()
  if(quick AND NOT SCFA_DRY_RUN)
    list(JOIN not_quick ", " not_quick)
    scfa_print("\nWhat ran passed. --quick ran the tests that the plan names, in the dev build, and left out: \
${not_quick}, the tests for memory errors and races, and the recorded games. Before a push: ${SCFA_COMMAND} check")
  elseif(left_out AND NOT SCFA_DRY_RUN)
    scfa_print("\nWhat ran passed. The parts above did not run.")
  elseif(NOT SCFA_DRY_RUN)
    scfa_print("\nPassed. GitHub also builds for the other systems and plays the recorded games on them.")
  endif()
endfunction()
