include("${CMAKE_CURRENT_LIST_DIR}/../base/any-cmake.cmake" NO_POLICY_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Added in our engine implementation (https://github.com/Draiget/scfa-re/issues/1103): the build tools of a workflow's
# job. A job uses none that its computer brings, but those of cmake/settings/tools.cmake, and says which it used.
#
#   cmake "-DTOOLS=cmake ninja" -DFOLDER=<folder> -DPATHS=<file> -P cmake/launch/job-tools.cmake
#     Puts each tool into FOLDER, its digest compared, and its folder into the file PATHS, one a line ($GITHUB_PATH).
#     With -DVARIABLES=<file> ($GITHUB_ENV) an "llvm" among them goes there as LLVM_ROOT and not into PATH: only the
#     toolchain files take it.
#   cmake "-DUSED=cmake ninja" -P cmake/launch/job-tools.cmake
#     Prints the versions that the job finds, and stops when one is older than its RELEASE.
#
# The CMake of the computer runs the first, as nothing else is there yet.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/TOOLCHAINS.md#the-tools-of-a-workflow
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states


include("${CMAKE_CURRENT_LIST_DIR}/../cache/bring-tools.cmake")

function(_scfa_job_install)
  set(ENV{SCFA_CACHE_DIR} "${FOLDER}")
  scfa_this_computer(computer)
  foreach(name IN LISTS TOOLS)
    set(system ALL)
    if(name STREQUAL "llvm") # each system has a row of its own
      string(REGEX MATCH "^[a-z]+" system "${computer}")
      string(TOUPPER "${system}" system)
    endif()
    scfa_fetch_tool(programs why ${system} ${name} "${computer}")
    if(programs STREQUAL "")
      message(FATAL_ERROR "The job gets no ${name}: ${why}")
    endif()
    if(name STREQUAL "llvm")
      cmake_path(GET programs PARENT_PATH root)
      file(APPEND "${VARIABLES}" "LLVM_ROOT=${root}\n")
      continue()
    endif()
    cmake_path(NATIVE_PATH programs programs)
    file(APPEND "${PATHS}" "${programs}\n")
  endforeach()
endfunction()

function(_scfa_job_used)
  foreach(name IN LISTS USED)
    set(system ALL)
    unset(program_${name}) # a value, an empty one too, stops the search
    if(name STREQUAL "git")
      set(system LINUX) # elsewhere the computer's own does
    endif()
    if(name STREQUAL "llvm")
      scfa_this_computer(computer)
      string(REGEX MATCH "^[a-z]+" system "${computer}")
      string(TOUPPER "${system}" system)
      find_program(program_${name} clang PATHS "$ENV{LLVM_ROOT}/bin" NO_DEFAULT_PATH NO_CACHE)
    else()
      find_program(program_${name} "${name}" NO_CACHE)
    endif()
    if(NOT program_${name})
      message(FATAL_ERROR "The job has no ${name}")
    endif()
    execute_process(COMMAND "${program_${name}}" --version OUTPUT_VARIABLE said ERROR_VARIABLE said
      COMMAND_ERROR_IS_FATAL ANY)
    if(NOT said MATCHES "([0-9]+(\\.[0-9]+)+)")
      message(FATAL_ERROR "${program_${name}} does not say its version: ${said}")
    endif()
    set(found "${CMAKE_MATCH_1}")
    scfa_tool_of(release ${system} ${name} RELEASE)
    message(STATUS "${name} ${found}, ${program_${name}}")
    if(found VERSION_LESS release)
      message(FATAL_ERROR "The job uses ${name} ${found} of its computer, and cmake/settings/tools.cmake names ${release}."
        " Use .github/actions/tools before the first step that needs it")
    endif()
  endforeach()
endfunction()

separate_arguments(TOOLS)
separate_arguments(USED)
if(TOOLS AND FOLDER AND PATHS)
  file(TO_CMAKE_PATH "${FOLDER}" FOLDER)
  file(TO_CMAKE_PATH "${PATHS}" PATHS)
  _scfa_job_install()
elseif(USED)
  _scfa_job_used()
else()
  scfa_fault(guide-command FOUND "Usage: cmake \"-DTOOLS=<names>\" -DFOLDER=<folder> -DPATHS=<file> -P cmake/launch/job-tools.cmake, or -DUSED=<names>"
    NEEDED "-DTOOLS with -DFOLDER and -DPATHS, or -DUSED" NEXT "Call it in one of those forms")
endif()
