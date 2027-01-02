include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The shader compiler DXC on Windows: Microsoft's release, whose two libraries lie beside the game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# Puts dxcompiler.dll and dxil.dll, which signs what the first compiles, beside <target>, in <directory>.
function(scfa_copy_dxc_release_beside target directory)
  set(release "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}")
  scfa_step(${target}_dxc DOES "Putting DXC beside ${target}" BECAUSE "Direct3D 12 and Vulkan compile their shaders with it"
    AFTER ${target}
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${release}/dxcompiler.dll" "${release}/dxil.dll" "${directory}")
endfunction()
