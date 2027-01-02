// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/PlatformDefines.h"

/**
 * Added in our engine implementation: `__argc` and `__argv`, the words that the program was started with, for all code
 * that reads them.
 * GUARDED(platform): only the C library of Windows has them.
 * - **Place:** https://github.com/Draiget/scfa-re/blob/master/docs/platforms/system/threads-and-programs.md#program-arguments
 * - **Differs:** on Windows <cstdlib> has both, as macros that call the C library; elsewhere they are variables of
 *   platform/posix/Win32Shim.cpp, which are set before the engine's own ones.
 * - **Right:** the words of the command line, the program first, as the original engine finds them.
 * - **Use:** `__argc` and `__argv` behind this header.
 * - **Never:** a declaration of your own: on Windows it names the macro.
 * - **Test:** ArgsFixture.FindsAnOptionIgnoringCase
 */
#if SCFA_PLATFORM_WINDOWS
#include <cstdlib>
#else
extern int __argc;
extern char** __argv;
#endif
