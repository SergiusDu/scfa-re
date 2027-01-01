// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

/**
 * The texture part of D3DX11 of the DirectX SDK of June 2010.
 */
#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
// All that the headers below include themselves, read before the annotations are defined.
#include <cfloat>
#include <climits>
#include <new>
#include <d3d11.h>

#include "platform/windows/directx-sdk/DefineSdkAnnotations.inc"
#include <d3dx11tex.h>
#include "platform/windows/directx-sdk/UndefineSdkAnnotations.inc"
#endif
