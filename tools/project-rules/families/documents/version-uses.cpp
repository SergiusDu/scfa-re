// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Compares source-located document versions with the pinned tool catalog.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "version-uses.h"
#include "version-catalog.h"

#include "../../facts/version-words.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace architecture_check
{
  namespace
  {
    bool Word(
      char c
    )
    {
      return std::isalnum(static_cast<unsigned char>(c)) != 0;
    }

    bool ExactRelease(
      std::string_view version,
      const GuidePin& pin
    )
    {
      return version == pin.release ||
        (pin.release.size() == 40 && version.size() >= 8 && pin.release.starts_with(version));
    }

    const GuidePin* Before(
      std::string_view line,
      std::size_t at,
      const std::vector<GuidePin>& pins
    )
    {
      auto rest = line.substr(0, at);
      constexpr std::array<std::string_view, 6> fillers{"version", "release", "tag", "at", "commit", "v"};
      for (;;) {
        const auto end = rest.find_last_not_of(" \t`*_-:@/([=\"'");
        rest = rest.substr(0, end == std::string_view::npos ? 0 : end + 1);
        const auto filler = std::ranges::find_if(fillers, [&](auto word) {
          return rest.ends_with(word) && (rest.size() == word.size() || !Word(rest[rest.size() - word.size() - 1]));
        });
        if (filler == fillers.end()) {
          break;
        }
        rest.remove_suffix(filler->size());
      }
      const GuidePin* selected = nullptr;
      for (const auto& pin : pins) {
        if (
          !pin.system && rest.ends_with(pin.name) &&
          (rest.size() == pin.name.size() || !Word(rest[rest.size() - pin.name.size() - 1])) &&
          (!selected || selected->name.size() < pin.name.size())
        ) {
          selected = &pin;
        }
      }
      return selected;
    }

    std::set<std::string> SystemsIn(
      std::string_view line,
      const std::vector<GuidePin>& pins
    )
    {
      std::set<std::string> versions;
      for (const auto& pin : pins) {
        if (!pin.system) {
          continue;
        }
        for (auto at = line.find(pin.name); at != std::string_view::npos; at = line.find(pin.name, at + 1)) {
          auto start = at + pin.name.size();
          if ((at && Word(line[at - 1])) || start == line.size() || !std::string_view(" -:").contains(line[start])) {
            continue;
          }
          ++start;
          const auto end = std::min(line.find_first_not_of("0123456789.", start), line.size());
          auto version = line.substr(start, end - start);
          while (version.ends_with('.')) {
            version.remove_suffix(1);
          }
          if (
            !version.empty() && (end == line.size() || !Word(line[end])) &&
            (pin.release == version || pin.release.starts_with(std::string(version) + '.'))
          ) {
            versions.insert(pin.name + " " + std::string(version));
          }
        }
      }
      return versions;
    }

    bool Past(
      std::string_view path
    )
    {
      return path.starts_with("docs/changelog/") || path.starts_with("docs/measurements/") ||
        path.starts_with(".plans/") || path.substr(path.rfind('/') + 1).starts_with("CHANGELOG");
    }

    bool PinnedInstall(
      std::string_view line
    )
    {
      if (line.find_first_of("@=-") == std::string_view::npos) {
        return false;
      }
      const auto digitAfter = [&](std::string_view marker) {
        const auto at = line.find(marker);
        if (at == std::string_view::npos) {
          return false;
        }
        auto value = line.substr(at + marker.size());
        value.remove_prefix(std::min(value.find_first_not_of(" =\"'v"), value.size()));
        return !value.empty() && value.front() >= '0' && value.front() <= '9';
      };
      if (line.contains("sdkmanager ") && digitAfter("android-")) {
        return true;
      }
      if (line.contains(" Install-Module ") || line.starts_with("Install-Module ")) {
        return digitAfter("Version ");
      }
      const auto manager = [&](std::string_view name) {
        const auto at = line.find(name);
        return at != std::string_view::npos && (!at || !Word(line[at - 1]));
      };
      const auto any = [&](const auto& names) {
        return std::ranges::any_of(names, manager);
      };
      constexpr std::array<std::string_view, 4> python{
        "pip install ", "pip3 install ", "pipx install ", "uv pip install "
      };
      constexpr std::array<std::string_view, 5> node{"npm ", "pnpm ", "yarn ", "npx ", "brew install "};
      constexpr std::array<std::string_view, 13> system{
        "apt install ",
        "apt-get install ",
        "dnf install ",
        "yum install ",
        "apk add ",
        "apt add ",
        "apt-get add ",
        "dnf add ",
        "yum add ",
        "apk install ",
        "choco install ",
        "winget install ",
        "dotnet tool install "
      };
      if (any(python)) {
        return digitAfter("==");
      }
      const bool cargo = manager("cargo install ");
      if (any(node) || manager("go install ") || cargo) {
        return digitAfter("@") || (cargo && (digitAfter("--version") || digitAfter(" -v")));
      }
      return (any(system) || manager("gem install ")) &&
        (digitAfter("=") || digitAfter("--version") || digitAfter(" -v"));
    }

    bool Download(
      std::string_view url
    )
    {
      const auto scheme = url.find("://");
      const auto slash = url.find('/', scheme == std::string_view::npos ? 0 : scheme + 3);
      if (
        slash == std::string_view::npos || url.contains("/Draiget/scfa-re/") || VersionsIn(url.substr(slash)).empty()
      ) {
        return false;
      }
      constexpr std::array<std::string_view, 21> signs{
        "/releases/download/",
        "/archive/",
        "//codeload.",
        "//raw.githubusercontent.com",
        "//cdn.",
        "//esm.",
        "//unpkg.",
        "//cdnjs.",
        ".zip",
        ".tar",
        ".tgz",
        ".exe",
        ".msi",
        ".7z",
        ".dmg",
        ".jar",
        ".whl",
        ".deb",
        ".rpm",
        ".pkg",
        ".AppImage"
      };
      return std::ranges::any_of(signs, [&](auto sign) {
        return url.contains(sign);
      });
    }
  } // namespace

  void DocumentVersions::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto catalog = ReadGuideCatalog(tree);
    for (const auto& file : tree.files) {
      const auto say = [&](int line, std::string kind, std::string version) {
        auto found = kind + ": " + version;
        faults.push_back(
          {std::string(id),
           file.path,
           line,
           std::move(kind),
           std::move(found),
           "Link the pin or its source. See docs/rules/every-version-stands-in-one-file.md"}
        );
      };
      std::set<std::pair<int, std::string>> downloads;
      const bool mayNameDownload = !file.path.starts_with("tests/") && !file.path.starts_with("docs/rules/");
      const auto checkDownload = [&](int line, std::string_view address) {
        if (mayNameDownload && Download(address) && downloads.emplace(line, address).second) {
          say(line, "a download in a version", std::string(address));
        }
      };
      for (const auto& link : file.links) {
        checkDownload(link.line, link.target);
      }
      const bool tellVersions = !Past(file.path) && !file.path.starts_with("dependencies/patches/") &&
        !file.path.starts_with("docs/reference/build-options/");
      const auto readLine = [&](int line, std::string_view text) {
        if (text.size() > 20000) {
          return;
        }
        // Install pins, URL versions, system releases and digest tokens all contain a digit.
        const bool numbered = std::ranges::any_of(text, [](char c) {
          return c >= '0' && c <= '9';
        });
        if (numbered && PinnedInstall(text)) {
          say(line, "a package in a version, installed by hand", std::string(text));
        }
        if (
          text.contains("rustup ") && (text.contains(" stable") || text.contains(" beta") || text.contains(" nightly"))
        ) {
          say(line, "a release that moves", std::string(text));
        }
        if (!numbered) {
          return;
        }
        std::string lower = GuideLower(text);
        for (auto at = lower.find("http"); at != std::string::npos; at = lower.find("http", at + 4)) {
          const auto end = std::min(lower.find_first_of(" \t<>)`'\"", at), lower.size());
          checkDownload(line, text.substr(at, end - at));
          std::fill(
            lower.begin() + static_cast<std::ptrdiff_t>(at), lower.begin() + static_cast<std::ptrdiff_t>(end), ' '
          );
        }
        std::set<std::string> versions;
        if (tellVersions) {
          versions = SystemsIn(lower, catalog.pins);
        }
        for (const auto& version : VersionsIn(lower)) {
          if (version.value.size() == 64 && file.path != "android/README.md" && !file.path.starts_with("tests/")) {
            say(line, "a digest", version.value);
            continue;
          }
          if (!tellVersions) {
            continue;
          }
          const auto* pin = Before(lower, version.begin, catalog.pins);
          if (pin && pin->allSystems && !ExactRelease(version.value, *pin)) {
            pin = nullptr;
          }
          if (!pin && (std::ranges::count(version.value, '.') >= 2 || version.value.size() >= 7)) {
            const auto named = std::ranges::find_if(catalog.pins, [&](const auto& candidate) {
              return !candidate.system && ExactRelease(version.value, candidate) && lower.contains(candidate.name);
            });
            pin = named == catalog.pins.end() ? nullptr : &*named;
          }
          if (pin) {
            versions.insert(pin->name + " " + version.value);
          }
        }
        for (const auto& version : versions) {
          say(line, "a version in a text", version);
        }
      };
      for (const auto& row : file.prose) {
        readLine(row.line, row.text);
      }
      for (const auto& code : file.code) {
        if (!code.block) {
          continue;
        }
        std::string_view text = code.text;
        for (int line = code.line + 1; !text.empty(); ++line) {
          const auto end = text.find('\n');
          readLine(line, text.substr(0, end));
          text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        }
      }
    }
  }

  void DocumentRowWord::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto catalog = ReadGuideCatalog(tree);
    for (const auto& file : tree.files) {
      if (file.path.starts_with("docs/changelog/") || file.path.starts_with("tests/launch/")) {
        continue;
      }
      for (const auto& code : file.code) {
        if (code.block || !IsGuideRowWord(code.text) || catalog.keys.contains(code.text)) {
          continue;
        }
        const auto row = std::ranges::find(file.prose, code.line, &MarkdownText::line);
        if (row == file.prose.end()) {
          continue;
        }
        const auto word = row->text.find(code.text);
        const auto tools = row->text.find("tools.cmake", word == std::string::npos ? 0 : word + code.text.size());
        if (word != std::string::npos && tools != std::string::npos && tools - word <= code.text.size() + 65) {
          faults.push_back(
            {std::string(id),
             file.path,
             code.line,
             code.text,
             "names `" + code.text + "`, which no row of cmake/settings/tools.cmake has",
             "Name the word that the rows have today"}
          );
        }
      }
    }
  }
} // namespace architecture_check
