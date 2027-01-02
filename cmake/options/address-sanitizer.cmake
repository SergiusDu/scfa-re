include_guard(GLOBAL)
# scfa-re: System and runtime support for the Supreme Commander: Forged Alliance engine.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Clang's Windows GNU driver selects the import and thunk libraries. The game stages the matching DLL.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#windows-instrumentation-runtimes
include("${CMAKE_CURRENT_LIST_DIR}/../base/long-lists.cmake")

function(scfa_windows_asan_dll_name out)
  set(${out} libclang_rt.asan_dynamic.dll PARENT_SCOPE)
endfunction()

function(_scfa_windows_asan_runtime out)
  set(${out} "${SCFA_CXX_LIBRARY}/lib/${CMAKE_CXX_COMPILER_TARGET}" PARENT_SCOPE)
endfunction()

function(scfa_windows_asan_import_library out)
  _scfa_windows_asan_runtime(runtime)
  scfa_windows_asan_dll_name(dll)
  set(${out} "${runtime}/${dll}.a" PARENT_SCOPE)
endfunction()

function(scfa_prepare_windows_address_sanitizer)
  _scfa_windows_asan_runtime(runtime)
  scfa_windows_asan_dll_name(dll)
  foreach(file IN ITEMS "${dll}" "${dll}.a" libclang_rt.asan_dynamic_runtime_thunk.a)
    if(NOT EXISTS "${runtime}/${file}")
      scfa_fault(compiler-not-pinned FOUND "the Windows target resource bundle lacks ${runtime}/${file}"
        NEEDED "the AddressSanitizer runtime from the pinned LLVM source"
        NEXT "Configure with the project-built Windows resource bundle, or provide the runtime in the named bundle")
    endif()
  endforeach()
  cmake_language(DEFER DIRECTORY "${PROJECT_SOURCE_DIR}" CALL _scfa_asan_dll_beside_programs)
endfunction()

# The first import library initializes the sanitizer before other DLLs. The second import library and the complete
# thunk archive resolve the instrumented code after the C++ library.
function(scfa_check_windows_asan_link_order)
  set(remaining ${ARGN} "-###")
  scfa_take_part(driver remaining)
  if(remaining)
    scfa_fault(option-effect FOUND "the Windows AddressSanitizer link probe exceeds the command line budget"
      NEEDED "one complete Clang link command" NEXT "Remove repeated options from the link probe")
  endif()
  scfa_ask(ignored WHY "where Clang places the Windows AddressSanitizer libraries" ENDS 0
    COMMAND ${driver} ERROR_VARIABLE trace)
  string(REGEX MATCH "[^\r\n]*ld[.]lld([.]exe)?\" [^\r\n]+" command "${trace}")
  separate_arguments(words NATIVE_COMMAND "${command}")
  list(TRANSFORM words REPLACE "^.*[/\\\\]" "")
  list(FILTER words INCLUDE REGEX "^(libclang_rt[.]asan_dynamic([.]dll|_runtime_thunk)[.]a|(dll)?crt2[.]o|Call[.]obj|-lc[+][+]|--(require-defined|whole-archive|no-whole-archive)|_+asan_seh_interceptor)$")
  set(expected "^libclang_rt[.]asan_dynamic[.]dll[.]a;(dll)?crt2[.]o;Call[.]obj;-lc[+][+];")
  string(APPEND expected "libclang_rt[.]asan_dynamic[.]dll[.]a;libclang_rt[.]asan_dynamic_runtime_thunk[.]a;")
  string(APPEND expected "--require-defined;_+asan_seh_interceptor;--whole-archive;libclang_rt[.]asan_dynamic_runtime_thunk[.]a;--no-whole-archive$")
  if(NOT "${words}" MATCHES "${expected}")
    scfa_fault(option-effect FOUND "the Windows AddressSanitizer link has this sequence: ${words}"
      NEEDED "the DLL before startup, the import library after C++ and the entire runtime thunk"
      NEXT "Look at the MinGW link in ${CMAKE_CXX_COMPILER}'s -### output")
  endif()
endfunction()

# Windows looks for a program's DLL beside it. Tests are not the only programs: the build starts its own tools too, so
# each program, and each DLL that is linked here, waits until the DLL is there.
function(_scfa_asan_programs out directory)
  set(programs "")
  get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target IN LISTS targets)
    get_target_property(type ${target} TYPE)
    if(type MATCHES "^(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY)$")
      list(APPEND programs ${target})
    endif()
  endforeach()
  get_property(children DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
  foreach(child IN LISTS children)
    _scfa_asan_programs(more "${child}")
    list(APPEND programs ${more})
  endforeach()
  set(${out} "${programs}" PARENT_SCOPE)
endfunction()

function(_scfa_asan_dll_beside_programs)
  _scfa_windows_asan_runtime(runtime)
  scfa_windows_asan_dll_name(name)
  set(dll "${runtime}/${name}")
  _scfa_asan_programs(programs "${PROJECT_SOURCE_DIR}")
  set(copies "")
  foreach(program IN LISTS programs)
    get_target_property(folder ${program} RUNTIME_OUTPUT_DIRECTORY)
    if(NOT folder)
      get_target_property(folder ${program} BINARY_DIR)
    endif()
    list(APPEND copies "${folder}/${name}")
  endforeach()
  list(REMOVE_DUPLICATES copies)
  foreach(copy IN LISTS copies)
    add_custom_command(OUTPUT "${copy}" DEPENDS "${dll}"
      COMMAND "${CMAKE_COMMAND}" -E copy "${dll}" "${copy}" VERBATIM)
  endforeach()
  add_custom_target(scfa_asan_dll DEPENDS ${copies})
  foreach(program IN LISTS programs)
    add_dependencies(${program} scfa_asan_dll)
    # The linker's command names them, which is no reason for Ninja to link anew after an update of the compiler.
    set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS
      "${runtime}/${name}.a" "${runtime}/libclang_rt.asan_dynamic_runtime_thunk.a")
  endforeach()
endfunction()
