// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads catalog pins and their documented names from typed CMake commands.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "version-catalog.h"
#include "../../facts/version-words.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace architecture_check
{
  constexpr std::string_view toolPath = "cmake/settings/tools.cmake";

  std::string GuideLower(
    std::string_view text
  )
  {
    std::string lower(text);
    std::ranges::transform(lower, lower.begin(), [](unsigned char c) {
      return static_cast<char>(std::tolower(c));
    });
    return lower;
  }

  bool IsGuideRowWord(
    std::string_view text
  )
  {
    return text.size() >= 3 && std::ranges::all_of(text, [](char c) {
      return c >= 'A' && c <= 'Z';
    });
  }

  std::string ReleaseOf(
    std::string_view pin,
    std::string_view alias
  )
  {
    const auto tag = pin.substr(0, pin.find('@'));
    if (tag.starts_with(std::string(alias) + '-')) {
      return std::string(tag.substr(alias.size() + 1));
    }
    const auto versions = VersionsIn(tag);
    if (!versions.empty()) {
      return versions.front().value;
    }
    return std::string(tag.substr(tag.rfind(':') + 1));
  }

  GuideCatalog ReadGuideCatalog(
    const DocumentTree& tree
  )
  {
    GuideCatalog result;
    const auto found = tree.commands.find(std::string(toolPath));
    if (found == tree.commands.end()) {
      return result;
    }
    static const std::multimap<std::string_view, std::string_view> systems{
      {"WINDOWS llvm", "llvm"},
      {"WINDOWS llvm", "clang"},
      {"WINDOWS llvm", "clang-cl"},
      {"WINDOWS runner", "windows"},
      {"LINUX llvm", "llvm"},
      {"LINUX llvm", "clang"},
      {"LINUX image", "ubuntu"},
      {"LINUX runner", "ubuntu"},
      {"LINUX glibc", "glibc"},
      {"LINUX oldest-glibc", "glibc"},
      {"ANDROID ndk", "ndk"},
      {"ANDROID sdk", "android sdk"},
      {"WINDOWS msvc", "msvc"},
      {"MACOS sdk", "macos sdk"},
      {"MACOS oldest-macos", "macos"},
      {"MACOS runner", "macos"},
      {"IMAGE go", "go"}
    };
    static const std::multimap<std::string_view, std::string_view> aliases{
      {"LIBRARY mbedtls", "mbed tls"},
      {"LIBRARY zstd", "zstandard"},
      {"LIBRARY xz", "xz utils"},
      {"LIBRARY dxc", "directx shader compiler"},
      {"LIBRARY exo2", "exo 2"},
      {"LIBRARY vulkan", "vulkan headers"},
      {"IMAGE go", "golang"},
      {"IMAGE otel-collector", "opentelemetry-collector"},
      {"IMAGE otel-collector", "opentelemetry-collector-contrib"},
      {"IMAGE otel-collector", "otelcol"}
    };
    constexpr std::array<std::string_view, 6> plain{"vulkan", "server", "map-java", "netlab-java", "dxsdk", "go"};
    for (const auto& command : found->second) {
      const auto kind = command.name == "scfa_tool" ? command.At(0)
        : command.name == "scfa_library"            ? "LIBRARY"
        : command.name == "scfa_image"              ? "IMAGE"
                                                    : "";
      if (kind.empty()) {
        continue;
      }
      const auto own = GuideLower(command.At(command.name == "scfa_tool" ? 1 : 0));
      const auto row = kind + " " + own;
      std::string release, upstream;
      result.keys.insert(kind);
      for (std::size_t at = 0; at < command.words.size(); ++at) {
        if (IsGuideRowWord(command.At(at)) && !command.words[at].quoted) {
          result.keys.insert(command.At(at));
        }
        if (command.At(at) == "RELEASE") {
          release = command.At(at + 1);
        } else if (command.At(at) == "NEWEST") {
          upstream = command.At(at + 1);
        }
      }
      for (auto [at, end] = systems.equal_range(row); at != end; ++at) {
        result.pins.push_back({std::string(at->second), ReleaseOf(GuideLower(release), at->second), true, false});
      }
      if (kind != "LIBRARY" && kind != "IMAGE" && kind != "ALL") {
        continue;
      }
      std::set<std::string> names;
      if (!std::ranges::contains(plain, own)) {
        names.insert(own);
      }
      if (upstream.starts_with("github:") || upstream.starts_with("tags:") || upstream.starts_with("commit:")) {
        const auto slash = upstream.find('/');
        if (slash != std::string::npos) {
          const auto name = GuideLower(std::string_view(upstream).substr(slash + 1));
          if (!std::ranges::contains(plain, name)) {
            names.insert(name);
          }
        }
      }
      for (auto [at, end] = aliases.equal_range(row); at != end; ++at) {
        names.emplace(at->second);
      }
      for (const auto& name : names) {
        result.pins.push_back({name, ReleaseOf(release, {}), false, kind == "ALL"});
      }
    }
    return result;
  }

} // namespace architecture_check
