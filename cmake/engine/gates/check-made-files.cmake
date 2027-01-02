# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Ninja looks through what the compiler read for the targets in a build folder: a file that the build makes, and that its reader
# does not name, is compiled against an old one, or before it is there (row made-files-are-inputs in
# cmake/settings/build-and-test.cmake). Ninja knows that only of what it has compiled, and looks at the default targets when
# nobody names some, to which the tests do not belong. So the targets have a name here, and one that is not compiled is a fault.
#
#   cmake -DFOLDER=<build folder> "-DTARGETS=<target>;..." -P cmake/engine/gates/check-made-files.cmake
#   cmake -DFOLDER=<build folder> -DPRESET=<build preset>  -P cmake/engine/gates/check-made-files.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
# Guard: BuildRules.AMadeFileHasItsReaderAndAScriptItsPart in tests/launch/BuildRules.cpp
include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

if(DEFINED PRESET)
  file(READ "${CMAKE_CURRENT_LIST_DIR}/../../../CMakePresets.json" text)
  string(JSON presets ARRAY_SPLIT "${text}" buildPresets)
  foreach(preset IN LISTS presets)
    string(JSON name GET "${preset}" name)
    if(name STREQUAL PRESET)
      string(JSON TARGETS ARRAY_SPLIT "${preset}" targets)
      list(TRANSFORM TARGETS REPLACE "\"" "")
    endif()
  endforeach()
endif()
if("${TARGETS}" STREQUAL "")
  scfa_fault(made-files FOUND "no target to look at" NEEDED "TARGETS, or a PRESET of CMakePresets.json that names some"
    NEXT "Name what this build has made: without a name Ninja leaves the tests out")
endif()
if(NOT DEFINED NINJA)
  file(STRINGS "${FOLDER}/CMakeCache.txt" NINJA REGEX "^CMAKE_MAKE_PROGRAM:")
  string(REGEX REPLACE "^[^=]*=" "" NINJA "${NINJA}")
endif()
scfa_ask(plan WHY "whether these targets are compiled" ENDS 0 COMMAND "${NINJA}" -C "${FOLDER}" -n ${TARGETS})
string(REGEX MATCH "\\] Building [A-Z]+ object ([^\n]+)" missing "${plan}")
if(missing)
  scfa_fault(made-files FOUND "${CMAKE_MATCH_1} is not compiled as the build has it now, so nobody knows what it reads"
    NEEDED "a finished build of ${TARGETS}" NEXT "Build them, then ask again")
endif()
scfa_ask(said WHY "what the compiler read, against what the build makes" ENDS 0 1
  COMMAND "${NINJA}" -C "${FOLDER}" -t missingdeps ${TARGETS})
if(NOT said_END EQUAL 0)
  scfa_fault(made-files FOUND "a file of this build is read by a step that does not name it.\n${said}"
    NEEDED "each made file among the inputs of its reader" NEXT "Name it in the DEPENDS of that step, or add_dependencies the target that makes it")
elseif(NOT said MATCHES "Processed [1-9]")
  scfa_fault(made-files FOUND "Ninja looked at nothing: ${said}" NEEDED "a look at each file that was compiled"
    NEXT "Correct the targets, or what this script reads of Ninja's answer")
endif()
message("${said}")
