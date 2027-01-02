include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A small project that a test configures is made by the compiler and the Ninja of the build that runs the test, never by
# those that happen to lie in PATH: a computer may have none there, or others.
# docs/rules/everything-is-built-with-the-pinned-tools-or-not-at-all.md
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")

# Sets <out> to the options for `cmake -G Ninja` that name the tools of the configured build folder <build>.
# The Windows folders are the build's own record of its last configure (cmake/base/toolchains/windows-clang-common.cmake):
# a test that ctest starts gets them from that build, never from the shell that started ctest.
function(scfa_parent_build_tools out build)
  load_cache("${build}" READ_WITH_PREFIX parent_
    CMAKE_TOOLCHAIN_FILE CMAKE_C_COMPILER CMAKE_CXX_COMPILER CMAKE_AR CMAKE_MAKE_PROGRAM
    SCFA_LLVM_OF_THIS_BUILD SCFA_SYSTEM_LAYER_OF_THIS_BUILD SCFA_CXX_LIBRARY_OF_THIS_BUILD SCFA_LINUX_LLVM_ROOT)
  set(options "-DCMAKE_MAKE_PROGRAM=${parent_CMAKE_MAKE_PROGRAM}")
  if(parent_CMAKE_TOOLCHAIN_FILE)
    list(APPEND options "-DCMAKE_TOOLCHAIN_FILE=${parent_CMAKE_TOOLCHAIN_FILE}")
    if(parent_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])macos-clang-arm64[.]cmake$")
      # The toolchain stores its archiver under the selected LLVM's bin, even when the root itself is a normal variable.
      if(NOT parent_CMAKE_AR)
        scfa_fault(compiler-not-pinned FOUND "${build} has no CMAKE_AR in its cache, so the LLVM of that build is not known"
          NEEDED "CMAKE_AR in the cache of ${build}, with the LLVM of that build behind it"
          NEXT "Configure that build from the root of the checkout again")
      endif()
      cmake_path(GET parent_CMAKE_AR PARENT_PATH bin)
      cmake_path(GET bin PARENT_PATH root)
      list(APPEND options "-DSCFA_MACOS_LLVM_ROOT=${root}")
    elseif(parent_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])windows-clang-x(64|86)[.]cmake$")
      # The three folders that the toolchain asks for, which only the root of the checkout sets by itself.
      list(APPEND options "-DSCFA_LLVM_ROOT=${parent_SCFA_LLVM_OF_THIS_BUILD}"
        "-DSCFA_SYSTEM_LAYER=${parent_SCFA_SYSTEM_LAYER_OF_THIS_BUILD}"
        "-DSCFA_CXX_LIBRARY=${parent_SCFA_CXX_LIBRARY_OF_THIS_BUILD}")
    elseif(parent_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])linux-clang-(x64|arm64)[.]cmake$")
      # The bundle and the pinned compiler of that build, as for Windows: the Linux toolchain refuses to configure
      # without a verified bundle, and no small project of a test enters the root that prepares one.
      list(APPEND options "-DSCFA_LINUX_LLVM_ROOT=${parent_SCFA_LINUX_LLVM_ROOT}"
        "-DSCFA_CXX_LIBRARY=${parent_SCFA_CXX_LIBRARY_OF_THIS_BUILD}")
    endif()
  else()
    list(APPEND options "-DCMAKE_C_COMPILER=${parent_CMAKE_C_COMPILER}"
      "-DCMAKE_CXX_COMPILER=${parent_CMAKE_CXX_COMPILER}")
  endif()
  set(${out} "${options}" PARENT_SCOPE)
endfunction()

