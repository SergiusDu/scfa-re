# The version a build reports (cmake/engine/build-info.cmake), checked in a small git repository of its own (issue #525).
#
# ctest runs it as `build_info`, and so does the check of a release. It writes a few kB.
#
#   cmake -DSCFA_ROOT=<checkout> -DWORK=<empty folder> -P tests/release/BuildInfoTests.cmake

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
find_program(GIT git REQUIRED)
set(_repo "${WORK}/repo")
set(_out "${WORK}/out/BuildInfoGenerated.h")
file(REMOVE_RECURSE "${WORK}/repo" "${WORK}/out")
file(MAKE_DIRECTORY "${_repo}/docs/reference" "${_repo}/data/fa-lua" "${WORK}/out")
set(_failed 0)

function(run_git)
  execute_process(COMMAND "${GIT}" -C "${_repo}" -c user.name=test -c user.email=test@example.invalid
      -c commit.gpgsign=false -c tag.gpgsign=false -c core.autocrlf=false -c core.hooksPath=/dev/null ${ARGV}
    RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_VARIABLE _error)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "git ${ARGV}: ${_error}")
  endif()
endfunction()

set(development "") # more words for the build step

# Runs the build step; `rc` is 0 when it went through.
function(build_info expect rc)
  scfa_ask(_said WHY "how the build step ends here" EACH_END_BECAUSE "a case says itself whether the step has to fail"
    COMMAND "${CMAKE_COMMAND}" "-DSCFA_SOURCE_DIR=${_repo}" "-DSCFA_OUT=${_out}" -DSCFA_ARCH=x64
      -DSCFA_CONFIG=Release "-DSCFA_EXPECT_VERSION=${expect}" ${development} -P "${SCFA_ROOT}/cmake/engine/build-info.cmake"
    ERROR_VARIABLE _error)
  set(${rc} "${_said_END}" PARENT_SCOPE)
  set(build_error "${_error}" PARENT_SCOPE)
endfunction()

# check(<what> <version it must report, a regex> <numbers> <0|1 dirty>)
function(check what shown numbers dirty)
  build_info("" _rc)
  if(NOT _rc EQUAL 0)
    message(SEND_ERROR "${what}: the step failed: ${build_error}")
    return()
  endif()
  file(READ "${_out}" _text)
  foreach(_want "#define SCFA_BUILD_SHOWN \"${shown}\"\n" "#define SCFA_BUILD_VERSION_NUMBERS ${numbers}\n" "#define SCFA_BUILD_DIRTY ${dirty}\n")
    if(NOT _text MATCHES "${_want}")
      message(SEND_ERROR "${what}: no ${_want} in:\n${_text}")
    endif()
  endforeach()
  message(STATUS "${what}: ok")
endfunction()

file(WRITE "${_repo}/docs/reference/SWITCHES.md" "| `sim_Test` | 1 |\n")
file(WRITE "${_repo}/data/fa-lua/manifest.txt" "one\n")
run_git(init -q)
run_git(add -A)
run_git(commit -q -m first)
check("a commit without a release" "[0-9a-f]+" "0,0,0,0" 0)

run_git(tag 2026.11.016-nightly)
check("a nightly" "2026\.11\.016-nightly" "2026,11,16,0" 0)
run_git(tag 2026.11.016)
run_git(tag v1.1.2)
run_git(tag 2026.05.11.001-nightly)
check("a release, over a nightly and old tags on its commit" "2026\.11\.016" "2026,11,16,0" 0)
build_info("2026.11.016" _rc)
if(NOT _rc EQUAL 0)
  message(SEND_ERROR "a release build of its own tag was refused: ${build_error}")
endif()
# A nightly of the same commit, which has the release's tag as well.
build_info("2026.11.016-nightly" _rc)
file(READ "${_out}" _text)
if(NOT _rc EQUAL 0 OR NOT _text MATCHES "#define SCFA_BUILD_SHOWN \"2026\\.11\\.016-nightly\"\n")
  message(SEND_ERROR "a nightly of a release's commit was refused or has another name: ${build_error}\n${_text}")
endif()
build_info("2026.11.017" _rc)
if(_rc EQUAL 0)
  message(SEND_ERROR "a build that reports another release went through")
endif()

# `scfa build dev` on the commit of a release: the game would take it for one, and on Windows its own data for the folder's.
set(development -DSCFA_DEVELOPMENT=ON)
check("a build for development, on a release's commit" "2026\\.11\\.016-[0-9a-f]+" "0,0,0,0" 0)
set(development "")

# The release job's refreshed files lie here, outside the tracked ones.
file(WRITE "${_repo}/build/fa-lua-refreshed/manifest.txt" "two\n")
check("untracked files" "2026\.11\.016" "2026,11,16,0" 0)

# 2026.11.016 was built like this: a tracked file replaced in the checkout.
file(WRITE "${_repo}/data/fa-lua/manifest.txt" "two\n")
check("a replaced tracked file" "2026\.11\.016-[0-9a-f]+-dirty" "0,0,0,0" 1)
build_info("2026.11.016" _rc)
if(_rc EQUAL 0)
  message(SEND_ERROR "a release build with local edits went through")
elseif(NOT build_error MATCHES "manifest\.txt")
  message(SEND_ERROR "the error doesn't name the edited file: ${build_error}")
endif()
run_git(checkout -q -- data/fa-lua/manifest.txt)

file(WRITE "${_repo}/docs/reference/SWITCHES.md" "| `sim_Other` | 1 |\n")
run_git(commit -q -a -m second)
check("a commit after a release" "2026\.11\.016-[0-9a-f]+" "0,0,0,0" 0)

# The commit itself, by which a crash report finds the source, and a program that nobody gets, which has none (issue #1225).
scfa_ask(_commit WHY "the commit that a crash report finds the source by" ENDS 0
  COMMAND "${GIT}" -C "${_repo}" rev-parse HEAD)
file(READ "${_out}" _text)
if(NOT _commit MATCHES "^[0-9a-f]+$" OR NOT _text MATCHES "#define SCFA_BUILD_COMMIT \"${_commit}\"\n")
  scfa_fault(test-inputs FOUND "the text does not name the commit ${_commit}:\n${_text}" NEEDED "SCFA_BUILD_COMMIT with it"
    NEXT "Look at cmake/engine/build-info.cmake")
endif()
set(development -DSCFA_WITHOUT_GIT=ON)
check("a program that nobody gets" "unknown" "0,0,0,0" 0)
file(READ "${_out}" _text)
run_git(commit -q --allow-empty -m third)
build_info("" _rc)
file(READ "${_out}" _again)
if(NOT _again STREQUAL _text OR _text MATCHES "${_commit}")
  scfa_fault(test-inputs FOUND "a new commit changes the text of a program that nobody gets:\n${_again}"
    NEEDED "the same text, so that nothing is compiled again" NEXT "Look at cmake/engine/build-info.cmake")
endif()
