include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Calls the functions of the marks as CASE says, and prints what they would make: cmake -DCASE=<name> -P marks.cmake. For
# the tests BuildRules.* in BuildRules.cpp beside it. It writes nothing: what makes something is replaced by a print.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
foreach(command IN ITEMS add_executable add_library add_custom_target add_test set_target_properties set_tests_properties
    target_include_directories target_link_libraries define_property)
  cmake_language(EVAL CODE "function(${command})\n  message(\"${command}: \${ARGV}\")\nendfunction()")
endforeach()
function(add_custom_command)
  message("add_custom_command: ${ARGV}")
endfunction()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
function(scfa_delete_made kept folder path)
  set(${kept} "" PARENT_SCOPE)
  if(path MATCHES "mine")
    set(${kept} "${path} stays: nothing in it says that `scfa` made it" PARENT_SCOPE)
  endif()
endfunction()
set(cmake "${CMAKE_COMMAND}")

# ---- What is right ----
cmake_path(SET PROJECT_SOURCE_DIR NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..") # a script has no project
if(CASE STREQUAL "right")
  set(CMAKE_CURRENT_BINARY_DIR /build)
  scfa_target(prog KIND EXECUTABLE FOR "stands for a program" SOURCES a.cpp b.cpp EXCLUDE_FROM_ALL)
  scfa_target(lib KIND STATIC FOR "stands for a library" SOURCES a.cpp)
  scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it when it starts" IN in.txt OUT out.txt
    COMMAND copy "a;b" "" out.txt COMMAND second)
  scfa_step(after DOES "Signing the program" BECAUSE "the system starts no other" AFTER prog COMMAND sign it)
  scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls" ALONE "it ends its own process" NEEDS prog)
  scfa_run(WHY "prints words for the test" COMMAND "${cmake}" -E echo "a;b" "" "c d" OUTPUT_VARIABLE said)
  message("run: ${said}")
  scfa_ask(answer WHY "whether two files are equal" ENDS 0 1 COMMAND "${cmake}" -E echo yes)
  message("ask: ${answer} ${answer_END}")
  scfa_ask(answer WHY "whether that file is there" ENDS 0 1 COMMAND "${cmake}" -E compare_files /nowhere/a /nowhere/b
    ERROR_QUIET)
  message("ask: ${answer_END}")
  scfa_delete(made.txt IN /nowhere WHY "nobody reads it any more")
  scfa_instead(WANTED "a cat" TAKEN "a dog" RIGHT_BECAUSE "both have four legs")

# ---- A missing, an empty and a private mark ----
elseif(CASE STREQUAL "target without FOR")
  scfa_target(prog KIND EXECUTABLE SOURCES a.cpp)
elseif(CASE STREQUAL "step without BECAUSE")
  scfa_step(copy DOES "Copying the text" IN in.txt OUT out.txt COMMAND copy)
elseif(CASE STREQUAL "step without IN")
  scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" OUT out.txt COMMAND copy)
elseif(CASE STREQUAL "step without OUT")
  scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" IN in.txt COMMAND copy)
elseif(CASE STREQUAL "step without COMMAND")
  scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" IN in.txt OUT out.txt)
elseif(CASE STREQUAL "step AFTER with IN")
  scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" IN in.txt AFTER prog COMMAND copy)
elseif(CASE STREQUAL "test without BREAKS")
  scfa_test(walls SOURCES a.cpp ENGINE none)
elseif(CASE STREQUAL "test with an engine")
  scfa_test(walls SOURCES a.cpp ENGINE simulation BREAKS "units walk through walls")
elseif(CASE STREQUAL "run without WHY")
  scfa_run(COMMAND "${cmake}" -E true)
elseif(CASE STREQUAL "ask without ENDS")
  scfa_ask(answer WHY "whether it is there" COMMAND "${cmake}" -E true)
elseif(CASE STREQUAL "write without WHY")
  scfa_write(/nowhere/a.txt CONTENT "text")
elseif(CASE STREQUAL "delete without WHY")
  scfa_delete(/nowhere/a.txt)
elseif(CASE STREQUAL "instead without RIGHT_BECAUSE")
  scfa_instead(WANTED "a cat" TAKEN "a dog")
