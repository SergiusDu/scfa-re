// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Supplies document facts and guard sources to the checker and to its planted samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../build/build-input.h"
#include "../../../facts/markdown-document.h"
#include "../../../facts/document-guards.h"

namespace architecture_check
{
  struct DocumentReaders
  {
    std::function<MarkdownFile(const std::string&, std::string_view)> markdown;
    std::function<GuardSource(const std::string&, std::string_view)> guard;
  };

  void JudgeDocuments(
    const BuildInput& input,
    const std::function<void(const GuideFile&, Faults&)>& judgeFile,
    Faults& faults,
    const DocumentReaders& readers
  );

  std::vector<SampleResult> CheckDocumentSamples();
} // namespace architecture_check
