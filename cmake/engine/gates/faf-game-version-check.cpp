// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Checks FAF's published version against the version range the game accepts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "faf-game-version-check.h"

#include "source-file-lines.h"

#include <charconv>
#include <format>
#include <system_error>

namespace scfa::gates::faf_version
{
  namespace
  {
    /**
     * Reads the leading decimal version from a matching definition or Lua assignment.
     */
    std::optional<int> NumberIn(std::string_view text, std::string_view name, bool definition)
    {
      for (auto line : source::LinesOf(text)) {
        line = source::LeftTrimmed(line);
        if (definition) {
          if (!line.starts_with('#')) {
            continue;
          }
          line.remove_prefix(1);
          if (source::TakeIdentifier(line) != "define") {
            continue;
          }
        }
        if (source::TakeIdentifier(line) != name) {
          continue;
        }
        line = source::LeftTrimmed(line);
        if (!definition) {
          if (!line.starts_with('=')) {
            continue;
          }
          line = source::LeftTrimmed(line.substr(1));
        }
        if (line.empty() || line.front() < '0' || line.front() > '9') {
          continue;
        }
        int number = 0;
        const auto [end, error] = std::from_chars(line.data(), line.data() + line.size(), number);
        if (error != std::errc{}) {
          throw Failure(std::format("{} is no version", line));
        }
        if (!definition || source::LeftTrimmed(line.substr(static_cast<std::size_t>(end - line.data()))).empty()) {
          return number;
        }
      }
      return std::nullopt;
    }

    int Defined(std::string_view header, const std::string& name)
    {
      if (const auto number = NumberIn(header, name, true)) {
        return *number;
      }
      throw Failure(std::format("{} has no #define {}", kHeader, name));
    }

    std::string Loaded(
      System& system,
      const std::string& path
    )
    {
      std::optional<std::string> text = system.Load(path);
      if (!text) {
        throw Failure(std::format("{} cannot be read", path));
      }
      return *std::move(text);
    }
  } // namespace

  std::pair<int, int> SupportedRange(
    std::string_view header
  )
  {
    return {Defined(header, "SCFA_FAF_GAME_VERSION_OLDEST"), Defined(header, "SCFA_FAF_GAME_VERSION_LATEST")};
  }

  std::optional<int> ModVersion(
    std::string_view modInfo
  )
  {
    return NumberIn(modInfo, "version", false);
  }

  Answer Check(
    System& system,
    const std::string& root,
    const Words& branches
  )
  {
    const auto [oldest, latest] = SupportedRange(Loaded(system, std::format("{}/{}", root, kHeader)));
    Answer answer;
    for (const std::string& row : branches) {
      const std::size_t at = row.find('=');
      if (at == std::string::npos) {
        throw Failure(std::format("'{}' is no <branch>=<file>", row));
      }
      const std::string branch = row.substr(0, at);
      if (at + 1 == row.size()) {
        answer.seen.push_back(std::format("{}: no mod_info.lua (branch missing), skipped", branch));
        continue;
      }
      const std::optional<int> version = ModVersion(Loaded(system, row.substr(at + 1)));
      if (!version) {
        throw Failure(std::format("FAForever/fa {}: mod_info.lua has no 'version = N' line", branch));
      }
      answer.seen.push_back(std::format("{}: game version {}", branch, *version));
      if (*version > latest) {
        answer.refused.push_back(
          std::format(
            "FAForever/fa {} is at game version {}; the engine supports up to {}. Raise SCFA_FAF_GAME_VERSION_LATEST "
            "in "
            "{}, add the engine patches FAF released with it to the fix table in src/moho/sim/FafGameVersion.cpp, and "
            "release before FAF deploys it.",
            branch,
            *version,
            latest,
            kHeader
          )
        );
      }
    }
    answer.seen.push_back(std::format("engine supports game versions {} to {}", oldest, latest));
    return answer;
  }
} // namespace scfa::gates::faf_version
