// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

#include "../PlatformDefines.h"

#if SCFA_PLATFORM_POSIX

#include <csignal>

namespace platform::posix
{
  using SignalHandler = void (*)(int signalNumber, siginfo_t* info, void* context);

  /**
   * @brief Lets `handler` have the signals that end a program for a fault: SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT.
   *
   * A program that has this file in it writes the signal and the raw stack to stderr from its start on, before anything
   * calls this: so a fault in the making of its static objects, and one in a test without the engine, names its
   * function.
   *
   * @param flags of sigaction(2), beside SA_SIGINFO and SA_NODEFER. With the latter a fault in the handler itself comes
   * to the handler too: the kernel would end the process at once for a signal that is blocked.
   */
  void TakeFatalSignals(SignalHandler handler, int flags) noexcept;

  /**
   * @brief Gives the signal to what took it before this file, once the handler that calls this has returned.
   *
   * On Android that is the system's own handler, which writes its record of the crash and lets Android know of one,
   * elsewhere the default action or a memory checker. It gets the signal in the code that was interrupted, so that the
   * stack is the crash's own: a fault happens again by itself there, with its address; what was sent (abort's) is sent
   * again.
   */
  void PassOnFatalSignal(int signalNumber, const siginfo_t* info) noexcept;
} // namespace platform::posix

#endif // SCFA_PLATFORM_POSIX
