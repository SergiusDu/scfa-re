// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Asks all rules, takes out what a row allows, and names the rows that nothing needs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "ask-the-rules.h"

#include "../families/inputs/documents/judge-documents.h"
#include "../families/build/facts.h"
#include "findings-between-checks.h"
#include "../families/inputs/build/judge-build.h"
#include "../families/inputs/registry.h"
#include "write-rule-page.h"
#include "../families/inputs/workflows/judge-workflows.h"
#include "../families/build/build-input.h"
#include "../families/build/build-policy.h"
#include "../families/build/rule-page-reductions.h"
#include "../families/documents/document-policy.h"

#include "../core/ban-on-going-round.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <ostream>
#include <sstream>

namespace architecture_check
{
  std::string Tell(
    const Verdict& verdict
  )
  {
    std::string text;
    for (const Fault& fault : verdict.faults) {
      const auto row = verdict.rules.find(fault.rule);
      text += fault.file + ":" + std::to_string(fault.line) + ": " + fault.rule + ": " + fault.found + "\n";
      if (row != verdict.rules.end()) {
        text += "  Why it matters: " + row->second.reason + ".\n";
      }
      text += "  What to do: " + fault.next + ".\n";
      if (row != verdict.rules.end()) {
        text += "  " + std::string(kCheckPages) + row->second.page + "\n";
      }
      text.append("  ").append(kNoWayRound).push_back('\n');
    }
    for (const std::string& off : verdict.told) {
      text += "A rule is off: " + off + "\n";
    }
    return text + std::to_string(verdict.files) + " files of the build, " + std::to_string(verdict.rules.size()) +
      " rules, " + std::to_string(verdict.exceptionRows) + " exceptions: " + std::to_string(verdict.faults.size()) +
      " faults\n";
  }

  int RunChecks(
    const std::filesystem::path& root,
    std::string inventory,
    std::ostream& out,
    const std::string& today,
    const CheckOptions& options
  )
  {
    Generation generation(options.store, options.program);
    const auto emit = [&](const PassReport& pass) {
      const auto counts = generation.Counts();
      std::cerr << "Files read " << counts.read << "; files judged by file rules " << counts.judged << '\n';
      out << pass.verdict;
      if (pass.status == 0 && !options.verifyPage.empty()) {
        std::ifstream saved(options.verifyPage);
        const std::string previous(std::istreambuf_iterator<char>(saved), {});
        if (!saved || previous != pass.page) {
          out << kRulePage << ":1: rule-coverage: the rule page needs to be regenerated with project-rules page\n";
          return 1;
        }
      }
      if (options.targetOwners && pass.status == 0) {
        out << pass.owners;
      }
      return pass.status;
    };
    const auto read = [&] {
      std::istringstream paths(inventory);
      return ReadTree(root, paths, IsRead, options.jobs, [&](const auto& name, const auto& file) {
        return generation.Read(name, file);
      }, [&](auto name) {
        return generation.ExistingKind(name);
      }, [&](const auto& name, const auto& file, const auto* text) {
        return generation.Uses(name, file, text);
      });
    };
    const auto evaluate = [&](const Tree& tree) {
      const FamilyInputs stored{
        [&](const auto& name, const auto& text) {
        return generation.Parse(name, text);
      },
        [&](const auto& name, const auto& text) {
        return generation.Cpp(name, text);
      },
        {[&](auto name, auto text, auto kind) {
        return generation.Workflow(name, text, kind);
      },
         [&](auto name, auto text) {
        return generation.WorkflowScript(name, text);
      },
         [&](auto text) {
        return generation.CacheLineEndings(text);
      },
         [&](auto text) {
        return generation.WorkflowForkGuide(text);
      }},
        {[&](const auto& name, auto text) {
        return generation.Markdown(name, text);
      },
         [&](const auto& name, auto text) {
        return generation.DocumentGuardSource(name, text);
      }},
        [&] {
        generation.BeginJudging();
      },
        [&](auto& commands) {
        generation.KeepCommands(commands);
      },
        [&](auto name, auto kind, const auto& judge, auto& faults) {
        generation.Judge(name, kind, judge, faults);
      }
      };
      const auto verdict = JudgeUsing(tree, today, stored);
      PassReport pass;
      pass.status = verdict.faults.empty() ? 0 : 1;
      pass.verdict = Tell(verdict);
      if (pass.status == 0 && !options.verifyPage.empty()) {
        pass.page = DescribeRulePage(tree);
      }
      for (const auto& owner : verdict.targetOwners) {
        pass.owners.append(kTargetOwnerPrefix).append(owner).push_back('\n');
      }
      return pass;
    };
    return Run(
      {options.showPage,
       {read},
       {[&] {
      return generation.Recall(root, inventory, today, options.jobs, !options.verifyPage.empty());
    },
        [&] {
      generation.LoadFacts();
    },
        [&](const Tree& tree, PassReport report) {
      if (!options.store.empty()) {
        std::istringstream paths(inventory);
        auto names = ReadNames(paths);
        SavedPass pass;
        static_cast<PassReport&>(pass) = std::move(report);
        pass.day = today;
        pass.inventory = std::move(inventory);
        generation.Publish(tree, names, std::move(pass));
      }
    }},
       {emit,
        [&](const Tree& tree) {
      out << DescribeRulePage(tree);
      return 0;
    }},
       evaluate}
    );
  }
} // namespace architecture_check
