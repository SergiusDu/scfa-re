include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Declares the standalone Windows CRT comparison without any engine objects.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/programs/properties/shipped-program.cmake")

function(scfa_register_windows_crt_program_coverage)
  scfa_test_cmake(windows_crt_inventory_rows BREAKS "a CRT inventory row lacks its provider group, reason or simulation reach"
    LABEL Launch READS tests/windows/crt cmake/deps/cxx-library/windows-crt-inventory.cmake
      cmake/deps/cxx-library/windows-crt-symbols.cmake
    COMMAND -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/inventory-rows.cmake")
  if(SCFA_PLATFORM_WINDOWS)
    scfa_test_cmake(windows_crt_dll_families BREAKS "a foreign Windows CRT provider can satisfy the game's import check"
      LABEL Launch READS tests/windows/crt/providers cmake/programs/properties/check-windows-crt-imports.cmake
        cmake/deps/cxx-library/windows-crt-inventory.cmake cmake/deps/cxx-library/windows-crt-symbols.cmake
      COMMAND "-DARCH=${SCFA_TARGET_ARCH}" "-DBUILD=${PROJECT_BINARY_DIR}" "-DCOMPILER=${CMAKE_C_COMPILER}"
        "-DDLLTOOL=${SCFA_LLVM_ROOT}/bin/llvm-dlltool${CMAKE_HOST_EXECUTABLE_SUFFIX}"
        "-DREADER=${SCFA_LLVM_ROOT}/bin/llvm-readobj${CMAKE_HOST_EXECUTABLE_SUFFIX}"
        "-DTARGET_TRIPLE=${CMAKE_CXX_COMPILER_TARGET}"
        -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/providers/prove-crt-dll-families.cmake")
  endif()
  scfa_test_cmake(windows_crt_program_coverage BREAKS "a new Windows game executable can be built without a CRT scope"
    LABEL Launch READS tests/windows/crt cmake/programs/properties cmake/deps/cxx-library/windows-crt-symbols.cmake
    COMMAND "-DBUILD=${PROJECT_BINARY_DIR}" "-DWORK=${PROJECT_BINARY_DIR}/windows-crt-program-coverage"
      "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/program-coverage.cmake")
endfunction()

function(scfa_add_windows_crt_byte_probe)
  if(NOT SCFA_PLATFORM_WINDOWS OR NOT SCFA_LLVM_ROOT)
    return()
  endif()
  scfa_shipped_program(scfa_windows_crt_byte_probe EXCLUDE_FROM_ALL
    FOR "compares the linked Windows byte operations with the system UCRT"
    SOURCES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/WindowsCrtByteProbe.cpp")
  if("THINLTO" IN_LIST SCFA_SWITCHES_ON)
    target_compile_definitions(scfa_windows_crt_byte_probe PRIVATE SCFA_CRT_PROBE_FORM="ThinLTO")
  else()
    target_compile_definitions(scfa_windows_crt_byte_probe PRIVATE SCFA_CRT_PROBE_FORM="machine")
  endif()
  scfa_ours(scfa_windows_crt_byte_probe)
  target_link_libraries(scfa_windows_crt_byte_probe PRIVATE scfa_codegen)

  scfa_shipped_program(scfa_windows_crt_import_plant EXCLUDE_FROM_ALL EXTERNAL_WINDOWS_DEBUG
    FOR "proves that a Windows link fails when a caller imports an unlisted CRT symbol"
    SOURCES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/WindowsCrtImportPlant.cpp")
  scfa_ours(scfa_windows_crt_import_plant)
  target_link_libraries(scfa_windows_crt_import_plant PRIVATE scfa_codegen)
endfunction()
