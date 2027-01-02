# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# A changed, added, renamed or removed file of data/scfa reaches the folder beside the built game, also when nothing else
# has changed: with the real Ninja and the functions of cmake/assets/engine-data/copy-beside-program.cmake. ctest runs it as `data_folder`:
#
#   cmake -DBUILD=<a configured build folder> -DWORK=<a folder of its own> -P tests/launch/data-folder.cmake
#
# It builds a few times and writes some kB, all of them into WORK. Nothing is compiled.
# https://github.com/Draiget/scfa-re/issues/1205
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
load_cache("${BUILD}" READ_WITH_PREFIX THE_ CMAKE_MAKE_PROGRAM)
cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "a folder that an earlier run kept would count for this one")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the test can be written to")
endif()
set(MADE "${WORK}/build")
set(DATA "${WORK}/data/scfa")

# `game` stands for the program: it is made once, and no Lua file is an input of it. `packed` stands for the archive inside
# the Windows program, which takes the same list.
scfa_write("${WORK}/CMakeLists.txt" WHY "the small project that copies the data beside the program"
  CONTENT "cmake_minimum_required(VERSION ${CMAKE_VERSION})\nproject(DataFolder LANGUAGES NONE)\n"
  "include(\"${SOURCE}/cmake/assets/engine-data/copy-beside-program.cmake\")\n" [[
add_custom_command(OUTPUT game.bin COMMAND "${CMAKE_COMMAND}" -E touch game.bin)
add_custom_target(game ALL DEPENDS game.bin)
scfa_copy_engine_data_beside(game "${PROJECT_BINARY_DIR}")
scfa_files_and_their_names(inputs "${PROJECT_SOURCE_DIR}/data/scfa")
add_custom_command(OUTPUT packed.txt COMMAND "${CMAKE_COMMAND}" -E echo x >> packed.txt DEPENDS ${inputs})
add_custom_target(packed ALL DEPENDS packed.txt)
]])
scfa_write("${DATA}/lua/one.lua" CONTENT "one\n" WHY "a data file that reaches the folder beside the program")
scfa_write("${DATA}/lua/ui/two.lua" CONTENT "two\n" WHY "a data file that reaches the folder beside the program")
scfa_write("${DATA}/effects/three.fx" CONTENT "three\n" WHY "a data file that reaches the folder beside the program")

set(times 0)
function(build what)
  scfa_ask(text WHY "whether the small build stands"
    EACH_END_BECAUSE "a build that does not stand is told below with its words"
    COMMAND "${CMAKE_COMMAND}" --build "${MADE}" ERROR_VARIABLE build_error)
  set(status "${text_END}")
  set(text "${text}${build_error}")
  if(NOT status EQUAL 0)
    scfa_fault(program-end FOUND "${what}: the build ended with ${status}:\n${text}"
      NEEDED "the small build standing"
      NEXT "Cure what the build says")
  endif()
  # Both folders hold the same files with the same text.
  foreach(side wanted there)
    set(folder "${DATA}")
    if(side STREQUAL "there")
      set(folder "${MADE}/scfa")
    endif()
    file(GLOB_RECURSE files RELATIVE "${folder}" "${folder}/*")
    set(${side} "")
    foreach(file IN LISTS files)
      file(SHA256 "${folder}/${file}" digest)
      string(APPEND ${side} "  ${file} ${digest}\n")
    endforeach()
  endforeach()
  if(NOT there STREQUAL wanted)
    scfa_fault(test-inputs FOUND "${what}: beside the program stand\n${there}and not\n${wanted}"
      NEEDED "the same data files beside the program as in the folder of the test"
      NEXT "Look at which file differs, and at the copy step that brings it")
  endif()
  math(EXPR times "${times} + 1")
  file(STRINGS "${MADE}/packed.txt" packed)
  list(LENGTH packed packed)
  if(NOT packed EQUAL times)
    scfa_fault(test-inputs FOUND "${what}: the archive inside the program was made ${packed} times and not ${times}"
      NEEDED "the archive made once for each changed data file"
      NEXT "Look at what the build took for a change of the data")
  endif()
  set(times "${times}" PARENT_SCOPE)
endfunction()

scfa_run(WHY "configure the small project of the data-folder case"
  COMMAND "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${THE_CMAKE_MAKE_PROGRAM}" -S "${WORK}"
  -B "${MADE}" OUTPUT_QUIET)
build("the first build")
scfa_write("${DATA}/lua/one.lua" CONTENT "another one\n" WHY "a data file that was edited")
build("a file was edited")
scfa_delete("${DATA}/effects/three.fx" IN "${WORK}" WHY "a file of the data was deleted")
build("a file was deleted")
file(RENAME "${DATA}/lua/ui/two.lua" "${DATA}/lua/ui/renamed.lua")
build("a file was renamed")
# It keeps its old time, as one from an archive or of another folder does.
file(COPY "${SOURCE}/LICENSE" DESTINATION "${DATA}/lua")
build("an older file was added")

scfa_delete("${MADE}/scfa" IN "${WORK}" WHY "the copy beside the program has to be made anew")
math(EXPR times "${times} - 1") # no file of the project was changed, so the archive is not made again
build("the copy was deleted")

scfa_ask(text WHY "whether a build without a change does no work" ENDS 0
  COMMAND "${CMAKE_COMMAND}" --build "${MADE}")
if(NOT text MATCHES "no work to do")
  scfa_fault(test-inputs FOUND "nothing was changed, and yet the build did something:\n${text}"
    NEEDED "a build that does no work without a change"
    NEXT "Look at what the build did without a changed data file")
endif()
