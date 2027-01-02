include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Vulkan on macOS: MoltenVK beside the programs that load it from there (VulkanLibrary, SystemPosix.h).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# The target scfa_moltenvk: a step of its own, so that a test which needs only this library doesn't build the client and
# DXC. Its property SCFA_FROM is the file that it copies.
function(scfa_add_moltenvk)
  if(NOT SCFA_PLATFORM_MACOS)
    return()
  endif()
  set(library "${SCFA_DEPENDENCIES_DIR}/MoltenVK/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib")
  scfa_copy_step(scfa_moltenvk DOES "copies MoltenVK beside the programs that load it from there"
    BECAUSE "a step of its own, so that a test which needs only this library doesn't build the client and DXC"
    IN "${library}" OUT "${CMAKE_CURRENT_BINARY_DIR}/libMoltenVK.dylib")
  set_target_properties(scfa_moltenvk PROPERTIES SCFA_FROM "${library}")
endfunction()
