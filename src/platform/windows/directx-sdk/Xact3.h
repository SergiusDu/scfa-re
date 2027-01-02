// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

/**
 * XACT 3 of the DirectX SDK of June 2010. On the other systems <xact3.h> is a header of our own.
 */
#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
// All that the headers below include themselves, read before the annotations are defined.
#include <cfloat>
#include <climits>
#include <windows.h>
#include <objbase.h>
#include <mmreg.h>
#if defined(__MINGW32__)
#include <comdecl.h>
#endif

#include "platform/windows/directx-sdk/DefineSdkAnnotations.inc"
#include <xact3.h>
#include "platform/windows/directx-sdk/UndefineSdkAnnotations.inc"
#else
#include <xact3.h>
#endif
