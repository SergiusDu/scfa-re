include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# One row for each test program, read by every system. It says what breaks when it fails, or is refused.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
#
#   scfa_test(<name> SOURCES <file>... ENGINE none|<engine> BREAKS "<what a player or developer then has>"
#     [LABEL <label>] [PROGRAM <target>] [MAIN own|plain] [LIBRARIES <target>...] [INCLUDES <folder>...]
#     [DEFINES <name>=<value>...] [LINK_OPTIONS <option>...] [NEEDS <target or file>...] [BESIDE <file>...]
#     [ARGUMENTS <word>...] [ENVIRONMENT <name>=<operation>:<value>...]
#     [EACH_BUILD "<what it checks>"] [ALONE "<why it needs a process of its own>"] [PARTS <count>]
#     [FIRST "<what it waits for so long>"] [READS <path>...] [EACH_RUN "<what no file shows>"]
#     [LEAVES <case of GoogleTest>...]
#     [ONLY <word>... [BECAUSE "<why>"]]
#     [ON <word>... [<SOURCES, ENGINE, MAIN and each word above that takes several> ...] [BECAUSE "<why>"]]...)
#
# Paths begin in the checkout. The program is scfa_<name>_tests, or PROGRAM. ENGINE none compiles SOURCES with the
# engine's options and links nothing of it. What each engine is, scfa_engine_for_tests says for the build. MAIN own: the
# program has a `main` of its own, which starts GoogleTest; plain: one that does without it and counts its faults itself.
# Else it is GoogleTest's. NEEDS is built before it, BESIDE is copied next to it. EACH_BUILD
# is for the few that every build makes and runs. PARTS makes <name>_1 to <name>_<count> of it, side by side: test-parts.cmake.
# FIRST starts a test before the others: one that lasts long and starts last keeps the whole run waiting. What passed is left
# out until its program or a file that it reads changes. A path of the checkout in ARGUMENTS or ENVIRONMENT counts by itself;
# READS names what the test asks Checkout.h for, as scfa_test_reads takes them. EACH_RUN is for one that hangs
# on something else: a driver, a font, an address of the computer, another program. One that skipped a case runs again; such
# cases of a long test get one of their own: LEAVES them, scfa_test_cases takes them.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
#
# <word> is a system (windows, linux, macos, android; others for all but windows) or a part of the build that
# scfa_build_has names. A row with ONLY is there on any of its systems, when the build has all of its parts. ON adds its
# words to the row there. Naming a system asks for BECAUSE: whoever adds one sees whether the reason holds for it too.
#
#   scfa_test_again(<name> OF <name of the row> BREAKS "<...>" ARGUMENTS <word>... [LABEL <label>] [ENVIRONMENT ...]
#     [RUNS_ONLY_HERE] [EACH_RUN "<what no file shows>"])
#
# One more test of the program of a row. It fails when its words choose none: cmake/programs/test-programs.cmake. With
# RUNS_ONLY_HERE also when a case skips.
#
#   scfa_test_cases(<name> OF <name of the row> BREAKS "<...>" CASES <case>... <the other words of scfa_test_again>)
#                                                       cases that the row LEAVES; `left` is all of them: test-cases.cmake
#   scfa_test_file(<name of the row> FILE <file> [INCLUDES <folder>...] [DEFINES <name>=<value>...])
#                                                                            one file of it has these of its own
#   scfa_test_path(<name of the row> <word> <path>)   what scfa::tests::PathFromBuild("<word>") answers while it runs
#   scfa_test_module(<target> FOR "<what it stands for>" SOURCES <file>... [LIBRARIES <target>...] [DEFINES <name>...])
#                                                                            a library that a test loads
#   scfa_test_script(<name> PYTHON <file> BREAKS "<...>" [LABEL <label>] [READS <path>...])
#   scfa_test_script(<name> CMAKE <arguments> -P <file> BREAKS "<...>" [LABEL <label>] [READS <path>...] [NEEDS <input>...])
#                                                                            a script, where there is a Python
#   scfa_test_cmake(<name> COMMAND <arguments> -P <file> BREAKS "<...>" [LABEL <label>]
#                                                                            [READS <path>...] [NEEDS <input>...]) a CMake script, always
#   scfa_first_test(<name> BREAKS "<...>" BEFORE <folder>... COMMAND <program> <arg>...)
#
# One that every test of these folders needs: when it fails, none of them runs, also when only one was asked for.
#
# No DEFINES names the checkout, the build folder or a product: no build in another folder can take such an object from the
# compiler cache. A test asks tests/checkout/Checkout.h for the path while it runs. The fault folder-in-test holds that.
include("${CMAKE_CURRENT_LIST_DIR}/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/test-parts.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/test-beside.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/test-cases.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/test-folders.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/test-script.cmake")
define_property(TEST PROPERTY SCFA_BREAKS BRIEF_DOCS "What breaks when the test fails")
define_property(TEST PROPERTY SCFA_ALONE BRIEF_DOCS "Why the test has a program of its own")
define_property(TEST PROPERTY SCFA_READS BRIEF_DOCS "What of the checkout the test opens while it runs")
define_property(TEST PROPERTY SCFA_EACH_RUN BRIEF_DOCS "What the test hangs on that no file shows")
define_property(TARGET PROPERTY SCFA_TESTS BRIEF_DOCS "The row of a test program")

