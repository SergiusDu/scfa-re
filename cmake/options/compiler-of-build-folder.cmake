include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# CMake keeps the compiler of a build folder from its first configure on, whatever the toolchain file names later. After a
# raise the folder would go on with the old one, beside a new archiver, linker and C++ library.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <out> to the name of the variable with the folder that the toolchain file of this build takes its compiler from.
function(_scfa_folder_of_toolchain out)
  if(SCFA_PLATFORM_ANDROID) # first: to other checks it is Linux too
    set(name SCFA_ANDROID_NDK)
  elseif(SCFA_PLATFORM_WINDOWS)
    set(name SCFA_LLVM_ROOT)
  elseif(SCFA_PLATFORM_MACOS)
    set(name SCFA_MACOS_LLVM_ROOT)
  else()
    set(name SCFA_LINUX_LLVM_ROOT)
  endif()
  set(${out} ${name} PARENT_SCOPE)
endfunction()

# After the languages <language>... are enabled: stops when the folder has a compiler of one from elsewhere.
function(scfa_check_compiler_of_build_folder)
  _scfa_folder_of_toolchain(name)
  if(NOT DEFINED ${name} OR "${${name}}" STREQUAL "")
    return() # no toolchain file; what follows says which ones there are
  endif()
  foreach(language IN LISTS ARGN)
    set(compiler "${CMAKE_${language}_COMPILER}")
    cmake_path(IS_PREFIX ${name} "${compiler}" NORMALIZE inside)
    if(NOT inside)
      message(STATUS "This folder has ${compiler}, and ${name} is ${${name}}")
      scfa_fault(compiler-not-pinned FOUND "this build folder was configured for another compiler, which CMake keeps"
        NEEDED "the compiler that the toolchain file names" NEXT "Configure it with --fresh; a command of scfa does that by itself")
    endif()
  endforeach()
endfunction()
