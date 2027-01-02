// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Converts Markdown bytes to facts without repository or process access.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../facts/markdown-document.h"

namespace architecture_check
{
  MarkdownFile ReadMarkdown(std::string_view path, std::string_view bytes);
} // namespace architecture_check
