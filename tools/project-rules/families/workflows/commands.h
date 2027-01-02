// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Identifies commands started by decoded workflow steps.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../facts/workflow-commands.h"

namespace architecture_check
{
  inline bool IsScfaCommand(
    const Word& word
  )
  {
    return word.text == "./scfa" || word.text == "./scfa.cmd" || word.text == "scfa" || word.text == "scfa.cmd";
  }

  inline bool IsScfaCheck(
    std::span<const Word> words
  )
  {
    return words.size() >= 3 && words[1].text == "check" && IsScfaCommand(words.front());
  }

  inline std::string_view WorkflowArgument(
    const Word& word
  )
  {
    const std::string_view text = word.text;
    return text.substr(0, text.find_first_of(");|&"));
  }
} // namespace architecture_check
