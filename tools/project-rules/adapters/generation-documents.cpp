// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Builds the typed document input view for a checkout or a planted sample.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "findings-between-checks.h"
#include "../families/inputs/documents/read-document-guards.h"
#include "../readers/read-markdown.h"

namespace architecture_check
{
  MarkdownFile Generation::Markdown(
    const std::string& name,
    std::string_view text
  )
  {
    if (store_.empty()) {
      return ReadMarkdown(name, text);
    }
    auto& source = data_.sources.at(name);
    if (!source.markdown) {
      source.markdown = ReadMarkdown(name, text);
      source.encoded = {};
      dirty_ = true;
    }
    return *source.markdown;
  }

  GuardSource Generation::DocumentGuardSource(
    const std::string& name,
    std::string_view text
  )
  {
    if (store_.empty()) {
      return ReadDocumentGuard(name, text);
    }
    auto& source = data_.sources.at(name);
    if (!source.documentGuard) {
      source.documentGuard = ReadDocumentGuard(name, text);
      source.encoded = {};
      dirty_ = true;
    }
    return *source.documentGuard;
  }
} // namespace architecture_check
