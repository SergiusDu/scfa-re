// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Checks isolated sources for outside capabilities and include cycles.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "uses.h"

#include <algorithm>
#include <map>

namespace architecture_check
{
  namespace
  {
    constexpr std::array standard{"algorithm",   "array",    "cctype",      "charconv", "chrono",     "compare",
                                  "concepts",    "cstddef",  "cstdint",     "expected", "functional", "iomanip",
                                  "iosfwd",      "iterator", "limits",      "map",      "memory",     "optional",
                                  "ranges",      "set",      "span",        "sstream",  "stdexcept",  "string",
                                  "string_view", "tuple",    "type_traits", "utility",  "vector"};

    bool ParserHeader(
      std::string_view file,
      std::string_view header
    )
    {
      return (file == "readers/yaml-tree.h" && header == "rapidyaml.hpp") ||
        (file == "readers/fold-utf8-case.cpp" && (header == "cmark-gfm.h" || header == "utf8.h")) ||
        (file == "readers/read-markdown.cpp" &&
         (header == "cmark-gfm.h" || header == "cmark-gfm-core-extensions.h" || header == "utf8.h"));
    }

    void Wrong(
      std::string_view file,
      int line,
      std::string_view key,
      std::string found,
      Faults& faults
    )
    {
      faults.push_back(
        {std::string(LayerUpwards::id),
         std::string(file),
         line,
         std::string(key),
         std::move(found),
         "Keep the dependency in the layer that owns it"}
      );
    }

    void CheckCapabilities(
      const LayerFacts& tree,
      Faults& faults
    )
    {
      std::map<std::string_view, std::set<int>, std::less<>> resolved;
      for (const auto& use : tree.cpp) {
        if (use.include) {
          resolved[use.file].insert(use.line);
        }
      }
      for (const auto& file : tree.files) {
        if (!file.path.starts_with(kArchitecture)) {
          continue;
        }
        const auto rest = file.path.substr(kArchitecture.size());
        if (rest.starts_with("adapters/") || rest.starts_with("cli/")) {
          continue;
        }
        const auto found = resolved.find(file.path);
        for (const auto& header : file.includes) {
          if (
            header.path.empty() || (found != resolved.end() && found->second.contains(header.line)) ||
            ParserHeader(rest, header.path) || std::ranges::contains(standard, header.path)
          ) {
            continue;
          }
          Wrong(file.path, header.line, header.path, "it takes unavailable header " + std::string(header.path), faults);
        }
        for (const auto& object : file.mutableNamespaceObjects) {
          if (std::ranges::none_of(file.restricted, [&](const auto& token) {
            return (token.text == "static" || token.text == "thread_local") && token.line == object.line;
          })) {
            Wrong(
              file.path,
              object.line,
              object.text,
              "mutable namespace state at `" + std::string(object.text) + "`",
              faults
            );
          }
        }
        for (const auto& token : file.restricted) {
          if (token.text == "static" || token.text == "thread_local") {
            Wrong(file.path, token.line, token.text, "a rule has mutable static state", faults);
          } else if (
            token.text == "extern" || token.text == "asm" || token.text == "__asm" || token.text == "__asm__"
          ) {
            Wrong(file.path, token.line, token.text, "it declares external linkage outside an adapter", faults);
          } else {
            Wrong(file.path, token.line, token.text, "it uses " + std::string(token.text) + " from the host", faults);
          }
        }
      }
    }

    void CheckIncludeCycles(
      const LayerFacts& tree,
      Faults& faults
    )
    {
      std::map<std::string_view, std::vector<const CppUse*>, std::less<>> edges;
      for (const auto& use : tree.cpp) {
        if (use.include && use.target.starts_with(kArchitecture)) {
          edges[use.file].push_back(&use);
        }
      }
      std::set<std::string_view> seen;
      std::set<std::string_view> active;
      const auto visit = [&](this const auto& walk, std::string_view file) -> void {
        if (!seen.insert(file).second) {
          return;
        }
        active.insert(file);
        if (const auto found = edges.find(file); found != edges.end()) {
          for (const auto* use : found->second) {
            if (active.contains(use->target)) {
              Wrong(use->file, use->line, use->target, "it closes an include cycle through " + use->target, faults);
            } else {
              walk(use->target);
            }
          }
        }
        active.erase(file);
      };
      for (const auto& [file, uses] : edges) {
        visit(file);
      }
    }
  } // namespace

  void CheckCheckerSources(
    const LayerFacts& tree,
    Faults& faults
  )
  {
    CheckCapabilities(tree, faults);
    CheckIncludeCycles(tree, faults);
  }
} // namespace architecture_check
