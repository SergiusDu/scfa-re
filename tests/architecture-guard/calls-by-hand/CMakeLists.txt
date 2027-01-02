# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# A function that a file declares by hand is called without any include, so no reader sees which part it belongs to. The
# linker does: each part of the program is linked with the parts that it may use and no others. This calls, from each
# part, a function of every other one. What is permitted must link; of the rest forbidden-calls.cmake expects that the
# linker misses each function by its name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/files/write.cmake")

# _scfa_calls_of(<target> <part> <called part>...)
#
# A library <target> that is linked like <part> and calls a function of each <called part>, declared by hand.
function(_scfa_calls_of target part)
  set(text "")
  set(calls "")
  foreach(called IN LISTS ARGN)
    string(MAKE_C_IDENTIFIER "${called}" called)
    string(APPEND text "void ${called}_is_here();\n")
    string(APPEND calls "  ${called}_is_here();\n")
  endforeach()
  set(source "${CMAKE_CURRENT_BINARY_DIR}/${target}.cpp")
  scfa_write("${source}" CONTENT "${text}\nvoid ${target}()\n{\n${calls}}\n"
    WHY "each part calls a function of every other one, declared by hand, so that only the permitted links join")
  scfa_target(${target} KIND SHARED EXCLUDE_FROM_ALL
    FOR "calls, declared by hand, the functions of the parts it may not use from the part ${part}"
    SOURCES "${source}")
  string(MAKE_C_IDENTIFIER "${part}" name)
  get_target_property(libraries links_${name} LINK_LIBRARIES)
  get_target_property(options links_${name} LINK_OPTIONS)
  if(libraries)
    target_link_libraries(${target} PRIVATE ${libraries})
  endif()
  if(options)
    target_link_options(${target} PRIVATE ${options})
  endif()
endfunction()

# _scfa_row_of_links(<rows> <part> <target>)
#
# Adds to <rows> what <target>, which stands for <part>, is linked with: read from the target when the build is written,
# so that a link which somebody adds anywhere, at any time, stands there too.
function(_scfa_row_of_links rows part target)
  set(${rows} "${${rows}}${part} $<JOIN:$<TARGET_PROPERTY:${target},LINK_LIBRARIES>, >\n" PARENT_SCOPE)
endfunction()

# Makes a library that calls the functions of each part from each part, the permitted ones and the forbidden ones, and
# registers the test that expects the linker to miss each forbidden function by its name.
function(scfa_architecture_guard_calls_by_hand)
  # LLVM's linker stops after twenty missing functions; the others name all. Its form for Windows writes the option in its
  # own way and only warns of the other one, so a trial would choose the wrong one.
  set(name_all "")
  if(CMAKE_CXX_COMPILER_LINKER_ID STREQUAL "LLD")
    if(CMAKE_CXX_COMPILER_LINKER_FRONTEND_VARIANT STREQUAL "MSVC")
      set(name_all LINKER:/errorlimit:0)
    else()
      set(name_all LINKER:--error-limit=0)
    endif()
  endif()
  scfa_architecture_guard_parts(
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../tools/architecture-guard/architecture.module")
  set(expected "")
  set(links "")
  foreach(part IN LISTS PARTS)
    string(MAKE_C_IDENTIFIER "${part}" name)
    _scfa_calls_of(permitted_${name} "${part}" ${USES_${part}})
    set_property(GLOBAL APPEND PROPERTY SCFA_ARCHITECTURE_GUARD_PERMITTED permitted_${name})
    _scfa_row_of_links(links "${part}" links_${name})

    set(others ${PARTS})
    list(REMOVE_ITEM others "${part}" ${USES_${part}})
    _scfa_calls_of(forbidden_${name} "${part}" ${others})
    target_link_options(forbidden_${name} PRIVATE ${name_all})
    list(TRANSFORM others REPLACE "[^A-Za-z0-9]" "_")
    list(JOIN others " " others)
    string(APPEND expected "forbidden_${name} ${others}\n")
  endforeach()

  # What the build links each part with, for the test that compares it with what the program itself reads. The planted row
  # is the innermost part's with a link to the next one, added when the row stands already.
  list(GET PARTS 0 inner)
  list(GET PARTS 1 outer)
  string(MAKE_C_IDENTIFIER "${outer}" outer)
  _scfa_calls_of(planted_link "${inner}")
  set(planted "")
  _scfa_row_of_links(planted "${inner}" planted_link)
  target_link_libraries(planted_link PRIVATE links_${outer})
  file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/links.txt" CONTENT "${links}")
  file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/planted-link.txt" CONTENT "${planted}")

  set(expected_file "${CMAKE_CURRENT_BINARY_DIR}/expected.txt")
  scfa_write("${expected_file}" CONTENT "${expected}"
    WHY "the test links each forbidden library and expects the linker to miss each function by name")
  scfa_test_cmake(architecture-guard-forbidden-calls
    BREAKS "a part links a function of a part it may not use, declared by hand"
    COMMAND "-DBUILD=${PROJECT_BINARY_DIR}" "-DEXPECTED=${expected_file}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/forbidden-calls.cmake"
    READS calls-by-hand/forbidden-calls.cmake)
endfunction()
scfa_architecture_guard_calls_by_hand()
