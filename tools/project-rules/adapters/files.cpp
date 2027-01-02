// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the checkout and its commands into one evaluation's inventory.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "ask-the-rules.h"
#include "../families/build/facts.h"

#include "../families/build/build-input.h"
#include "../families/selectors.h"
#include "../readers/find-source-uses.h"
#include "../readers/read-build-text.h"

#include <algorithm>
#include <fstream>
#include <future>
#include <iterator>
#include <span>
#include <stdexcept>

namespace architecture_check
{
  bool IsRead(
    const std::string& name
  )
  {
    return selection::text(name);
  }

  namespace
  {
    std::string ReadText(
      const std::filesystem::path& file
    )
    {
      std::ifstream in(file, std::ios::binary);
      if (!in) {
        throw std::runtime_error(file.string() + " cannot be read");
      }
      std::string text{std::istreambuf_iterator<char>(in), {}};
      std::erase(text, '\r');
      return text;
    }

    Tree ReadPaths(
      const std::filesystem::path& root,
      const std::span<const std::string> names,
      bool (*reads)(const std::string&),
      const SourceReader& read,
      const InventoryReader& inventory,
      const SourceUsesReader& uses
    )
    {
      Tree tree;
      for (const auto& name : names) {
        const auto path = [&] {
          return root / std::filesystem::path(std::u8string(name.begin(), name.end()));
        };
        auto kind = inventory ? inventory(name) : std::nullopt;
        if (!kind) {
          const auto state = std::filesystem::symlink_status(path());
          kind = std::filesystem::is_symlink(state) ? 'l' : std::filesystem::exists(state) ? 'p' : '-';
        }
        if (*kind == '-') {
          continue;
        }
        tree.names.insert(name);
        if (*kind == 'l') {
          tree.links.insert(name);
          continue;
        }
        const std::string* text = nullptr;
        if (reads(name)) {
          const auto file = path();
          text = &tree.texts.emplace(name, read ? read(name, file) : ReadText(file)).first->second;
        }
        if (reads == IsRead && selection::includingSources(name)) {
          const auto file = path();
          auto found = uses ? uses(name, file, text) : ReadSourceUses(name, text ? *text : ReadText(file));
          if (!found.capitals.rows.empty()) {
            tree.capitalIncludes.emplace(name, std::move(found.capitals));
          }
          if (!found.modules.rows.empty()) {
            tree.gameModuleUses.emplace(name, std::move(found.modules));
          }
        }
      }
      return tree;
    }
  } // namespace

  std::vector<std::string> ReadNames(
    std::istream& names
  )
  {
    std::vector<std::string> files;
    for (std::string name; std::getline(names, name, '\0');) {
      if (names.eof()) {
        throw std::runtime_error("the inventory has a path without its NUL terminator");
      }
      if (!name.empty()) {
        files.push_back(std::move(name));
      }
    }
    if (names.bad()) {
      throw std::runtime_error("the inventory cannot be read");
    }
    std::ranges::sort(files);
    files.erase(std::unique(files.begin(), files.end()), files.end());
    return files;
  }

  Tree ReadTree(
    const std::filesystem::path& root,
    std::istream& names,
    bool (*reads)(const std::string&),
    const std::size_t jobs,
    const SourceReader& read,
    const InventoryReader& inventory,
    const SourceUsesReader& uses
  )
  {
    const auto files = ReadNames(names);
    const auto workers = std::min(jobs, files.size());
    const auto attachReader = [&](Tree& tree) {
      if (reads == IsRead) {
        tree.readReferenced = [root, read](const std::string& name) -> std::optional<std::string> {
          const auto file = root / std::filesystem::path(std::u8string(name.begin(), name.end()));
          if (std::filesystem::is_regular_file(std::filesystem::symlink_status(file))) {
            return read ? read(name, file) : ReadText(file);
          }
          return std::nullopt;
        };
      }
    };
    if (workers < 2) {
      auto tree = ReadPaths(root, files, reads, read, inventory, uses);
      attachReader(tree);
      return tree;
    }
    const std::span<const std::string> paths(files);
    const auto chunk = [&](const std::size_t worker) {
      const auto first = paths.size() * worker / workers;
      const auto last = paths.size() * (worker + 1) / workers;
      return paths.subspan(first, last - first);
    };
    std::vector<std::future<Tree>> pending;
    pending.reserve(workers - 1);
    for (std::size_t worker = 1; worker < workers; ++worker) {
      pending.push_back(std::async(std::launch::async, [&root, reads, &read, &inventory, &uses, names = chunk(worker)] {
        return ReadPaths(root, names, reads, read, inventory, uses);
      }));
    }
    Tree tree = ReadPaths(root, chunk(0), reads, read, inventory, uses);
    for (auto& next : pending) {
      auto part = next.get();
      tree.names.merge(part.names);
      tree.links.merge(part.links);
      tree.texts.merge(part.texts);
      tree.capitalIncludes.merge(part.capitalIncludes);
      tree.gameModuleUses.merge(part.gameModuleUses);
    }
    attachReader(tree);
    return tree;
  }
} // namespace architecture_check
