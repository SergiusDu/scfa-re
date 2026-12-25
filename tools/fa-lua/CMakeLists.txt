# scfa_pack_zip (pack_zip.cpp) on its own, for the build machine: a cross build can't run the packer
# it builds for the target, so cmake/assets/lua-archive.cmake builds this project with the build machine's
# compiler and packs scfa-lua.nx2 with it.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaFaLuaTools LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23) # as the engine's build compiles it
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(scfa_pack_zip pack_zip.cpp)
