// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "tools/project-rules/facts/commands.h"

#include <algorithm>
#include <array>
#include <ranges>
#include <string_view>

namespace rules
{
  /**
   * Recognize a clone that copies repository metadata without checking out files.
   * [GIT_ALLOW_PROTOCOL](https://git-scm.com/docs/git#Documentation/git.txt-codeGITALLOWPROTOCOLcode)
   * still restricts the operation if Git rewrites the repository address.
   * [A checkout can run a hook](https://git-scm.com/docs/githooks#_post_checkout).
   */
  [[nodiscard]] inline bool IsFileOnlyGitClone(
    const architecture_check::Command& call,
    const std::size_t git
  )
  {
    if (call.name != "execute_process" && call.name != "scfa_run" && call.name != "scfa_ask") {
      return false;
    }
    static constexpr std::array<std::string_view, 7> prefix{
      "COMMAND", "${CMAKE_COMMAND}", "-E", "env", "GIT_ALLOW_PROTOCOL=file", "git", "clone"
    };
    constexpr auto wordsBeforeGit = prefix.size() - 2;
    if (git < wordsBeforeGit || git + 1 >= call.words.size()) {
      return false;
    }
    const auto first = call.words.begin() + static_cast<std::ptrdiff_t>(git - wordsBeforeGit);
    if (!std::ranges::equal(prefix, std::ranges::subrange(first, first + prefix.size()), {}, {},
                            &architecture_check::Word::text)) {
      return false;
    }
    const auto optionIsLocal = [](const std::string_view word) {
      return word == "--local" || word == "--shared" || word == "--no-checkout" || word == "--quiet";
    };
    bool local = false;
    bool noCheckout = false;
    auto option = git + 2;
    for (; option < call.words.size() && optionIsLocal(call.words[option].text); ++option) {
      local |= call.words[option].text == "--local";
      noCheckout |= call.words[option].text == "--no-checkout";
    }
    if (!local || !noCheckout || option + 2 >= call.words.size() || call.words[option].text != "--" ||
        !call.words[option + 1].quoted || !call.words[option + 2].quoted) {
      return false;
    }
    const auto end = option + 3;
    if (end == call.words.size()) {
      return true;
    }
    const auto& next = call.words[end].text;
    return next == "COMMAND" || next == "RESULT_VARIABLE" || next == "COMMAND_ERROR_IS_FATAL";
  }
} // namespace rules
