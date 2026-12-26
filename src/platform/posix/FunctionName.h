// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#pragma once

#if SCFA_PLATFORM_POSIX

#include <cstddef>

namespace platform::posix
{
  /** Where an address of code lies: @ref DescribeCode writes it as text. */
  struct CodePlace
  {
    const char* file = nullptr; ///< the program or library, as the system loaded it; none when the address is in none
    std::size_t offset = 0;     ///< from where that file was loaded
    char function[384]{};       ///< its name as the linker has it, or "" when the file does not say it
    std::size_t functionOffset = 0; ///< from where the function starts
  };

  /**
   * @brief Finds the program or library and the function that hold `address`.
   *
   * dladdr(3) alone names only what a file offers to other files on Linux and Android, which is next to nothing of a
   * program. So the symbol table of the file itself is read there; a program that was stripped has none.
   *
   * @param address of the code.
   * @param returned whether a call returns to `address`, as in a stack. When the called function never does, its call
   * is the last instruction of the caller, and the address is already the start of another function: that of the byte
   *   before it counts, but where a signal stopped the program (@ref KeepStoppedAt).
   * @note For handlers of fatal signals: it allocates nothing and takes no lock beside dladdr's.
   */
  [[nodiscard]] CodePlace FindCode(const void* address, bool returned = false) noexcept;

  /**
   * @brief Keeps where a signal has stopped the program, for @ref FindCode.
   *
   * That address stands in the stack as the others do, but no call returns to it: the instruction there was about to
   * run. It can be the first one of its function, and the byte before it belongs to another.
   *
   * @param context the third argument of the signal's handler, which calls this before it takes the stack.
   */
  void KeepStoppedAt(const void* context) noexcept;

  /** @return the address of the last @ref KeepStoppedAt, or null. */
  [[nodiscard]] const void* StoppedAt() noexcept;
} // namespace platform::posix

#endif // SCFA_PLATFORM_POSIX
