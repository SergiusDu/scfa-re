include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Who may write into the shared cache: a build runs what is in there, so nobody but this user. cache.cmake asks.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

# Sets <why> to the reason when somebody else than this user can put files into <dir>, also as another folder in its
# place: the build runs what is in there. <dir> may not be there yet.
function(_scfa_cache_who_writes why dir)
  set(${why} "" PARENT_SCOPE)
  foreach(question -u -un -g -gn)
    scfa_ask(id${question} WHY "who this user is" EACH_END_BECAUSE "without an answer the folder counts as another user's"
      COMMAND id ${question} ERROR_QUIET)
  endforeach()
  # Many systems give each user a group of the same name with nobody else in it, and open new folders to it. Others have
  # one for all, as "staff" on macOS.
  set(group -perm -0020)
  if("${id-un}" STREQUAL "${id-gn}")
    list(APPEND group ! -group "${id-g}")
  endif()

  set(folders "")
  foreach(folder "${dir}" "${dir}/downloads" "${dir}/built" "${dir}/objects" "${dir}/locks" "${dir}/used-by")
    if(IS_DIRECTORY "${folder}")
      list(APPEND folders "${folder}")
    endif()
  endforeach()
  if(folders)
    scfa_ask(open WHY "whether another user can write into the cache folders" ENDS 0 1
      COMMAND find -H ${folders} -prune "(" ! -user "${id-u}" -o -perm -0002 ")" ERROR_QUIET)
    if(open OR open_END)
      set(${why} "it belongs to another user, or every user can write to it" PARENT_SCOPE)
      return()
    endif()
    scfa_ask(open WHY "whether each user of its group can write into the cache folders" ENDS 0 1
      COMMAND find -H ${folders} -prune ${group} ERROR_QUIET)
    if(open OR open_END)
      set(${why} "it can be written by each user of its group, which `chmod -R go-w ${dir}` ends" PARENT_SCOPE)
      return()
    endif()
  endif()

  # Whoever can write into a folder above it can put another one in its place. The system's own folders end the search.
  set(there "${dir}") # or the first folder above it that is there: a new CMake stops at a path that leads to nothing
  while(there AND NOT IS_DIRECTORY "${there}")
    cmake_path(GET there PARENT_PATH there)
  endwhile()
  file(REAL_PATH "${there}" folder)
  set(folders "")
  if(NOT there STREQUAL dir)
    list(APPEND folders "${folder}")
  endif()
  while(TRUE)
    cmake_path(GET folder PARENT_PATH parent)
    if(parent STREQUAL folder)
      break()
    endif()
    set(folder "${parent}")
    if(IS_DIRECTORY "${folder}")
      list(APPEND folders "${folder}")
    endif()
  endwhile()
  scfa_ask(system WHY "which of the folders above are the system's" EACH_END_BECAUSE "each folder that is not named is looked at"
    COMMAND find -H ${folders} -prune -user 0 ERROR_QUIET)
  string(REPLACE "\n" ";" system "${system}")
  set(owner "")
  if(NOT "${id-u}" STREQUAL "0") # in a container root's home folder can be one from outside, with the owner that it has there
    set(owner ! -user "${id-u}" -o)
  endif()
  foreach(folder IN LISTS folders)
    if(folder IN_LIST system)
      return()
    endif()
    scfa_ask(open WHY "whether this folder above the cache is open to others" ENDS 0 1
      COMMAND find -H "${folder}" -prune "(" ${owner} -perm -0002 -o ${group} ")" ERROR_QUIET)
    if(open OR open_END)
      set(${why} "it is in ${folder}, which belongs to another user or is open to others (`chmod go-w` ends that)"
        PARENT_SCOPE)
      return()
    endif()
  endforeach()
endfunction()

# Takes the right to write into <path>, and into all that is in it, from everybody but this user. What a system gives to
# new folders can hold it. Sets <failed> to 0, or to another number when something stays as it is.
function(_scfa_cache_close failed path)
  set(closed_END 0)
  if(NOT CMAKE_HOST_WIN32)
    scfa_ask(closed WHY "no other user can write into the cache" EACH_END_BECAUSE "the caller goes on without what stays open"
      COMMAND chmod -R go-w "${path}" ERROR_QUIET)
  endif()
  set(${failed} "${closed_END}" PARENT_SCOPE)
endfunction()
