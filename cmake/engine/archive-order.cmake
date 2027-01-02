# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1066
#
# Refuses an archive of the engine that has not the objects of the shipped program in their order. The order decides which
# static object is made first, so a test would try another engine than the one that plays.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
#
#   cmake -DAR=<ar or llvm-ar; not llvm-lib, whose list hides the order> -DARCHIVE=<file> -DOBJECTS=<file with a line for each object> -DTHIN=<whether the archive has to be thin> -P archive-order.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

scfa_ask(there WHY "the objects of the archive, in their order" ENDS 0 COMMAND "${AR}" t "${ARCHIVE}")
string(REGEX MATCHALL "[^\r\n]+" there "${there}")
file(STRINGS "${OBJECTS}" wanted)
foreach(names IN ITEMS there wanted)
  set(${names}_names "")
  set(${names}_paths "")
  foreach(each IN LISTS ${names})
    string(REPLACE "\\" "/" path "${each}")
    cmake_path(NORMAL_PATH path) # CMake's list has engine.dir/./src/a.cpp.obj, and the archiver tells it without the dot
    string(REGEX REPLACE "^.*/" "" each "${path}")
    if(each MATCHES "\\.(o|obj)$")
      list(APPEND ${names}_names "${each}")
      list(APPEND ${names}_paths "/${path}")
    endif()
  endforeach()
endforeach()
list(LENGTH wanted_names count)
list(LENGTH there_names stored)
if(count EQUAL 0 OR NOT stored EQUAL count)
  scfa_fault(engine-order FOUND "the archive ${ARCHIVE} has ${stored} objects, the engine ${count}" NEEDED "each object of the engine, once"
    NEXT "Build it again; when it stays, look at what cmake/engine/archive.cmake links")
endif()
if(NOT there_names STREQUAL wanted_names)
  set(at 0)
  foreach(pair IN ZIP_LISTS wanted_names there_names)
    if(NOT pair_0 STREQUAL pair_1)
      set(there "${pair_1}")
      set(needed "${pair_0}")
      break()
    endif()
    math(EXPR at "${at} + 1")
  endforeach()
  scfa_fault(engine-order FOUND "from object ${at} on, the archive ${ARCHIVE} has ${there} where the engine has ${needed}"
    NEEDED "the order of the shipped program" NEXT "Look at how cmake/engine/archive.cmake hands the objects to the archiver")
endif()
if(THIN)
  file(READ "${ARCHIVE}" kind LIMIT 7)
  if(NOT "${kind}" MATCHES "^!<thin>") # file(READ) adds the end of the line
    scfa_fault(engine-thin FOUND "the archive ${ARCHIVE} holds a copy of each object" NEEDED "a thin archive, which names them"
      NEXT "Look at STATIC_LIBRARY_OPTIONS in cmake/engine/archive.cmake")
  endif()
  # Objects of one name lie in different folders, and only a thin archive tells them: one path has to end with the other.
  foreach(pair IN ZIP_LISTS wanted_paths there_paths)
    string(LENGTH "${pair_0}" needed)
    string(LENGTH "${pair_1}" given)
    if(needed GREATER given)
      string(FIND "${pair_0}" "${pair_1}" at REVERSE)
      math(EXPR end "${needed} - ${given}")
    else()
      string(FIND "${pair_1}" "${pair_0}" at REVERSE)
      math(EXPR end "${given} - ${needed}")
    endif()
    if(NOT at EQUAL end)
      scfa_fault(engine-order FOUND "the archive ${ARCHIVE} has ${pair_1} where the engine has ${pair_0}"
        NEEDED "the order of the shipped program" NEXT "Look at how cmake/engine/archive.cmake hands the objects to the archiver")
    endif()
  endforeach()
endif()
