# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Where ccache keeps what the checkouts of a user compile: a folder for each kind of build, in the folder that the
# checkouts share, so that a build of one kind never pushes out the objects of another:
#
#   <shared folder>/objects/<system and processor that compile>/<those that the object is for>/<mode>
#
# All kinds together have one limit, and each has its share of it. A kind counts whether it was ever built or not: so the
# limit of a kind is always the same, and the folders never take more than the whole, whatever is built next.
#
# A folder that somebody chose for ccache, in CCACHE_DIR or in its settings, stays the one folder for every kind, with the
# limit that ccache has there. So does ccache's own when nothing is shared (SCFA_CACHE_DIR=OFF).
# https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/cache.cmake")

# Sets <out> to the KiB that the objects of all kinds may take together, 0 for no limit, and to "" when <ccache> has one
# folder for all. It is the max_size of ccache, when somebody set one, or else 30 GB.
function(scfa_limit_of_all_compiled_objects out ccache)
  set(${out} "" PARENT_SCOPE)
  scfa_cache_dir(shared)
  if(shared STREQUAL "")
    return()
  endif()
  scfa_ask(settings WHY "whether somebody chose where ccache keeps its objects, and how many" ENDS 0
    COMMAND "${ccache}" --show-config)
  if(NOT settings MATCHES "(^|\n)\\(default\\) cache_dir = ")
    return()
  endif()
  set(limit 29296875) # 30 GB
  if(NOT settings MATCHES "(^|\n)\\(default\\) max_size = ")
    scfa_ask(numbers WHY "the limit that somebody chose for ccache" ENDS 0 COMMAND "${ccache}" --print-stats)
    if(NOT numbers MATCHES "(^|\n)max_cache_size_kibibyte\t([0-9]+)")
      scfa_fault(cache-used FOUND "ccache --print-stats does not say max_cache_size_kibibyte"
        NEEDED "the limit of ccache in KiB" NEXT "Read in the manual of this ccache how it says its limit now")
    endif()
    set(limit "${CMAKE_MATCH_2}")
  endif()
  set(${out} "${limit}" PARENT_SCOPE)
endfunction()

# Sets <folder> to where <ccache> keeps the objects of the kind <kind>, and <limit> to the KiB that they may take;
# both to "" when ccache has one folder for every kind. <share> of <all> parts of the limit is that kind's. What
# <kind>, <share> and <all> are decides the layer above (cmake/options/compile/compiler-cache.cmake): this layer
# decides no option. For a configure that has its settings applied.
function(scfa_folder_of_compiled_objects folder limit ccache share all kind)
  set(${folder} "" PARENT_SCOPE)
  set(${limit} "" PARENT_SCOPE)
  scfa_limit_of_all_compiled_objects(whole "${ccache}")
  if(whole STREQUAL "")
    return()
  endif()
  scfa_cache_open(shared)
  if(shared STREQUAL "") # it cannot be used, which one line has told
    return()
  endif()
  string(TOLOWER "${kind}" kind)
  set(kib 0)
  if(whole GREATER 0)
    math(EXPR kib "${whole} * ${share} / ${all}")
    if(kib EQUAL 0) # which would be no limit
      set(kib 1)
    endif()
  endif()
  set(${folder} "${shared}/objects/${kind}" PARENT_SCOPE)
  set(${limit} ${kib} PARENT_SCOPE)
endfunction()

# Sets <out> to the folders of all kinds that were built on this computer.
function(scfa_folders_of_compiled_objects out)
  set(${out} "" PARENT_SCOPE)
  scfa_cache_dir(shared)
  if(shared STREQUAL "")
    return()
  endif()
  scfa_cache_state(state "${shared}")
  if(NOT state STREQUAL "cache") # SCFA_CACHE_DIR can name any folder of the user's
    return()
  endif()
  scfa_glob_pattern(pattern "${shared}")
  file(GLOB folders LIST_DIRECTORIES ON "${pattern}/objects/*/*/*")
  list(FILTER folders EXCLUDE REGEX "/\\.[^/]*$") # the Finder's
  set(${out} "${folders}" PARENT_SCOPE)
endfunction()
