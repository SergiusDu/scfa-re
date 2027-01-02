include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The graphics layer of the Windows build for its tests, and no other part of the engine: a pull request that changes it gets
# its tests in minutes (.github/workflows/graphics-tests.yml).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/objects-without-client.cmake")

# The target scfa_graphics_layer, for the folder of the tests and after scfa_add_whole_engine: the objects that scfa_engine
# compiles for the game, named as files, so a test waits for these alone. What they call outside themselves the test has in
# tests/gal/RestOfTheEngine.cpp.
function(scfa_add_graphics_layer_for_tests)
  include("${PROJECT_SOURCE_DIR}/src/sources.cmake")
  scfa_read_engine_sources(engine_sources)
  set(sources ${engine_sources})
  list(FILTER sources INCLUDE REGEX "^scfa/gal/")
  set(beside
    legacy/containers/SlabAllocator.cpp
    legacy/containers/String.cpp
    moho/math/Vector4f.cpp
    platform/windows/LoaderLiftWindows.cpp
    scfa/core/containers/String.cpp
    scfa/core/memory/MemoryRefusal.cpp
    scfa/core/utils/EmbeddedFiles.cpp
    scfa/core/utils/LocalCache.cpp
    scfa/core/utils/Logging.cpp
    scfa/view/ScreenSpaces.cpp)
  foreach(source IN LISTS beside)
    if(NOT source IN_LIST engine_sources)
      scfa_fault(engine-whole FOUND "the tests of the graphics layer take ${source}, which is no source of the engine"
        NEEDED "files that src/sources.cmake names" NEXT "Name the file that has its functions now, in this file")
    endif()
  endforeach()
  scfa_object_files_of(objects scfa_engine ${sources} ${beside})
  get_target_property(precompiled scfa_engine PRECOMPILE_HEADERS)
  get_target_property(without scfa_engine DISABLE_PRECOMPILE_HEADERS) # so is every build with the compiler cache
  if(precompiled AND NOT without) # clang-cl leaves what the header defines in an object of its own
    get_target_property(built scfa_engine BINARY_DIR)
    set(header "${built}/CMakeFiles/scfa_engine.dir/cmake_pch.cxx.obj")
    set_source_files_properties("${header}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    list(PREPEND objects "${header}")
  endif()
  scfa_target(scfa_graphics_layer KIND INTERFACE FOR "the graphics layer without the rest of the engine, for its tests")
  target_sources(scfa_graphics_layer INTERFACE ${objects})
  target_link_libraries(scfa_graphics_layer INTERFACE scfa_sim_settings scfa_directxtex scfa_zstd
    d3d9 d3dx9_43 d3d10 d3d11 d3d12 dxgi d3dcompiler dxguid)
  scfa_delay_test_directx(scfa_graphics_layer) # a computer of GitHub has no d3dx9_43.dll
  scfa_test_engine_objects(scfa_graphics_layer) # its tests are none of the quick ones, which wait for no file of the engine
endfunction()
