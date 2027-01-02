include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# ccache reads a source before the compiler does. When somebody saves it between the two, the object of the new text lies in
# the cache under the name of the old text, and every later build of the old text takes it. ccache sees only a save that
# comes a tenth of a second after its start or later, and has no setting for the others. So when a file of the checkout was
# saved while a build compiled, the cache forgets all that was made for it since that build began.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
# What it does not see stands in docs/reference/SWITCHES.md, "A file that is saved during a compile".
# Guard: the test compiler_cache, tests/launch/header-saved-during-a-compile.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../files/delete.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

# Sets <out> to ON when <file> was written at <since>, in ms since 1970, or later. The clock of a file goes in steps of up to
# 10 ms, and some disks keep whole seconds only.
function(_scfa_written_since out file since)
  file(TIMESTAMP "${file}" written "%s%f" UTC)
  set(${out} OFF PARENT_SCOPE)
  if(written MATCHES "^([0-9]+)[0-9][0-9][0-9]$")
    set(ms "${CMAKE_MATCH_1}")
    set(step 10)
    if(written MATCHES "000000$")
      set(step 1000)
    endif()
    math(EXPR ms "${ms} + ${step}")
    if(NOT ms LESS since)
      set(${out} ON PARENT_SCOPE)
    endif()
  endif()
endfunction()

# Sets <out> to those of the files behind it that were written since <since>, and when <one> is ON to the first alone. <plan>
# is a file that CMake wrote before the build: to compare with it costs a hundredth of reading a time.
function(_scfa_written out one plan since)
  _scfa_written_since(planned "${plan}" ${since}) # somebody configured while the build went on
  set(found "")
  foreach(file IN LISTS ARGN)
    if(NOT planned AND EXISTS "${plan}" AND NOT "${file}" IS_NEWER_THAN "${plan}")
      continue()
    endif()
    _scfa_written_since(written "${file}" ${since})
    if(written)
      list(APPEND found "${file}")
      if(one)
        break()
      endif()
    endif()
  endforeach()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()

# Sets <out> to a file of <checkout> that was written since <since>, and to "" when there is none. What the builds themselves
# write does not count, nor what no compiler reads.
function(_scfa_saved_source out checkout plan since)
  scfa_glob_pattern(pattern "${checkout}")
  file(GLOB places LIST_DIRECTORIES ON "${pattern}/*")
  list(FILTER places EXCLUDE REGEX "/([.][^/]*|build|docs|tmp)$")
  set(saved "")
  foreach(place IN LISTS places)
    set(files "${place}")
    if(IS_DIRECTORY "${place}")
      scfa_glob_pattern(pattern "${place}")
      file(GLOB_RECURSE files "${pattern}/*")
    endif()
    list(FILTER files EXCLUDE REGEX "/android/([^/]+/)?build/|/[.](cxx|gradle|git)/|/[.][^/]*$|[.](cmake|lua|md)$")
    _scfa_written(saved ON "${plan}" ${since} ${files})
    if(saved)
      break()
    endif()
  endforeach()
  set(${out} "${saved}" PARENT_SCOPE)
endfunction()

# Sets <out> to the folder in which the ccache of a build keeps its objects, "" for a build that has none. <plan> is the
# build's build.ninja, whose compiles have ccache as their launcher.
function(_scfa_folder_of_objects out plan)
  set(${out} "" PARENT_SCOPE)
  file(STRINGS "${plan}" launchers REGEX "^  LAUNCHER = .* namespace=scfa-re " LIMIT_COUNT 1)
  if(NOT launchers)
    return()
  endif()
  string(REGEX REPLACE "^  LAUNCHER = " "" launcher "${launchers}")
  separate_arguments(words NATIVE_COMMAND "${launcher}")
  list(GET words 0 ccache)
  list(FILTER words INCLUDE REGEX "^cache_dir=")
  if(words)
    list(GET words 0 folder)
    string(REGEX REPLACE "^cache_dir=" "" folder "${folder}")
  else() # the one that its owner chose
    scfa_ask(folder WHY "the folder of the objects" ENDS 0 COMMAND "${ccache}" --get-config cache_dir)
  endif()
  set(${out} "${folder}" PARENT_SCOPE)
endfunction()

# Deletes what ccache got since <SINCE>, when a file of <CHECKOUT> was saved since then, and sets <out> to one line about it.
# LOG is what ccache wrote for each file of this build, FROM the build folder.
function(scfa_forget_mixed_objects out)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "LOG;FROM;CHECKOUT;SINCE" "")
  set(${out} "" PARENT_SCOPE)
  if(NOT EXISTS "${it_LOG}" OR "${it_SINCE}" STREQUAL "") # nothing was compiled through the cache, or nothing at all
    return()
  endif()
  file(STRINGS "${it_LOG}" made REGEX "^cache_miss$" LIMIT_COUNT 1)
  if(NOT made) # the cache got nothing new
    return()
  endif()
  set(plan "${it_FROM}/build.ninja")
  _scfa_saved_source(saved "${it_CHECKOUT}" "${plan}" ${it_SINCE})
  if(NOT saved)
    return()
  endif()
  _scfa_folder_of_objects(folder "${plan}")
  if(NOT folder)
    return()
  endif()
  scfa_glob_pattern(pattern "${folder}")
  file(GLOB_RECURSE results "${pattern}/[0-9a-f]/*")
  list(FILTER results INCLUDE REGEX "/[0-9a-f]/[0-9A-Za-z]*[0-9][0-9A-Za-z]*$") # its counters and locks have other names
  _scfa_written(results OFF "${plan}" ${it_SINCE} ${results})
  # ccache also sets the time of a result when a build takes it, and a folder that its owner chose may have the results of
  # other projects. The head of a result says when it was made and for whom:
  # https://github.com/ccache/ccache/blob/v4.14.4/src/ccache/core/cacheentry.cpp CacheEntry::Header::serialize
  # A head of another form proves nothing. Its result goes only from a folder of ours, and else the line below tells of it.
  math(EXPR since "${it_SINCE} / 1000")
  set(count 0)
  set(stays "")
  foreach(result IN LISTS results)
    file(READ "${result}" head LIMIT 64 HEX)
    if(head MATCHES "^ccac01........(................)")
      math(EXPR made "0x${CMAKE_MATCH_1}")
      if(made LESS since OR NOT head MATCHES "07736366612d7265") # the namespace scfa-re, behind its length
        continue()
      endif()
      scfa_made("${result}") # by this project, as its head says
    endif()
    scfa_delete_made(kept "${folder}" "${result}")
    if(kept)
      string(APPEND stays " ${kept}.")
    endif()
    math(EXPR count "${count} + 1")
  endforeach()
  set(text "${saved} was saved while this build compiled, so the compiler cache forgets the ${count} objects made meanwhile: one could be of the other text.")
  if(count EQUAL 0) # ccache has counted one: it lies under a name of another form
    set(stays " no object of this build was found in ${folder}.")
  endif()
  if(stays)
    string(APPEND text " Empty it with `scfa clean cache`, as one may still be there:${stays}")
  endif()
  message("${text}")
  set(${out} "- ${text}\n" PARENT_SCOPE)
endfunction()
