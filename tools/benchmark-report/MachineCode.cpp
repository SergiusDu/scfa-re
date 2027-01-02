// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "MachineCode.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <tuple>
#include <utility>

namespace benchmark_report
{
  namespace
  {

    constexpr std::uint64_t Start = 14695981039346656037ULL;

    void Mix(
      std::uint64_t& digest,
      const char one
    )
    {
      digest = (digest ^ static_cast<unsigned char>(one)) * 1099511628211ULL;
    }

    bool IsDigit(
      const char one,
      const bool hexadecimal
    )
    {
      return (one >= '0' && one <= '9') || (hexadecimal && one >= 'a' && one <= 'f');
    }

    bool IsInName(
      const char one
    )
    {
      return (one >= '0' && one <= '9') || (one >= 'a' && one <= 'z') || (one >= 'A' && one <= 'Z') || one == '_' ||
        one == '%';
    }

  } // namespace

  std::expected<void, std::string> MachineCode::UseWindowsLinkMap(
    std::istream& input,
    const std::span<const ExecutableSection> sections
  )
  {
    auto map = ReadWindowsLinkMap(input, sections);
    if (!map) {
      return std::unexpected(std::move(map.error()));
    }
    mWindowsRanges = std::move(map->functions);
    mNames = std::move(map->names);
    mFunctions.reserve(mWindowsRanges.size());
    return {};
  }

  void MachineCode::AddInstruction(
    Function& function,
    const std::string_view text
  )
  {
    ++function.instructions;
    // Whom it calls is code. What the tool adds behind `;`, `#` or `//` is a remark on an address.
    for (std::size_t at = 0; at < text.size();) {
      if (IsDigit(text[at], false) && (at == 0 || !IsInName(text[at - 1]))) {
        const bool hexadecimal = text.substr(at).starts_with("0x");
        for (at += hexadecimal ? 2 : 0; at < text.size() && IsDigit(text[at], hexadecimal); ++at) {
          Mix(function.numbers, text[at]);
        }
        Mix(function.numbers, ' ');
        Mix(function.code, '0');
      } else {
        Mix(function.code, text[at++]);
      }
    }
    Mix(function.code, '\n');
  }

  void MachineCode::StoreWindowsFunction()
  {
    while (mWindowsNext < mWindowsAliasEnd) {
      const auto& alias = mWindowsRanges[mWindowsNext++];
      mWindowsFunction.name = alias.nameOffset;
      mWindowsFunction.length = alias.nameLength;
      mFunctions.push_back(mWindowsFunction);
    }
    mWindowsEnd = 0;
  }

