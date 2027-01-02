include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Included by tests/launch/compiler-cache.cmake: SCFA_COMPILER_CACHE_REQUIRED=ON, as launch-base of CMakePresets.json sets
# it on every system. A configure without the cache that it was asked for stops, and one that asks for none goes on.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/steps-of-the-cache-cases.cmake")

# Sets <out> to what the configure of the small project in its build folder <folder> says, and to how it ends.
function(_configure_required out folder)
  scfa_parent_build_tools(tools "${BUILD}")
  scfa_ask(text WHY "the configure that asks for the cache" EACH_END_BECAUSE "the end is a part of the answer"
    COMMAND "${CMAKE_COMMAND}" -G Ninja ${tools} "-DSCFA_MODE=${MODE}" -DCMAKE_BUILD_TYPE=Release -DOPTIONS= ${ARGN}
      -S "${WORK}/first" -B "${WORK}/first/build/${folder}"
    ERROR_VARIABLE wrong)
  string(REGEX REPLACE "[ \n]+" " " text "${text} ${wrong}")
  set(${out} "${text} status ${text_END}" PARENT_SCOPE)
endfunction()

function(prove_that_a_required_cache_is_there)
  _configure_required(said required-off -DSCFA_COMPILER_CACHE=OFF -DSCFA_COMPILER_CACHE_REQUIRED=ON)
  expect("required, but switched off: it stops" said MATCHES "status [1-9]")
  expect("required, but switched off: it says so" said MATCHES "SCFA_COMPILER_CACHE is off")

  file(MAKE_DIRECTORY "${WORK}/nothing/ccache-dir")
  set(path "$ENV{PATH}")
  set(ENV{PATH} "${WORK}/nothing")
  _configure_required(said required-missing -DSCFA_COMPILER_CACHE=ON -DSCFA_COMPILER_CACHE_REQUIRED=ON
    "-DSCFA_CCACHE=${WORK}/nothing/ccache" "-DCMAKE_PROGRAM_PATH=${WORK}/nothing"
    -DCMAKE_FIND_USE_SYSTEM_ENVIRONMENT_PATH=OFF -DCMAKE_FIND_USE_CMAKE_PATH=OFF
    -DCMAKE_FIND_USE_CMAKE_ENVIRONMENT_PATH=OFF -DCMAKE_FIND_USE_CMAKE_SYSTEM_PATH=OFF
    -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF -DCMAKE_FIND_USE_PACKAGE_ROOT_PATH=OFF
    -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF)
  set(ENV{PATH} "${path}")
  expect("required, but no ccache: it stops" said MATCHES "status [1-9]")
  expect("required, but no ccache: it says why" said MATCHES "ccache is not installed")

  _configure_required(said required-fails -DSCFA_COMPILER_CACHE=ON -DSCFA_COMPILER_CACHE_REQUIRED=ON
    "-DSCFA_CCACHE=${WORK}/nothing/ccache-dir")
  expect("required, but ccache does not start: it stops" said MATCHES "status [1-9]")
  expect("required, but ccache does not start: it says why" said MATCHES "ccache fails")

  _configure_required(said not-required-off -DSCFA_COMPILER_CACHE=OFF)
  expect("not required and switched off: it goes on" said MATCHES "status 0")
  _configure_required(said required-on -DSCFA_COMPILER_CACHE=ON -DSCFA_COMPILER_CACHE_REQUIRED=ON)
  expect("required and there: it goes on" said MATCHES "status 0")
  expect("required and there: the cache is the launcher" said MATCHES "Compiler cache:")
endfunction()