# Names the libraries <...> for the rows with ENGINE <engine>.
function(scfa_engine_for_tests engine)
  set_property(GLOBAL PROPERTY "SCFA_TESTS_ENGINE_${engine}" ${ARGN})
endfunction()

function(scfa_support_for_tests)
  set_property(GLOBAL PROPERTY SCFA_TEST_SUPPORT ${ARGN})
endfunction()

# Notes that the test <name> of this folder starts <program>. By what the program links, the test gets the label Engine
# (cmake/programs/test-programs.cmake). Each row says it by itself, only an add_test beside the rows calls it.
function(scfa_test_starts name program)
  set_property(GLOBAL APPEND PROPERTY SCFA_TESTS_START "${name}" "${program}" "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()

# Notes that the tests <names> of this folder open <...>, files and folders of the checkout, while they run: "." is all of it,
# and "!<path>" takes away what the words before it chose.
function(scfa_test_reads names)
  foreach(path IN LISTS ARGN)
    string(REGEX REPLACE "^!" "" path "${path}")
    if(NOT EXISTS "${PROJECT_SOURCE_DIR}/${path}")
      scfa_fault(mark-missing FOUND "the test ${names} reads ${path}, which is not in the checkout"
        NEEDED "a file or folder that is there" NEXT "Correct what stands behind READS")
    endif()
  endforeach()
  set_tests_properties(${names} PROPERTIES SCFA_READS "${ARGN}")
endfunction()

# Says whether this build has <part>: <there> is ON or OFF.
function(scfa_build_has part there)
  set(here no)
  if(there)
    set(here yes)
  endif()
  set_property(GLOBAL PROPERTY "SCFA_TESTS_PART_${part}" "${here}")
endfunction()

# Sets <out> to whether what has the words <...> is for this build, and <system> to whether one of them is a system.
function(_scfa_row_is_here out system name)
  set(this windows)
  if(SCFA_PLATFORM_ANDROID)
    set(this android others)
  elseif(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID)
    set(this linux others)
  elseif(SCFA_PLATFORM_MACOS)
    set(this macos others)
  endif()
  set(asked OFF)
  set(any OFF)
  set(parts ON)
  foreach(word IN LISTS ARGN)
    if(word MATCHES "^(windows|linux|macos|android|others)$")
      set(asked ON)
      if(word IN_LIST this)
        set(any ON)
      endif()
      continue()
    endif()
    get_property(there GLOBAL PROPERTY "SCFA_TESTS_PART_${word}")
    if("${there}" STREQUAL "")
      scfa_fault(mark-missing FOUND "the test ${name} asks for `${word}`, which is no system and no part of the build"
        NEEDED "a word that scfa_test knows" NEXT "Name the part with scfa_build_has before the table is read")
    elseif("${there}" STREQUAL "no")
      set(parts OFF)
    endif()
  endforeach()
  set(${system} ${asked} PARENT_SCOPE)
  set(${out} OFF PARENT_SCOPE)
  if(parts AND (any OR NOT asked))
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to each of <...>, a path in the checkout, as a full one.
function(_scfa_in_checkout out)
  set(paths "")
  foreach(path IN LISTS ARGN)
    cmake_path(ABSOLUTE_PATH path BASE_DIRECTORY "${PROJECT_SOURCE_DIR}" NORMALIZE)
    list(APPEND paths "${path}")
  endforeach()
  set(${out} "${paths}" PARENT_SCOPE)
endfunction()

# Runs <program> with <...> after each link of it, where this computer can: not one of Android, or of Windows on another
# system, without an emulator, which for Windows is Wine. The test itself says it where the program runs.
function(_scfa_run_with_each_build program comment)
  set(emulator "")
  if(DEFINED CMAKE_CROSSCOMPILING_EMULATOR)
    set(emulator ${CMAKE_CROSSCOMPILING_EMULATOR})
  elseif(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL CMAKE_SYSTEM_NAME)
    return()
  endif()
  add_custom_command(TARGET ${program} POST_BUILD COMMAND ${emulator} "$<TARGET_FILE:${program}>" ${ARGN}
    COMMENT "${comment}" VERBATIM)
endfunction()

function(scfa_test name)
  set(one PROGRAM MAIN ENGINE BREAKS LABEL EACH_BUILD ALONE PARTS FIRST EACH_RUN BECAUSE)
  set(many SOURCES LIBRARIES INCLUDES DEFINES NEEDS BESIDE ARGUMENTS ENVIRONMENT LINK_OPTIONS ONLY READS LEAVES)
  # ---- The words of the row, and behind each ON those for some systems ----
  set(last 0)
  set(words_0 "")
  math(EXPR end "${ARGC} - 1")
  foreach(index RANGE 1 ${end})
    if(ARGV${index} STREQUAL "ON")
      math(EXPR last "${last} + 1")
      set(words_${last} "")
    else()
      list(APPEND words_${last} "${ARGV${index}}")
    endif()
  endforeach()
  cmake_parse_arguments(it "" "${one}" "${many}" ${words_0})
  scfa_look_at_marks(scfa_test "${name}" it)
  scfa_value_of(unknown it_UNPARSED_ARGUMENTS)
  scfa_value_of(only it_ONLY)
  if(it_ENGINE STREQUAL "client" AND NOT "client" IN_LIST only)
    scfa_fault(mark-missing FOUND "scfa_test(${name} ... ENGINE client) lacks ONLY client"
      NEEDED "a client requirement in every test that links the client" NEXT "Add client to the ONLY clause")
  endif()
  _scfa_row_is_here(here asked "${name}" ${only})
  if(NOT unknown STREQUAL "" OR (asked AND NOT DEFINED it_BECAUSE))
    scfa_fault(mark-missing FOUND "scfa_test(${name} ...) names a system without a BECAUSE, or says: ${unknown}"
      NEEDED "the words of cmake/base/marks/test.cmake, and a reason for each system"
      NEXT "Say BECAUSE \"...\" behind it")
  endif()
  foreach(word IN LISTS many)
    scfa_value_of(all_${word} it_${word})
  endforeach()
  foreach(index RANGE ${last})
    if(index EQUAL 0)
      continue()
    endif()
    cmake_parse_arguments(on "" "${one}" "${many}" ${words_${index}})
    scfa_value_of(where on_UNPARSED_ARGUMENTS)
    if(DEFINED on_ENGINE AND on_ENGINE STREQUAL "client" AND NOT "client" IN_LIST only AND NOT "client" IN_LIST where)
      scfa_fault(mark-missing FOUND "scfa_test(${name} ... ON ... ENGINE client) lacks a client requirement"
        NEEDED "the client part when an ON clause selects its engine" NEXT "Add client to the ON or ONLY clause")
    endif()
    foreach(word IN ITEMS PROGRAM BREAKS LABEL EACH_BUILD ALONE PARTS FIRST EACH_RUN ONLY)
      if(DEFINED on_${word}) # it would be lost without a word, and the row be there where it must not
        scfa_fault(mark-missing FOUND "scfa_test(${name} ... ON ... ${word}) says ${word} behind ON, which does not read it"
          NEEDED "${word} for the whole row" NEXT "Write ${word} before the first ON")
      endif()
    endforeach()
    _scfa_row_is_here(there asked "${name}" ${where})
    if(where STREQUAL "" OR (asked AND NOT DEFINED on_BECAUSE))
      scfa_fault(mark-missing FOUND "scfa_test(${name} ...) has an ON without a system or part, or without a BECAUSE"
        NEEDED "where it holds, and why not everywhere" NEXT "Say ON <system> ... BECAUSE \"...\"")
    endif()
    if(NOT there)
      continue()
    endif()
    foreach(word IN LISTS many)
      scfa_value_of(more on_${word})
      list(APPEND all_${word} ${more})
    endforeach()
    foreach(word IN ITEMS ENGINE MAIN)
      if(DEFINED on_${word})
        set(it_${word} "${on_${word}}")
      endif()
    endforeach()
  endforeach()
  set_property(GLOBAL PROPERTY "SCFA_TESTS_ROW_${name}" "")
  if(NOT here)
    return()
  endif()
  get_property(engine GLOBAL PROPERTY "SCFA_TESTS_ENGINE_${it_ENGINE}")
  if("${engine}" STREQUAL "")
    scfa_fault(mark-missing FOUND "scfa_test(${name} ... ENGINE ${it_ENGINE}) names an engine that this build has not"
      NEEDED "ENGINE none, or one that scfa_engine_for_tests names" NEXT "Say ONLY <the part that has it>")
  endif()
  _scfa_no_folder_in("${name}" ${all_DEFINES})
  # ---- The program ----
  set(program scfa_${name}_tests)
  if(DEFINED it_PROGRAM)
    set(program "${it_PROGRAM}")
  endif()
  set(all EXCLUDE_FROM_ALL)
  if(DEFINED it_EACH_BUILD)
    set(all "")
  endif()
  set(main gtest_main)
  if(DEFINED it_MAIN)
    if(it_MAIN STREQUAL "own")
      set(main gtest)
    elseif(it_MAIN STREQUAL "plain")
      set(main "") # with GoogleTest linked it would be watched for an end that only GoogleTest tells: test-programs.cmake
    else()
      scfa_fault(mark-missing FOUND "scfa_test(${name} ... MAIN ${it_MAIN}) has a main of no known kind"
        NEEDED "MAIN own, MAIN plain, or no MAIN" NEXT "Say own when it calls InitGoogleTest, else plain")
    endif()
  endif()
  _scfa_in_checkout(sources ${all_SOURCES})
  _scfa_in_checkout(includes src ${all_INCLUDES})
  scfa_target(${program} KIND EXECUTABLE FOR "tells when this breaks: ${it_BREAKS}" SOURCES ${sources} ${all})
  target_include_directories(${program} PRIVATE ${includes})
  target_compile_definitions(${program} PRIVATE ${all_DEFINES})
  get_property(support GLOBAL PROPERTY SCFA_TEST_SUPPORT)
  target_link_libraries(${program} PRIVATE ${engine} ${all_LIBRARIES} ${support} ${main})
  target_link_options(${program} PRIVATE ${all_LINK_OPTIONS})
  set_target_properties(${program} PROPERTIES SCFA_TESTS "${name}")
  set_property(GLOBAL PROPERTY "SCFA_TESTS_ROW_${name}" "${program}")
  set(needs ${all_NEEDS})
  if(all_NEEDS)
    set(targets ${all_NEEDS})
    list(FILTER targets EXCLUDE REGEX "/") # a file that a step makes: Ninja stops when none makes it
    if(targets)
      add_dependencies(${program} ${targets}) # CMake stops when one of them is not there
    endif()
  endif()
  if(all_BESIDE)
    _scfa_in_checkout(files ${all_BESIDE})
    scfa_put_beside(there ${program} ${files})
    list(APPEND needs ${there})
  endif()
  if(needs)
    list(PREPEND needs BUILD_DEPENDS)
  endif()
  if(DEFINED it_EACH_BUILD)
    _scfa_run_with_each_build(${program} "${it_EACH_BUILD}" ${all_ARGUMENTS})
  endif()
  # ---- The test ----
  scfa_leave_cases(others ${name} ${all_LEAVES})
  list(APPEND all_ARGUMENTS ${others})
  set(tests ${name})
  if(DEFINED it_PARTS)
    scfa_add_test_in_parts(${name} ${it_PARTS} ${program} ${all_ARGUMENTS} ${needs})
    set(tests "")
    foreach(part RANGE 1 ${it_PARTS})
      list(APPEND tests "${name}_${part}")
    endforeach()
  else()
    add_test(NAME ${name} COMMAND ${program} ${all_ARGUMENTS} ${needs})
    scfa_test_starts(${name} ${program})
  endif()
  scfa_value_of(label it_LABEL)
  foreach(test IN LISTS tests)
    _scfa_mark_test(${test} "${it_BREAKS}" "${label}" "${all_ENVIRONMENT}")
  endforeach()
  if(NOT label STREQUAL "")
    set_target_properties(${program} PROPERTIES FOLDER "Tests/${label}")
  endif()
  if(DEFINED it_ALONE)
    set_tests_properties(${tests} PROPERTIES SCFA_ALONE "${it_ALONE}")
  endif()
  if(DEFINED it_EACH_RUN)
    set_tests_properties(${tests} PROPERTIES SCFA_EACH_RUN "${it_EACH_RUN}")
  endif()
  # The path of the checkout can hold signs of a regular expression: a control character stands for it.
  string(ASCII 1 root)
  string(REPLACE "${PROJECT_BINARY_DIR}" "" given "${all_ARGUMENTS};${all_ENVIRONMENT}") # NEEDS says what is built
  string(REPLACE "${PROJECT_SOURCE_DIR}" "${root}" given "${given}")
  string(REGEX MATCHALL "${root}[^\";,=]*" given "${given}")
  foreach(path IN LISTS given)
    string(REGEX REPLACE "^${root}/?" "" path "${path}")
    if(path STREQUAL "")
      set(path .)
    endif()
    list(APPEND all_READS "${path}")
  endforeach()
  if(all_READS)
    list(REMOVE_DUPLICATES all_READS)
    scfa_test_reads("${tests}" ${all_READS})
    set_property(GLOBAL PROPERTY "SCFA_TESTS_READS_${name}" "${all_READS}")
  endif()
  if(DEFINED it_FIRST)
    set_tests_properties(${tests} PROPERTIES COST 1000) # the parts of a test, long too, have 100
  endif()
endfunction()

# Gives the test <name> its marks.
function(_scfa_mark_test name breaks label environment)
  set_tests_properties(${name} PROPERTIES SCFA_BREAKS "${breaks}")
  if(NOT label STREQUAL "")
    set_tests_properties(${name} PROPERTIES LABELS "${label}")
  endif()
  if(NOT environment STREQUAL "")
    set_tests_properties(${name} PROPERTIES ENVIRONMENT_MODIFICATION "${environment}")
  endif()
endfunction()

# Sets <out> to the program of the row <name>. A name that no row has said is refused, "" is one of another build.
function(_scfa_program_of_test out name)
  get_property(known GLOBAL PROPERTY "SCFA_TESTS_ROW_${name}" SET)
  if(NOT known)
    scfa_fault(mark-missing FOUND "scfa_test_again(... OF ${name}): no row before it has this name"
      NEEDED "the name of a row" NEXT "Write it behind that row")
  endif()
  get_property(program GLOBAL PROPERTY "SCFA_TESTS_ROW_${name}")
  set(${out} "${program}" PARENT_SCOPE)
endfunction()


function(scfa_test_module name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "FOR" "SOURCES;LIBRARIES;DEFINES")
  _scfa_in_checkout(sources ${it_SOURCES})
  scfa_target(${name} KIND MODULE FOR "${it_FOR}" SOURCES ${sources} EXCLUDE_FROM_ALL)
  target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(${name} PRIVATE ${it_LIBRARIES})
  target_compile_definitions(${name} PRIVATE ${it_DEFINES})
endfunction()

function(scfa_first_test name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "BREAKS" "BEFORE;COMMAND")
  scfa_look_at_marks(scfa_first_test "${name}" it)
  add_test(NAME ${name} COMMAND ${it_COMMAND} WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    BUILD_DEPENDS "${CMAKE_CURRENT_FUNCTION_LIST_FILE}") # ctest leaves one out that names no file, and this runs each time
  set_tests_properties(${name} PROPERTIES FIXTURES_SETUP ${name} SCFA_BREAKS "${it_BREAKS}"
    SCFA_EACH_RUN "what the others need has to be there in this run")
  foreach(folder IN LISTS it_BEFORE)
    get_property(tests DIRECTORY "${folder}" PROPERTY TESTS)
    list(REMOVE_ITEM tests ${name})
    if(tests)
      set_property(TEST ${tests} DIRECTORY "${folder}" APPEND PROPERTY FIXTURES_REQUIRED ${name})
    endif()
  endforeach()
endfunction()
# Notes the object libraries whose users link the engine into a test.
function(scfa_test_engine_objects)
  set_property(GLOBAL APPEND PROPERTY SCFA_ENGINES ${ARGN})
endfunction()