  void MachineCode::WindowsInstruction(
    std::string_view line
  )
  {
    if (mWindowsAddressMismatch || mWindowsNext == mWindowsRanges.size()) {
      return;
    }
    const auto first = line.find_first_not_of(" \t");
    const auto colon = line.find(':');
    if (first == std::string_view::npos || colon == std::string_view::npos || first >= colon) {
      return;
    }
    std::uint64_t address = 0;
    const auto* const end = line.data() + colon;
    const auto parsed = std::from_chars(line.data() + first, end, address, 16);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
      return;
    }
    const auto instruction = line.find_first_not_of(" \t", colon + 1);
    if (instruction == std::string_view::npos) {
      return;
    }
    if (address < mWindowsLastInstruction) {
      mWindowsAddressMismatch = true;
      return;
    }
    mWindowsLastInstruction = address;
    if (mWindowsEnd != 0 && address >= mWindowsEnd) {
      StoreWindowsFunction();
    }
    if (mWindowsNext == mWindowsRanges.size()) {
      return;
    }
    if (mWindowsEnd == 0) {
      const auto& firstAlias = mWindowsRanges[mWindowsNext];
      if (address != firstAlias.address) {
        mWindowsAddressMismatch = address > firstAlias.address;
        return;
      }
      mWindowsEnd = firstAlias.contributionEnd;
      mWindowsAliasEnd = mWindowsNext + 1;
      while (mWindowsAliasEnd < mWindowsRanges.size() && mWindowsRanges[mWindowsAliasEnd].address == address) {
        mWindowsEnd = std::min(mWindowsEnd, mWindowsRanges[mWindowsAliasEnd++].contributionEnd);
      }
      if (mWindowsAliasEnd < mWindowsRanges.size()) {
        mWindowsEnd = std::min(mWindowsEnd, mWindowsRanges[mWindowsAliasEnd].address);
      }
      mWindowsFunction = {Start, Start, 0, 0, 0};
    }
    AddInstruction(mWindowsFunction, line.substr(instruction));
  }

  void MachineCode::Line(
    const std::string_view line
  )
  {
    if (!mWindowsRanges.empty()) {
      WindowsInstruction(line);
      return;
    }
    if (line.starts_with('<') && line.ends_with(">:")) {
      const auto name = line.substr(1, line.size() - 3);
      mFunctions.push_back({Start, Start, std::uint32_t(mNames.size()), std::uint32_t(name.size()), 0});
      mNames += name;
      return;
    }
    const auto begin = line.find_first_not_of(" \t");
    if (!mFunctions.empty() && begin != 0 && begin != std::string_view::npos) {
      AddInstruction(mFunctions.back(), line.substr(begin));
    }
  }

  void MachineCode::Read(
    std::string_view part
  )
  {
    for (auto end = part.find('\n'); end != std::string_view::npos; end = part.find('\n')) {
      auto line = part.substr(0, end);
      if (!mRest.empty()) {
        mRest += line;
        line = mRest;
      }
      Line(line.ends_with('\r') ? line.substr(0, line.size() - 1) : line);
      mRest.clear();
      part.remove_prefix(end + 1);
    }
    mRest += part;
  }

  std::string_view MachineCode::NameOf(
    const Function& function
  ) const
  {
    return std::string_view(mNames).substr(function.name, function.length);
  }

  std::expected<void, std::string> MachineCode::End()
  {
    if (!mRest.empty()) {
      Line(std::exchange(mRest, {}));
    }
    if (!mWindowsAddressMismatch) {
      StoreWindowsFunction();
    }
    if (mWindowsNext < mWindowsRanges.size()) {
      const auto& missing = mWindowsRanges[mWindowsNext];
      return std::unexpected(
        std::format(
          "no matching instruction address for LLD COFF symbol {} at {:#x}",
          std::string_view(mNames).substr(missing.nameOffset, missing.nameLength),
          missing.address
        )
      );
    }
    mWindowsRanges = std::vector<WindowsFunctionRange>{};
    std::ranges::sort(mFunctions, {}, [&](const Function& one) {
      return std::tuple(NameOf(one), one.code, one.numbers);
    });
    return {};
  }

  std::string MachineCode::Compare(
    const MachineCode& baseline,
    const MachineCode& candidate,
    const std::size_t shown,
    std::string& all
  )
  {
    if (baseline.mFunctions.empty() || candidate.mFunctions.empty()) {
      return "FUNCTIONS  not known: a program has no names in it\n";
    }
    struct Change
    {
      std::string_view what, name;
      std::uint32_t before, after;
    };
    std::vector<Change> changes;
    std::string withOtherNumbers;
    std::uint32_t equal = 0;
    std::uint32_t numbers = 0;
    std::uint32_t fresh = 0;
    std::uint32_t gone = 0;
    const auto& left = baseline.mFunctions;
    const auto& right = candidate.mFunctions;
    // Several functions can have one name, each file its own. Those with equal code are taken out first, the others go
    // in pairs.
    std::vector<const Function*> alone[2];
    for (std::size_t l = 0, r = 0; l < left.size() || r < right.size();) {
      const auto name = r == right.size() || (l < left.size() && baseline.NameOf(left[l]) <= candidate.NameOf(right[r]))
        ? baseline.NameOf(left[l])
        : candidate.NameOf(right[r]);
      alone[0].clear();
      alone[1].clear();
      while (true) {
        const bool hasLeft = l < left.size() && baseline.NameOf(left[l]) == name;
        const bool hasRight = r < right.size() && candidate.NameOf(right[r]) == name;
        if (!hasLeft && !hasRight) {
          break;
        }
        if (hasLeft && hasRight && left[l].code == right[r].code) {
          if (left[l].numbers == right[r].numbers) {
            ++equal;
          } else {
            ++numbers;
            withOtherNumbers += std::format(
              "  numbers {:>6} {:>7} instructions  {}\n", left[l].instructions, right[r].instructions, name
            );
          }
          ++l;
          ++r;
        } else if (hasLeft && (!hasRight || left[l].code < right[r].code)) {
          alone[0].push_back(&left[l++]);
        } else {
          alone[1].push_back(&right[r++]);
        }
      }
      for (std::size_t at = 0; at < std::max(alone[0].size(), alone[1].size()); ++at) {
        const auto before = at < alone[0].size() ? alone[0][at]->instructions : 0;
        const auto after = at < alone[1].size() ? alone[1][at]->instructions : 0;
        const bool isNew = at >= alone[0].size();
        const bool isGone = at >= alone[1].size();
        fresh += isNew;
        gone += isGone;
        changes.push_back({isNew ? "new" : isGone ? "gone" : "other", name, before, after});
      }
    }
    std::ranges::stable_sort(changes, std::ranges::greater{}, [](const Change& one) {
      return one.before > one.after ? one.before - one.after : one.after - one.before;
    });
    std::string text = std::format(
      "FUNCTIONS  {} with the same instructions, {} of them with other numbers (constants or addresses); {} with "
      "others, {} new, {} gone\n",
      equal + numbers,
      numbers,
      changes.size() - fresh - gone,
      fresh,
      gone
    );
    for (std::size_t at = 0; at < changes.size(); ++at) {
      const auto& one = changes[at];
      const auto line = std::format("  {:6} {:>7} {:>7} instructions  {}\n", one.what, one.before, one.after, one.name);
      all += line;
      if (at < shown) {
        text += line;
      }
    }
    all += withOtherNumbers;
    return text;
  }

} // namespace benchmark_report
