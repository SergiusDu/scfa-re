include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1066
#
# When `scfa` leaves CMake out (cmake/launch/configured.cmake), on a small repository that this script makes:
#
#   cmake -DWORK=<an empty folder or one of an earlier run> -DNINJA=<ninja> -P tests/launch/configured.cmake
#
# WORK/"my [a] checkout" is a git repository with a copy of cmake/, presets for dev and play, a toolchain file that
# reads its compiler's version from WORK/compiler, and a CMakeLists.txt that adds a line to WORK/runs each time CMake
# runs it. Each run is the real scfa_configure in a script of its own. It says for each line whether it holds and
# fails after the last one when any does not. The test configured runs it.
#
# Each run starts several programs, so the cases are in parts that run beside each other, each with a repository of its
# own in WORK/<part>: this script starts itself once for each, with -DPART.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#phases
cmake_path(SET SOURCE NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-configured.cmake"))
  message(FATAL_ERROR "WORK has to name a folder that is not there yet, or one that this script made.")
endif()
if(NOT EXISTS "${NINJA}")
  message(FATAL_ERROR "NINJA has to name the ninja program.")
endif()
file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/made-by-configured.cmake" "")
file(REAL_PATH "${WORK}" WORK)
file(TO_CMAKE_PATH "${NINJA}" NINJA)
if(NOT DEFINED PART)
  set(commands "")
  foreach(part files around endings)
    list(APPEND commands COMMAND "${CMAKE_COMMAND}" "-DWORK=${WORK}/${part}" "-DNINJA=${NINJA}" -DPART=${part}
      -P "${CMAKE_CURRENT_LIST_FILE}")
  endforeach()
  execute_process(${commands} RESULTS_VARIABLE results OUTPUT_VARIABLE errors ERROR_VARIABLE errors)
  foreach(part files around endings)
    if(EXISTS "${WORK}/${part}.log")
      file(READ "${WORK}/${part}.log" said)
      string(STRIP "${said}" said)
      message("${said}")
    endif()
  endforeach()
  if(NOT results STREQUAL "0;0;0")
    message(FATAL_ERROR "Not all of it holds. ${errors}")
  endif()
  return()
endif()
set(CHECKOUT "${WORK}/my [a] checkout")
set(WRONG 0)
# Nothing of the person's own settings, and no repository around WORK: a build folder is inside a checkout.
set(ENV{GIT_CONFIG_GLOBAL} "${WORK}/made-by-configured.cmake")
set(ENV{GIT_CONFIG_NOSYSTEM} 1)
set(ENV{GIT_CEILING_DIRECTORIES} "${WORK}")
foreach(name AUTHOR COMMITTER)
  set(ENV{GIT_${name}_NAME} test)
  set(ENV{GIT_${name}_EMAIL} test@localhost)
endforeach()
foreach(name SCFA_WITH SCFA_COMMAND SCFA_INSIDE GITHUB_ACTIONS)
  unset(ENV{${name}})
endforeach()
set(ENV{SCFA_OUTPUT} quiet)
set(ENV{SCFA_TOOLS_READY} given) # its commands are to fetch nothing
set(ENV{SCFA_TEST_VALUE} one)
set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 2)
# A folder of PATH in which a program can appear.
file(MAKE_DIRECTORY "${WORK}/bin" "${WORK}/more")
set(bin "${WORK}/bin")
set(more "${WORK}/more")
cmake_path(NATIVE_PATH bin bin)
cmake_path(NATIVE_PATH more more)
set(separator ":")
if(CMAKE_HOST_WIN32)
  set(separator ";")
endif()
set(ENV{PATH} "${bin}${separator}$ENV{PATH}")

include("${CMAKE_CURRENT_LIST_DIR}/repository-of-configured-commands.cmake")

# ---- What is asked ----

set(ENV{PROBE_PROFILE} dev)
set(OPTIONS "")
set(RUNS 0)

# Configures once; sets RAN to how often CMake ran for it, STATUS and TEXT.
function(configure)
  execute_process(COMMAND "${CMAKE_COMMAND}" -P "${CHECKOUT}/cmake/launch/scfa.cmake" -- probe ${OPTIONS}
    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE status OUTPUT_VARIABLE text ERROR_VARIABLE text)
  set(lines "")
  if(EXISTS "${WORK}/runs")
    file(STRINGS "${WORK}/runs" lines)
  endif()
  list(LENGTH lines runs)
  math(EXPR ran "${runs} - ${RUNS}")
  set(RUNS ${runs} PARENT_SCOPE)
  set(RAN ${ran} PARENT_SCOPE)
  set(STATUS "${status}" PARENT_SCOPE)
  set(TEXT "${text}" PARENT_SCOPE)
