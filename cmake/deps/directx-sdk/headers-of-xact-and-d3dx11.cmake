include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The DirectX SDK of June 2010, for two headers that the system layer has not: xact3.h, the game's sound, and d3dx11tex.h.
# Every other header and each import library of DirectX comes from the system layer, so nothing of the SDK is linked.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <out> to the option that puts the headers of the DirectX SDK behind all others: a header that both have is the layer's.
function(scfa_directx_sdk_headers_last out)
  set(${out} "$<$<COMPILE_LANGUAGE:C,CXX>:-idirafter${SCFA_DXSDK_DIR}/Include>" PARENT_SCOPE)
endfunction()
