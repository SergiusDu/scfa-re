include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Attaches the CRT provider check to a shipped Windows program's link.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../engine/links/link-map.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/cxx-library/windows-crt-symbols.cmake")

function(scfa_require_windows_crt_inventory_program program)
  scfa_windows_crt_programs(programs)
  if(NOT program IN_LIST programs)
    scfa_fault(option-effect FOUND "Windows CRT inventory has no program ${program}"
      NEEDED "a CRT import scope for each shipped Windows executable"
      NEXT "Declare the program in windows-crt-symbols.cmake and record only its observed CRT imports")
  endif()
endfunction()

function(scfa_check_windows_crt_imports program)
  set(script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check-windows-crt-imports.cmake")
  set(archive "${SCFA_CXX_LIBRARY}/lib/${CMAKE_CXX_COMPILER_TARGET}/libllvmlibc.a")
  set(reader "${SCFA_LLVM_ROOT}/bin/llvm-readobj${CMAKE_HOST_EXECUTABLE_SUFFIX}")
  set(disassembler "${SCFA_LLVM_ROOT}/bin/llvm-objdump${CMAKE_HOST_EXECUTABLE_SUFFIX}")
  set(inventory "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../deps/cxx-library")
  scfa_link_map_of(map ${program})
  set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS
    "${script}" "${reader}" "${disassembler}" "${archive}"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-crt-callers.cmake"
    "${inventory}/windows-crt-inventory.cmake" "${inventory}/windows-crt-symbols.cmake")
  scfa_step("${program}_windows_crt_imports" AFTER ${program}
    DOES "Checking the Windows CRT imports of ${program}"
    BECAUSE "only the linked image reveals the runtime providers left after optimization"
    COMMAND "${CMAKE_COMMAND}" "-DIMAGE=$<TARGET_FILE:${program}>" "-DREADER=${reader}"
      "-DDISASSEMBLER=${disassembler}" "-DMAP=${map}" "-DPROGRAM=${program}" "-DARCH=${SCFA_TARGET_ARCH}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check-windows-crt-imports.cmake")
endfunction()