endfunction()

# Says whether <what> holds: CMake ran <ran> times, the command ended well or, with FAILS, did not, and it said <SAYS>.
function(expect what ran)
  cmake_parse_arguments(PARSE_ARGV 2 is "FAILS" "SAYS" "")
  configure()
  set(why "")
  if(NOT RAN EQUAL ran)
    string(APPEND why " CMake ran ${RAN} times instead of ${ran};")
  endif()
  if(is_FAILS AND STATUS EQUAL 0)
    string(APPEND why " it ended well;")
  elseif(NOT is_FAILS AND NOT STATUS EQUAL 0)
    string(APPEND why " status ${STATUS};")
  endif()
  if(is_SAYS)
    string(FIND "${TEXT}" "${is_SAYS}" at)
    if(at EQUAL -1)
      string(APPEND why " lacks '${is_SAYS}';")
    endif()
  endif()
  if(why STREQUAL "")
    file(APPEND "${WORK}.log" "ok: ${what}\n")
  else()
    file(APPEND "${WORK}.log" "WRONG: ${what}:${why} it said:\n${TEXT}\n")
    math(EXPR wrong "${WRONG} + 1")
    set(WRONG ${wrong} PARENT_SCOPE)
  endif()
  set(RUNS ${RUNS} PARENT_SCOPE)
endfunction()

# Adds <text> to the end of <file>, as somebody who edits it.
function(append file text)
  file(READ "${file}" before)
  scfa_write("${file}" CONTENT "${before}${text}" WHY "an edit, after which CMake runs or does not")
endfunction()

# CMake runs after <what>, and not the time after.
function(expect_one_run what)
  expect("runs after ${what}" 1)
  expect("  and not again" 0)
  set(RUNS ${RUNS} PARENT_SCOPE)
  set(WRONG ${WRONG} PARENT_SCOPE)
endfunction()

# Runs CMake without scfa, and stops when that did not end as <wanted> says.
function(by_hand wanted)
  scfa_ask(said WHY "how CMake ends without scfa" EACH_END_BECAUSE "the end is compared with the wanted one below"
    COMMAND "${CMAKE_COMMAND}" "${CHECKOUT}/build/${host}-dev" ERROR_QUIET)
  set(ended "failed")
  if(said_END EQUAL 0)
    set(ended "ended well")
  endif()
  if(NOT ended STREQUAL wanted)
    scfa_fault(test-inputs FOUND "the configure by hand gave ${said_END}" NEEDED "that it ${wanted}"
      NEXT "Look at the project that repository-of-configured-commands.cmake makes")
  endif()
  math(EXPR runs "${RUNS} + 1")
  set(RUNS ${runs} PARENT_SCOPE)
endfunction()

if(PART STREQUAL "files") # ---- What counts in the checkout ----

expect("runs in a new folder" 1)
expect("nothing changed: CMake does not run, and that is said" 0 SAYS "(nothing changed)")
append("${CHECKOUT}/CMakePresets.json" "\n")
expect_one_run("CMakePresets.json was edited")
append("${CHECKOUT}/cmake/base/files/glob.cmake" "\n")
expect_one_run("a .cmake file was edited")
append("${CHECKOUT}/src/x.lua" "y\n")
expect_one_run("a file of an unknown kind was edited")
file(READ "${CHECKOUT}/cmake/engine/gates/function-spelling.cpp" source)
scfa_write("${CHECKOUT}/cmake/engine/gates/function-spelling.cpp" CONTENT "${source}\n" WHY "an edited C++ source of the build")
expect_one_run("cmake/engine/gates/function-spelling.cpp was edited")
append("${CHECKOUT}/tests/launch/Rules.cpp" "\n") # the rules of the build read their tests
expect_one_run("a test of the rules was edited")
file(WRITE "${CHECKOUT}/cmake/new.cmake" "# 1\n")
expect_one_run("an untracked .cmake file was added")
append("${CHECKOUT}/cmake/new.cmake" "# 2\n")
expect_one_run("the untracked .cmake file was edited")
file(WRITE "${CHECKOUT}/src/c.cpp" "int c;\n")
expect_one_run("a C++ source was added")
file(REMOVE "${CHECKOUT}/src/b.cpp")
expect_one_run("a C++ source was deleted")
append("${CHECKOUT}/cmake/base/files/delete.cmake" "\n") # not changed until now, so no difference to the index is left
git(commit --quiet --message pulled -- cmake/base/files/delete.cmake)
expect_one_run("a commit changed a .cmake file, as `git pull` does")
append("${CHECKOUT}/src/x.lua" "added\n")
file(WRITE "${CHECKOUT}/src/e.cpp" "int e;\n")
file(WRITE "${CHECKOUT}/src/new ;[2].lua" "n\n")
expect_one_run("a counted file was edited, and a source and a file with an odd name added")
git(add --all)
expect("does not run after `git add` of them" 0)
git(commit --quiet --message added)
expect("does not run after their commit" 0)
append("${CHECKOUT}/src/new ;[2].lua" "m\n")
expect_one_run("the file with the odd name was edited")
foreach(flag assume-unchanged skip-worktree)
  git(update-index --${flag} src/x.lua)
  append("${CHECKOUT}/src/x.lua" "${flag}\n")
  expect("runs after an edit of a file marked ${flag}" 1)
  expect("  and every time" 1)
  git(update-index --no-${flag} src/x.lua)
