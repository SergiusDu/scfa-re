include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The simulation as Windows builds it, scfa_sim: the objects that the whole engine has compiled already, without the client's, and
# what linking them takes. Linux, macOS and Android compile it by itself (simulation.cmake).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../links/system-libraries-on-windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/objects-without-client.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/whole-engine-on-windows.cmake")

# The target scfa_sim_settings: how scfa_engine is compiled, without its libraries.
function(_scfa_add_simulation_settings)
  scfa_target(scfa_sim_settings KIND INTERFACE FOR "how each file of the simulation is compiled, also in a test that takes a few of them")
  target_compile_definitions(scfa_sim_settings INTERFACE $<TARGET_PROPERTY:scfa_engine,INTERFACE_COMPILE_DEFINITIONS>)
  target_include_directories(scfa_sim_settings INTERFACE "${PROJECT_SOURCE_DIR}/src" "${SCFA_DEPENDENCIES_DIR}/zlib")
  scfa_whole_engine_options(options)
  target_compile_options(scfa_sim_settings INTERFACE ${options})
  target_link_libraries(scfa_sim_settings INTERFACE scfa_codegen)
endfunction()

# The targets scfa_sim and scfa_sim_settings, for the folder of scfa_engine. scfa_sim is the simulation as programs without the
# client link it, with no window library, Direct3D, D3DX, XACT, DirectSound or FFmpeg.
#
# GUARDED(sim-parity): the objects are those of scfa_engine, in its order, never a library that compiles them again.
#   Why: static initializers run in the order of the link. A second library would put the objects of the game in another
#     order, and Lua functions and reflected types would be registered in another one than in the simulation alone.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/engine/start-order.cmake looks at the order at each
#     optimized link.
#   To change it: compare what scfa_registration_dump and scfa_registration_dump_sim print, set by set
#     (https://github.com/Draiget/scfa-re/blob/master/tests/registry/RegistrationDump.cpp).
function(scfa_add_simulation_from_whole_engine)
  _scfa_add_simulation_settings()
  scfa_client_only_sources(client)
  if(SCFA_SIM_ALONE)
    scfa_object_files_without(objects scfa_engine ${client})
  else()
    scfa_objects_without(objects scfa_engine ${client})
  endif()
  # scfa::gal::Math without D3DX, of which the game has an object of its own, is compiled by each program that links scfa_sim:
  # it has a static initializer, and so its object links behind the program's own. One of an object library would link first.
  scfa_target(scfa_sim KIND INTERFACE FOR "the simulation, for programs without a window: headless and the server")
  target_sources(scfa_sim INTERFACE ${objects} "${PROJECT_SOURCE_DIR}/src/scfa/gal/MatrixPortable.cpp")
  set_target_properties(scfa_sim PROPERTIES SCFA_OBJECTS "${objects}") # for the gates that read them
  if(NOT SCFA_SIM_ALONE)
    add_dependencies(scfa_sim scfa_engine)
  endif()
  target_link_libraries(scfa_sim INTERFACE
    scfa_sim_settings
    scfa_netchannel # the game channel (moho/net/NetGameChannel.cpp) carries connections on it
    scfa_monocypher
    scfa_zstd)
  scfa_link_windows_libraries_of_simulation(scfa_sim)
  target_link_options(scfa_sim INTERFACE $<TARGET_PROPERTY:scfa_engine,INTERFACE_LINK_OPTIONS>)
  if(SCFA_ENABLE_TRACY) # the objects call it, as those of the game do
    target_link_libraries(scfa_sim INTERFACE TracyClient)
  endif()
endfunction()
