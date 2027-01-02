// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks when compiled code is read and saved in a workflow.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "compiled-cache.h"

#include "started-commands.h"

#include <iterator>

namespace architecture_check
{
  namespace
  {
    bool MustCompileFromScratch(
      std::string_view path
    )
    {
      const auto name = path.substr(path.rfind('/') + 1);
      constexpr std::array<std::string_view, 4> prefixes{"nightly", "replay", "parity", "x87"};
      return std::ranges::any_of(prefixes, [&](auto prefix) {
        return name.starts_with(prefix);
      });
    }

    bool IsCachePart(
      std::string_view part
    )
    {
      return !part.empty() && std::ranges::all_of(part, [](char c) {
        return (c >= 'a' && c <= 'z') || AsciiDigit(c) || c == '-';
      });
    }

    /** Whether `step` runs a command of the launcher that configures with SCFA_CHECK_SETTINGS and compiles. */
    bool CompilesWithCheckSettings(
      const WorkflowStep& step
    )
    {
      return VisitWorkflowCommands(step, [](std::span<const Word> words) {
        if (words.size() < 3 || !IsScfaCommand(words.front())) {
          return false;
        }
        const auto part = WorkflowArgument(words[2]);
        if (!IsCachePart(part) || part.starts_with('-')) {
          return false;
        }
        if (words[1].text == "build" || words[1].text == "test") {
          return true;
        }
        return IsScfaCheck(words) && words.size() >= 5 && words[3].text == "--job" &&
          !WorkflowArgument(words[4]).empty();
      });
    }

    bool MarksCacheDone(
      const WorkflowStep& step
    )
    {
      const auto* done = StepInput(step, "done");
      return done && done->text == "true";
    }
  } // namespace

  void CompiledCacheOrder::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto tell = [&](std::string_view file, int line, const char* found, const char* next) {
      faults.push_back({std::string(id), std::string(file), line, {}, found, next});
    };
    std::size_t jobs = 0;
    for (const auto& file : tree.files) {
      if (file.kind != WorkflowKind::Workflow) {
        continue;
      }
      for (const auto& job : file.jobs) {
        const auto compiled = [](const WorkflowStep& step) {
          return LocalWorkflowAction(step) == ".github/actions/compiled";
        };
        const auto first = std::ranges::find_if(job.steps, compiled);
        if (first == job.steps.end()) {
          continue;
        }
        ++jobs;
        const auto tellJob = [&](const char* found, const char* next) {
          tell(file.path, job.id.line, found, next);
        };
        if (MustCompileFromScratch(file.path)) {
          tellJob("it ships or proves what it compiles", "Compile all of it here.");
        }
        const auto finish = std::ranges::find_if(std::next(first), job.steps.end(), compiled);
        const auto* part = StepInput(*first, "part");
        const auto* endPart = finish == job.steps.end() ? nullptr : StepInput(*finish, "part");
        if (
          !part || !IsCachePart(part->text) || !endPart || part->text != endPart->text || MarksCacheDone(*first) ||
          !MarksCacheDone(*finish)
        ) {
          tellJob(
            "it takes compiled code and does not end it", "Name the same part again behind the build, with done."
          );
          continue;
        }
        if (!std::ranges::any_of(std::next(first), finish, CompilesWithCheckSettings)) {
          tellJob(
            "nothing builds with what it takes",
            "Run a job of `scfa check`, `scfa build` or `scfa test` between the two."
          );
        }
        const auto save = std::ranges::find_if(job.steps, [](const WorkflowStep& step) {
          const auto* key = StepInput(step, "key");
          return key && key->text.starts_with("compiled-");
        });
        if (save == job.steps.end()) {
          continue;
        }
        if (StepInput(*save, "key")->text != "compiled-" + part->text + "-${{ steps.compiled.outputs.version }}") {
          tellJob("it saves under another name than it reads", "Name the part in the key.");
        }
        const auto* path = StepInput(*save, "path");
        if (!path || path->text != "${{ steps.compiled.outputs.path }}") {
          tellJob("it saves other files than it reads", "Use the path output of the compiled cache step.");
        }
        if (save < finish || std::ranges::any_of(std::next(save), job.steps.end(), [](const WorkflowStep& step) {
          return step.run || step.name;
        })) {
          tellJob("it saves before its last check", "Save behind it.");
        }
      }
    }
    if (!std::ranges::any_of(tree.compiledProducer, [](const Command& command) {
      return command.name == "file" && command.At(0) == "APPEND" && command.At(1) == "$ENV{GITHUB_ENV}" &&
        std::ranges::any_of(command.words, [](const Word& word) {
        return word.text == R"(SCFA_CHECK_SETTINGS=${options}\n)";
      });
    })) {
      tell(kCompiledProducer, 1, "a configure does not turn the cache on", "Export SCFA_CHECK_SETTINGS.");
    }
    if (!std::ranges::any_of(tree.compiledConsumer, [](const Command& command) {
      return command.name == "set" && command.words.size() == 3 && command.At(0) == "settings" &&
        command.At(1) == "-C" && command.At(2) == "$ENV{SCFA_CHECK_SETTINGS}";
    })) {
      tell(kCompiledConsumer, 1, "a configure does not turn the cache on", "Pass SCFA_CHECK_SETTINGS to CMake via -C.");
    }
    const auto steps = tree.cmake.find(kCompiledSteps);
    if (steps == tree.cmake.end() || !std::ranges::any_of(steps->second, [](const Command& command) {
      return command.name == "list" && command.words.size() == 4 && command.At(0) == "APPEND" &&
        command.At(1) == "settings" && command.At(2) == "-C" && command.At(3) == "$ENV{SCFA_CHECK_SETTINGS}";
    })) {
      tell(kCompiledSteps, 1, "a configure does not turn the cache on", "Pass SCFA_CHECK_SETTINGS to CMake via -C.");
    }
    if (jobs < 5) {
      tell(workflow, 1, "this rule no longer sees the jobs with compiled code", "Check their compiled cache steps.");
    }
  }
} // namespace architecture_check
