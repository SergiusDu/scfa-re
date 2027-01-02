// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Projects file paths and configured names into the specific-name policy.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names
#include "read-naming-settings.h"
#include "../registry.h"
#include "../../../readers/read-build-text.h"
#include "../../../readers/fold-utf8-case.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    struct NamingSettings
    {
      std::set<std::string, std::less<>> roots;
      std::vector<std::pair<std::string, std::string>> prescribed;
      std::set<std::string, std::less<>> empty;
    };

    NamingSettings ReadNamingSettings(
      std::span<const Command> commands
    )
    {
      NamingSettings settings;
      for (const auto& command : commands) {
        if (command.name == "scfa_name_scope" && command.At(0).ends_with('/') && !command.At(1).empty()) {
          settings.roots.insert(command.At(0));
        } else if (command.name == "scfa_prescribed_filename" && !command.At(0).empty() && !command.At(2).empty()) {
          settings.prescribed.emplace_back(command.At(0), command.At(1));
        } else if (command.name == "scfa_empty_names") {
          for (const auto& word : command.words) {
            settings.empty.insert(FoldUtf8Case(word.text));
          }
        }
      }
      return settings;
    }

    std::vector<NamedThing> FileNames(
      const auto& paths,
      const NamingSettings& settings
    )
    {
      std::map<std::string_view, NamedThing> files;
      std::set<std::string_view> folders;
      for (const std::string_view path : paths) {
        const auto root = std::ranges::find_if(settings.roots, [&](auto& scope) {
          return path.starts_with(scope);
        });
        if (root == settings.roots.end()) {
          continue;
        }
        const auto leaf = path.substr(path.rfind('/') + 1);
        const auto dot = leaf.rfind('.');
        const auto stem = dot == 0 ? leaf : leaf.substr(0, dot);
        if (std::ranges::none_of(settings.prescribed, [&](const auto& row) {
          return leaf == row.first && (row.second == "." || path.starts_with(row.second));
        })) {
          const auto subject = path.substr(0, path.size() - leaf.size() + stem.size());
          auto& thing = files.try_emplace(subject, NamedThing{"file", stem, {}, {}, subject}).first->second;
          thing.places.push_back(path);
        }
        for (auto slash = path.rfind('/'); slash != path.npos && slash + 1 >= root->size();
             slash = slash == 0 ? path.npos : path.rfind('/', slash - 1)) {
          folders.insert(path.substr(0, slash));
        }
      }
      std::vector<NamedThing> things;
      things.reserve(files.size() + folders.size());
      for (auto& [stem, file] : files) {
        file.folded = FoldUtf8Case(file.name);
        things.push_back(std::move(file));
      }
      for (const auto folder : folders) {
        const auto name = folder.substr(folder.rfind('/') + 1);
        things.push_back({"folder", name, FoldUtf8Case(name), {folder}, folder});
      }
      return things;
    }

    std::vector<SampleResult> CheckSpecificNameSamples()
    {
      const NamingSettings settings{{"fixture/"}, {{"CMakeLists.txt", "."}}, {"misc", "common"}};
      return SpecificNameRules::CheckSamples([&](const NamingSample& sample, const auto& visit) {
        auto names = FileNames(sample.files, settings);
        for (const auto& name : sample.additional) {
          names.push_back({name.kind, name.name, FoldUtf8Case(name.name), {name.place}, name.place});
        }
        visit(NamingFacts{names, settings.empty});
      });
    }

    void DescribeSpecificNames(
      RulePage& page,
      const Texts& texts
    )
    {
      const auto file = texts.find(kNamingSettings);
      const auto settings =
        file == texts.end() ? NamingSettings{} : ReadNamingSettings(ReadCMake(file->first, file->second));
      std::string selector;
      for (const auto& root : settings.roots) {
        selector.append(selector.empty() ? "" : " + ").append(root).append("**");
      }
      for (const auto& [filename, folder] : settings.prescribed) {
        selector.append(" - ").append(folder).append(" ").append(filename);
      }
      for (const auto id : SpecificNameRules::ids) {
        auto& scopes = page.rules.at(std::string(id)).scopes;
        scopes.insert({"tree", selector});
        if (id == EmptyNames::id) {
          std::string words = "empty words";
          for (const auto& word : settings.empty) {
            words.append(" ").append(word);
          }
          scopes.insert({"tree", std::move(words)});
        }
      }
    }
  } // namespace

  void JudgeSpecificNames(
    const std::set<std::string>& paths,
    std::span<const Command> commands,
    Faults& faults
  )
  {
    const auto settings = ReadNamingSettings(commands);
    if (settings.roots.empty() || settings.empty.empty()) {
      faults.push_back(
        {std::string(DuplicateNames::id),
         kNamingSettings,
         1,
         "naming-settings",
         "the naming settings have no roots or empty words",
         "Restore the rows that select the naming inputs"}
      );
      return;
    }
    const auto names = FileNames(paths, settings);
    const NamingFacts facts{names, settings.empty};
    SpecificNameRules::JudgeTrees([&](auto) -> const auto& {
      return facts;
    }, faults);
  }

  RuleFamily RegisterSpecificNames()
  {
    return {SpecificNameRules::ids, CheckSpecificNameSamples, DescribeSpecificNames};
  }
} // namespace architecture_check