endforeach()
git(init --quiet dependencies/sub)
git(-C dependencies/sub commit --quiet --allow-empty --message one)
git(add --force dependencies/sub) # a submodule, as the index has it
configure()
foreach(commit two three)
  git(-C dependencies/sub commit --quiet --allow-empty --message ${commit})
  expect_one_run("a submodule moved to commit ${commit}")
endforeach()

elseif(PART STREQUAL "around") # ---- What counts beside it ----

configure()
set(OPTIONS -DSCFA_TEST_OPTION=1)
expect_one_run("another -D")
set(ENV{SCFA_TEST_VALUE} two)
expect_one_run("another value of a variable that a build file reads")
set(ENV{CL} "/DSCFA_TEST=1")
expect_one_run("a variable that the compiler reads got a value")
set(ENV{ANDROID_NDK_ROOT} "${WORK}/more") # scfa itself sets LLVM_ROOT
expect_one_run("a variable that scfa_environment is asked for got a value")
set(ENV{FAF_GTEST_DIR} "${WORK}/more")
expect_one_run("the old spelling of a variable that a build file reads got a value")
set(ENV{PATH} "$ENV{PATH}${separator}${more}")
expect_one_run("another PATH")
set(ccache "${WORK}/bin/ccache")
if(CMAKE_HOST_WIN32)
  string(APPEND ccache ".exe")
endif()
file(WRITE "${ccache}" "no program")
file(CHMOD "${ccache}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
expect_one_run("ccache appeared in a folder of PATH")
file(WRITE "${WORK}/compiler" "2")
expect_one_run("the toolchain's answer changed")
set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 3)
expect("does not run after another CMAKE_BUILD_PARALLEL_LEVEL" 0)
file(WRITE "${CHECKOUT}/dependencies/one/.faf-download" "2\n")
expect_one_run("a dependency's mark changed")
file(MAKE_DIRECTORY "${CHECKOUT}/dependencies/two")
expect_one_run("a dependency's folder without a mark appeared")
file(REMOVE_RECURSE "${CHECKOUT}/dependencies/one")
expect_one_run("a dependency's folder is gone")
append("${CHECKOUT}/build/${host}-dev/CMakeCache.txt" "SCFA_BY_HAND:STRING=1\n")
expect_one_run("CMakeCache.txt was edited by hand")
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1 COMMAND_ERROR_IS_FATAL ANY) # for a file system that keeps whole seconds
file(TOUCH "${CHECKOUT}/CMakeLists.txt")
expect_one_run("a watched file got a newer time and kept its content")
file(REMOVE "${CHECKOUT}/build/${host}-dev/scfa-configured.txt")
expect_one_run("scfa-configured.txt was deleted")
set(ENV{PROBE_ANYWAY} ON)
expect("runs with --configure" 1)
unset(ENV{PROBE_ANYWAY})
expect("  and not again" 0)

else() # ---- What does not count, failures, times and what always runs ----

configure()

append("${CHECKOUT}/src/a.cpp" "int d;\n")
expect("does not run after a C++ source was edited" 0)
git(commit --quiet --message source -- src/a.cpp)
expect("does not run after that edit was committed" 0)
append("${CHECKOUT}/tests/sim/Sim.cpp" "int d;\n")
expect("does not run after another test was edited" 0)
append("${CHECKOUT}/data/x.txt" "y\n")
expect("does not run after a file in data/ was edited" 0)
git(commit --quiet --message data -- data/x.txt)
git(commit --quiet --allow-empty --message nothing)
expect("does not run after commits that change no counted file" 0)

# A file with LF that is written again with what it had: git warns at such a file, only the first time that it reads it.
git(config core.autocrlf true)
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1 COMMAND_ERROR_IS_FATAL ANY)
file(TOUCH "${CHECKOUT}/src/lines ;[1].lua")
expect("does not run after a file was written again under core.autocrlf" 0)
expect("  nor the second time" 0)
file(CONFIGURE OUTPUT "${CHECKOUT}/src/lines ;[1].lua" CONTENT "x\ny\n" NEWLINE_STYLE CRLF)
expect("does not run after it got other line ends" 0)
expect("  nor the second time" 0)

