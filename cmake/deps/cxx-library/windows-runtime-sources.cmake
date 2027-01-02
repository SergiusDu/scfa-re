include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Stages the pinned LLVM runtime sources without altering the shared tool archive.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#windows-runtime-patches
include("${CMAKE_CURRENT_LIST_DIR}/../../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

function(scfa_windows_runtime_patches out processor)
  set(patches "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/windows-runtime.patch"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/folder-with-a-blank.patch")
  if(processor STREQUAL "i686")
    list(APPEND patches "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/windows-x86-libc-exports.patch")
  endif()
  set(${out} "${patches}" PARENT_SCOPE)
endfunction()

# GUARDED(speed): each hunk of the patches stands in the staged sources before LLVM compiles them.
#   Why: a lost hunk still gives a library that works, only slower, and nobody would see it.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#windows-runtime-patches
#   Guard: git takes the patches back in thought. A source that lacks a hunk, or has another line there, stops the build.
#     The sources themselves are those of the digest in cmake/settings/tools.cmake.
#   To change it: change a patch. Nothing here names what the files have to be.
function(scfa_check_windows_runtime_sources staged processor)
  scfa_windows_runtime_patches(patches "${processor}")
  cmake_path(GET staged PARENT_PATH ceiling)
  scfa_ask(said WHY "whether each hunk of the Windows runtime patch stands in the staged sources" ENDS 0 1
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${ceiling}" git -C "${staged}" -c core.autocrlf=false
      apply --reverse --check ${patches} ERROR_VARIABLE lacks)
  if(NOT said_END EQUAL 0)
    string(STRIP "${lacks}" lacks)
    scfa_fault(compiler-not-pinned FOUND "the staged LLVM runtime sources lack a part of a Windows runtime patch: ${lacks}"
      NEEDED "the pinned sources with the whole patch" NEXT "Review the patches in cmake/deps/cxx-library/patches")
  endif()
endfunction()

function(scfa_stage_windows_runtime_sources pinned staged processor)
  foreach(project IN ITEMS cmake libc libcxx libcxxabi libunwind llvm runtimes)
    file(COPY "${pinned}/${project}" DESTINATION "${staged}"
      PATTERN test EXCLUDE PATTERN benchmarks EXCLUDE)
  endforeach()
  file(COPY "${pinned}/libc/benchmarks" DESTINATION "${staged}/libc")
  # The builtins alone: the sanitizers of compiler-rt need no patch and are made from the pinned source.
  file(COPY "${pinned}/compiler-rt/cmake" DESTINATION "${staged}/compiler-rt")
  file(COPY "${pinned}/compiler-rt/lib/builtins" DESTINATION "${staged}/compiler-rt/lib")
  cmake_path(GET staged PARENT_PATH ceiling)
  scfa_windows_runtime_patches(patches "${processor}")
  scfa_run(WHY "applies the Windows runtime patch to a private copy of the pinned LLVM sources"
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${ceiling}" git -C "${staged}" -c core.autocrlf=false
      apply ${patches})
  scfa_check_windows_runtime_sources("${staged}" "${processor}")
endfunction()