elseif(CASE STREQUAL "fault without NEXT")
  scfa_fault(program-end FOUND "one thing" NEEDED "another")
elseif(CASE STREQUAL "the name again")
  scfa_target(copy-text KIND EXECUTABLE FOR "Copy text" SOURCES a.cpp)
elseif(CASE STREQUAL "one word")
  scfa_run(WHY "test" COMMAND "${cmake}" -E true)
elseif(CASE STREQUAL "a home folder")
  scfa_run(WHY "copies it to /home/somebody/x" COMMAND "${cmake}" -E true)

# ---- An end that is no answer ----
elseif(CASE STREQUAL "another end")
  scfa_ask(answer WHY "whether that file is there" ENDS 0 COMMAND "${cmake}" -E compare_files /nowhere/a /nowhere/b)
elseif(CASE STREQUAL "no program")
  scfa_ask(answer WHY "whether it starts" ENDS 0 1 COMMAND /nowhere/program)
elseif(CASE STREQUAL "first of a chain")
  scfa_ask(answer WHY "whether both end right" ENDS 0 COMMAND "${cmake}" -E false COMMAND "${cmake}" -E true)
elseif(CASE STREQUAL "its own verdict")
  scfa_run(WHY "judges the end itself" COMMAND "${cmake}" -E false RESULT_VARIABLE passed_by)
elseif(CASE STREQUAL "run that fails")
  scfa_run(WHY "a program that fails" COMMAND "${cmake}" -E false)
elseif(CASE STREQUAL "run without a program")
  scfa_run(WHY "a program that is not there" COMMAND /nowhere/program)
elseif(CASE STREQUAL "run whose first fails")
  scfa_run(WHY "a chain whose first program fails" COMMAND "${cmake}" -E false COMMAND "${cmake}" -E true)

# ---- A file that stays ----
elseif(CASE STREQUAL "a file that stays")
  scfa_delete(/nowhere/mine.txt IN /nowhere WHY "nobody reads it any more")

# ---- The rules at the start of a configure ----
elseif(CASE MATCHES "^configure where (nothing breaks|something breaks|git is not)$")
  set(how "${CMAKE_MATCH_1}")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/rules.cmake")
  function(scfa_ask_rules broken) # the program itself is asked by the other tests
    set(${broken} OFF PARENT_SCOPE)
    if(how STREQUAL "something breaks")
      set(${broken} ON PARENT_SCOPE)
    endif()
  endfunction()
  cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH CMAKE_CURRENT_SOURCE_DIR)
  if(NOT how STREQUAL "git is not") # tests/ has no .git, the folder above it has
    cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH CMAKE_CURRENT_SOURCE_DIR)
  endif()
  scfa_judge_files()

# ---- The finished Android app ----
elseif(CASE MATCHES "^app (whole|without a file|for small pages|without its start)$")
  set(how "${CMAKE_MATCH_1}")
  function(scfa_run)
  endfunction()
  function(scfa_ask out)
    if("${ARGV}" MATCHES "which files")
      set(said "assets/engine/scfa-lua.nx2\nassets/engine/scfa-ui.nx2\nlib/arm64-v8a/libscfa_client.so\nlib/arm64-v8a/libscfa_java.so")
      if(how STREQUAL "without a file")
        string(REPLACE "assets/engine/scfa-ui.nx2\n" "" said "${said}")
      endif()
    elseif("${ARGV}" MATCHES "how the parts of lib/arm64-v8a/([a-z_]+)[.]so")
      set(pages 0x4000)
      if(how STREQUAL "for small pages" OR CMAKE_MATCH_1 STREQUAL "libscfa_java") # that one is not to be asked
        set(pages 0x1000)
      endif()
      set(said "  LOAD 0x000000 0x0000 0x0000 0x71c 0x71c R 0x4000\n  LOAD 0x000720 0x4720 0x4720 0x1b0 0x1b0 R E ${pages}")
    else()
      set(said "0000000000004720 T SDL_main")
      if(how STREQUAL "without its start")
        set(said "0000000000004720 T SDL_mainly")
      endif()
    endif()
    set(${out} "${said}" PARENT_SCOPE)
  endfunction()
  set(APK app.apk)
  set(WORK "${CMAKE_CURRENT_LIST_DIR}/plan") # there already, and nothing is deleted here
  set(READELF llvm-readelf)
  set(NM llvm-nm)
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/check-apk.cmake")

