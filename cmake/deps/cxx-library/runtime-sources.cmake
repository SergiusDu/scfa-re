include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Stages the pinned LLVM runtime sources without altering the shared tool archive, for the C++ library that
# make-once-for-windows.cmake makes for Windows or for Linux. Which patch hunks a system takes stands here alone:
# the Windows runtime patch (its string hunks are in Windows code paths) for Windows, and the folder-with-a-blank
# patch for both, which every system's LLVM build needs where a folder has a blank in its name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#windows-runtime-patches
include("${CMAKE_CURRENT_LIST_DIR}/../../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Sets <out> to the patches that <system> (WINDOWS or LINUX) takes in the staged sources for <processor>.
function(scfa_runtime_patches out system processor)
  set(patches "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/folder-with-a-blank.patch")
  if(system STREQUAL "WINDOWS")
    list(PREPEND patches "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/windows-runtime.patch")
    if(processor STREQUAL "i686")
      list(APPEND patches "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/windows-x86-libc-exports.patch")
    endif()
  elseif(NOT system STREQUAL "LINUX")
    scfa_fault(compiler-not-pinned FOUND "the C++ library staging has no patches for ${system}"
      NEEDED "WINDOWS or LINUX" NEXT "Look at scfa_runtime_patches in cmake/deps/cxx-library/runtime-sources.cmake")
  endif()
  set(${out} "${patches}" PARENT_SCOPE)
endfunction()

# GUARDED(speed): each hunk of the patches stands in the staged sources before LLVM compiles them.
#   Why: a lost hunk still gives a library that works, only slower, and nobody would see it.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#windows-runtime-patches
#   Guard: git takes the patches back in thought. A source that lacks a hunk, or has another line there, stops the build.
#     The sources themselves are those of the digest in cmake/settings/tools.cmake.
#   To change it: change a patch. Nothing here names what the files have to be.
function(scfa_check_runtime_sources staged system processor)
  scfa_runtime_patches(patches "${system}" "${processor}")
  cmake_path(GET staged PARENT_PATH ceiling)
  scfa_ask(said WHY "whether each hunk of the ${system} runtime patch stands in the staged sources" ENDS 0 1
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${ceiling}" git -C "${staged}" -c core.autocrlf=false
      apply --reverse --check ${patches} ERROR_VARIABLE lacks)
  if(NOT said_END EQUAL 0)
    string(STRIP "${lacks}" lacks)
    scfa_fault(compiler-not-pinned FOUND "the staged LLVM runtime sources lack a part of a ${system} runtime patch: ${lacks}"
      NEEDED "the pinned sources with the whole patch" NEXT "Review the patches in cmake/deps/cxx-library/patches")
  endif()
endfunction()

function(scfa_stage_runtime_sources pinned staged system processor)
  foreach(project IN ITEMS cmake libc libcxx libcxxabi libunwind llvm runtimes)
    file(COPY "${pinned}/${project}" DESTINATION "${staged}"
      PATTERN test EXCLUDE PATTERN benchmarks EXCLUDE)
  endforeach()
  file(COPY "${pinned}/libc/benchmarks" DESTINATION "${staged}/libc")
  # The builtins alone: the sanitizers of compiler-rt need no patch and are made from the pinned source
  # (for Windows, by the instrumentation part; on Linux they stay the pinned install's, see named.cmake).
  file(COPY "${pinned}/compiler-rt/cmake" DESTINATION "${staged}/compiler-rt")
  file(COPY "${pinned}/compiler-rt/lib/builtins" DESTINATION "${staged}/compiler-rt/lib")
  # What signs a pointer on ARM64 takes its header (compiler-rt/lib/builtins/CMakeLists.txt names the folder for each processor).
  file(COPY "${pinned}/third-party/siphash/include" DESTINATION "${staged}/third-party/siphash")
  cmake_path(GET staged PARENT_PATH ceiling)
  scfa_runtime_patches(patches "${system}" "${processor}")
  scfa_run(WHY "applies the ${system} runtime patch to a private copy of the pinned LLVM sources"
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${ceiling}" git -C "${staged}" -c core.autocrlf=false
      apply ${patches})
  scfa_check_runtime_sources("${staged}" "${system}" "${processor}")
endfunction()
