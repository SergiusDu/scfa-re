// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// For the tests alone: a fault writes its stack to stderr before anybody handles it. GoogleTest catches the exception
// and names the test and a number, not the function. On POSIX platform/posix/FatalSignals.cpp does the same.

#include "platform/windows/Stack.h"

#include <array>
#include <atomic>
#include <csignal>
#include <cstdio>

namespace
{
  void WriteStack(
    const char* const what,
    const DWORD code,
    CONTEXT context // the walk changes it
  )
  {
    // The first ones of a process: a test may bring about many faults, and handle each.
    constinit static std::atomic<int> sLeft{3};
    if (sLeft.fetch_sub(1, std::memory_order_relaxed) <= 0) {
      return;
    }
    std::fprintf(stderr, "%s 0x%08lX, whoever handles it; stack:\n", what, code);
    if (platform::windows::SymbolsReady()) {
      std::array<std::uintptr_t, 32> frames{};
      const std::uint32_t count = platform::windows::WalkStack(::GetCurrentThread(), context, frames, platform::windows::StackNames::Symbols);
      for (std::uint32_t index = 0; index < count; ++index) {
        char line[512];
        platform::windows::DescribeCode(reinterpret_cast<const void*>(frames[index]), line, sizeof(line));
        std::fprintf(stderr, "  %s\n", line);
      }
    }
    (void)std::fflush(stderr);
  }

  LONG CALLBACK OnFault(
    EXCEPTION_POINTERS* const info
  )
  {
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    if (
      code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_ILLEGAL_INSTRUCTION || code == EXCEPTION_BREAKPOINT ||
      code == EXCEPTION_INT_DIVIDE_BY_ZERO || code == EXCEPTION_IN_PAGE_ERROR
    ) {
      WriteStack("fault", code, *info->ContextRecord);
    }
    return EXCEPTION_CONTINUE_SEARCH;
  }

  /// abort() is no exception on Windows. What the test itself sets for the signal takes this one's place.
  void OnAbort(
    const int signalNumber
  )
  {
    CONTEXT context{};
    ::RtlCaptureContext(&context);
    WriteStack("signal", static_cast<DWORD>(signalNumber), context);
  }

  [[maybe_unused]] const bool kInstalled = [] {
    // Last in the row, 0, which is still before GoogleTest: it catches in frames, and all handlers of this row come
    // first. AddressSanitizer maps its shadow memory by a fault that its own handler in this row answers. As the first
    // one, this handler would run for each of them, touch memory without a shadow itself, and come again until the
    // stack is used up: https://github.com/llvm/llvm-project/blob/main/compiler-rt/lib/asan/asan_win.cpp
    (void)::AddVectoredExceptionHandler(0, &OnFault);
    (void)std::signal(SIGABRT, &OnAbort);
    return true;
  }();
} // namespace
