include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether a build used its cache of compiled code, for each source. A compiler that goes past the cache makes the right
# object, only slowly, and all tests pass, so only the counters of ccache tell.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/record/caches.cmake")

function(scfa_uncached reason)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "SOURCE;BECAUSE" "")
  set_property(GLOBAL APPEND PROPERTY SCFA_UNCACHED "${reason} ${it_SOURCE}")
endfunction()
include("${CMAKE_CURRENT_LIST_DIR}/../settings/uncached.cmake")

# Stops when none of the <misses> objects of the build <name> came from the entry that master kept, though both were made <with>
# the same: `cmake/`, compiler and computer. The libraries in such a build have not changed, so theirs at least have to be found.
# <before> is what the entry says of itself, "" for one that says nothing. With another one of them no object has to fit.
function(scfa_judge_cache_reuse name hits misses with before)
  if(hits EQUAL 0 AND with STREQUAL before)
    scfa_fault(cache-used FOUND "${name} compiled all ${misses} objects anew, and master has kept them with the same compiler and rows"
      NEEDED "the objects of all that has not changed taken from the cache"
      NEXT "Look with CCACHE_DEBUG=1 what differs between the two compiles of one file: a folder, a time, a variable")
  endif()
endfunction()

# Sets <hits> to how many objects came from the cache and <misses> to how many were compiled for it. <statistics> is what
# `ccache --print-stats` says after the build <name>, and <record>... the folders that its build folders keep their record in.
# It stops at a build that compiled nothing through the cache, at an object that was not kept, and at each compile that went
# past the cache and has no row in cmake/settings/uncached.cmake.
function(scfa_judge_cache_use hits misses name statistics)
  foreach(counter IN ITEMS direct_cache_hit preprocessed_cache_hit cache_miss local_storage_write)
    if(NOT statistics MATCHES "(^|\n)${counter}\t([0-9]+)")
      scfa_fault(cache-used FOUND "ccache --print-stats does not say ${counter}" NEEDED "the counters of a build"
        NEXT "Look what the pinned ccache calls it now, and write that name in cmake/cache/judge-use.cmake")
    endif()
    set(${counter} "${CMAKE_MATCH_2}")
  endforeach()

  # ---- What went past the cache: how often by ccache's sums, and which source by the record of each build folder ----
  set(reasons "")
  set(told "")
  string(REGEX MATCHALL "[a-z_]+\t[1-9][0-9]*" counters "${statistics}")
  foreach(counter IN LISTS counters)
    string(REGEX MATCH "^([a-z_]+)\t([0-9]+)$" _ "${counter}")
    set(reason "${CMAKE_MATCH_1}")
    set(times ${CMAKE_MATCH_2})
    scfa_cache_refuses(refused ${reason})
    if(refused)
      list(APPEND reasons ${reason})
      list(APPEND told "${reason} ${times}")
      set(counted_${reason} ${times})
      set(seen_${reason} 0)
    endif()
  endforeach()
  list(JOIN told ", " told)
  if(told STREQUAL "")
    set(told "nothing")
  endif()
  get_property(rows GLOBAL PROPERTY SCFA_UNCACHED)
  set(past "")
  foreach(record IN LISTS ARGN)
    scfa_cache_refused(calls "${record}")
    cmake_path(SET checkout NORMALIZE "${record}/../../../")
    foreach(call IN LISTS calls)
      string(REGEX MATCH "^([0-9]+) ([a-z_]+) (.*)$" _ "${call}")
      set(times ${CMAKE_MATCH_1})
      set(reason ${CMAKE_MATCH_2})
      set(source "${CMAKE_MATCH_3}")
      if(DEFINED seen_${reason})
        math(EXPR seen_${reason} "${seen_${reason}} + ${times}")
      endif()
      set(known OFF)
      foreach(row IN LISTS rows)
        string(REGEX MATCH "^([a-z_]+) (.+)$" _ "${row}")
        if(reason STREQUAL CMAKE_MATCH_1 AND source MATCHES "${CMAKE_MATCH_2}")
          set(known ON)
        endif()
      endforeach()
      if(NOT known)
        string(REPLACE "${checkout}" "" source "${source}")
        list(APPEND past "${source}: ${reason}")
      endif()
    endforeach()
  endforeach()
  foreach(reason IN LISTS reasons)
    if(NOT seen_${reason} EQUAL counted_${reason})
      list(APPEND past "${reason}: ccache counted ${counted_${reason}}, the records of the build folders have ${seen_${reason}}")
    endif()
  endforeach()
  if(NOT past STREQUAL "")
    list(LENGTH past count)
    list(SUBLIST past 0 10 past)
    list(JOIN past "\n    " past)
    scfa_fault(cache-used FOUND "${name} compiled past its cache in ${count} ways. ccache counted ${told}\n    ${past}"
      NEEDED "each object taken from the cache or kept in it, or a row with the reason in cmake/settings/uncached.cmake"
      NEXT "Look in ccache's manual what the counter means, and cure what makes ccache refuse this compile")
  endif()

  # ---- And what used it ----
  math(EXPR taken "${direct_cache_hit} + ${preprocessed_cache_hit}")
  if(taken EQUAL 0 AND cache_miss EQUAL 0)
    scfa_fault(cache-used FOUND "${name} compiled, and nothing came from its cache or went into it"
      NEEDED "each object taken from the cache or kept in it"
      NEXT "Look what the configure says of ccache, then how a compile starts: cmake/options/compile")
  endif()
  if(local_storage_write LESS cache_miss)
    scfa_fault(cache-used FOUND "${name} compiled ${cache_miss} objects for its cache, and ${local_storage_write} went into it"
      NEEDED "each object taken from the cache or kept in it" NEXT "Look whether ccache may write there: ccache --show-stats -v")
  endif()
  set(${hits} ${taken} PARENT_SCOPE)
  set(${misses} ${cache_miss} PARENT_SCOPE)
endfunction()
