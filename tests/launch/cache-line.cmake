include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The one short line of a build's cache use: small stats_log files are fed to scfa_cache_account, and <out>_LINE is
# expected word for word: all reused, one compiled, one past the cache, nothing done, no cache at all. It writes only into
# WORK, a folder of its own:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/cache-line.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/record/caches.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

# scfa_cache_account tells the time saved with _scfa_time (cmake/base/record/times.cmake); here the line is of it.
function(_scfa_time out ms)
  set(${out} "${ms} ms" PARENT_SCOPE)
endfunction()
# Deleting the counted log is the record's own mark's business (tests/launch/marks.cmake stubs the same seam).
function(scfa_delete_made kept folder path)
  set(${kept} "" PARENT_SCOPE)
endfunction()
# Whether COMPILED came through ccache, as the case says it: ON, or OFF for a folder without the cache.
set(COMPILED ON)
function(_scfa_uses_ccache out folder)
  set(${out} ${COMPILED} PARENT_SCOPE)
endfunction()

if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-cache-line.cmake"))
  scfa_fault(file-stays FOUND "WORK is \"${WORK}\", with files that this script has not made"
    NEEDED "a folder that is not there yet, or one of an earlier run" NEXT "Name another folder with -DWORK")
endif()
file(REMOVE_RECURSE "${WORK}")
scfa_write("${WORK}/made-by-cache-line.cmake" CONTENT "" WHY "the next run knows that it may delete this folder")

# Stops when <case> gave <got> and not <want>; else says the line it got.
function(check case got want)
  if(NOT got STREQUAL want)
    scfa_fault(cache-used FOUND "${case}: the line is `${got}`"
      NEEDED "the line `${want}`" NEXT "Read scfa_cache_account in cmake/base/record/caches.cmake")
  endif()
  message("${case}: ${got}")
endfunction()

# Makes the record and build folders of <case> under WORK. <log> is the stats_log line by line, <made> what this
# folder made into the cache in an earlier build; either \"\" when there is none.
function(fixture case log made)
  set(record "${WORK}/${case}/record")
  set(build "${WORK}/${case}/build")
  file(MAKE_DIRECTORY "${record}" "${build}")
  if(NOT log STREQUAL "")
    scfa_write("${record}/ccache.log" CONTENT "${log}" WHY "a small stats_log for the case")
  endif()
  if(NOT made STREQUAL "")
    scfa_write("${record}/made.txt" CONTENT "${made}" WHY "what this folder made before")
  endif()
  set(record "${record}" PARENT_SCOPE)
  set(build "${build}" PARENT_SCOPE)
endfunction()

# ---- All reused ----
fixture(reused "# one.cpp\ndirect_cache_hit\n# two.cpp\npreprocessed_cache_hit\nlocal_storage_read_hit\n" "")
set(COMPILED ON)
scfa_cache_account(page LOG "${record}/ccache.log" MADE "${record}/made.txt" FROM "${build}"
  TOOK "7 ${build}/one.cpp" "9 ${build}/two.cpp")
check("all reused" "${page_LINE}" "Cache: 2 of 2 files reused, 0 compiled")

# ---- One compiled ----
fixture(compiled "# one.cpp\ndirect_cache_hit\n# two.cpp\ncache_miss\nlocal_storage_write\n" "")
scfa_cache_account(page LOG "${record}/ccache.log" MADE "${record}/made.txt" FROM "${build}"
  TOOK "7 ${build}/one.cpp" "9 ${build}/two.cpp")
check("one compiled" "${page_LINE}" "Cache: 1 of 2 files reused, 1 compiled")

# ---- One past the cache ----
fixture(past "# one.cpp\ndirect_cache_hit\n# two.cpp\nrecache\n" "")
scfa_cache_account(page LOG "${record}/ccache.log" MADE "${record}/made.txt" FROM "${build}"
  TOOK "7 ${build}/one.cpp" "9 ${build}/two.cpp")
check("one past the cache" "${page_LINE}" "Cache: 1 of 2 files reused, 0 compiled, 1 past the cache (recache)")

# ---- Nothing done ----
fixture(idle "" "")
scfa_cache_account(page LOG "${record}/ccache.log" MADE "${record}/made.txt" FROM "${build}")
check("nothing done" "${page_LINE}" "")

# ---- No cache at all ----
fixture(off "" "")
set(COMPILED OFF)
scfa_cache_account(page LOG "${record}/ccache.log" MADE "${record}/made.txt" FROM "${build}"
  TOOK "7 ${build}/one.cpp" "9 ${build}/two.cpp")
check("no cache at all" "${page_LINE}" "Cache: ccache was not used, 2 compiled")
set(COMPILED ON)