# It leaves CMakeCache.txt as it was: only build.ninja tells.
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1 COMMAND_ERROR_IS_FATAL ANY) # for a file system that keeps whole seconds
by_hand("ended well")
expect_one_run("a configure by hand")
# This one leaves build.ninja too: only the number of the plan tells.
scfa_write("${WORK}/fail" CONTENT "" WHY "the project fails while this file is there")
by_hand("failed")
scfa_made("${WORK}/fail")
scfa_delete("${WORK}/fail" IN "${WORK}" WHY "the project configures again without it")
expect_one_run("a configure by hand that failed")

file(WRITE "${WORK}/offline" "")
append("${CHECKOUT}/src/x.lua" "offline\n")
expect("runs when faf-uid cannot be downloaded" 1)
expect("  and every time" 1)
file(REMOVE "${WORK}/offline")
expect_one_run("the download works again")

# This file is no program, so ccache "fails", as one does whose cache cannot be written.
file(WRITE "${WORK}/find-ccache" "${WORK}/find-ccache")
append("${CHECKOUT}/src/x.lua" "ccache\n")
expect("runs when ccache fails" 1)
expect("  and every time" 1)
file(REMOVE "${WORK}/find-ccache")
set(OPTIONS -DSCFA_COMPILER_CACHE=OFF)
expect_one_run("the compiler cache was switched off")
set(OPTIONS "")
expect_one_run("that option is no longer given")

set(ENV{SCFA_TEST_VALUE} bad)
expect("another value with which configure fails: runs" 1 FAILS)
set(ENV{SCFA_TEST_VALUE} one)
expect_one_run("the value of the last good configure is back")

file(READ "${CHECKOUT}/src/x.lua" before)
append("${CHECKOUT}/src/x.lua" "z\n")
scfa_write("${WORK}/fail" CONTENT "" WHY "the project fails while this file is there")
expect("a configure that fails: runs" 1 FAILS)
scfa_write("${CHECKOUT}/src/x.lua" CONTENT "${before}" WHY "the text of the last good configure is back") # all is as at the last configure that ended well
expect("  runs again the next time" 1 FAILS)
expect("  and again" 1 FAILS)
scfa_made("${WORK}/fail")
scfa_delete("${WORK}/fail" IN "${WORK}" WHY "the project configures again without it")
expect_one_run("the fault was mended")

# Two builds in one folder would write each other's objects, and the cache would keep one under the name of the other:
# https://github.com/Draiget/scfa-re/issues/1026
set(lock "${CHECKOUT}/tmp/locks/build-${host}-dev")
file(LOCK "${lock}" GUARD PROCESS)
scfa_write("${lock}.holder" CONTENT "the other build" WHY "who waits reads here whom for")
set(ENV{PROBE_HAS_THE_LOCK} ON) # the command ends where it would begin to wait
file(READ "${CHECKOUT}/src/x.lua" before)
scfa_write("${CHECKOUT}/src/x.lua" CONTENT "${before}two builds\n" WHY "a change that asks for a configure")
expect("waits while another command works in the folder" 0 FAILS
  SAYS "Waiting for the other build, which works in build/${host}-dev")
unset(ENV{PROBE_HAS_THE_LOCK})
file(LOCK "${lock}" RELEASE)
expect_one_run("the other command gave the folder back")
file(WRITE "${WORK}/during" "")
append("${CHECKOUT}/src/x.lua" "w\n")
expect("a file is edited while configure runs: runs" 1)
expect_one_run("that: the edit counts the next time")

set(ENV{PROBE_PROFILE} dev-tests)
set(ENV{SCFA_OUTPUT} verbose)
expect("what is left out for the tests names the build that runs it" 0 SAYS "build dev --configure")
set(ENV{SCFA_OUTPUT} quiet)
expect("  and the short output its folder" 0 SAYS "dev-configure (nothing changed)")

set(ENV{PROBE_PROFILE} play)
set(OPTIONS -DSCFA_PROFILE=OFF) # else it looks for a profile that fits the compiled files, of which there are none
expect("the play preset runs" 1)
expect("  and every time" 1)
set(ENV{PROBE_PROFILE} dev)
file(REMOVE_RECURSE "${CHECKOUT}/.git")
expect("a checkout without git runs" 1)
expect("  and every time" 1)

endif()

if(WRONG)
  message(FATAL_ERROR "${WRONG} lines do not hold.")
endif()
