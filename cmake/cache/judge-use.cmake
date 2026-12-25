include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether a build used its cache of compiled code. One whose compiler goes past the cache is right and slow, and all its
# tests pass, so only the counters of ccache tell.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <hits> to how many objects came from the cache and <misses> to how many were compiled for it, by <statistics>, what
# `ccache --print-stats` says after the build <name>, which compiles in any case. A build that got nothing from the cache
# and kept nothing in it stops, whoever called it.
function(scfa_judge_cache_use hits misses name statistics)
  foreach(counter IN ITEMS direct_cache_hit preprocessed_cache_hit cache_miss local_storage_write)
    if(NOT statistics MATCHES "(^|\n)${counter}\t([0-9]+)")
      scfa_fault(cache-used FOUND "ccache --print-stats does not say ${counter}" NEEDED "the counters of a build"
        NEXT "Look what the pinned ccache calls it now, and write that name in cmake/cache/judge-use.cmake")
    endif()
    set(${counter} "${CMAKE_MATCH_2}")
  endforeach()
  math(EXPR taken "${direct_cache_hit} + ${preprocessed_cache_hit}")
  if(taken EQUAL 0 AND (cache_miss EQUAL 0 OR local_storage_write EQUAL 0))
    # What it did instead has a counter of its own: called_for_link, bad_compiler_arguments, internal_error, disabled...
    string(REGEX MATCHALL "[a-z_]+\t[1-9][0-9]*" others "${statistics}")
    list(FILTER others EXCLUDE REGEX "^(stats_|max_|cache_size_)")
    list(JOIN others ", " others)
    string(REPLACE "\t" " " others "${others}")
    if(others STREQUAL "")
      set(others "not one call")
    endif()
    scfa_fault(cache-used FOUND "${name} compiled, and nothing came from its cache or went into it. ccache counted: ${others}"
      NEEDED "each object taken from the cache or kept in it"
      NEXT "Look what the configure says of ccache, then how a compile starts: cmake/options/compile")
  endif()
  set(${hits} ${taken} PARENT_SCOPE)
  set(${misses} ${cache_miss} PARENT_SCOPE)
endfunction()
