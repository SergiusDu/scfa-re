// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Supplies the File API replies and generated ownership tables to the target policy.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#include "check-generated-targets.h"

#include "../families/build/generated-edges.h"
#include "../readers/read-target-reply.h"

#include <charconv>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    std::ifstream Open(
      const std::filesystem::path& file
    )
    {
      std::ifstream input(file, std::ios::binary);
      if (!input) {
        throw std::runtime_error("cannot read " + file.string());
      }
      return input;
    }

    void ReadRows(
      const std::filesystem::path& file,
      const auto& use
    )
    {
      auto input = Open(file);
      for (std::string row; std::getline(input, row);) {
        if (row.ends_with('\r')) {
          row.pop_back();
        }
        const auto split = row.find('|');
        if (split == 0 || split == std::string::npos || split + 1 == row.size()) {
          throw std::runtime_error("invalid row in " + file.string());
        }
        use(row.substr(0, split), row.substr(split + 1));
      }
      if (!input.eof()) {
        throw std::runtime_error("cannot read " + file.string());
      }
    }

    std::string CurrentIndex(
      const std::filesystem::path& reply,
      const std::filesystem::path& wanted
    )
    {
      std::filesystem::path newest;
      for (const auto& entry : std::filesystem::directory_iterator(reply)) {
        if (auto name = entry.path().filename(); name.string().starts_with("index-") && name.extension() == ".json") {
          if (newest.empty() || name > newest) {
            newest = std::move(name);
          }
        }
      }
      if (
        newest.empty() || std::filesystem::last_write_time(reply / newest) < std::filesystem::last_write_time(wanted)
      ) {
        throw std::runtime_error("no current codemodel in " + wanted.parent_path().string());
      }
      return newest.string();
    }

    std::filesystem::path Utf8(
      std::string_view path
    )
    {
      return std::filesystem::path(std::u8string(path.begin(), path.end()));
    }
  } // namespace

  int CheckTargetReply(
    const std::filesystem::path& build,
    std::ostream& out
  )
  {
    try {
      const auto reply = build / ".cmake/api/v1/reply";
      const auto index = CurrentIndex(reply, build / "plan-wanted");
      TargetLayers layers;
      ReadRows(build / "target-layers", [&](auto target, const auto& owner) {
        const auto split = owner.find('|');
        int rank = -1;
        if (split == std::string::npos || split + 1 == owner.size()) {
          throw std::runtime_error("invalid layer of " + target);
        }
        const auto [end, error] = std::from_chars(owner.data(), owner.data() + split, rank);
        if (error != std::errc{} || end != owner.data() + split || rank < 0) {
          throw std::runtime_error("invalid layer rank of " + target);
        }
        if (!layers.emplace(target, TargetLayer{rank, owner.substr(split + 1)}).second) {
          throw std::runtime_error("duplicate layer of " + target);
        }
      });
      std::map<std::filesystem::path, std::string> products;
      ReadRows(build / "target-products", [&](auto target, const auto& file) {
        products.insert_or_assign(Utf8(file).lexically_normal(), std::move(target));
      });
      const auto facts = ReadTargetReply(index, std::move(layers), [&](auto name) {
        const auto path = Utf8(name);
        if (path != path.filename() || path.extension() != ".json") {
          throw std::runtime_error("invalid codemodel reply name: " + std::string(name));
        }
        auto input = Open(reply / path);
        return std::string(std::istreambuf_iterator<char>(input), {});
      }, [&](auto source, auto path) -> std::string_view {
        if (products.empty()) {
          return {};
        }
        const auto found = products.find((Utf8(source) / Utf8(path)).lexically_normal());
        return found == products.end() ? std::string_view{} : found->second;
      });
      Faults faults;
      TargetReplyRules::Judge([&](auto) -> const auto& {
        return facts;
      }, faults);
      for (const auto& fault : faults) {
        out << fault.found << '\n';
      }
      return faults.empty() ? 0 : 1;
    } catch (const std::exception& error) {
      out << error.what() << '\n';
      return 2;
    }
  }
} // namespace architecture_check
