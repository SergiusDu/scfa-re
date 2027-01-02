include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Proves the runtime inventory rejects missing reasons and unknown provider groups and reach categories.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/deps/cxx-library/windows-crt-inventory.cmake")

function(scfa_prove_crt_inventory_rows)
  scfa_windows_crt_inventory(inventory)
  foreach(field IN ITEMS group reason reach)
    scfa_ask(refused WHY "reject a Windows CRT row with invalid ${field}" ENDS 1
      COMMAND "${CMAKE_COMMAND}" "-DINVALID_FIELD=${field}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/inventory-rows.cmake")
  endforeach()
endfunction()

if(DEFINED INVALID_FIELD)
  set(group runtime)
  set(reason "initializes the runtime")
  set(reach indirect)
  if(INVALID_FIELD STREQUAL "group")
    set(group unknown)
  elseif(INVALID_FIELD STREQUAL "reason")
    set(reason " ")
  elseif(INVALID_FIELD STREQUAL "reach")
    set(reach untraced)
  endif()
  scfa_check_windows_crt_ownership("${group}" "${reason}" "${reach}"
    "example|both|${group}|windows-ucrt|${reason}|${reach}|headless")
else()
  scfa_prove_crt_inventory_rows()
endif()
