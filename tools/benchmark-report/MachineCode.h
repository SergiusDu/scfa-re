// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "WindowsLinkMap.h"

#include <cstdint>
#include <expected>
#include <istream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace benchmark_report
{

  /// The functions of a finished program, read from `llvm-objdump` disassembly. A large program's disassembly is
  /// streamed in parts and retained as instruction counts, digests and name ranges. Windows names come from the link
  /// map.
  class MachineCode
  {
  public:
    /** Supplies names and bounds for PE disassembly, which must include instruction addresses. */
    [[nodiscard]] std::expected<void, std::string>
    UseWindowsLinkMap(std::istream& input, std::span<const ExecutableSection> sections);

    /// Takes the next part of the text; it may end within a line.
    void Read(std::string_view part);

    /// Has to follow the last part.
    [[nodiscard]] std::expected<void, std::string> End();

    /// Writes what differs, a line for each function: those that one side alone has and those with other code, the
    /// largest change first. `all` gets every one, the answer the first `shown`.
    [[nodiscard]] static std::string
    Compare(const MachineCode& baseline, const MachineCode& candidate, std::size_t shown, std::string& all);

  private:
    struct Function
    {
      std::uint64_t code = 0; ///< the instructions with their registers, without any number
      std::uint64_t numbers =
        0; ///< the numbers in them: constants, and addresses, which move with what lies before the function
      std::uint32_t name = 0; ///< its place in `mNames`
      std::uint32_t length = 0;
      std::uint32_t instructions = 0;
    };

    static void AddInstruction(Function& function, std::string_view text);
    void Line(std::string_view line);
    void WindowsInstruction(std::string_view line);
    void StoreWindowsFunction();
    [[nodiscard]] std::string_view NameOf(const Function& function) const;

    std::string mNames;
    std::vector<Function> mFunctions; ///< sorted by name, then code, after End()
    std::string mRest;                ///< the line that the last part broke off in
    std::vector<WindowsFunctionRange> mWindowsRanges;
    std::size_t mWindowsNext = 0;
    std::size_t mWindowsAliasEnd = 0;
    std::uint64_t mWindowsEnd = 0;
    std::uint64_t mWindowsLastInstruction = 0;
    bool mWindowsAddressMismatch = false;
    Function mWindowsFunction;
  };

} // namespace benchmark_report
