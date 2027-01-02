// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "BuiltProgram.h"

#include <algorithm>
#include <bit>
#include <charconv>
#include <cstdint>
#include <expected>
#include <format>
#include <istream>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace benchmark_report
{

  struct WindowsFunctionRange
  {
    std::uint64_t address;
    std::uint64_t contributionEnd;
    std::uint32_t nameOffset;
    std::uint32_t nameLength;
  };

  static_assert(sizeof(WindowsFunctionRange) == 24);

  struct WindowsLinkMap
  {
    std::vector<WindowsFunctionRange> functions;
    std::string names;
  };

  /**
   * @brief Reads the LLD COFF map and converts code-symbol RVAs into the disassembler's virtual addresses.
   * @see [The finished programs, side by
   * side](https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-finished-programs-side-by-side)
   */
  [[nodiscard]] inline std::expected<WindowsLinkMap, std::string> ReadWindowsLinkMap(
    std::istream& input,
    const std::span<const ExecutableSection> sections
  )
  {
    std::string lineStorage;
    const auto read = [&]() {
      if (!std::getline(input, lineStorage)) {
        return false;
      }
      if (lineStorage.ends_with('\r')) {
        lineStorage.pop_back();
      }
      return true;
    };
    if (!read() || lineStorage != "Address  Size     Align Out     In      Symbol") {
      return std::unexpected("expected LLD COFF link map header (Address, Size, Align, Out, In, Symbol)");
    }

    const auto number = [](const std::string_view word, std::uint32_t& value, const int base) {
      const auto* const end = word.data() + word.size();
      const auto parsed = std::from_chars(word.data(), end, value, base);
      return parsed.ec == std::errc{} && parsed.ptr == end;
    };
    WindowsLinkMap map;
    std::vector<bool> seen(sections.size());
    std::optional<std::uint64_t> imageBase;
    std::uint64_t outputBegin = 0;
    std::uint64_t outputEnd = 0;
    std::uint64_t inputBegin = 0;
    std::uint64_t inputEnd = 0;
    bool outputSeen = false;
    bool inputSeen = false;
    bool executable = false;
    std::size_t lineNumber = 1;
    const auto badRow = [&]() {
      return std::unexpected(std::format("unrecognized LLD COFF link map row at line {}", lineNumber));
    };
    while (read()) {
      ++lineNumber;
      const std::string_view line = lineStorage;
      if (line.empty()) {
        continue;
      }
      std::uint32_t rva = 0;
      std::uint32_t size = 0;
      std::uint32_t align = 0;
      if (
        line.size() <= 24 || line[8] != ' ' || line[17] != ' ' || line[23] != ' ' ||
        !number(line.substr(0, 8), rva, 16) || !number(line.substr(9, 8), size, 16)
      ) {
        return badRow();
      }
      const auto alignment = line.substr(18, 5);
      const auto alignStart = alignment.find_first_not_of(' ');
      const auto columns = line.substr(24);
      const auto indent = columns.find_first_not_of(' ');
      if (
        indent == std::string_view::npos || alignStart == std::string_view::npos ||
        !number(alignment.substr(alignStart), align, 10)
      ) {
        return badRow();
      }
      const auto name = columns.substr(indent);
      const auto end = std::uint64_t{rva} + size;
      if (indent == 0 && std::has_single_bit(align) && name.find_first_of(" \t") == std::string_view::npos) {
        outputSeen = true;
        inputSeen = false;
        executable = false;
        outputBegin = rva;
        outputEnd = end;
        const auto section = std::ranges::find(sections, name, &ExecutableSection::name);
        if (section == sections.end()) {
          continue;
        }
        const auto index = static_cast<std::size_t>(section - sections.begin());
        if (
          seen[index] || section->size != size || section->address < rva ||
          section->address > std::numeric_limits<std::uint64_t>::max() - size ||
          (imageBase && section->address - rva != *imageBase)
        ) {
          return std::unexpected(std::format("LLD COFF link map disagrees with executable section {}", name));
        }
        seen[index] = true;
        imageBase = section->address - rva;
        executable = true;
      } else if (
        indent == 8 && outputSeen && std::has_single_bit(align) && name.contains(":(") && name.ends_with(')') &&
        rva >= outputBegin && end <= outputEnd
      ) {
        inputSeen = true;
        inputBegin = rva;
        inputEnd = end;
      } else if (indent == 16 && inputSeen && align == 0 && size == 0 && rva >= inputBegin && rva <= inputEnd) {
        if (!executable) {
          continue;
        }
        if (rva == inputEnd) {
          continue;
        }
        if (name.size() > std::numeric_limits<std::uint32_t>::max() - map.names.size()) {
          return badRow();
        }
        map.functions.push_back({
          *imageBase + rva,
          *imageBase + inputEnd,
          static_cast<std::uint32_t>(map.names.size()),
          static_cast<std::uint32_t>(name.size()),
        });
        map.names += name;
      } else {
        return badRow();
      }
    }
    if (!input.eof() || input.bad()) {
      return std::unexpected("could not read the complete LLD COFF link map");
    }
    if (std::ranges::find(seen, false) != seen.end()) {
      return std::unexpected("LLD COFF link map lacks an executable section of the program");
    }
    if (map.functions.empty()) {
      return std::unexpected("LLD COFF link map has no executable symbols");
    }
    if (!std::ranges::is_sorted(map.functions, {}, &WindowsFunctionRange::address)) {
      std::ranges::sort(map.functions, {}, &WindowsFunctionRange::address);
    }
    return map;
  }

} // namespace benchmark_report
