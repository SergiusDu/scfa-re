// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Gives the rules on the modules of the game the uses of each source and the rows of the settings.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "judge-game-modules.h"

#include "../../../readers/find-source-uses.h"
#include "../../../readers/read-build-text.h"
#include "../registry.h"

namespace architecture_check
{
  namespace
  {
    struct GameModulePermits
    {
      std::vector<GameModulePermit> inputOwners;
      std::vector<GameModulePermit> telemetryPorts;
      std::vector<GameModulePermit> analysisHeaders;
    };

    void AddPermits(
      const std::span<const Command> commands,
      GameModulePermits& permits
    )
    {
      for (const auto& command : commands) {
        const bool analysis = command.name == "scfa_telemetry_analysis_header";
        auto* const rows = analysis                   ? &permits.analysisHeaders
          : command.name == "scfa_native_input_owner" ? &permits.inputOwners
          : command.name == "scfa_telemetry_port"     ? &permits.telemetryPorts
                                                      : nullptr;
        for (std::size_t word = analysis ? 0 : 1; rows && word < command.words.size(); ++word) {
          rows->push_back({analysis ? "" : command.At(0), command.At(word), command.line});
        }
      }
    }

    std::vector<SampleResult> CheckGameModuleSamples()
    {
      return GameModuleRules::CheckSamples([](const GameModuleSample& sample, const auto& visit) {
        const std::string file(sample.file);
        std::set<std::string> names{file};
        for (std::string_view others = sample.others; !others.empty();) {
          const auto end = std::min(others.find(' '), others.size());
          names.emplace(others.substr(0, end));
          others.remove_prefix(std::min(end + 1, others.size()));
        }
        std::set<std::string> links;
        std::map<std::string, GameModuleUses> files;
        if (sample.linked) {
          links.insert(file);
        } else if (selection::includingSources(file)) {
          if (auto uses = ReadSourceUses(file, sample.text).modules; !uses.rows.empty()) {
            files.emplace(file, std::move(uses));
          }
        }
        GameModulePermits permits;
        AddPermits(ReadCMake(kNativeInputOwners, std::string(sample.rows)), permits);
        visit(
          GameModuleFacts{names, links, files, permits.inputOwners, permits.telemetryPorts, permits.analysisHeaders}
        );
      });
    }

    void DescribeGameModules(
      RulePage& page,
      const Texts&
    )
    {
      const auto sources = [](const auto& folders, const std::string& rows) {
        return RuleCoverage{"tree", (folders & selection::includingSources).Describe() + rows};
      };
      const std::string ports = std::string(" + rows of ") + kTelemetryPorts;
      const std::string owners = std::string(" + rows of ") + kNativeInputOwners;
      page.rules.at(std::string(SharedInputIncludes::id)).scopes.insert(sources(selection::Folder(kSharedInput), ""));
      page.rules.at(std::string(NativeInputOwner::id))
        .scopes.insert(sources(selection::Folder(kEngineSources), owners));
      page.rules.at(std::string(TelemetryIncludes::id))
        .scopes.insert(sources(selection::Folder(kEngineSources) + selection::Folder(kTelemetryAnalysis), ports));
    }
  } // namespace

  void JudgeGameModules(
    const Tree& tree,
    const std::map<std::string, Commands>& commands,
    Verdict& verdict
  )
  {
    GameModulePermits permits;
    for (const auto* const file : {kNativeInputOwners, kTelemetryPorts}) {
      if (const auto found = commands.find(file); found != commands.end()) {
        AddPermits(found->second, permits);
      }
    }
    const GameModuleFacts facts{
      tree.names, tree.links, tree.gameModuleUses, permits.inputOwners, permits.telemetryPorts, permits.analysisHeaders
    };
    GameModuleRules::JudgeTrees([&](auto) -> const auto& {
      return facts;
    }, verdict.faults);
    verdict.told.append_range(UnjudgedGameModules(tree.names));
  }

  RuleFamily RegisterGameModules()
  {
    return {GameModuleRules::ids, CheckGameModuleSamples, DescribeGameModules};
  }
} // namespace architecture_check
