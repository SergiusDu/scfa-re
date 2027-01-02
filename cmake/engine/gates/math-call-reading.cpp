// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads the calls of the math that one printed object names, from its disassembly and its relocations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "math-call-reading.h"

#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <utility>

namespace scfa::gates::math
{
  std::string_view Trimmed(std::string_view text)
  {
    constexpr std::string_view blank = " \t";
    const std::size_t first = text.find_first_not_of(blank);
    return first == std::string_view::npos ? std::string_view{}
                                           : text.substr(first, text.find_last_not_of(blank) - first + 1);
  }

  std::string_view TakeLastWord(std::string_view& text)
  {
    text = Trimmed(text);
    const std::size_t at = text.find_last_of(" \t");
    const std::string_view word = at == std::string_view::npos ? text : text.substr(at + 1);
    text.remove_suffix(word.size());
    return word;
  }

  bool IsHex(std::string_view text)
  {
    return !text.empty() && text.find_first_not_of("0123456789abcdef") == std::string_view::npos;
  }

  bool HasUnderscore(ObjectForm form)
  {
    return form == ObjectForm::MachO || form == ObjectForm::CoffX86;
  }

  bool IsCoff(ObjectForm form)
  {
    return form == ObjectForm::Coff || form == ObjectForm::CoffX86;
  }

  std::string_view NameInC(std::string_view symbol, ObjectForm form)
  {
    if (constexpr std::string_view import = "__imp_"; IsCoff(form) && symbol.starts_with(import)) {
      symbol.remove_prefix(import.size());
    }
    if (HasUnderscore(form) && symbol.starts_with('_')) {
      symbol.remove_prefix(1);
    }
    if (IsCoff(form) && (symbol == "_hypot" || symbol == "_hypotf")) {
      symbol.remove_prefix(1);
    }
    return symbol;
  }

  std::string_view Referred(std::string_view line, ObjectForm form)
  {
    std::string_view symbol = TakeLastWord(line);
    const std::string_view kind = TakeLastWord(line);
    constexpr auto kinds =
      std::to_array<std::string_view>({"ARM64_RELOC_", "X86_64_RELOC_", "R_X86_64_", "R_AARCH64_", "IMAGE_REL_"});
    if (std::ranges::none_of(kinds, [kind](std::string_view start) { return kind.starts_with(start); })) {
      return {};
    }
    if (const std::size_t at = symbol.rfind("0x"); at != std::string_view::npos && at > 0 &&
        (symbol[at - 1] == '-' || symbol[at - 1] == '+') && IsHex(symbol.substr(at + 2))) {
      symbol = symbol.substr(0, at - 1);
    }
    return NameInC(symbol, form);
  }

  namespace
  {
    constexpr std::string_view kInitializer = "_GLOBAL__sub_I_";
  } // namespace

  Calls CallsIn(
    std::string_view disassembly, std::string_view relocations, ObjectForm form,
    const std::function<std::string(std::string_view address)>& nameAt
  )
  {
    Calls calls;
    std::set<std::string, std::less<>> code;
    std::string function = "?";
    std::string_view section;
    EachLine(disassembly, [&](std::string_view line) {
      constexpr std::string_view heading = "Disassembly of section ";
      if (line.starts_with(heading)) {
        section = line.substr(heading.size());
        section = section.substr(0, section.find_last_not_of(':') + 1);
        const std::size_t comma = section.rfind(','); // "__TEXT,__text" here, "__text" with the relocations
        code.emplace(comma == std::string_view::npos ? section : section.substr(comma + 1));
        return;
      }
      if (const std::size_t open = line.find(" <");
          open != std::string_view::npos && line.ends_with(">:") && IsHex(line.substr(0, open))) {
        function = line.substr(open + 2, line.size() - open - 4);
        if (form == ObjectForm::MachO) {
          // Apple's assembler labels the start of each section ltmp<number>. The function there is the symbol at that
          // address, and the static initialisers in __StaticInit have none.
          if (function.starts_with("ltmp")) {
            if (std::string named = nameAt(line.substr(0, open)); !named.empty()) {
              function = std::move(named);
            }
          }
          if (function.starts_with("ltmp") && section.ends_with("__StaticInit")) {
            function = kInitializer;
          }
        }
        if (HasUnderscore(form) && function.starts_with("__GLOBAL__")) {
          function.erase(0, 1);
        }
        return;
      }
      if (const std::string_view symbol = Referred(line, form); IsMathFunction(symbol)) {
        calls.emplace(symbol, Normalized(function));
      }
    });

    section = {};
    EachLine(relocations, [&](std::string_view line) {
      constexpr std::string_view heading = "RELOCATION RECORDS FOR [";
      if (line.starts_with(heading)) {
        section = line.substr(heading.size());
        section = section.substr(0, section.rfind(']'));
      } else if (const std::string_view symbol = Referred(line, form);
                 // What a profile counted names each function that was called: .llvm.call-graph-profile.
                 IsMathFunction(symbol) && !code.contains(section) && !section.starts_with(".llvm.")) {
        calls.emplace(symbol, kInData);
      }
    });
    return calls;
  }
} // namespace scfa::gates::math
