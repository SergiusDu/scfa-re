# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# scfa_tests: one target that builds every GoogleTest executable below a directory.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   scfa_add_tests_target(<directory>)
#
# A target counts as a test when it links gtest or gtest_main, so a new test needs no list
# entry here. Run them all with `ctest --test-dir <build> --output-on-failure`.

include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/../base/rows/test-parts.cmake")

function(_scfa_collect_gtest_targets directory out)
  set(found "")
  get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target IN LISTS targets)
    get_target_property(type ${target} TYPE)
    if(NOT type STREQUAL "EXECUTABLE")
      continue()
    endif()
    get_target_property(libraries ${target} LINK_LIBRARIES)
    if(libraries AND ("gtest" IN_LIST libraries OR "gtest_main" IN_LIST libraries))
      list(APPEND found ${target})
    endif()
  endforeach()
  get_property(children DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
  foreach(child IN LISTS children)
    _scfa_collect_gtest_targets("${child}" child_found)
    list(APPEND found ${child_found})
  endforeach()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()

# What the commands start ctest with: it names the tests that stand and where (tools/testwatch/TestWatch.cpp).
# cmake/launch/steps.cmake knows its place in the build folder.
function(_scfa_add_test_watch)
  scfa_target(scfa_test_watch KIND EXECUTABLE FOR "names the tests that stand, and leaves one that works alone"
    SOURCES "${PROJECT_SOURCE_DIR}/tools/testwatch/TestWatch.cpp" EXCLUDE_FROM_ALL)
  target_include_directories(scfa_test_watch PRIVATE "${PROJECT_SOURCE_DIR}/src") # platform/PlatformDefines.h
  target_link_libraries(scfa_test_watch PRIVATE scfa_codegen) # the settings of every program in src and tools
  scfa_ours(scfa_test_watch)
  set(programs scfa_test_watch)
  if(WIN32) # macOS and Linux have a program that reads the stacks of another one
    scfa_target(scfa_stackdump KIND EXECUTABLE FOR "reads the stacks of the programs that stand, on Windows"
      SOURCES "${PROJECT_SOURCE_DIR}/scripts/stackdump.cpp" EXCLUDE_FROM_ALL)
    target_include_directories(scfa_stackdump PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(scfa_stackdump PRIVATE scfa_codegen dbghelp)
    scfa_ours(scfa_stackdump)
    list(APPEND programs scfa_stackdump)
  endif()
  set_target_properties(${programs} PROPERTIES FOLDER "Tests" RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/testwatch")
  # It names a test that stands, and leaves one that works alone.
  scfa_test(test_watch LABEL Platform ENGINE none MAIN own
    BREAKS "a test that stands is not named, or one that works alone is ended"
    SOURCES tests/platform/TestWatchTests.cpp
    NEEDS ${programs} scfa_test_end)
  scfa_test_path(test_watch test-watch "$<TARGET_FILE:scfa_test_watch>")
  scfa_test_path(test_watch test-end "$<TARGET_FILE:scfa_test_end>")
endfunction()

# What the compiler read of the files that this build makes: cmake/engine/gates/check-made-files.cmake.
function(_scfa_add_made_files_test)
  if(NOT CMAKE_GENERATOR MATCHES "Ninja")
    return()
  endif()
  scfa_test_cmake(made_files LABEL "Platform;Engine" # with the engine there is most to look at
    BREAKS "a file is compiled against an old text, or a clean build fails now and then"
    READS cmake/engine/gates/check-made-files.cmake
    COMMAND "-DFOLDER=${PROJECT_BINARY_DIR}" -DTARGETS=scfa_tests
      -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-made-files.cmake")
  set_tests_properties(made_files PROPERTIES
    SCFA_EACH_RUN "it looks at what the last build has compiled")
endfunction()

# Sets <out> to all programs that <directory> and the folders below it declare.
function(_scfa_programs_below out directory)
  set(folders "${directory}")
  set(programs "")
  while(folders)
    list(POP_FRONT folders folder)
    get_property(below DIRECTORY "${folder}" PROPERTY SUBDIRECTORIES)
    list(APPEND folders ${below})
    get_property(targets DIRECTORY "${folder}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS targets)
      get_target_property(type ${target} TYPE)
      if(type STREQUAL "EXECUTABLE")
        list(APPEND programs ${target})
      endif()
    endforeach()
  endwhile()
  set(${out} "${programs}" PARENT_SCOPE)
endfunction()

# Which programs a new commit links again: cmake/engine/gates/check-commit-reach.cmake.
function(_scfa_add_commit_reach_test directory)
  get_property(with GLOBAL PROPERTY SCFA_LINKS_COMMIT)
  if(NOT CMAKE_GENERATOR MATCHES "Ninja" OR NOT with)
    return()
  endif()
  _scfa_programs_below(without "${directory}")
  list(REMOVE_ITEM without ${with})
  scfa_test_cmake(commit_reach LABEL Platform
    BREAKS "after each commit most tests are linked and run again, though nothing in them has changed"
    READS cmake/engine/gates/check-commit-reach.cmake
    COMMAND "-DFOLDER=${PROJECT_BINARY_DIR}" "-DWITH=${with}" "-DWITHOUT=${without}"
      -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-commit-reach.cmake")
  set_tests_properties(commit_reach PROPERTIES
    SCFA_EACH_RUN "it looks at the plan of this build")
endfunction()

# Sets <out> to the names of all tests of this build.
function(_scfa_names_of_tests out)
  set(folders "${PROJECT_SOURCE_DIR}")
  set(names "")
  while(folders)
    list(POP_FRONT folders folder)
    get_property(below DIRECTORY "${folder}" PROPERTY SUBDIRECTORIES)
    list(APPEND folders ${below})
    get_property(tests DIRECTORY "${folder}" PROPERTY TESTS)
    list(APPEND names ${tests})
  endwhile()
  set(${out} "${names}" PARENT_SCOPE)
endfunction()

# Stops at one of the tests <...> that is a script and that no part has: `scfa test <how> <part>` could not tell whether to run it.
# For the program of any other test _scfa_add_tests_by_part asks the same.
function(scfa_look_at_parts_of_scripts)
  get_property(starts GLOBAL PROPERTY SCFA_TESTS_START)
  set(homeless "")
  foreach(test IN LISTS ARGN)
    scfa_parts_of_test(parts "${test}")
    if(NOT parts AND NOT test IN_LIST starts)
      list(APPEND homeless ${test})
    endif()
  endforeach()
  if(homeless)
    list(JOIN homeless ", " homeless)
    scfa_fault(test-part FOUND "no part of the project has these tests: ${homeless}"
      NEEDED "a part for each, so that `scfa test <how> <part>` knows whether to run it"
      NEXT "Name each in cmake/settings/test-parts.cmake: scfa_tests_of(<part>... NAMES <test>...)")
  endif()
endfunction()

# Makes the target <name>, which builds the programs <...>.
function(_scfa_group_tests name)
  add_custom_target(${name})
  if(ARGN)
    add_dependencies(${name} ${ARGN})
  endif()
  set_target_properties(${name} PROPERTIES FOLDER "Tests")
endfunction()

# Makes scfa_tests_<part> of <targets> for each part of cmake/settings/parts.cmake that has some, and writes the file
# tests-by-part.txt with a line "<part> <target>" for each, by which `scfa test <how> <part>` chooses.
# The programs with the label Existing: `cmake --build <folder> --target existing_tests`, as CONTRIBUTING.md has it.
function(_scfa_add_existing_tests)
  set(existing "")
  foreach(target IN LISTS ARGN)
    get_target_property(folder ${target} FOLDER)
    if(folder STREQUAL "Tests/Existing")
      list(APPEND existing ${target})
    endif()
  endforeach()
  _scfa_group_tests(existing_tests ${existing})
endfunction()

function(_scfa_add_tests_by_part)
  set(lines "")
  set(homeless "")
  set(with_tests "") # from the targets themselves: a list from elsewhere was empty once, and no part had its target
  foreach(target IN LISTS ARGN)
    get_target_property(sources ${target} SOURCES)
    get_target_property(base ${target} SOURCE_DIR)
    set(files "")
    foreach(source IN LISTS sources)
      cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${base}" NORMALIZE)
      cmake_path(RELATIVE_PATH source BASE_DIRECTORY "${PROJECT_SOURCE_DIR}")
      list(APPEND files "${source}")
    endforeach()
    scfa_parts_of_program(parts none "${target}" ${files})
    foreach(home IN LISTS none)
      list(APPEND homeless "${home} (${target})")
    endforeach()
    foreach(part IN LISTS parts)
      list(APPEND with_tests ${part})
      list(APPEND of_${part} ${target})
      string(APPEND lines "${part} ${target}\n")
    endforeach()
  endforeach()
  if(homeless)
    list(JOIN homeless ", " homeless)
    scfa_fault(test-part FOUND "No part of the project has these tests: ${homeless}"
      NEEDED "a part for each, so that `scfa test <how> <part>` runs it"
      NEXT "Name each in a scfa_tests_of row of cmake/settings/test-parts.cmake")
  endif()
  list(REMOVE_DUPLICATES with_tests)
  foreach(part IN LISTS with_tests)
    _scfa_group_tests(scfa_tests_${part} ${of_${part}} scfa_test_watch) # ctest is started by it
    if(TARGET scfa_stackdump) # it reads the stacks for it on Windows
      add_dependencies(scfa_tests_${part} scfa_stackdump)
    endif()
  endforeach()
  scfa_write("${PROJECT_BINARY_DIR}/tests-by-part.txt" CONTENT "${lines}"
    WHY "`scfa test <how> <part>` chooses the tests of a part by this file")
endfunction()

# What the look below asks CMake and tells it. tests/launch/marks.cmake answers instead.
function(_scfa_links_of out target)
  set(all "")
  foreach(property IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES MANUALLY_ADDED_DEPENDENCIES)
    get_target_property(links ${target} ${property})
    list(APPEND all "${links}")
  endforeach()
  set(${out} "${all}" PARENT_SCOPE)
endfunction()

function(_scfa_is_target out name)
  set(is OFF)
  if(TARGET "${name}")
    set(is ON)
  endif()
  set(${out} ${is} PARENT_SCOPE)
endfunction()

function(_scfa_label_engine name folder)
  set_property(TEST "${name}" DIRECTORY "${folder}" APPEND PROPERTY LABELS Engine)
endfunction()

# Sets <out> to whether building <target> takes the whole engine: it, or something that it links or waits for, however far
# away, is one of the engine's object libraries (scfa_engine_archive).
# Guard: BuildRules.ATestGetsItsJobByWhatItsProgramTakes in tests/launch/BuildRules.cpp
function(_scfa_takes_engine out target)
  get_property(engines GLOBAL PROPERTY SCFA_ENGINES)
  set(seen ${target})
  set(open ${target})
  set(takes OFF)
  while(open)
    list(POP_FRONT open each)
    if(each IN_LIST engines)
      set(takes ON)
      break()
    endif()
    _scfa_links_of(links ${each})
    # The names inside $<LINK_ONLY:...> and $<$<CONFIG:...>:...> count too: such a program waits for them as well.
    string(REPLACE "::" "@@" links "${links}")
    string(REGEX MATCHALL "[A-Za-z0-9_@.+-]+" names "${links}")
    list(TRANSFORM names REPLACE "@@" "::")
    foreach(name IN LISTS names)
      _scfa_is_target(is "${name}")
      if(is AND NOT name IN_LIST seen)
        list(APPEND seen "${name}")
        list(APPEND open "${name}")
      endif()
    endforeach()
  endwhile()
  set(${out} ${takes} PARENT_SCOPE)
endfunction()

# Gives each test whose program takes the engine the label Engine, and builds the programs of the others by one target,
# scfa_quick_tests. They need a few files each, so a job of their own tells of them long before the engine is compiled:
# `ctest -LE "^Engine$"` there and `ctest -L "^Engine$"` after the long build are all tests, each once.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
function(_scfa_part_quick_tests)
  get_property(engines GLOBAL PROPERTY SCFA_ENGINES)
  if(NOT engines)
    scfa_fault(engine-known FOUND "no library is known as the engine's, so each test would count as one without it"
      NEEDED "scfa_engine_archive before the tests" NEXT "Call it for the engine's object library (cmake/engine/archive.cmake)")
  endif()
  set(quick "")
  foreach(target IN LISTS ARGN)
    _scfa_takes_engine(takes ${target})
    if(NOT takes)
      list(APPEND quick ${target})
    endif()
  endforeach()
  _scfa_group_tests(scfa_quick_tests ${quick})
  get_property(starts GLOBAL PROPERTY SCFA_TESTS_START)
  while(starts)
    list(POP_FRONT starts name program folder)
    _scfa_takes_engine(takes ${program})
    if(takes)
      _scfa_label_engine("${name}" "${folder}")
    endif()
  endwhile()
endfunction()

# A test program that has no case, or whose --gtest_filter names none, fails: else a case that got another name, or whose
# file is no longer linked, passes without having run. ctest reads the file before it starts the tests, so it holds for
# each of them, and not for a program that somebody starts by hand.
# https://google.github.io/googletest/advanced.html#enforcing-having-at-least-one-test-case
# Guard: PartRules.ATestProgramThatRunsNothingFails in tests/launch/PartRules.cpp
function(_scfa_tests_fail_when_empty)
  set(file "${PROJECT_BINARY_DIR}/tests-fail-when-empty.cmake")
  scfa_write("${file}" CONTENT
    "set(ENV{GTEST_FAIL_IF_NO_TEST_LINKED} 1)\nset(ENV{GTEST_FAIL_IF_NO_TEST_SELECTED} 1)\n"
    WHY "a test program that runs no case fails, so ctest reads this file before it starts")
  set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" APPEND PROPERTY TEST_INCLUDE_FILES "${file}")
endfunction()

# On Linux the runtime of a sanitizer writes bare addresses unless it finds llvm-symbolizer, which stands beside the compiler
# and in no PATH. With it a report names the function and the line. On macOS the runtime asks the system's atos, on Windows the
# system itself.
# https://github.com/Draiget/scfa-re/blob/master/docs/measurements/BUILD_OPTIONS.md#names-in-a-report
# Guard: PartRules.AReportNamesFunctions in tests/launch/PartRules.cpp
function(_scfa_reports_name_functions)
  if(NOT LINUX OR NOT SCFA_SWITCHES_ON MATCHES "ASAN|TSAN")
    return()
  endif()
  cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH beside)
  find_program(SCFA_LLVM_SYMBOLIZER NAMES llvm-symbolizer HINTS "${beside}" NO_DEFAULT_PATH REQUIRED)
  set(file "${PROJECT_BINARY_DIR}/names-in-reports.cmake")
  scfa_write("${file}" CONTENT
    "set(ENV{ASAN_SYMBOLIZER_PATH} \"${SCFA_LLVM_SYMBOLIZER}\")\nset(ENV{TSAN_SYMBOLIZER_PATH} \"${SCFA_LLVM_SYMBOLIZER}\")\n"
    WHY "the runtime of a sanitizer finds the program that turns an address into a function")
  set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" APPEND PROPERTY TEST_INCLUDE_FILES "${file}")
endfunction()

# Gives each of the tests <...> that no row made what a row gives its program: the names of the functions in which a fault
# stopped it. The engine has that in it on Linux, macOS and Android, and the walk along the stack on Windows.
function(_scfa_tests_name_their_crash)
  foreach(target IN LISTS ARGN)
    get_target_property(row ${target} SCFA_TESTS)
    get_target_property(libraries ${target} LINK_LIBRARIES)
    if(row OR NOT libraries)
      continue()
    endif()
    set(engine OFF)
    if(libraries MATCHES "(^|;)scfa_(engine|sim|client)_whole(;|$)")
      set(engine ON)
    endif()
    if(TARGET scfa_fault_stack)
      target_link_libraries(${target} PRIVATE scfa_fault_stack $<$<NOT:$<BOOL:${engine}>>:scfa_stack>)
    elseif(NOT engine)
      target_link_libraries(${target} PRIVATE scfa_crash_stack)
    endif()
  endforeach()
endfunction()

function(_scfa_add_test_end)
  scfa_test(test_end LABEL Platform ENGINE none MAIN own
    BREAKS "CTest reports success for a test process that exited before its last case"
    SOURCES tests/platform/TestEndTests.cpp
    INCLUDES tools
    ARGUMENTS "$<TARGET_FILE:scfa_test_end>"
    NEEDS scfa_test_end)
endfunction()

function(_scfa_tests_reach_their_end)
  list(JOIN ARGN "\n" names)
  scfa_write("${PROJECT_BINARY_DIR}/gtest-programs.txt" CONTENT "${names}\n" WHY "the completion check verifies every GoogleTest program")
  if(CMAKE_CROSSCOMPILING_EMULATOR)
    return()
  endif()
  set_property(TARGET ${ARGN} PROPERTY TEST_LAUNCHER "$<TARGET_FILE:scfa_test_end>")
  foreach(target IN LISTS ARGN)
    add_dependencies(${target} scfa_test_end)
  endforeach()
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/linux-tool-test-coverage.cmake")

function(scfa_add_tests_target directory)
  _scfa_add_test_end()
  _scfa_add_test_watch()
  _scfa_add_made_files_test()
  _scfa_add_commit_reach_test("${directory}")
  _scfa_tests_fail_when_empty()
  _scfa_reports_name_functions()
  _scfa_collect_gtest_targets("${directory}" targets)
  _scfa_tests_reach_their_end(${targets})
  _scfa_tests_name_their_crash(${targets})
  # A test of ctest that is no GoogleTest program: the golden check of tools/difffuzz/dump.cmake.
  if(TARGET scfa_math_dump)
    list(APPEND targets scfa_math_dump)
  endif()
  list(REMOVE_DUPLICATES targets)
  # Target dependencies, not DEPENDS: the same build order, and the list stays readable as the target's
  # MANUALLY_ADDED_DEPENDENCIES (cmake/launch/legacy-targets.cmake links the old program names from it).
  _scfa_group_tests(scfa_tests ${targets})
  _scfa_add_linux_tool_coverage("${directory}" ${targets})
  _scfa_part_quick_tests(${targets})
  _scfa_add_tests_by_part(${targets})
  _scfa_names_of_tests(names)
  scfa_look_at_parts_of_scripts(${names})
  scfa_look_at_left_cases()
  _scfa_add_existing_tests(${targets})
  list(LENGTH targets count)
  message(STATUS "scfa_tests: ${count} test executables")
endfunction()
