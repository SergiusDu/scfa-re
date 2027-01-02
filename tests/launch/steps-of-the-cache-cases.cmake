include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Included by tests/launch/compiler-cache.cmake: the steps that every case of the compiler cache uses:
# a wrong line, a run, a compile and an expectation.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")

# Says a wrong line. The count is of the whole run: a variable would end with the function that a case stands in.
function(wrong text)
  message("WRONG: ${text}")
  set_property(GLOBAL APPEND PROPERTY SCFA_WRONG_LINES one)
endfunction()

# Runs a program, which has to succeed, and sets <out> to what it prints.
function(run out)
  scfa_ask(said WHY "a step of the cache cases" ENDS 0 COMMAND ${ARGN} ERROR_VARIABLE _said)
  set(${out} "${said}\n" PARENT_SCOPE) # the lines are searched with their ends, and scfa_ask takes the last one off
endfunction()

# Compiles the sources of <checkout> anew with the options behind it. What became of each compile is read from the
# counters of ccache itself (--print-stats), never from a file of ours. <wanted> is hit when every compile of the
# build came from the cache, miss when each one was compiled and kept, one when that is one of them and the other came
# from the cache, and refused when ccache let it go past. With CONFIGURED the build folder stays as it is, options too.
# With OTHER_COMPILER the build in <checkout>/build/other is made by the other driver of the same LLVM (clang
# for clang++, clang++ for clang or clang-cl), in a folder of its own. MODE is the mode of the
# build, and with FOLDER_OF_ITS_KIND the counters are those of the folder that this kind of build has, which FOLDER_USED
# names. Sets OBJECT to the digest of the object
# of one.cpp, and CCACHE_USED to the ccache that the configure named.
function(compile what checkout wanted)
  set(build "${WORK}/${checkout}/build/one")
  if(OTHER_COMPILER)
    set(build "${WORK}/${checkout}/build/other")
    cmake_path(GET COMPILER PARENT_PATH _bin)
    cmake_path(GET COMPILER FILENAME _driver)
    cmake_path(REMOVE_EXTENSION _driver)
    if(_driver MATCHES "cl" AND NOT _driver MATCHES "clang[+]") # clang-cl
      set(_other "clang++")
    elseif(_driver MATCHES "[+][+]$" OR _driver STREQUAL "c++")
      set(_other "clang")
    else()
      set(_other "clang++")
    endif()
    set(tools "-DCMAKE_MAKE_PROGRAM=${THE_CMAKE_MAKE_PROGRAM}"
      "-DCMAKE_C_COMPILER=${_bin}/${_other}${EXE}" "-DCMAKE_CXX_COMPILER=${_bin}/${_other}${EXE}")
    load_cache("${BUILD}" READ_WITH_PREFIX OTHER_ SCFA_SYSTEM_LAYER_OF_THIS_BUILD)
    if(OTHER_SCFA_SYSTEM_LAYER_OF_THIS_BUILD)
      list(APPEND tools "-DCMAKE_SYSROOT=${OTHER_SCFA_SYSTEM_LAYER_OF_THIS_BUILD}")
    endif()
  else()
    scfa_parent_build_tools(tools "${BUILD}")
  endif()
  string(JOIN ";" _options ${ARGN})
  string(REPLACE ";" "\\;" _options "${_options}")
  if(CONFIGURED)
    set(text "Compiler cache: ${CCACHE_USED}\n")
  else()
    run(text "${CMAKE_COMMAND}" -G Ninja ${tools}
      "-DSCFA_MODE=${MODE}" -DCMAKE_BUILD_TYPE=Release -DSCFA_COMPILER_CACHE=ON "-DOPTIONS=${_options}" -S "${WORK}/${checkout}" -B "${build}")
  endif()
  if(NOT text MATCHES "Compiler cache: ([^\n]+ccache[^\n]*)")
    string(REGEX MATCH "No compiler cache[^\n]*" why "${text}")
    if(DEFINED ENV{SCFA_CCACHE_NEEDED})
      scfa_fault(cache-used FOUND "${why}" NEEDED "a compiler cache, as SCFA_CCACHE_NEEDED says"
        NEXT "Look at the output of the configure for the reason")
    endif()
    message("skipped: ${why}")
    scfa_delete("${WORK}" WHY "the cases need a compiler cache" IN "${WORK}/..")
    cmake_language(EXIT 0)
  endif()
  set(ccache "${CMAKE_MATCH_1}")
  set(CCACHE_USED "${ccache}" PARENT_SCOPE)
  # Without the lines of the probe of the configure, which the judge would read.
  scfa_delete("${build}/record" WHY "the judge reads only the compiles of the case" IN "${WORK}")
  file(MAKE_DIRECTORY "${build}/record")
  scfa_mark(not_marked "${build}/record") # the record of a measured build deletes in it what it has counted
  expect("${what}: the folder of the record is marked" "${not_marked}" STREQUAL "0")
  set(object "${build}/CMakeFiles/one.dir/src/one.cpp.${SUFFIX}")
  file(GLOB objects "${build}/CMakeFiles/one.dir/src/*.${SUFFIX}")
  foreach(_object IN LISTS objects)
    scfa_delete("${_object}" WHY "the compile below makes it anew" IN "${WORK}")
  endforeach()
  set(folder "")
  if(FOLDER_OF_ITS_KIND)
    string(TOLOWER "${MODE}" _kind)
    file(GLOB folder "$ENV{SCFA_CACHE_DIR}/objects/*/*/${_kind}")
  endif()
  set(FOLDER_USED "${folder}" PARENT_SCOPE)
  if(folder)
    list(PREPEND folder --dir)
  endif()
  run(text "${ccache}" ${folder} --zero-stats)
  run(build_text "${CMAKE_COMMAND}" --build "${build}")
  run(stats "${ccache}" ${folder} --print-stats)
  # Two sources: a hit is two, a miss is two kept, and one refused option makes the build refused for one of them.
  set(got nothing)
  if("\n${stats}" MATCHES "\ncompile_failed\t[1-9]")
    set(got "a compile that failed")
  elseif("\n${stats}" MATCHES "\nunsupported_(compiler_option|code_directive)\t[1-9]")
    set(got refused)
  elseif("\n${stats}" MATCHES "\nlocal_storage_write\t2\n")
    set(got miss)
  elseif("\n${stats}" MATCHES "\nlocal_storage_write\t1\n" AND "\n${stats}" MATCHES "\npreprocessed_cache_hit\t1\n")
    set(got one)
  elseif("\n${stats}" MATCHES "\npreprocessed_cache_hit\t2\n") # the settings row cache-reads-all forbids direct mode
    set(got hit)
  endif()
  file(GLOB left "${object}.*")
  list(REMOVE_ITEM left "${object}.d")
  if(left)
    wrong("${what}: the compile left ${left}")
  endif()
  if(got STREQUAL wanted)
    message("ok: ${what}: ${wanted}")
  else()
    string(REGEX REPLACE "[^\n]*\t0\n" "" stats "${stats}")
    wrong("${what}: ${wanted} expected, got ${got}\n${stats}\n${build_text}")
  endif()
  file(SHA256 "${object}" digest)
  set(OBJECT "${digest}" PARENT_SCOPE)
endfunction()

# Says whether <what> holds.
function(expect what)
  if(${ARGN})
    message("ok: ${what}")
  else()
    wrong("${what}")
  endif()
endfunction()
