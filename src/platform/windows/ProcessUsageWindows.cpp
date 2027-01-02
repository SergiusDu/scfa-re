// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: Windows' answer to ProcessUsage.h and ThreadUsage.h.

#include "platform/ProcessUsage.h"
#include "platform/ThreadUsage.h"

#include "platform/Platform.h"

#include <psapi.h>

namespace platform::process
{
  namespace
  {
    /**
     * PROCESS_MEMORY_COUNTERS_EX2, which the headers of the system layer do not have:
     * https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters_ex2
     */
    struct CountersWithPrivateWorkingSet
    {
      PROCESS_MEMORY_COUNTERS_EX counters;
      SIZE_T PrivateWorkingSetSize;
      ULONG64 SharedCommitUsage;
    };
    static_assert(sizeof(CountersWithPrivateWorkingSet) == (sizeof(void*) == 8 ? 96 : 56));
  } // namespace

  Usage ReadUsage() noexcept
  {
    Usage usage;
    FILETIME created{};
    FILETIME ended{};
    FILETIME kernel{};
    FILETIME user{};
    if (::GetProcessTimes(::GetCurrentProcess(), &created, &ended, &kernel, &user) != FALSE) {
      const auto seconds = [](const FILETIME& time) {
        // In steps of 100 ns: https://learn.microsoft.com/en-us/windows/win32/api/minwinbase/ns-minwinbase-filetime
        return static_cast<double>((static_cast<std::uint64_t>(time.dwHighDateTime) << 32U) | time.dwLowDateTime) / 1e7;
      };
      usage.cpuSeconds = seconds(kernel) + seconds(user);
    }
    // PrivateWorkingSetSize is there from Windows 10 22H2 on; an older one refuses the larger structure.
    CountersWithPrivateWorkingSet counters{};
    if (
      ::K32GetProcessMemoryInfo(
        ::GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)
      ) != FALSE &&
      counters.PrivateWorkingSetSize != 0
    ) {
      usage.memory = counters.PrivateWorkingSetSize;
    } else {
      PROCESS_MEMORY_COUNTERS older{};
      if (::K32GetProcessMemoryInfo(::GetCurrentProcess(), &older, sizeof(older)) != FALSE) {
        usage.memory = older.WorkingSetSize;
      }
    }
    return usage;
  }

  std::uint64_t MemoryOfTheComputer() noexcept
  {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    return ::GlobalMemoryStatusEx(&status) != FALSE ? status.ullTotalPhys : 0U;
  }
} // namespace platform::process

namespace platform
{
  ThreadClock ThreadClock::OfThisThread() noexcept
  {
    ThreadClock clock;
    clock.mThread =
      reinterpret_cast<std::uintptr_t>(::OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, ::GetCurrentThreadId()));
    return clock;
  }

  double ThreadClock::Seconds() const noexcept
  {
    FILETIME created{};
    FILETIME ended{};
    FILETIME kernel{};
    FILETIME user{};
    if (
      mThread != 0 && ::GetThreadTimes(reinterpret_cast<HANDLE>(mThread), &created, &ended, &kernel, &user) != FALSE
    ) {
      const auto steps = [](const FILETIME& time) {
        return (static_cast<std::uint64_t>(time.dwHighDateTime) << 32U) | time.dwLowDateTime;
      };
      mLast = static_cast<double>(steps(kernel) + steps(user)) / 1e7; // steps of 100 ns
    }
    return mLast;
  }
} // namespace platform
