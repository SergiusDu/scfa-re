// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BuiltProgram.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <iterator>
#include <set>

namespace benchmark_report
{
  namespace
  {

    /// Calls `each` with every line of `text`, without the blanks at both ends.
    void ForEachLine(
      const std::string_view text,
      const auto& each
    )
    {
      for (std::size_t from = 0; from < text.size();) {
        const auto end = std::min(text.find('\n', from), text.size());
        auto line = text.substr(from, end - from);
        from = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
          line.remove_suffix(1);
        }
        line.remove_prefix(std::min(line.find_first_not_of(" \t"), line.size()));
        if (!line.empty()) {
          each(line);
        }
      }
    }

    std::string Row(
      const std::string_view name,
      const std::uint64_t baseline,
      const std::uint64_t candidate
    )
    {
      const auto change = baseline == 0
        ? std::string("new")
        : std::format("{:+.2f} %", 100.0 * (double(candidate) / double(baseline) - 1.0));
      return std::format("  {:30} {:>14} {:>14}  {}\n", name, baseline, candidate, change);
    }

  } // namespace

  BuiltProgram ReadBuiltProgram(
    const std::string_view sections,
    const std::string_view libraries,
    const std::uint64_t bytes
  )
  {
    BuiltProgram program;
    program.bytes = bytes;
    std::uint64_t inSections = 0;
    ForEachLine(sections, [&](const std::string_view line) { // `<number> <name> <size, 16> <address> <kind>`
      const auto words = SplitCommand(line, true);
      std::uint64_t size = 0;
      if (
        words.size() >= 4 &&
        std::ranges::all_of(
          words[0],
          [](const char one) {
        return one >= '0' && one <= '9';
      }
        ) &&
        std::from_chars(words[2].data(), words[2].data() + words[2].size(), size, 16).ptr ==
          words[2].data() + words[2].size()
      ) {
        // What starts as zeros has a size and no bytes in the file. Apple's `__thread_bss` is called DATA all the same.
        const bool zeros = words.back() == "BSS" || words[1] == "__thread_bss";
        inSections += zeros ? 0 : size;
        // Apple's programs have `__const` in more than one segment, and the tool names the section alone.
        const std::string told = words[1] + (zeros ? ", not in the file" : "");
        std::string name = told;
        for (int more = 2; program.sections.contains(name); ++more) {
          name = std::format("{} ({})", told, more);
        }
        program.sections[name] = size;
        if (words.size() >= 5 && (words[4] == "TEXT" || words[4] == "TEXT,")) {
          std::uint64_t address = 0;
          const auto* const end = words[3].data() + words[3].size();
          if (
            const auto parsed = std::from_chars(words[3].data(), end, address, 16);
            parsed.ec == std::errc{} && parsed.ptr == end
          ) {
            program.executableSections.push_back({words[1], address, size});
          }
        }
      }
    });
    program.outside = bytes - std::min(bytes, inSections);
    ForEachLine(libraries, [&](std::string_view line) {
      constexpr std::string_view OfWindows = "DLL Name: ";
      if (line.starts_with(OfWindows)) {
        line.remove_prefix(OfWindows.size());
      } else if (line.starts_with("NEEDED ")) {
        line.remove_prefix(line.find_first_not_of(' ', 7));
      } else if (const auto version = line.find(" (compatibility version"); version != std::string_view::npos) {
        line = line.substr(0, version);
      } else {
        return;
      }
      program.libraries.emplace_back(line);
    });
    std::ranges::sort(program.libraries);
    return program;
  }

  std::string CompareBuiltPrograms(
    const BuiltProgram& baseline,
    const BuiltProgram& candidate
  )
  {
    std::string text = std::format("RESULT     {:21} {:>14} {:>14}\n", "in bytes", "baseline", "candidate");
    text += Row("the program", baseline.bytes, candidate.bytes);
    std::set<std::string> names;
    for (const auto* const side : {&baseline, &candidate}) {
      for (const auto& [name, size] : side->sections) {
        names.insert(name);
      }
    }
    std::uint32_t equal = 0;
    for (const auto& name : names) {
      const auto size = [&](const BuiltProgram& side) {
        return side.sections.contains(name) ? side.sections.at(name) : 0;
      };
      if (size(baseline) == size(candidate)) {
        ++equal;
      } else {
        text += Row(name, size(baseline), size(candidate));
      }
    }
    if (baseline.outside != candidate.outside) {
      text += Row("outside of sections", baseline.outside, candidate.outside);
    }
    text += std::format("  {} more sections of equal size\n", equal);
    for (const auto& [one, other, whose] :
         {std::tuple{&baseline, &candidate, "baseline"}, std::tuple{&candidate, &baseline, "candidate"}}) {
      std::vector<std::string> alone;
      std::ranges::set_difference(one->libraries, other->libraries, std::back_inserter(alone));
      for (const auto& library : alone) {
        text += std::format("  the {} alone asks the system for {}\n", whose, library);
      }
    }
    return text;
  }

} // namespace benchmark_report
