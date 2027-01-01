// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
// Stacks and the names in them on Windows, for the engine's crash report and for the tests. POSIX:
// platform/posix/Backtrace.h.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <dbghelp.h>

namespace platform::windows
{
  /** @return whether dbghelp has the names of this process. It loads them once; the other threads do not wait for that.
   */
  [[nodiscard]] bool SymbolsReady();

  /**
   * How a stack is read and its addresses are named. WithoutLoader takes neither dbghelp's symbols nor the loader lock,
   * which a frozen thread may hold for good: "module+0x<offset>", for the build's symbols.
   */
  enum class StackNames : std::uint8_t
  {
    Symbols,
    WithoutLoader,
  };

  /** Writes `address module+0xoffset function+0xoffset (file:line)` to `out`, as much of it as is known and fits. */
  void DescribeCode(const void* address, char* out, std::size_t outBytes);

  /** Writes `address module+0xoffset` to `out`, as StackNames::WithoutLoader has it. */
  void DescribeCodeWithoutLoader(std::uintptr_t address, char* out, std::size_t outBytes);

  /**
   * @brief The addresses of the code that `thread` is in, the innermost first.
   *
   * A return address is one less than it stands in the stack, and so in the call: that can be the last instruction of
   * its function.
   *
   * @param thread this one, or one that is suspended.
   * @param context its registers. The walk changes them.
   * @param read reads the memory of the stack, for a thread that runs again and whose stack was copied before.
   * @param names whether the walk may ask dbghelp for the modules and functions that it passes.
   * @return how many `frames` were written.
   */
  [[nodiscard]] std::uint32_t WalkStack(
    HANDLE thread,
    CONTEXT& context,
    std::span<std::uintptr_t> frames,
    PREAD_PROCESS_MEMORY_ROUTINE64 read = nullptr,
    StackNames names = StackNames::Symbols
  );
} // namespace platform::windows
