// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_POSIX

#include "platform/posix/FatalSignals.h"

#include "platform/posix/Backtrace.h"
#include "platform/posix/FunctionName.h"

#include <algorithm>
#include <array>
#include <cstdio>

#include <pthread.h>
#include <unistd.h>

namespace
{
  constexpr std::array kFatalSignals{SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT};

  constinit std::array<struct sigaction, kFatalSignals.size()> gEarlierActions{};
  constinit platform::posix::SignalHandler gHandler = nullptr; // the last one that TakeFatalSignals got

  /// Until a program takes the signals itself: async-signal-safe but for the reading of the names.
  void WriteStack(
    const int signalNumber,
    siginfo_t* const info,
    void* const context
  )
  {
    platform::posix::KeepStoppedAt(context);
    char line[128];
    const int length = std::snprintf(
      line,
      sizeof(line),
      "fatal signal %d at address %p before the diagnostic hooks; stack:\n",
      signalNumber,
      info->si_addr
    );
    (void)::write(2, line, static_cast<std::size_t>(length));
    void* frames[64];
    const int count = platform::posix::Backtrace(frames, static_cast<int>(std::size(frames)));
    platform::posix::BacktraceSymbolsFd(frames, count, 2);
    platform::posix::PassOnFatalSignal(signalNumber, info);
  }

  // Priority 100: before the reflection pre-registration phase (101, StaticInitPhase.h).
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wprio-ctor-dtor"
  __attribute__((constructor(100))) void InstallAtTheStart()
  {
    platform::posix::TakeFatalSignals(&WriteStack, SA_RESETHAND);
  }
#pragma clang diagnostic pop
} // namespace

void platform::posix::TakeFatalSignals(
  const SignalHandler handler,
  const int flags
) noexcept
{
  struct sigaction action{};
  action.sa_sigaction = handler;
  action.sa_flags = SA_SIGINFO | SA_NODEFER | flags;
  sigemptyset(&action.sa_mask);
  for (std::size_t index = 0; index < kFatalSignals.size(); ++index) {
    struct sigaction earlier{};
    if (
      ::sigaction(kFatalSignals[index], &action, &earlier) == 0 && earlier.sa_sigaction != handler &&
      earlier.sa_sigaction != gHandler
    ) {
      gEarlierActions[index] = earlier;
    }
  }
  gHandler = handler;
}

void platform::posix::PassOnFatalSignal(
  const int signalNumber,
  const siginfo_t* const info
) noexcept
{
  const auto found = std::find(kFatalSignals.begin(), kFatalSignals.end(), signalNumber);
  (void)::sigaction(signalNumber, &gEarlierActions[static_cast<std::size_t>(found - kFatalSignals.begin())], nullptr);
  if (info->si_code <= 0) {
    sigset_t only{};
    sigemptyset(&only);
    sigaddset(&only, signalNumber);
    (void)::pthread_sigmask(SIG_BLOCK, &only, nullptr); // until the handler returns
    (void)::raise(signalNumber);
  }
}

#endif // SCFA_PLATFORM_POSIX
