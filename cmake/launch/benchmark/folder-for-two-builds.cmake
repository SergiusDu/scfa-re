# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Which folder somebody means who leaves two builds in it for `scfa benchmark`, and whether it can hold them.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
# Tried by tests/launch/every-kind-of-folder-for-two-builds.cmake.
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/lock.cmake")

# Sets <out> to the whole path of <given>, a folder below <root> or anywhere, links followed as the system does: CMake takes `..` behind a
# link for the folder above the name of the link, and a program does not. The folder itself may be new. Sets <fault> to why it cannot be
# used, "" when it can.
function(scfa_whole_path_of_folder out fault given root)
  cmake_path(SET given "${given}") # with the slashes of CMake; `..` stays until the links are followed
  string(REGEX REPLACE "(.)/+$" "\\1" given "${given}")
  set(${out} "${given}" PARENT_SCOPE)
  if(given MATCHES "[][;]")
    set(${fault} "${given}: a folder with [, ] or ; in its name falls apart in a list of CMake. Give another one." PARENT_SCOPE)
    return()
  endif()
  cmake_path(ABSOLUTE_PATH given BASE_DIRECTORY "${root}" OUTPUT_VARIABLE whole)
  set(new "") # what is not there yet
  while(NOT EXISTS "${whole}")
    cmake_path(GET whole FILENAME name)
    cmake_path(GET whole PARENT_PATH whole)
    set(new "/${name}${new}")
  endwhile()
  file(REAL_PATH "${whole}" whole)
  set(${out} "${whole}${new}" PARENT_SCOPE)
  set(${fault} "" PARENT_SCOPE)
endfunction()

# Sets <fault> to why two builds cannot be left in <folder>, a whole path, "" when they can: an older pair lies there, whose result would
# be taken for theirs, or a command of the checkout <root> empties it. All of build/ and tmp/ is theirs, and tmp/benchmark alone is kept.
function(scfa_fault_of_folder_for_two_builds fault folder root)
  scfa_whole_path_of_folder(kept wrong tmp/benchmark "${root}")
  string(TOLOWER "${kept}" kept_small)
  string(TOLOWER "${folder}" folder_small)
  foreach(name IN ITEMS build tmp tmp/benchmark/scratch)
    scfa_whole_path_of_folder(emptied wrong "${name}" "${root}") # build/ may be a link to another disk
    string(TOLOWER "${emptied}" emptied_small) # SCRATCH is scratch on a Mac and on Windows
    cmake_path(IS_PREFIX emptied_small "${folder_small}" NORMALIZE inside)
    if(inside AND name STREQUAL "tmp" AND NOT folder_small STREQUAL kept_small)
      cmake_path(IS_PREFIX kept_small "${folder_small}" NORMALIZE is_kept)
      if(is_kept)
        set(inside OFF)
      endif()
    endif()
    if(inside)
      set(${fault} "${folder} lies in ${emptied}, which our commands empty. Give a folder in ${kept}, or one outside of the checkout."
        PARENT_SCOPE)
      return()
    endif()
  endforeach()
  scfa_glob_pattern(pattern "${folder}")
  file(GLOB there LIST_DIRECTORIES true "${pattern}/*")
  list(FILTER there EXCLUDE REGEX "/being-made[.]lock([.]holder)?$") # of a command that was refused, or of one at work: the lock tells
  set(${fault} "" PARENT_SCOPE)
  if(there)
    set(${fault} "${folder} is not empty. Two builds and their result get a folder of their own: give a new one." PARENT_SCOPE)
  endif()
endfunction()

# Keeps <folder>, which is there, for this command <who> until it ends. Sets <fault> to who has it, "" without one: each checkout has
# locks of its own, and two of them can be given one folder outside.
function(scfa_keep_folder_for_two_builds fault folder who)
  scfa_try_lock(other "${folder}/being-made.lock" "${who}")
  set(${fault} "" PARENT_SCOPE)
  if(other)
    set(${fault} "${other} works in ${folder}. Give another folder, or wait for its end." PARENT_SCOPE)
  endif()
endfunction()
