include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Declares a distributable executable together with the properties of its finished image.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../options/judge-settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../engine/links/link-map.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../engine/links/address-space-on-windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../engine/links/link-optimization-of.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-crt-imports.cmake")

function(scfa_shipped_program program)
  if(SCFA_PLATFORM_WINDOWS)
    scfa_require_windows_crt_inventory_program(${program})
  endif()
  cmake_parse_arguments(PARSE_ARGV 1 declaration "EXCLUDE_FROM_ALL;EXTERNAL_WINDOWS_DEBUG;START_ORDER" "FOR" "SOURCES")
  set(exclude "")
  if(declaration_EXCLUDE_FROM_ALL)
    set(exclude EXCLUDE_FROM_ALL)
  endif()
  scfa_target(${program} KIND EXECUTABLE FOR "${declaration_FOR}" SOURCES ${declaration_SOURCES} ${exclude})
  scfa_register_program_link_settings(${program})
  if(NOT SCFA_PLATFORM_LINUX OR NOT declaration_START_ORDER) # Android too
    scfa_check_link_optimization(${program})
  endif()
  if(NOT SCFA_PLATFORM_WINDOWS)
    return()
  endif()
  scfa_check_windows_crt_imports(${program})

  set(manifest_source "${PROJECT_SOURCE_DIR}/src/moho/app/MohoManifest.rc")
  set(manifest "${PROJECT_SOURCE_DIR}/src/moho/app/res/main.manifest")
  # GUARDED(behaviour): each shipped Windows executable owns an asInvoker process manifest.
  #   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
  #   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/programs/properties/check-windows-image.cmake
  #   To change it: repeat the missing-manifest probe and the Windows standard-user launch.
  if(NOT TARGET scfa_windows_process_manifest)
    scfa_target(scfa_windows_process_manifest KIND OBJECT FOR "the process manifest shared by Windows executables"
      SOURCES "${manifest_source}")
    set_property(SOURCE "${manifest_source}" APPEND PROPERTY OBJECT_DEPENDS "${manifest}")
  endif()
  target_link_libraries(${program} PRIVATE scfa_windows_process_manifest)
  scfa_target_takes(${program} PRIVATE link windows-shadow-stack)
  scfa_choose_address_space(${program} PRIVATE)
  scfa_named_options(stack_option link stack-size)
  scfa_named_options(heap_option link heap-size)
  string(REGEX REPLACE "^.*=" "" stack_reserve "${stack_option}")
  string(REGEX REPLACE "^.*=" "" heap_reserve "${heap_option}")
  set(external_debug OFF)
  if(SCFA_RELEASED OR declaration_EXTERNAL_WINDOWS_DEBUG)
    set(external_debug ON)
    scfa_target_takes(${program} PRIVATE link windows-external-debug)
  endif()

  set(reader "${SCFA_LLVM_ROOT}/bin/llvm-readobj${CMAKE_HOST_EXECUTABLE_SUFFIX}")
  set(pdb_reader "${SCFA_LLVM_ROOT}/bin/llvm-pdbutil${CMAKE_HOST_EXECUTABLE_SUFFIX}")
  scfa_link_map_of(map ${program})
  set(address_space full)
  if(SCFA_ARCH_X64 AND DEFINED SCFA_X64_LARGE_ADDRESS)
    set(address_space "${SCFA_X64_LARGE_ADDRESS}")
  endif()
  set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check-windows-image.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-resource.cmake" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-stack-canary.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-pdb-identity.cmake"
    "${manifest}" "${reader}" "${pdb_reader}")
  scfa_step("${program}_image_properties" AFTER ${program}
    DOES "Checking the finished Windows image of ${program}"
    BECAUSE "the PE header, the resource and the linker's map determine what actually ships"
    COMMAND "${CMAKE_COMMAND}" "-DIMAGE=$<TARGET_FILE:${program}>" "-DARCH=${SCFA_TARGET_ARCH}"
      "-DMANIFEST=${manifest}" "-DREADER=${reader}" "-DPDB_READER=${pdb_reader}" "-DMAP=${map}" "-DLIBRARY=${SCFA_CXX_LIBRARY}"
      "-DSTACK_RESERVE=${stack_reserve}" "-DHEAP_RESERVE=${heap_reserve}"
      "-DADDRESS_SPACE=${address_space}" "-DRELEASED=${external_debug}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check-windows-image.cmake")
endfunction()
