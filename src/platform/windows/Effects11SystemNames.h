// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

/**
 * What the sources of Effects 11 (dependencies/FX11) take for granted from the headers of Microsoft's SDK, and the system
 * layer, mingw-w64, does not bring by itself. Each of those sources has it before its first line: the row effects11 of
 * cmake/settings/language.cmake.
 */
#include <cfloat>

#include <d3d11.h>
#include <d3d11shader.h>

#ifndef D3D11_DEFAULT_BORDER_COLOR_COMPONENT
#define D3D11_DEFAULT_BORDER_COLOR_COMPONENT (0.0f)
#endif

// https://learn.microsoft.com/en-us/windows/win32/api/d3d11shader/ne-d3d11shader-d3d11_shader_version_type
#ifndef D3D11_SHVER_GET_TYPE
#define D3D11_SHVER_VERTEX_SHADER 1
#define D3D11_SHVER_GET_TYPE(version) (((version) >> 16) & 0xffff)
#endif
