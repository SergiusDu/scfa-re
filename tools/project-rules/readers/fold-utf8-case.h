// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Case-folds UTF-8 text with the same Unicode tables as the Markdown reader.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names
#pragma once

#include <string>
#include <string_view>

namespace architecture_check
{
  std::string FoldUtf8Case(std::string_view text);
} // namespace architecture_check
