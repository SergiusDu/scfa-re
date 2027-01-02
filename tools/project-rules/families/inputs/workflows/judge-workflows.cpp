// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Supplies the same workflow facts to the checker and the policy's samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "../registry.h"
#include "judge-workflows.h"

#include "../../build/build-input.h"
#include "../../../readers/read-cache-stores.h"
#include "read-workflow-starts.h"
#include "../../../readers/read-build-text.h"

#include <filesystem>
#include <regex>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    SourceOpens OpensIn(
      const std::string& text
    )
    {
      // The roots a source opens a checkout file by: the macros and the one name two test programs give the root on
      // master, and `InCheckout("...")` here. A bare SCFA_SOURCE_DIR names no file, so it cannot be followed.
      static const std::regex root(
        R"re(\b(SCFA_SOURCE_DIR|SCFA_TEST_LUA_DIR|kSource)\b\)?((?:\s*[/+]?\s*"[^"\n]*")*))re"
      );
      static const std::regex call(
        R"re(\bInCheckout\s*\(\s*("[^"\n]*")?((?:\s*\)*\s*[/+]?\s*"[^"\n]*")*))re"
      );
      static const std::regex literal(R"re("([^"\n]*)")re");
      SourceOpens all;
      if (!text.contains("SCFA_SOURCE_DIR") && !text.contains("SCFA_TEST_LUA_DIR") && !text.contains("kSource") &&
          !text.contains("InCheckout")) {
        return all;
      }
      const auto add = [&](std::string base, const std::string& names) {
        std::filesystem::path path = std::move(base);
        for (std::sregex_iterator name(names.begin(), names.end(), literal), end; name != end; ++name) {
          const std::string part = (*name)[1];
          path /= part.substr(std::min(part.find_first_not_of('/'), part.size()));
        }
        std::string file = path.lexically_normal().generic_string();
        file.erase(file.find_last_not_of('/') + 1);
        if (!file.empty()) {
          all.opened.push_back(std::move(file));
        }
      };
      for (std::sregex_iterator it(text.begin(), text.end(), root), end; it != end; ++it) {
        const std::string names = (*it)[2];
        if (names.empty()) {
          const bool isNamed = it->position() > 10 && text.substr(it->position() - 10, 10) == "kSource = ";
          all.unread = all.unread || ((*it)[1] == "SCFA_SOURCE_DIR" && !isNamed);
          continue;
        }
        add((*it)[1] == "SCFA_TEST_LUA_DIR" ? "tests/lua" : "", names);
      }
      for (std::sregex_iterator it(text.begin(), text.end(), call), end; it != end; ++it) {
        if (!(*it)[1].matched) {
          continue;
        }
        add("", (*it)[1].str() + (*it)[2].str());
      }
      return all;
    }

    struct WorkflowInputs
    {
      std::vector<WorkflowFile> files;
      std::vector<std::string> cacheLineEndings;
      ForkGuide forkGuide;
      std::map<std::string, std::string, std::less<>> sources;
      std::set<std::string> names;

      void Read(
        std::string_view path,
        std::string_view text,
        Faults& faults,
        const WorkflowReaders& readers = {}
      )
      {
        names.insert(std::string(path));
        if (path == kCacheAttributes) {
          cacheLineEndings = readers.attributes ? readers.attributes(text) : ReadCacheLineEndings(text);
        } else if (path == kForkGuide) {
          forkGuide = readers.forkGuide ? readers.forkGuide(text) : ReadForkGuide(text);
        } else if (path.ends_with(".cpp") || path.ends_with(".h") || path.ends_with(".inl")) {
          sources.emplace(std::string(path), std::string(text));
        } else if (const auto kind = ClassifyWorkflow(path)) {
          auto file = readers.workflow ? readers.workflow(path, text, *kind) : ReadWorkflow(path, text, *kind);
          if (file) {
            files.push_back(std::move(*file));
          } else {
            faults.push_back(std::move(file.error()));
          }
        }
      }

      std::map<std::string, SourceOpens, std::less<>> Opens() const
      {
        std::map<std::string, SourceOpens, std::less<>> opens;
        for (const auto& [path, text] : sources) {
          auto found = OpensIn(text);
          if (!found.opened.empty() || found.unread) {
            opens.emplace(path, std::move(found));
          }
        }
        return opens;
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
    const std::set<std::string>& names,
    const std::map<std::string, Commands>& cmake,
    const std::function<void(const WorkflowFile&, Faults&)>& judgeFile,
    Faults& faults,
    const WorkflowReaders& readers
  )
  {
    WorkflowInputs inputs;
    inputs.names = names;
    for (const auto& [path, yaml] : texts) {
      inputs.Read(path, yaml, faults, readers);
    }
    auto scripts = ReadWorkflowEntrySources(texts, [&](std::string_view name, std::string_view text) {
      return readers.script ? readers.script(name, text) : ReadWorkflowRun(name, {std::string(text), 1, 1});
    });
    const WorkflowTree tree = inputs.View(cmake)
                                .WithSourceOpens(inputs.Opens(), inputs.names)
                                .WithEntrySources(std::move(scripts));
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
        inputs.names.insert(name);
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
        visit(inputs.View(cmake)
                .WithSourceOpens(inputs.Opens(), inputs.names)
                .WithEntrySources(ReadWorkflowEntrySources(sample.additional)));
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