# Sets <out> to the C++ compiler of the configured build folder <build>: the one its cache names where the build has
# no toolchain file, and the one behind the LLVM root that its toolchain file put in the cache where it has one. The
# toolchain files set CMAKE_CXX_COMPILER as a normal variable (macos-clang-arm64.cmake, windows-clang-common.cmake,
# linux-clang.cmake), so that variable has no cache entry to load in such a build.
function(scfa_parent_build_cxx_compiler out build)
  load_cache("${build}" READ_WITH_PREFIX parent_
    CMAKE_TOOLCHAIN_FILE CMAKE_CXX_COMPILER CMAKE_AR
    SCFA_LLVM_OF_THIS_BUILD SCFA_LINUX_LLVM_ROOT)
  set(compiler "")
  if(parent_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])macos-clang-arm64[.]cmake$")
    if(parent_CMAKE_AR)
      cmake_path(GET parent_CMAKE_AR PARENT_PATH bin)
      cmake_path(GET bin PARENT_PATH root)
      set(compiler "${root}/bin/clang++")
    endif()
  elseif(parent_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])windows-clang-x(64|86)[.]cmake$")
    if(parent_SCFA_LLVM_OF_THIS_BUILD)
      set(compiler "${parent_SCFA_LLVM_OF_THIS_BUILD}/bin/clang++")
      if(CMAKE_HOST_WIN32)
        string(APPEND compiler ".exe")
      endif()
    endif()
  elseif(parent_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])linux-clang-(x64|arm64)[.]cmake$")
    if(parent_SCFA_LINUX_LLVM_ROOT)
      set(compiler "${parent_SCFA_LINUX_LLVM_ROOT}/bin/clang++")
    endif()
  else()
    set(compiler "${parent_CMAKE_CXX_COMPILER}")
    if(compiler)
      list(GET compiler 0 compiler)
    endif()
  endif()
  if(NOT compiler OR NOT EXISTS "${compiler}")
    scfa_fault(compiler-not-pinned FOUND "${build} names no C++ compiler that is there (\"${compiler}\")"
      NEEDED "the compiler of the build in ${build}, with a toolchain file or without one"
      NEXT "Configure that build from the root of the checkout again, or look at what its cache holds")
  endif()
  set(${out} "${compiler}" PARENT_SCOPE)
endfunction()

# Stops when the small projects that this script configures would search the computer for a compiler: CMake takes the one
# that the environment names in CXX, and the test sets it to the compiler of its own build.
function(scfa_require_compiler_of_the_build)
  if(NOT EXISTS "$ENV{CXX}")
    scfa_fault(compiler-not-pinned FOUND "the test names no compiler for its small projects, or one that is not there"
      NEEDED "the compiler of the build that runs the test" NEXT "Start it by ctest, or set CXX to that compiler")
  endif()
endfunction()

# Writes the compiler and the kind of linker of the build that runs the test into <_project>, the text of a small
# CMakeLists.txt. The benchmark takes neither from the environment, so a project that it configures has to name its own. An
# older linker of the computer tells nothing of what it has read, and the benchmark asks for that.
function(scfa_name_tools_of_the_build _project) # its own names begin with _, or they would hide the caller's text
  scfa_require_compiler_of_the_build()
  set(_text "${${_project}}")
  if(NOT DEFINED ENV{SCFA_LINKER_TYPE_OF_THE_BUILD})
    scfa_fault(compiler-not-pinned FOUND "the test names no linker for its small projects"
      NEEDED "the kind of linker of the build that runs the test" NEXT "Start it by ctest, which hands it over")
  endif()
  string(REPLACE "\nproject(" "\nset(CMAKE_CXX_COMPILER \"$ENV{CXX}\")\nset(CMAKE_LINKER_TYPE $ENV{SCFA_LINKER_TYPE_OF_THE_BUILD})\nproject("
    _named "${_text}")
  if(_named STREQUAL _text)
    scfa_fault(compiler-not-pinned FOUND "the small project has no line that begins with project("
      NEEDED "the place before which a compiler can be named" NEXT "Write project( at the start of a line")
  endif()
  set(${_project} "${_named}" PARENT_SCOPE)
endfunction()
