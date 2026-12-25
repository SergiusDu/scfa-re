# A test gets the label Engine by what its program links or waits for, however far away, and scfa_quick_tests builds the
# programs of all others: with the real function of cmake/programs/test-programs.cmake. ctest runs it as `quick_tests`:
#
#   cmake -DBUILD=<a configured build folder> -DWORK=<a folder of its own> -P tests/launch/quick-tests.cmake
#
# It configures once and writes some kB, all of them into WORK. Nothing is compiled.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
load_cache("${BUILD}" READ_WITH_PREFIX THE_ CMAKE_MAKE_PROGRAM)
file(REMOVE_RECURSE "${WORK}")

# Each program stands for a way to the engine, or for none. In "ring" two libraries name each other, and the one that
# is asked first links the engine last.
file(WRITE "${WORK}/CMakeLists.txt" "cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})\nproject(QuickTests LANGUAGES NONE)\n"
  "enable_testing()\nset(SOURCE \"${SOURCE}\")\n" [[
include("${SOURCE}/cmake/base/marks/test.cmake")
include("${SOURCE}/cmake/programs/test-programs.cmake")
function(thing name)
  add_library(${name} INTERFACE)
  target_link_libraries(${name} INTERFACE ${ARGN})
endfunction()
thing(engine)
thing(other)
thing(archive)
thing(whole engine "$<LINK_LIBRARY:WHOLE_ARCHIVE,archive>")
thing(hidden "$<LINK_ONLY:engine>")
thing(near far)
thing(far near engine)
add_custom_target(made)
add_dependencies(made engine)

thing(plain_tests other)
thing(direct_tests engine)
thing(whole_tests other whole)
thing(hidden_tests hidden)
thing(ring_tests far)
thing(ring_again_tests near)
thing(debug_tests "$<$<CONFIG:Debug>:engine>")
thing(waits_tests other)
add_dependencies(waits_tests made)
set(programs "")
foreach(name IN ITEMS plain direct whole hidden ring ring_again debug waits)
  add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -E true)
  scfa_test_starts(${name} ${name}_tests)
  list(APPEND programs ${name}_tests)
endforeach()
set_tests_properties(direct PROPERTIES LABELS Sim)
add_test(NAME script COMMAND ${CMAKE_COMMAND} -E true)
if(ENGINE)
  set_property(GLOBAL APPEND PROPERTY SCFA_ENGINES engine)
endif()
_scfa_part_quick_tests(${programs})
get_property(quick TARGET scfa_quick_tests PROPERTY MANUALLY_ADDED_DEPENDENCIES)
message(STATUS "quick: ${quick}")
]])

function(configure ends out)
  file(REMOVE_RECURSE "${WORK}/build")
  execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${THE_CMAKE_MAKE_PROGRAM}" ${ARGN} -S "${WORK}"
    -B "${WORK}/build" RESULT_VARIABLE result OUTPUT_VARIABLE said ERROR_VARIABLE said)
  if(NOT "${result}" MATCHES "^${ends}$")
    message(FATAL_ERROR "WRONG: the configure with ${ARGN} ended with ${result}:\n${said}")
  endif()
  set(${out} "${said}" PARENT_SCOPE)
endfunction()

# Sets <out> to the names of the tests that `ctest <...>` chooses.
function(chosen out)
  execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${WORK}/build" -N ${ARGN} OUTPUT_VARIABLE said
    COMMAND_ERROR_IS_FATAL ANY)
  string(REGEX MATCHALL "Test +#[0-9]+: [a-z_]+" lines "${said}")
  list(TRANSFORM lines REPLACE ".*: " "")
  set(${out} "${lines}" PARENT_SCOPE)
endfunction()

function(same what found needed)
  if(NOT "${found}" STREQUAL "${needed}")
    message(SEND_ERROR "WRONG: ${what} are \"${found}\", not \"${needed}\"")
  endif()
endfunction()

configure(0 said -DENGINE=ON)
string(REGEX MATCH "quick: [^\n]*" quick "${said}")
same("the programs of scfa_quick_tests" "${quick}" "quick: plain_tests")
chosen(engine -L "^Engine$")
same("the tests with the label Engine" "${engine}" "direct;whole;hidden;ring;ring_again;debug;waits")
chosen(others -LE "^Engine$")
same("the tests without it" "${others}" "plain;script")
chosen(sim -L "^Sim$")
same("the tests with a label of their own" "${sim}" "direct")

# Nobody says what the engine is: then each test would count as quick, and the job for them would compile all of it.
configure(1 said -DENGINE=OFF)
if(NOT said MATCHES "engine-known: ")
  message(SEND_ERROR "WRONG: a build without an engine is refused by something else:\n${said}")
endif()
