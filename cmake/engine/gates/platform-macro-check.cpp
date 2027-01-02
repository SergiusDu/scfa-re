// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Checks that game sources use the shared platform and processor definitions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "platform-macro-check.h"

#include <format>
#include <array>
#include <algorithm>

namespace scfa::gates::platform_macros
{
  namespace
  {
    constexpr std::string_view kHeader = "src/platform/PlatformDefines.h"; // the one file that reads the compiler's own

    std::optional<std::string> Refuses(
      std::string_view line
    )
    {
      line = source::LeftTrimmed(line);
      if (!line.starts_with('#')) {
        return std::nullopt;
      }
      line.remove_prefix(1);
      constexpr auto directives = std::to_array<std::string_view>({"if", "elif", "ifdef", "ifndef", "elifdef", "elifndef"});
      if (!std::ranges::contains(directives, source::TakeIdentifier(line))) {
        return std::nullopt;
      }
      const std::size_t comment = std::min(line.find("//"), line.find("/*"));
      const bool explained = comment != std::string_view::npos && !source::LeftTrimmed(line.substr(comment + 2)).empty();
      auto condition = line.substr(0, comment);
      constexpr auto compiler = std::to_array<std::string_view>(
        {"_WIN32", "_WIN64", "__linux__", "__linux", "__ANDROID__", "__APPLE__", "__MACH__", "__unix__", "__unix"}
      );
      constexpr auto processor = std::to_array<std::string_view>(
        {"_M_IX86", "__i386__", "_M_X64", "_M_AMD64", "__x86_64__", "_M_ARM64", "__aarch64__", "__arm64__"}
      );
      std::string_view oldName;
      std::string_view compilerName;
      std::string_view processorName;
      std::string_view oneSystem;
      while (!(condition = source::LeftTrimmed(condition)).empty()) {
        const auto word = source::TakeIdentifier(condition);
        if (word.empty()) {
          condition.remove_prefix(1);
          continue;
        }
        if (oldName.empty() && ((word.starts_with("FAFRE_PLATFORM_") && word.size() > 15) ||
            (word.starts_with("FAFRE_ARCH_") && word.size() > 11))) {
          oldName = word.substr(6);
        }
        if (compilerName.empty() && std::ranges::contains(compiler, word)) {
          compilerName = word;
        }
        if (processorName.empty() && std::ranges::contains(processor, word)) {
          processorName = word;
        }
        if (oneSystem.empty() && (word == "SCFA_PLATFORM_LINUX" || word == "SCFA_PLATFORM_MACOS" ||
            word == "SCFA_PLATFORM_ANDROID")) {
          oneSystem = word.substr(14);
        }
      }
      if (!oldName.empty()) {
        return std::format("tests FAFRE_{0}, the name before 2026-12-08; use SCFA_{0} ({1})", oldName, kHeader);
      }
      if (!compilerName.empty()) {
        return std::format(
          "tests the compiler macro {}; use SCFA_PLATFORM_WINDOWS / _POSIX / _LINUX / _MACOS / _ANDROID ({})",
          compilerName, kHeader
        );
      }
      if (!processorName.empty()) {
        return std::format(
          "tests the compiler macro {}; use SCFA_ARCH_X86 / _X64 / _ARM64 / _64BIT / _X87 ({})", processorName, kHeader
        );
      }
      if (!explained && !oneSystem.empty()) {
        return std::format(
          "tests SCFA_PLATFORM_{} alone: code every POSIX system shares tests SCFA_PLATFORM_POSIX; for an API only {} "
          "has, name it in a comment on this line",
          oneSystem, oneSystem == "LINUX" ? "Linux" : oneSystem == "MACOS" ? "macOS" : "Android"
        );
      }
      return std::nullopt;
    }
  } // namespace

  const source::LineRule& Rule()
  {
    static const source::LineRule rule{
      .folders = {"src", "tests", "tools"},
      .covers =
        [](std::string_view path) {
      return (path.starts_with("src/") || path.starts_with("tests/") || path.starts_with("tools/")) &&
        path != kHeader &&
        source::EndsWithOneOf(path, {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"});
    },
      .refuses = Refuses,
      .planted = "#ifdef _WIN32",
    };
    return rule;
  }
} // namespace scfa::gates::platform_macros
