include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# How much memory the 32-bit game may use, and in which part of its address space the 64-bit game puts its heap.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")

# Gives each program that links <target> its address space and the size of its stacks. The 64-bit game has three forms,
# SCFA_X64_LARGE_ADDRESS: full, large-address-aware with high-entropy ASLR (the default); heap, large-address-aware with the
# image pinned low; none, the 2 GB image (/LARGEADDRESSAWARE:NO).
function(scfa_choose_address_space target scope)
  set(space address-space)
  if(SCFA_TARGET_ARCH STREQUAL "x64")
    set(SCFA_X64_LARGE_ADDRESS full CACHE STRING "x64 address-space mode: none, heap or full")
    set_property(CACHE SCFA_X64_LARGE_ADDRESS PROPERTY STRINGS none heap full)
    if(SCFA_X64_LARGE_ADDRESS STREQUAL "heap")
      set(space address-space-heap)
    elseif(NOT SCFA_X64_LARGE_ADDRESS STREQUAL "full")
      set(space address-space-none)
    endif()
  endif()
  scfa_target_takes(${target} ${scope} link ${space} stack-size heap-size)
endfunction()
