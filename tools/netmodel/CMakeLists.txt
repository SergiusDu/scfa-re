# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
# The network model of docs/measurements/NETWORK_MEASUREMENTS.md (Model.h) and its command line. It links nothing of
# the engine, so it builds in seconds. tests/netmodel/CMakeLists.txt adds this folder.

include("${PROJECT_SOURCE_DIR}/cmake/base/marks/target.cmake")

function(scfa_add_netmodel_program)
scfa_target(scfa_netmodel_core KIND STATIC EXCLUDE_FROM_ALL FOR "evaluates the game's network model" SOURCES
  Dist.cpp
  Measure.cpp
  Model.cpp
  Numbers.cpp
  Values.cpp
  "${PROJECT_SOURCE_DIR}/src/online/Json.cpp")
target_include_directories(scfa_netmodel_core PUBLIC "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tools")
target_compile_features(scfa_netmodel_core PUBLIC cxx_std_23)
# scfa_codegen: no fused multiply-add and no reordered sums, which would move the last digits.
target_link_libraries(scfa_netmodel_core PRIVATE scfa_codegen)
# --display starts another program.
if(SCFA_PLATFORM_WINDOWS)
  target_sources(scfa_netmodel_core PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/windows/ProcessWindows.cpp")
  target_link_libraries(scfa_netmodel_core PRIVATE shell32 ole32)
  if(MSVC)
    target_compile_options(scfa_netmodel_core PUBLIC /EHsc)
  endif()
  target_compile_definitions(scfa_netmodel_core PUBLIC _CRT_SECURE_NO_WARNINGS)
else()
  target_sources(scfa_netmodel_core PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/ProcessPosix.cpp")
  find_package(Threads REQUIRED)
  target_link_libraries(scfa_netmodel_core PRIVATE Threads::Threads)
endif()

scfa_target(scfa_netmodel KIND EXECUTABLE EXCLUDE_FROM_ALL FOR "runs network-model equations" SOURCES Main.cpp)
target_link_libraries(scfa_netmodel PRIVATE scfa_netmodel_core scfa_codegen)
scfa_ours(scfa_netmodel_core scfa_netmodel)
set_target_properties(scfa_netmodel_core scfa_netmodel PROPERTIES FOLDER "Tools")

endfunction()

scfa_add_netmodel_program()
