# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Gives the check the evidence emitted by the link of each ThinLTO game program.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/link-map.cmake")

function(scfa_link_optimization_arguments out program)
  set(here "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  set(check "${here}/check-link-optimization.cmake")
  set(exclusions "${here}/link-optimization-exclusions.cmake")
  set(map "")
  set(reader "")
  set(path_reader "")
  set(object_reader "")
  set(runtime "")
  set(system_layer "")
  set(elf_roots "")
  if(SCFA_PLATFORM_WINDOWS)
    set(format COFF)
    set(reader "${SCFA_LLVM_ROOT}/bin/llvm-pdbutil${CMAKE_HOST_EXECUTABLE_SUFFIX}")
    set(runtime "${SCFA_CXX_LIBRARY}")
    set(system_layer "${SCFA_SYSTEM_LAYER}")
    set(format_files "${here}/windows-link-modules.cmake" "${reader}")
    if(CMAKE_HOST_WIN32)
      set(path_reader "$<TARGET_FILE:scfa_gates>")
      add_dependencies(${program} scfa_gates)
      list(APPEND format_files "${path_reader}")
    endif()
  else()
    scfa_link_map_of(map ${program})
    set(format_files "${here}/mapped-object-origins.cmake")
    if(SCFA_PLATFORM_MACOS)
      set(format MachO)
      set(reader "${CMAKE_AR}")
      set(runtime "${SCFA_MACOS_LLVM_ROOT}")
      set(object_reader "${runtime}/bin/llvm-readobj")
      list(APPEND format_files "${reader}" "${object_reader}")
    elseif(SCFA_PLATFORM_ANDROID)
      set(format ELF)
      set(runtime "${SCFA_ANDROID_NDK}/toolchains/llvm/prebuilt")
      set(elf_roots "${runtime}")
    elseif(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID)
      set(format ELF)
      set(runtime "${SCFA_LINUX_LLVM_ROOT}")
      set(elf_roots "${runtime};/usr/lib;/lib;/usr/lib64;/lib64")
    else()
      scfa_fault(option-effect FOUND "${program}: no ThinLTO link-input evidence for ${CMAKE_SYSTEM_NAME}"
        NEEDED "a linker-produced list of input objects" NEXT "Register the linker format before building the game")
    endif()
  endif()
  set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${check}" "${exclusions}"
    "${here}/native-link-coverage.cmake" ${format_files})
  string(REPLACE ";" "|" elf_roots "${elf_roots}")
  set(${out} "-DLINK_FORMAT=${format}" "-DLINK_SYSTEM=${CMAKE_SYSTEM_NAME}" "-DARCH=${SCFA_TARGET_ARCH}" "-DIMAGE=$<TARGET_FILE:${program}>"
    "-DBUILD=${PROJECT_BINARY_DIR}" "-DSOURCES=${PROJECT_SOURCE_DIR}" "-DMAP=${map}" "-DLINK_READER=${reader}" "-DLINK_OBJECT_READER=${object_reader}"
    "-DLINK_PATH_READER=${path_reader}"
    "-DSYSTEM_LAYER=${system_layer}" "-DRUNTIME=${runtime}" "-DELF_ROOTS=${elf_roots}"
    "-DCXX_LIBRARY=${SCFA_CXX_LIBRARY}" PARENT_SCOPE)
endfunction()

function(scfa_check_link_optimization program)
  if(NOT "THINLTO" IN_LIST SCFA_SWITCHES_ON)
    return()
  endif()
  scfa_link_optimization_arguments(arguments ${program})
  scfa_step("${program}_link_optimization" AFTER ${program}
    DOES "Accounting for the native inputs of ${program}"
    BECAUSE "the link can accept machine code even when the game is optimized with ThinLTO"
    COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=${program}" ${arguments}
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check-link-optimization.cmake")
endfunction()
