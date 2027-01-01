# Runs a toolchain file outside a build, for `health`: cmake -DTOOLCHAIN=<file> -DBUILD=<folder for its probes> -P
# cmake/launch/toolchain.cmake. With -DVARIABLES=ON it prints every variable after it, for cmake/launch/configured.cmake.
# A build includes it after the version of CMakeLists.txt; a script has to say one itself.
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
set(CMAKE_CURRENT_BINARY_DIR "${BUILD}")
set(PROJECT_BINARY_DIR "${BUILD}")
include("${TOOLCHAIN}")
if(VARIABLES)
  get_cmake_property(names VARIABLES)
  foreach(name IN LISTS names)
    message(STATUS "${name}=${${name}}")
  endforeach()
  return()
endif()
get_property(other GLOBAL PROPERTY SCFA_OTHER_THAN_RELEASED)
list(REMOVE_DUPLICATES other)
foreach(line IN LISTS other)
  message(STATUS "differs: ${line}") # cmake/launch/commands/health.cmake reads it
endforeach()
