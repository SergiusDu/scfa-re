// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What a function is called on each system: function-spelling.h.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md
#include "function-spelling.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace scfa::gates::math
{
  namespace
  {
    void Replace(std::string& name, std::string_view from, std::string_view to)
    {
      for (std::size_t at = name.find(from); at != std::string::npos; at = name.find(from, at + to.size())) {
        name.replace(at, from.size(), to);
      }
    }

    std::string_view Trimmed(std::string_view name)
    {
      const auto start = name.find_first_not_of(" \t\r\n");
      if (start == std::string_view::npos) {
        return {};
      }
      return name.substr(start, name.find_last_not_of(" \t\r\n") - start + 1);
    }

    /**
     * Where the name of a function begins that Windows' demangler wrote: after its result and the way it is called.
     */
    std::size_t NameAfterTheCall(
      std::string_view function
    )
    {
      constexpr auto ways =
        std::to_array<std::string_view>({" __cdecl ", " __thiscall ", " __fastcall ", " __stdcall ", " __vectorcall "});
      int depth = 0;
      for (std::size_t at = 0; at < function.size(); ++at) {
        depth += function[at] == '<' ? 1 : function[at] == '>' ? -1 : 0;
        for (const std::string_view way : ways) {
          if (depth == 0 && function.substr(at).starts_with(way)) {
            return at + way.size();
          }
        }
      }
      return 0;
    }

    /**
     * `public: void __cdecl A::f(struct B *)const ` as the other systems write it, `A::f(B*) const`.
     */
    std::string FromWindows(
      std::string_view function
    )
    {
      const std::size_t start = NameAfterTheCall(function);
      if (start == 0) {
        return std::string(function);
      }
      const std::string_view rest = Trimmed(function.substr(start));
      // Of a lambda in a function: "`void __cdecl f(int)'::`1'::<lambda_10>::operator()(void)const".
      if (const std::size_t lambda = rest.rfind("::<lambda_"); rest.starts_with('`') && lambda != std::string_view::npos) {
        const std::size_t end = rest.rfind("'::`", lambda);
        if (end != std::string_view::npos && rest.find(">::operator()(", lambda) != std::string_view::npos) {
          return FromWindows(rest.substr(1, end - 1));
        }
      }
      std::string name(rest);
      // A namespace without a name, which a type has with a number of its file: "struct 0x5A7AE12D::SkewClock".
      Replace(name, "`anonymous namespace'", "(anonymous namespace)");
      for (std::size_t at = name.find("0x"); at != std::string::npos; at = name.find("0x", at + 1)) {
        const std::size_t end = name.find_first_not_of("0123456789ABCDEFabcdef", at + 2);
        // the number has no leading zeros, so it can be shorter than eight digits
        if (end > at + 2 && end <= at + 10 && name.compare(end, 2, "::") == 0) {
          name.replace(at, end - at, "(anonymous namespace)");
        }
      }
      for (const std::string_view kind : {"struct ", "class ", "enum ", "union "}) {
        for (std::size_t at = name.find(kind); at != std::string::npos; at = name.find(kind, at)) {
          if (at == 0 || std::string_view("(<, ").contains(name[at - 1])) {
            name.erase(at, kind.size());
          } else {
            ++at; // the end of a longer word
          }
        }
      }
      Replace(name, "unsigned __int64", "unsigned long");
      Replace(name, "__int64", "long");
      Replace(name, " *", "*");
      Replace(name, " &", "&");
      Replace(name, "(void)", "()");
      Replace(name, ")const", ") const");
      return name;
    }

    /**
     * `f(int)::$_10::operator()() const` as `f(int)`: the number counts the lambdas of the whole file.
     */
    void WithoutLambda(
      std::string& name
    )
    {
      constexpr std::string_view mark = "::$_";
      const std::size_t at = name.find(mark);
      if (at == std::string::npos) {
        return;
      }
      const std::string_view before = std::string_view(name).substr(0, at);
      const std::size_t rest = name.find_first_not_of("0123456789", at + mark.size());
      if (
        rest != std::string::npos && name.compare(rest, 13, "::operator()(") == 0 &&
        (before.ends_with(')') || before.ends_with(" const")) && !before.ends_with("(anonymous namespace)") &&
        std::ranges::count(before, '(') == std::ranges::count(before, ')')
      ) {
        name.resize(at);
      }
    }

  } // namespace

  std::string Normalized(std::string_view function)
  {
    constexpr std::string_view cold = " (.cold";
    if (const std::size_t at = function.rfind(cold); at != std::string_view::npos) {
      std::string_view rest = function.substr(at + cold.size());
      if (rest.starts_with('.')) {
        rest.remove_prefix(1);
        const std::size_t digits = std::min(rest.find_first_not_of("0123456789"), rest.size());
        rest.remove_prefix(digits);
      }
      if (rest == ")") {
        function = function.substr(0, at);
      }
    }
    std::string name;
    for (const char letter : FromWindows(function)) {
      if (letter == '>') {
        name.erase(name.find_last_not_of(" \t") + 1); // "> >" and ">>"
      }
      name += letter;
    }
    Replace(name, "std::__ndk1::", "std::__1::");
    WithoutLambda(name);
    return name;
  }

  std::string ReviewedSpelling(std::string_view function, std::string_view target)
  {
    struct AbiSpelling
    {
      std::string_view sizeType;
      std::string_view sizeSuffix;
      std::string_view dynamicExtent;
      std::string_view intmaxSuffix;
    };
    constexpr AbiSpelling lp64{"unsigned long", "ul", "18446744073709551615ul", "l"};
    constexpr AbiSpelling windowsX64{"unsigned long long", "ull", "18446744073709551615ull", "ll"};
    constexpr AbiSpelling windowsX86{"unsigned int", "u", "4294967295u", "ll"};
    const AbiSpelling& abi = target == "i686-w64-windows-gnu" ? windowsX86
      : target == "x86_64-w64-windows-gnu" ? windowsX64
                                            : lp64;
    std::string name = Normalized(function);
    for (const auto& [placeholder, spelling] : std::to_array<std::pair<std::string_view, std::string_view>>({
           {"@size_t@", abi.sizeType},
           {"@size_suffix@", abi.sizeSuffix},
           {"@dynamic_extent@", abi.dynamicExtent},
           {"@intmax_suffix@", abi.intmaxSuffix},
         })) {
      Replace(name, placeholder, spelling);
    }
    return name;
  }
} // namespace scfa::gates::math
