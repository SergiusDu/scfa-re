// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

/**
 * What Direct3D 11 says about a compiled shader, <d3d11shader.h>, with the ID of ID3D11ShaderReflection for `__uuidof` and
 * IID_PPV_ARGS. The system layer, mingw-w64, has the ID, but leaves out to connect the two.
 */
#include <windows.h>

#include <d3d11shader.h>

#if defined(__MINGW32__)
// IID_ID3D11ShaderReflection_v46, which the header takes for d3dcompiler_47.dll too.
static_assert(D3D_COMPILER_VERSION >= 46);
__CRT_UUID_DECL(ID3D11ShaderReflection, 0x8d536ca1, 0x0cca, 0x4956, 0xa8, 0x37, 0x78, 0x69, 0x63, 0x75, 0x55, 0x84)
#endif
