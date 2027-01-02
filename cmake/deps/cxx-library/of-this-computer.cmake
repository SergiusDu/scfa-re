include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a program for this computer itself is made with, brought before the toolchain file of this computer is read.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
include("${CMAKE_CURRENT_LIST_DIR}/make-once-for-windows.cmake")

# Before a project of <toolchain>, that of scfa_own_toolchain. What is there already costs a look. Linux and macOS find
# their C++ library beside the compiler or in the SDK. For the caller alone: the build may be for another processor.
function(scfa_prepare_own_cxx_library toolchain)
  if(toolchain MATCHES "/windows-clang-x64[.]cmake$")
    scfa_prepare_windows_stack(x64 "") # the floor, whatever the game is built for: it has to start here
    return(PROPAGATE SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY)
  endif()
endfunction()
