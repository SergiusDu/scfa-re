// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Owns one complete inventory of source facts and local findings between checks.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "generation-format.h"

#include <fstream>
#include <expected>
#include <mutex>

namespace architecture_check
{
  struct PassCounts
  {
    std::size_t read = 0;
    std::size_t judged = 0;
  };

  class Generation
  {
  public:
    Generation(std::filesystem::path store, const std::filesystem::path& program);
    const SavedPass* Recall(
      const std::filesystem::path& root,
      std::string_view inventory,
      std::string_view today,
      std::size_t jobs,
      bool needsPage
    );
    std::optional<char> ExistingKind(std::string_view name) const;
    void LoadFacts();
    std::string Read(const std::string& name, const std::filesystem::path& file);
    SourceUses Uses(const std::string& name, const std::filesystem::path& file, const std::string* text);
    Commands Parse(const std::string& name, const std::string& text);
    void KeepCommands(std::map<std::string, Commands>& input);
    CppFile Cpp(const std::string& name, const std::string& text);
    std::expected<WorkflowFile, Fault> Workflow(std::string_view name, std::string_view text, WorkflowKind kind);
    ForkGuide WorkflowForkGuide(std::string_view text);
    WorkflowRun WorkflowScript(std::string_view name, std::string_view text);
    std::vector<std::string> CacheLineEndings(std::string_view text);
    MarkdownFile Markdown(const std::string& name, std::string_view text);
    GuardSource DocumentGuardSource(const std::string& name, std::string_view text);
    void BeginJudging();
    void Judge(std::string_view name, FileFacts type, const std::function<void(Faults&)>& judge, Faults& faults);
    void Publish(const Tree& tree, std::span<const std::string> names, SavedPass pass);

    PassCounts Counts() const
    {
      return {reads_, judged_.size()};
    }

  private:
    std::filesystem::path store_;
    ContentDigest program_{};
    std::optional<SourceState> programState_;
    std::ifstream previous_;
    std::optional<SavedPass> pass_;
    std::vector<SourceObservation> observed_;
    std::string previousFacts_;
    const SourceObservation* Observation(std::string_view name) const;
    SavedGeneration data_;
    std::set<std::string, std::less<>> judged_;
    std::mutex mutex_;
    std::size_t reads_ = 0;
    bool dirty_ = false;
  };
} // namespace architecture_check
