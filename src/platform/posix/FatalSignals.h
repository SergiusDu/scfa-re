// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../PlatformDefines.h"

// Added in our engine implementation: the one way of a POSIX program to take the signals of a crash.
//
// A crash can come while its thread holds the heap's lock: glibc finds a block freed twice inside of free(), and
// abort() runs the handler right there. So a handler takes no memory. The first walk of a stack in a program does
// (glibc loads its unwinder then), which is why it is made here, before a handler is set.
//
// A program that has this file in it writes the signal and the raw stack to stderr from its start on, before anything
// takes the signals: so a fault in the making of its static objects, and one in a test without the engine, names its
// function (https://github.com/Draiget/scfa-re/issues/1076).

#if SCFA_PLATFORM_POSIX

#include <array>
#include <csignal>
#include <span>

namespace platform::posix
{
  /**
   * The signals of a crash. A compiler's trap is SIGILL on x86 and SIGTRAP on ARM64, where macOS ends a program with
   * a broken heap by one.
   */
  inline constexpr std::array kFatalSignals{SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGTRAP};

  using SignalHandler = void (*)(int signalNumber, siginfo_t* info, void* context);

  /**
   * Sets `handler` for each of `signals`, with `flags` beside SA_SIGINFO. The handler may walk the stack.
   * `earlier`, as long as `signals` or empty, gets what took them until now.
   * Returns the first signal that the system refused, whose number `errno` explains; 0 when it took all.
   */
  [[nodiscard]] int TakeSignals(
    SignalHandler handler,
    int flags,
    std::span<const int> signals = kFatalSignals,
    std::span<struct sigaction> earlier = {}
  ) noexcept;

  /**
   * Gives a signal to what took it before. For a handler too.
   */
  void GiveSignalBack(int signalNumber, const struct sigaction& earlier) noexcept;

  /**
   * Lets `handler` have every one of kFatalSignals, and keeps for PassOnFatalSignal what took them before this file.
   * `flags` stand beside SA_SIGINFO and SA_NODEFER. With the latter a fault in the handler itself comes to the handler
   * too: the kernel would end the process at once for a signal that is blocked.
   * Returns what TakeSignals returns.
   */
  [[nodiscard]] int TakeFatalSignals(SignalHandler handler, int flags) noexcept;

  /**
   * Gives the signal to what took it before this file, once the handler that calls this has returned.
   *
   * On Android that is the system's own handler, which writes its record of the crash and lets Android know of one,
   * elsewhere the default action or a memory checker. It gets the signal in the code that was interrupted, so that the
   * stack is the crash's own: a fault happens again by itself there, with its address; what was sent (abort's) is sent
   * again, and so is a trap, which x86 has behind it by then.
   */
  void PassOnFatalSignal(int signalNumber, const siginfo_t* info) noexcept;
} // namespace platform::posix

#endif // SCFA_PLATFORM_POSIX
