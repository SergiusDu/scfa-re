// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

/**
 * D3DX10 of the DirectX SDK of June 2010: its asynchronous, core and texture parts.
 */
#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
// All that the headers below include themselves, read before the annotations are defined.
#include <cfloat>
#include <climits>
#include <new>
#include <d3d10.h>

#include "platform/windows/directx-sdk/DefineSdkAnnotations.inc"
#include <d3dx10async.h>
#include <d3dx10core.h>
#include <d3dx10tex.h>
#include "platform/windows/directx-sdk/UndefineSdkAnnotations.inc"
#endif
