include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1066
#
# Makes the small repository of configured.cmake beside it, in CHECKOUT, with what WORK, SOURCE and NINJA name there.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#phases
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
function(git)
  execute_process(COMMAND git ${ARGN} WORKING_DIRECTORY "${CHECKOUT}" RESULT_VARIABLE status OUTPUT_VARIABLE text
    ERROR_VARIABLE text)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "git ${ARGN}: ${text}")
  endif()
endfunction()

cmake_host_system_information(RESULT arch QUERY OS_PLATFORM) # as cmake/launch/scfa.cmake names this machine
string(TOLOWER "${CMAKE_HOST_SYSTEM_NAME}-${arch}" host)
string(REPLACE "darwin-" "macos-" host "${host}")
string(REGEX REPLACE "-(x86_64|amd64)$" "-x64" host "${host}")
string(REGEX REPLACE "-aarch64$" "-arm64" host "${host}")

file(COPY "${SOURCE}/cmake" DESTINATION "${CHECKOUT}")
file(COPY "${SOURCE}/docs/measurements/BUILD_OPTIONS.md" DESTINATION "${CHECKOUT}/docs/measurements")
set(presets "")
set(builds "")
foreach(profile dev play)
  list(APPEND presets "{\"name\": \"${host}-${profile}\", \"generator\": \"Ninja\", \
\"binaryDir\": \"\${sourceDir}/build/\${presetName}\", \"toolchainFile\": \"\${sourceDir}/cmake/test-toolchain.cmake\", \
\"cacheVariables\": {\"CMAKE_MAKE_PROGRAM\": \"${NINJA}\"}}")
  list(APPEND builds "{\"name\": \"${host}-${profile}\", \"configurePreset\": \"${host}-${profile}\"}")
endforeach()
# `test dev` builds with a second preset of the same folder.
list(APPEND builds "{\"name\": \"${host}-dev-tests\", \"configurePreset\": \"${host}-dev\"}")
list(JOIN presets ", " presets)
list(JOIN builds ", " builds)
set(PRESETS "{\"version\": 6, \"configurePresets\": [${presets}], \"buildPresets\": [${builds}]}\n")
file(WRITE "${CHECKOUT}/CMakePresets.json" "${PRESETS}")
file(WRITE "${CHECKOUT}/cmake/test-toolchain.cmake" "file(READ \"${WORK}/compiler\" SCFA_TEST_COMPILER)\n")
file(WRITE "${WORK}/compiler" "1")
file(WRITE "${CHECKOUT}/CMakeLists.txt" "cmake_minimum_required(VERSION ${CMAKE_VERSION})
project(x NONE)
string(RANDOM LENGTH 16 number) # as cmake/base/plan/plan.cmake numbers the plan
file(WRITE \"\${CMAKE_CURRENT_BINARY_DIR}/plan-wanted\" \"\${number}\\n\")
set(offline OFF)
if(EXISTS \"${WORK}/offline\") # as cmake/deps/faf-uid-key.cmake marks a download that failed
  set(offline ON)
endif()
set(SCFA_FAF_UID_DOWNLOAD_FAILED \${offline} CACHE INTERNAL \"\")
if(EXISTS \"${WORK}/find-ccache\") # with the ccache that this file names, as cmake/options/compile/compiler-cache.cmake looks for it
  file(READ \"${WORK}/find-ccache\" ccache)
  set(SCFA_COMPILER_CACHE ON CACHE BOOL \"\")
  include(cmake/cache/find-ccache.cmake)
  scfa_find_ccache(ccache why)
  message(STATUS \"ccache: \${ccache} \${why}\")
endif()
file(APPEND \"${WORK}/runs\" \"run\\n\")
# From 4.4 on scfa has CMake refuse a -D that nothing reads, and these are the ones given here.
set(given \"\${SCFA_TEST_OPTION} \${SCFA_PROFILE} \${SCFA_PROCESSOR} \${SCFA_COMPILER_CACHE}\")
set(value \"\")
if(DEFINED ENV{SCFA_TEST_VALUE})
  set(value \"\$ENV{SCFA_TEST_VALUE}\")
endif()
if(EXISTS \"${WORK}/during\") # somebody saves a file while CMake runs
  file(REMOVE \"${WORK}/during\")
  file(APPEND \"\${CMAKE_CURRENT_SOURCE_DIR}/src/x.lua\" \"saved meanwhile\\n\")
endif()
if(EXISTS \"${WORK}/fail\" OR value STREQUAL \"bad\")
  message(FATAL_ERROR \"asked to fail\")
endif()
")
# The command through which scfa.cmake, with all that it sets up, reaches scfa_configure.
file(READ "${CHECKOUT}/cmake/settings/owners.cmake" owners)
string(APPEND owners [=[
scfa_dispatch(cmake/launch/scfa.cmake CALLS scfa_probe
  BECAUSE "the test checkout uses a probe of configure as its only command")
]=])
scfa_write("${CHECKOUT}/cmake/settings/owners.cmake" CONTENT "${owners}" WHY "the test checkout dispatches its probe")
file(WRITE "${CHECKOUT}/cmake/launch/commands/probe.cmake" "# probe: scfa_configure and nothing else
function(scfa_space_in_path out) # nothing here builds FFmpeg, the reason that a space is refused
  set(\${out} \"\" PARENT_SCOPE)
endfunction()
function(scfa_probe)
  scfa_environment(SCFA_CONFIGURE_ANYWAY PROBE_ANYWAY)
  scfa_configure(\"\$ENV{PROBE_PROFILE}\" build \${ARGV})
endfunction()
if(DEFINED ENV{PROBE_HAS_THE_LOCK}) # who started this command has it, and gives it back only behind this command
  function(scfa_wait_for_lock)
    scfa_exit(1)
  endfunction()
endif()
")
file(WRITE "${CHECKOUT}/.gitignore" "/build/\n/tmp/\n/dependencies/\n__pycache__/\n")
file(WRITE "${CHECKOUT}/src/x.lua" "x\n")
file(WRITE "${CHECKOUT}/src/a.cpp" "int a;\n")
file(WRITE "${CHECKOUT}/src/b.cpp" "int b;\n")
file(CONFIGURE OUTPUT "${CHECKOUT}/src/lines ;[1].lua" CONTENT "x\ny\n" NEWLINE_STYLE UNIX)
file(WRITE "${CHECKOUT}/data/x.txt" "x\n")
file(WRITE "${CHECKOUT}/tests/launch/Rules.cpp" "int rules;\n")
file(WRITE "${CHECKOUT}/tests/sim/Sim.cpp" "int sim;\n")
file(WRITE "${CHECKOUT}/dependencies/one/.faf-download" "1\n")
git(init --quiet)
git(add --all)
git(commit --quiet --message first)
