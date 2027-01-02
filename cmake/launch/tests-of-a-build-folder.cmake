include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which tests a build folder has, and the program of each.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/delete.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/long-lists.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

# Sets <out> to "<test>;<its program>;..." by the files that ctest reads in <folder> and in the folders that they name.
function(_scfa_programs_of_tests out folder)
  set(starter "[/\\\\]scfa_test_end([.]exe)?")
  set(all "")
  if(EXISTS "${folder}/CTestTestfile.cmake")
    file(STRINGS "${folder}/CTestTestfile.cmake" lines ENCODING UTF-8 REGEX "^(add_test|subdirs)\\(")
    foreach(line IN LISTS lines)
      string(REGEX REPLACE "\"[^\"]*${starter}\" +" "" line "${line}")
      if(line MATCHES "^add_test\\((\\[=*\\[|\")?([^]\" ]+)(\\]=*\\]|\")? +\"([^\"]+)\"") # [=[name]=], "name" or name
        list(APPEND all "${CMAKE_MATCH_2}" "${CMAKE_MATCH_4}")
      elseif(line MATCHES "^subdirs\\(\"?([^\")]+)")
        cmake_path(ABSOLUTE_PATH CMAKE_MATCH_1 BASE_DIRECTORY "${folder}" OUTPUT_VARIABLE below)
        _scfa_programs_of_tests(more "${below}")
        list(APPEND all ${more})
      endif()
    endforeach()
  endif()
  set(${out} "${all}" PARENT_SCOPE)
endfunction()

# Sets <names> to the tests in the build folder <folder> and <programs> to the program of each, which is no file when it
# is not built.
function(scfa_tests folder names programs)
  set(starter "[/\\\\]scfa_test_end([.]exe)?")
  cmake_path(GET CMAKE_COMMAND PARENT_PATH bin)
  cmake_path(ABSOLUTE_PATH folder BASE_DIRECTORY "${SCFA_ROOT}")
  scfa_ask(json WHY "which tests this build has" ENDS 0
    COMMAND "${bin}/ctest" --test-dir "${folder}" --show-only=json-v1)
  string(JSON tests ERROR_VARIABLE missing GET "${json}" tests)
  string(JSON count ERROR_VARIABLE missing LENGTH "${tests}")
  set(_names "")
  set(_programs "")
  if(count GREATER 0)
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
      string(JSON test GET "${tests}" ${index})
      string(JSON name GET "${test}" name)
      string(JSON program ERROR_VARIABLE missing GET "${test}" command 0)
      if(program MATCHES "${starter}$")
        string(JSON program ERROR_VARIABLE missing GET "${test}" command 1)
      endif()
      if(missing) # it is not built, and ctest leaves its name out
        if(NOT DEFINED unbuilt)
          _scfa_programs_of_tests(unbuilt "${folder}")
        endif()
        set(program "")
        list(FIND unbuilt "${name}" at)
        if(at GREATER_EQUAL 0)
          math(EXPR at "${at} + 1")
          list(GET unbuilt ${at} program)
        endif()
      endif()
      list(APPEND _names "${name}")
      list(APPEND _programs "${program}")
    endforeach()
  endif()
  set(${names} "${_names}" PARENT_SCOPE)
  set(${programs} "${_programs}" PARENT_SCOPE)
endfunction()

# Removes the test programs in the build folder <folder> that need the other arguments, files that did not build. An
# earlier build made them: their tests would pass for code that is no longer there.
function(scfa_remove_outdated_tests folder)
  # Ninja knows what is made of a file; from there on upwards.
  set(outdated ${ARGN})
  set(files ${ARGN})
  while(files)
    scfa_take_part(some files)
    scfa_ask(graph WHY "what Ninja makes of these files" ENDS 0
      COMMAND "${CMAKE_COMMAND}" --build "${SCFA_ROOT}/${folder}" -- -t query ${some})
    string(REGEX REPLACE "\n  input:[^\n]*(\n    [^\n]*)*" "" graph "\n${graph}")
    string(REGEX MATCHALL "\n    [^\n]+" lines "${graph}")
    foreach(line IN LISTS lines)
      string(STRIP "${line}" file)
      if(NOT file IN_LIST outdated)
        list(APPEND outdated "${file}")
        list(APPEND files "${file}")
      endif()
    endforeach()
  endwhile()

  scfa_full_build_folder("${folder}" top)
  scfa_tests("${folder}" names programs)
  foreach(program IN LISTS programs)
    string(REPLACE "${top}/" "" file "${program}")
    if(file IN_LIST outdated AND EXISTS "${program}")
      scfa_delete_made(kept "${top}" "${program}")
      if(kept)
        scfa_fault(outdated-test FOUND "${kept}" NEEDED "that no test program of older code stays"
          NEXT "End what holds the file, then run the same command again")
      endif()
    endif()
  endforeach()
endfunction()
