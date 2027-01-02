include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Locates the dependencies of the checkout.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

function(scfa_dependencies_location)
  set(SCFA_DEPENDENCIES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dependencies" CACHE PATH
    "Third-party tree (dependencies/ in the repository)")
  option(SCFA_FETCH_DEPENDENCIES "Fetch and patch dependencies/ at configure time" ON)
  return(PROPAGATE SCFA_DEPENDENCIES_DIR SCFA_FETCH_DEPENDENCIES)
endfunction()

function(scfa_directx_sdk_location)
  set(SCFA_DXSDK_DIR "${SCFA_DEPENDENCIES_DIR}/dxsdk" CACHE PATH "The headers of the DirectX SDK of June 2010, for xact3.h and d3dx11tex.h")
  if(NOT EXISTS "${SCFA_DXSDK_DIR}/Include/xact3.h")
    scfa_fault(option-row FOUND "SCFA_DXSDK_DIR=${SCFA_DXSDK_DIR} has no Include/xact3.h"
      NEEDED "the headers of the DirectX SDK of June 2010" NEXT "Configure with SCFA_FETCH_DEPENDENCIES=ON, which fetches them")
  endif()
  return(PROPAGATE SCFA_DXSDK_DIR)
endfunction()
