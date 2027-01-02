// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../PlatformDefines.h"

// Added in our engine implementation (Android port): the calling thread's return
// addresses, for the crash diagnostics and moho::PLAT_GetCallStack on POSIX. Linux and
// macOS take backtrace(3) and backtrace_symbols_fd(3) from their C library; bionic
// declares them only from Android 13 (API level 33), so Android walks the stack with the
// unwinder's _Unwind_Backtrace (platform/posix/Backtrace.cpp), which every C++ runtime
// with exceptions has.

#if SCFA_PLATFORM_POSIX

#if !SCFA_PLATFORM_ANDROID // bionic declares backtrace(3) from API level 33 only
#include <execinfo.h>
#endif

/**
 * GUARDED(platform): the functions that led to a place, for a report about a fault.
 * - **Place:** https://github.com/Draiget/scfa-re/blob/master/docs/platforms/system/threads-and-programs.md#call-stack
 * - **Differs:** Windows walks the stack by its debug library, with other registers on each processor, Linux and macOS
 * by backtrace, Android by its unwinder.
 * - **Right:** the innermost function first.
 * - **Use:** moho::PLAT_GetCallStack in the engine.
 * - **Never:** anything of the game by it: the addresses differ in every build.
 * - **Test:** CrashReport.EndsWhileAnotherThreadHoldsTheHeapLock,
 *   CrashReportDeathTest.ACrashInTheReportLeavesTheReasonAndTheStack,
 *   CrashReportDeathTest.ABrokenHeapEndsTheProgramBeforeItsHooks
 */
namespace platform::posix
{
#if SCFA_PLATFORM_ANDROID // the unwinder's walk, in Backtrace.cpp
  /**
   * Up to `maxFrames` return addresses of the calling thread, the innermost first, as
   * backtrace(3): frame 0 is an address in the function that called Backtrace.
   */
  [[nodiscard]] int Backtrace(void** frames, int maxFrames) noexcept;
#else
#if SCFA_PLATFORM_MACOS
  /**
   * @brief Puts the function that a signal stopped (StoppedAt in FunctionName.h) into a stack that has it not.
   *
   * backtrace(3) of macOS follows the frames, and a function that calls no other has none on ARM64: the stack of a
   * crash in it would begin with its caller.
   *
   * @return how many `frames` there are now, at most `maxFrames`.
   */
  [[nodiscard]] int AddStoppedFrame(void** frames, int count, int maxFrames) noexcept;
#endif

  /**
   * Inlined, so that frame 0 stays in the caller, as with backtrace(3) itself.
   */
  [[nodiscard, gnu::always_inline]] inline int Backtrace(
    void** const frames,
    const int maxFrames
  ) noexcept
  {
#if SCFA_PLATFORM_MACOS
    return AddStoppedFrame(frames, ::backtrace(frames, maxFrames), maxFrames);
#else
    return ::backtrace(frames, maxFrames);
#endif
  }
#endif

  /**
   * One line per frame on `fd`, as backtrace_symbols_fd(3): the module, the function and its
   * offset, and the address. Allocates nothing. It has the names of a program's own functions
   * (FunctionName.h), which the C libraries of Linux and Android do not find. A call that never
   * returns can be the last instruction of its function: the line names that one, not the next.
   */
  void BacktraceSymbolsFd(void* const* frames, int count, int fd) noexcept;
} // namespace platform::posix

#endif // SCFA_PLATFORM_POSIX
