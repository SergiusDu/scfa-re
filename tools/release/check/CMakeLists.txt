# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Builds the test or tool used to check the game's release or network model.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# scfa_release_check (Main.cpp) on its own: the packages of a release are looked at where nothing of the game is built.
# tools/release/inspect-release.cmake builds this project and starts its program.

# Engine addition: https://github.com/Draiget/scfa-re/issues/942
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(ScfaReleaseCheck LANGUAGES CXX)

include("../../../cmake/base/marks/target.cmake")

function(scfa_add_release_check_program)
  scfa_target(scfa_release_check KIND EXECUTABLE FOR "checks artifacts and writes notes for the game's releases"
    SOURCES Main.cpp EmbeddedData.cpp FafNotes.cpp GlibcVersions.cpp Manifest.cpp
  Notes.cpp ParityGate.cpp ProgramVersion.cpp ReleaseNotes.cpp ../../../src/online/Json.cpp)
target_compile_features(scfa_release_check PRIVATE cxx_std_23)
target_include_directories(scfa_release_check PRIVATE ../../../src)
if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  target_compile_options(scfa_release_check PRIVATE /EHsc)
  target_compile_definitions(scfa_release_check PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

endfunction()

scfa_add_release_check_program()
