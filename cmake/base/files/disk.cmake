include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the disk of the checkout does with names.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <out> to ON when the checkout lies on a disk that takes Windows.h and windows.h for one file. It is the disk that
# decides and not the system: a Mac has both kinds, and Linux meets this one in WSL, where it reads a disk of Windows.
function(scfa_disk_ignores_case out)
  set(${out} OFF PARENT_SCOPE)
  if(EXISTS "${PROJECT_SOURCE_DIR}/cmakelists.TXT")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()
