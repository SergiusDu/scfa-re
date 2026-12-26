# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The archive from which the tests link the engine (cmake/engine/archive.cmake), with the real CMake, Ninja, compiler,
# archiver and linker of a build, on a small engine of two object libraries. What each source prints before main() shows the
# order in which the static objects start. ctest runs it as `engine_archive`:
#
#   cmake -DBUILD=<a configured build folder> -DWORK=<a folder of its own in it> -P tests/launch/engine-archive.cmake
#
# engine-order looks into the archive alone. That a test takes all of it, that the source of a test does not wait for the
# engine, and that a changed object reaches the test is seen here only.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..") # whose files may be deleted
load_cache("${BUILD}" READ_WITH_PREFIX THE_ CMAKE_TOOLCHAIN_FILE CMAKE_MAKE_PROGRAM)
scfa_delete("${WORK}" IN "${BUILD}" WHY "a run that was broken off left it")
set(made "${WORK}/build")
set(suffix "")
if(CMAKE_HOST_WIN32)
  set(suffix .exe)
endif()

# Writes a source that says <word> when its static object starts.
function(source name word)
  scfa_write("${WORK}/${name}.cpp" CONTENT "extern \"C\" int puts(const char*);\nint ${name} = puts(\"${word}\");\n${ARGN}"
    WHY "it is a part of the small engine")
endfunction()

# Stops when the static objects of <program> do not start in the order of <wanted>.
function(starts program wanted)
  scfa_ask(text WHY "in which order its static objects start" ENDS 0 COMMAND "${made}/${program}${suffix}")
  string(REGEX MATCHALL "[a-z]+" text "${text}")
  if(NOT text STREQUAL wanted)
    scfa_fault(engine-order FOUND "${program} starts ${text}" NEEDED "${wanted}, as the program that names its objects does"
      NEXT "Look at what scfa_engine_archive links")
  endif()
endfunction()

source(first first)
source(second second)
source(third third)
source(own own "int main() {}\n")
# `game` names the objects, as the programs that are shipped do. The step of the archive starts in the checkout.
string(CONFIGURE [==[
cmake_minimum_required(VERSION @CMAKE_MINIMUM_REQUIRED_VERSION@)
project(EngineArchive CXX)
include("@SCFA_ROOT@/cmake/engine/archive.cmake")
add_library(simulation OBJECT first.cpp second.cpp)
add_library(client OBJECT third.cpp)
block()
  set(PROJECT_SOURCE_DIR "@SCFA_ROOT@")
  scfa_engine_archive(whole OF simulation client FOR "the test engine_archive")
endblock()
add_executable(game own.cpp)
target_link_libraries(game PRIVATE simulation client)
add_executable(taken own.cpp)
target_link_libraries(taken PRIVATE whole)
]==] text @ONLY)
scfa_write("${WORK}/CMakeLists.txt" CONTENT "${text}" WHY "it is the small engine with two programs")
scfa_ask(said WHY "configures the small engine" ENDS 0 COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${WORK}" -B "${made}"
  "-DCMAKE_MAKE_PROGRAM=${THE_CMAKE_MAKE_PROGRAM}" "-DCMAKE_TOOLCHAIN_FILE=${THE_CMAKE_TOOLCHAIN_FILE}"
  -DCMAKE_BUILD_TYPE=Release)

# Objects that the link of each test names are what makes CMake write the plan for minutes.
file(READ "${made}/build.ninja" ninja)
string(REGEX MATCH "\nbuild taken${suffix}[ :][^\n]*(\n [^\n]*)*" link "${ninja}")
if(NOT link MATCHES "whole_archive" OR link MATCHES "(simulation|client)\\.dir")
  scfa_fault(engine-whole FOUND "the link of a test is${link}" NEEDED "the archive, and no object of the engine by name"
    NEXT "Look at what scfa_engine_archive links")
endif()

# A mistake in the source of a test shows at once, and not after the whole engine.
string(REGEX MATCH "\nbuild ([^ \n]*taken\\.dir[^ \n]*own[^ \n:]*):" own "${ninja}")
scfa_ask(said WHY "compiles the source of a test alone" ENDS 0
  COMMAND "${CMAKE_COMMAND}" --build "${made}" --target "${CMAKE_MATCH_1}")
file(GLOB_RECURSE early "${made}/CMakeFiles/simulation.dir/*" "${made}/CMakeFiles/client.dir/*")
if(early)
  scfa_fault(engine-known FOUND "the source of a test waited for ${early}" NEEDED "only its link waits for the engine"
    NEXT "Take add_dependencies away from the archive's interface: INTERFACE_LINK_DEPENDS is for the link alone")
endif()

set(build "${CMAKE_COMMAND}" --build "${made}" --parallel 2)
scfa_ask(said WHY "builds both programs" ENDS 0 COMMAND ${build})
starts(game "first;second;third;own")
starts(taken "own;first;second;third") # the engine as in the game; before it the test's own, as archive.cmake says
source(second changed)
scfa_ask(said WHY "builds what a changed source of the engine asks for" ENDS 0 COMMAND ${build})
starts(taken "own;first;changed;third")
scfa_ask(said WHY "whether a build with nothing changed does nothing" ENDS 0 COMMAND ${build})
scfa_write("${WORK}/said.txt" CONTENT "${said}" WHY "it is compared")
scfa_write("${WORK}/wanted.txt" CONTENT "ninja: no work to do.\n" WHY "it is what Ninja says then")
message("The build with nothing changed: ${said}")
scfa_run(WHY "a build with nothing changed does nothing, and this one did something"
  COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${WORK}/said.txt" "${WORK}/wanted.txt")
scfa_delete("${WORK}" IN "${BUILD}" WHY "the test is over")
