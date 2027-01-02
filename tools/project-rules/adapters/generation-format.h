// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Encodes a complete snapshot of facts without filesystem access.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "source-state.h"
#include "../application/ports.h"
#include "../families/inputs/build/judge-build.h"
#include "../facts/document-guards.h"
#include "../facts/markdown-document.h"
#include "../facts/source-uses.h"
#include "../facts/workflow-document.h"
#include "../facts/workflow-starts.h"
#include "hash.h"

#include <iosfwd>

namespace architecture_check
{
  struct SourceToken
  {
    std::size_t begin;
    std::size_t size;
    int line;
    bool flag;
  };

  using CppTokens = std::array<std::vector<SourceToken>, 8>;

  struct SavedSource
  {
    std::optional<SourceState> state;
    ContentDigest content{};
    std::string text;
    std::optional<Commands> commands;
    std::optional<CppTokens> cpp;
    std::optional<WorkflowFile> workflow;
    std::optional<Fault> workflowFault;
    std::optional<WorkflowRun> workflowScript;
    std::optional<ForkGuide> forkGuide;
    std::optional<std::vector<std::string>> cacheLineEndings;
    std::optional<MarkdownFile> markdown;
    std::optional<GuardSource> documentGuard;
    std::array<std::optional<Faults>, static_cast<std::size_t>(FileFacts::Count)> findings;
    bool used = false;
    std::string_view encoded;
  };

  /** What one file uses. Its text stays out of the store, as the engine has tens of megabytes of it. */
  struct SavedSourceUses
  {
    std::optional<SourceState> state;
    SourceUses uses;
    bool used = false;
  };

  using SavedSources = std::map<std::string, SavedSource, std::less<>>;

  struct SavedGeneration
  {
    ContentDigest rows{};
    std::map<std::string, SavedSourceUses, std::less<>> uses;
    SavedSources sources;
  };

  inline constexpr std::size_t kGenerationLimit = 128 * 1024 * 1024;

  struct PassInput
  {
    std::string name;
    char kind{};
    std::optional<SourceState> state;
  };

  struct SavedPass : PassReport
  {
    ContentDigest program{};
    std::optional<SourceState> programState;
    std::string day;
    std::string inventory;
    std::size_t payloadSize = 0;
    std::vector<PassInput> inputs;
  };

  std::optional<SavedPass> DecodePass(std::istream& input);
  std::string EncodePass(const SavedPass& pass, const ContentDigest& program);

  SavedGeneration DecodeGeneration(std::string_view bytes, const ContentDigest& program);
  std::string
  EncodeGeneration(const SavedGeneration& generation, const ContentDigest& program, std::size_t previousSize);
} // namespace architecture_check
