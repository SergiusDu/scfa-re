# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds a standalone check for the host without configuring the engine.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/lock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/toolchains/toolchain-of-this-computer.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cxx-library/of-this-computer.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../cache/once/words-for-own-toolchain.cmake")

function(scfa_small_tool out target source build)
  cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../..")
  scfa_own_toolchain(toolchain "${root}")
  if(NOT toolchain)
    scfa_fault(compiler-not-pinned FOUND "no host toolchain for ${target} on ${CMAKE_HOST_SYSTEM_NAME}"
      NEEDED "the pinned compiler for the host platform" NEXT "Run the check on a supported host")
  endif()
  scfa_prepare_own_cxx_library("${toolchain}")
  scfa_words_for_own_toolchain(toolchain_words "${toolchain}")
  scfa_wait_for_lock("${build}.lock" "the ${target} host program")
  scfa_run(WHY "configuring the standalone ${target} check" COMMAND "${CMAKE_COMMAND}" -S "${root}/${source}" -B "${build}" -G Ninja
    -DCMAKE_BUILD_TYPE=Release ${toolchain_words})
  scfa_run(WHY "building the standalone ${target} check" COMMAND "${CMAKE_COMMAND}" --build "${build}" --target "${target}")
  set(program "${build}/${target}")
  if(CMAKE_HOST_WIN32)
    string(APPEND program ".exe")
  endif()
  set(${out} "${program}" PARENT_SCOPE)
endfunction()