# ---- A plan of another configure, and the engine's archive ----
elseif(CASE MATCHES "^plan (5|6)$")
  set(NUMBER ${CMAKE_MATCH_1})
  set(BUILD "${CMAKE_CURRENT_LIST_DIR}/plan") # its plan-wanted has 5
  function(scfa_write)
  endfunction()
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/plan/judge-plan.cmake")
elseif(CASE MATCHES "^archive (.+)$")
  string(REPLACE " " "\n" listed "${CMAKE_MATCH_1}")
  function(scfa_ask out)
    set(${out} "${listed}\n" PARENT_SCOPE)
  endfunction()
  set(OBJECTS "${CMAKE_CURRENT_LIST_DIR}/plan/objects.txt") # a.o, b.o, c.o
  set(AR ar)
  set(ARCHIVE engine.a)
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/engine/archive-order.cmake")
elseif(CASE MATCHES "^compiled ([0-9]+) ([0-9]+) ([0-9]+) ([a-z_]+)$") # hits, misses, kept, and what ccache counted besides
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/judge-use.cmake")
  scfa_judge_cache_use(hits misses linux-x64-test "bad_compiler_arguments\t0\ncache_miss\t${CMAKE_MATCH_2}\n\
direct_cache_hit\t${CMAKE_MATCH_1}\nlocal_storage_write\t${CMAKE_MATCH_3}\nmax_cache_size_kibibyte\t625000\n\
preprocessed_cache_hit\t0\n${CMAKE_MATCH_4}\t1441\n")
  message("${hits} taken, ${misses} compiled")
elseif(CASE MATCHES "^cache with ([a-z-]+) (.*)$") # the record of that name in tests/launch/records; what ccache counted
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/judge-use.cmake")
  set(record "${CMAKE_CURRENT_LIST_DIR}/records/${CMAKE_MATCH_1}")
  string(REGEX REPLACE "([a-z_]+) ([0-9]+) ?" "\\1\t\\2\n" counters "${CMAKE_MATCH_2}")
  scfa_judge_cache_use(hits misses linux-x64-test "cache_miss\t3\ndirect_cache_hit\t0\npreprocessed_cache_hit\t1400\n\
${counters}" "${record}")
  message("${hits} taken, ${misses} compiled")
elseif(CASE MATCHES "^compiles beside the calls (ON|OFF)$") # of a build folder /b, with the cache or without
  set(uses ${CMAKE_MATCH_1})
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/record/caches.cmake")
  function(_scfa_uses_ccache out folder)
    set(${out} ${uses} PARENT_SCOPE)
  endfunction()
  # one.cpp was asked for, two.cpp is of two targets, and three.c never came to ccache.
  _scfa_cache_missed(missed "${CMAKE_CURRENT_LIST_DIR}/records/handed/asked.txt" /b "7 /b/one.cpp" "9 /src/two.cpp"
    "8 /src/two.cpp" "5 /src/three.c")
  message("missed: ${missed}")
elseif(CASE STREQUAL "cache of a build") # asks the ccache of CCACHE; RECORD is that of the build folder
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/judge-use.cmake")
  scfa_ask(statistics WHY "the counters of the cache of the test" ENDS 0 COMMAND "${CCACHE}" --print-stats)
  scfa_judge_cache_use(hits misses one "${statistics}" "${RECORD}")
  message("${hits} taken, ${misses} compiled")
elseif(CASE STREQUAL "compiled without counters")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/judge-use.cmake")
  scfa_judge_cache_use(hits misses linux-x64-test "cache_miss\t5\n")
elseif(CASE MATCHES "^linker (ON|OFF)$")
  set(CMAKE_CXX_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED ${CMAKE_MATCH_1})
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/engine/archive.cmake")
  scfa_look_at_linker()
else()
  message(FATAL_ERROR "There is no case ${CASE}")
endif()
message("it went on")
