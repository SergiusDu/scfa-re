include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# FlatBuffers for the part that keeps facts, and for no other: its headers, and the C++ of KeptFacts.fbs, which its
# schema compiler makes while the guard is built (cmake/deps/flatbuffers/record-schema.cmake). CMakeLists.txt of the
# guard calls this with the part as `part`.
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
# https://github.com/Draiget/scfa-re/blob/master/docs/development/architecture-guard/GROWTH.md#a-store

include("${CMAKE_CURRENT_LIST_DIR}/../../../../../../cmake/deps/flatbuffers/record-schema.cmake")

# Gives <part> the library and the C++ of <schema>, under a name with small letters: a file that the build makes is
# included with the letters of its file on every system.
function(scfa_architecture_guard_kept_facts part schema)
  set(CMAKE_COMPILE_WARNING_AS_ERROR OFF) # of the library: nobody here changes its code
  scfa_add_flatbuffers()
  set(generated "${CMAKE_CURRENT_BINARY_DIR}/kept-facts")
  scfa_record_schema_header(architecture_guard_kept_facts_header header SCHEMA "${schema}" FOLDER "${generated}"
    BECAUSE "a run reads the facts that the run before it has written")
  scfa_copy_step(architecture_guard_kept_facts_small_letters
    DOES "Giving the C++ of KeptFacts a name with small letters"
    BECAUSE "a header is included with the letters of its file on every system"
    IN "${header}" OUT "${generated}/kept-facts-generated.h")
  target_sources(${part} PRIVATE "${header}" "${generated}/kept-facts-generated.h")
  target_include_directories(${part} SYSTEM PRIVATE "${generated}")
  target_link_libraries(${part} PRIVATE scfa_flatbuffers)
endfunction()
