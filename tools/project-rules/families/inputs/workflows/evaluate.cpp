// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Supplies the same workflow facts to the checker and the policy's samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "../registry.h"
#include "evaluate.h"

#include "../../build/build-input.h"
#include "../../../readers/read-cache-stores.h"
#include "read-workflow-starts.h"
#include "../../../readers/read.h"

#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    struct WorkflowInputs
    {
      std::vector<WorkflowFile> files;
      std::vector<std::string> cacheLineEndings;
      ForkGuide forkGuide;

      void Read(
        std::string_view path,
        std::string_view text,
        Faults& faults,
        const WorkflowReaders& readers = {}
      )
      {
        if (path == kCacheAttributes) {
          cacheLineEndings = readers.attributes ? readers.attributes(text) : ReadCacheLineEndings(text);
        } else if (path == kForkGuide) {
          forkGuide = readers.forkGuide ? readers.forkGuide(text) : ReadForkGuide(text);
        } else if (const auto kind = ClassifyWorkflow(path)) {
          auto file = readers.workflow ? readers.workflow(path, text, *kind) : ReadWorkflow(path, text, *kind);
          if (file) {
            files.push_back(std::move(*file));
          } else {
            faults.push_back(std::move(file.error()));
          }
        }
      }

      WorkflowTree View(
        const std::map<std::string, Commands>& cmake
      ) const
      {
        const auto commands = [&](const char* path) -> std::span<const Command> {
          const auto found = cmake.find(path);
          if (found == cmake.end()) {
            return {};
          }
          return found->second;
        };
        return {
          files,
          cmake,
          ReadCacheStores(commands(kCacheStores)),
          commands(kCompiledProducer),
          commands(kCompiledConsumer),
          cacheLineEndings,
          {},
          ReadCheckCondition(commands(kCheckCondition)),
          forkGuide
        };
      }
    };
  } // namespace

  void JudgeWorkflows(
    const Texts& texts,
    const std::map<std::string, Commands>& cmake,
    const std::function<void(const WorkflowFile&, Faults&)>& judgeFile,
    Faults& faults,
    const WorkflowReaders& readers
  )
  {
    WorkflowInputs inputs;
    for (const auto& [path, yaml] : texts) {
      inputs.Read(path, yaml, faults, readers);
    }
    auto scripts = ReadWorkflowEntrySources(texts, [&](std::string_view name, std::string_view text) {
      return readers.script ? readers.script(name, text) : ReadWorkflowRun(name, {std::string(text), 1, 1});
    });
    const WorkflowTree tree = inputs.View(cmake).WithEntrySources(std::move(scripts));
    for (const auto& file : inputs.files) {
      judgeFile(file, faults);
    }
    WorkflowRules::JudgeTrees([&](std::type_identity<WorkflowTree>) -> const auto& {
      return tree;
    }, faults);
  }

  std::vector<SampleResult> CheckWorkflowSamples()
  {
    auto samples = WorkflowRules::CheckSamples([](const WorkflowSample& sample, const auto& visit) {
      WorkflowInputs inputs;
      Faults faults;
      std::map<std::string, Commands> cmake;
      const auto read = [&](std::string_view path, std::string_view text) {
        std::string name(path);
        if (IsCMake(name)) {
          cmake.emplace(name, ReadCMake(name, std::string(text)));
        } else {
          inputs.Read(path, text, faults);
        }
      };
      read(sample.path, sample.yaml);
      for (const auto& source : sample.additional) {
        read(source.path, source.text);
      }
      std::ranges::sort(inputs.files, {}, &WorkflowFile::path);
      if (!faults.empty()) {
        // The sample is itself invalid. Let it fail with the parse diagnostic.
        throw std::logic_error(faults.front().file + ": " + faults.front().found);
      }
      if constexpr (std::invocable<decltype(visit), WorkflowFile>) {
        for (const auto& file : inputs.files) {
          visit(file);
        }
      } else {
        visit(inputs.View(cmake).WithEntrySources(ReadWorkflowEntrySources(sample.additional)));
      }
    });
    constexpr auto path = ".github/workflows/syntax-sample.yml";
    const auto bad = ReadWorkflow(path, "jobs: [", WorkflowKind::Workflow);
    const auto good = ReadWorkflow(path, "jobs: {}\n", WorkflowKind::Workflow);
    samples.push_back({kWorkflowSyntax, bad ? Faults{} : Faults{bad.error()}, {{path, 1, ""}}, 1});
    samples.push_back({kWorkflowSyntax, good ? Faults{} : Faults{good.error()}, {}, 1});
    return samples;
  }

  RuleFamily RegisterWorkflows()
  {
    return {kWorkflowRuleIds, CheckWorkflowSamples, [](RulePage& page, const Texts&) {
      Describe<WorkflowRules>(page);
      page.rules.at(std::string(kWorkflowSyntax)).scopes.insert({"file", DescribeInput("workflow files")});
    }};
  }
} // namespace architecture_check
