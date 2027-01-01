include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The objects of the whole engine without those of files that only the client has: what a program without a window, sound and
# drawing links. They are named, never compiled again.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Sets <out> to the files of scfa_engine that no program of the simulation links, by their names in its list of sources.
function(scfa_client_only_sources out)
  include("${PROJECT_SOURCE_DIR}/src/sources.cmake")
  scfa_read_engine_sources(SCFA_ENGINE_SOURCES)
  include("${PROJECT_SOURCE_DIR}/src/sim_sources.cmake")
  scfa_select_simulation_sources()
  set(client ${SCFA_ENGINE_SOURCES})
  list(REMOVE_ITEM client ${SCFA_SIM_SOURCES})
  if(SCFA_SERVER_MODE)
    # The golden test of the oracle reads the client's world (CWldSession). The channel to the server and the connector of
    # its lobby (/connectserver) are of no use to headless, and may not bring their sockets and ciphers there
    # (cmake/programs/headless-imports.cmake).
    list(APPEND client remote/client/OracleGolden.cpp remote/client/ServerConnect.cpp
      remote/client/ServerRelayConnector.cpp remote/client/ServerViewClient.cpp remote/client/NetworkSimDriver.cpp)
  endif()
  set(${out} "${client}" PARENT_SCOPE)
endfunction()

# Sets <out> to a regular expression for the object of <source> in <library>.
#
# The object is <library>.dir/<source>.obj, after a "./" segment. A source outside src/ (FX11, under the dependencies folder)
# is named after its path, which depends on where that folder is: <library>.dir/__/dependencies/FX11/x.cpp.obj when it is
# inside the source tree, <library>.dir/G_/<path>/FX11/x.cpp.obj (drive colon dropped) when it is not. Those match on the path
# from the dependencies folder on.
function(_scfa_object_pattern out library source)
  if(IS_ABSOLUTE "${source}")
    file(RELATIVE_PATH tail "${SCFA_DEPENDENCIES_DIR}" "${source}")
    if(tail MATCHES "^\\.\\./")
      string(REGEX REPLACE "^[A-Za-z]:" "" tail "${source}")
    else()
      set(tail "/${tail}")
    endif()
  else()
    set(tail "${source}")
  endif()
  string(REGEX REPLACE "([.+*?^$()|\\[\\]\\\\])" "\\\\\\1" tail "${tail}")
  if(NOT IS_ABSOLUTE "${source}")
    set(tail "${library}\\.dir/(\\./)?${tail}")
  endif()
  set(${out} "${tail}\\.obj$" PARENT_SCOPE)
endfunction()

# Sets <out> to the objects of <library> without those of <ARGN>, in the order of the library.
function(scfa_objects_without out library)
  set(objects "$<TARGET_OBJECTS:${library}>")
  set(patterns "")
  foreach(source IN LISTS ARGN)
    _scfa_object_pattern(pattern ${library} "${source}")
    list(APPEND patterns "${pattern}")
    list(LENGTH patterns count)
    if(count EQUAL 24) # a few dozen alternatives for each filter keep the regular expressions small
      list(JOIN patterns "|" patterns)
      set(objects "$<FILTER:${objects},EXCLUDE,${patterns}>")
      set(patterns "")
    endif()
  endforeach()
  if(NOT patterns STREQUAL "")
    list(JOIN patterns "|" patterns)
    set(objects "$<FILTER:${objects},EXCLUDE,${patterns}>")
  endif()
  set(${out} "${objects}" PARENT_SCOPE)
endfunction()

# Sets <out> to the same objects by their paths, in the same order.
#
# Named through $<TARGET_OBJECTS:<library>>, or in a folder where a target uses <library> as a library (the game does, so that
# folder does not build it), CMake has every program that links some of them wait for all of the library, the client's objects
# too. Named as files that the build makes, a program waits for those it links, and each object's own statement says what its
# compile needs. `scfa check --plan --same <build folder>=<build folder>` compares the two lists, their order and every command.
function(scfa_object_files_without out library)
  get_target_property(built ${library} BINARY_DIR)
  set(folder "${built}/CMakeFiles/${library}.dir")
  set(objects "")
  get_target_property(sources ${library} SOURCES)
  foreach(source IN LISTS sources)
    if(source IN_LIST ARGN)
      continue()
    endif()
    # A generator expression first: its end hides the file's ending, and a skipped source would be missing unseen.
    if(source MATCHES "[.](h|hpp|inl|inc|rc|manifest|natvis)$")
      continue() # read by others, or a resource of the client: no object of the simulation comes from it
    endif()
    if(NOT source MATCHES "\\$<" AND NOT source MATCHES "[.](c|cc|cpp|cxx|S)$")
      scfa_fault(engine-whole FOUND "SCFA_SIM_ALONE: nobody has said whether ${source} makes an object"
        NEEDED "a known ending for each source of ${library}, as an unknown one would be missing at the link alone"
        NEXT "Add the ending to one of the two lists here")
    endif()
    if(IS_ABSOLUTE "${source}" OR source MATCHES "\\$<")
      scfa_fault(engine-whole FOUND "SCFA_SIM_ALONE: ${source}, a source of the simulation, is not named from src/"
        NEEDED "sources named from src/, as the names of their objects follow from that"
        NEXT "Name it from src/, or build without SCFA_SIM_ALONE")
    endif()
    list(APPEND objects "${folder}/${source}.obj")
  endforeach()
  set_source_files_properties(${objects} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
  set(${out} "${objects}" PARENT_SCOPE)
endfunction()
