// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads shell commands and literal shell operands from a decoded workflow step.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "read-workflow.h"

#include "../facts/workflow-commands.h"

namespace architecture_check
{
  WorkflowRun ReadWorkflowRun(
    std::string_view path,
    WorkflowScalar script
  )
  {
    auto commands = ReadShell(std::string(path), script.text);
    WorkflowRun run{std::move(script), std::move(commands)};
    const std::string_view bytes = run.script.text;
    if (bytes.contains('#')) {
      WorkflowCommandScan scan(bytes);
      int line = run.script.sourceLine;
      for (std::size_t begin = 0; begin < bytes.size(); ++line) {
        const auto end = std::min(bytes.find('\n', begin), bytes.size());
        scan.Advance(end);
        if (const auto hash = scan.CommentOffset(); hash && *hash >= begin) {
          const auto prefix = bytes.substr(begin, *hash - begin);
          run.comments.push_back(
            {std::string(bytes.substr(*hash + 1, end - *hash - 1)),
             line,
             prefix.find_first_not_of(" \t") == prefix.npos}
          );
        }
        begin = std::min(end + 1, bytes.size());
      }
    }
    std::vector<WorkflowRun> subshells;
    VisitWorkflowCommands(run, [&](std::span<const Word> words) {
      if (words.size() < 3 || words[1].text != "-c") {
        return false;
      }
      const std::string_view call = words.front().text;
      const auto name = call.substr(call.find_last_of("/\\") + 1);
      if (name != "sh" && name != "bash" && name != "zsh") {
        return false;
      }
      const auto text = std::string_view(run.script.text).substr(words[2].begin);
      const char quote = text.front();
      if (quote != '\'' && quote != '"') {
        return false;
      }
      std::string child;
      for (std::size_t at = 1; at < text.size(); ++at) {
        const char c = text[at];
        if (c == quote) {
          if (at + 1 == text.size() || std::string_view(" \t\r\n;|&()").contains(text[at + 1])) {
            auto nested = ReadWorkflowRun(path, {std::move(child), run.script.line, run.script.sourceLine});
            nested.invocation = words.front().begin;
            subshells.push_back(std::move(nested));
          }
          break;
        }
        if (quote == '"' && c == '\\' && at + 1 < text.size() && std::string_view("$`\"\\\n").contains(text[at + 1])) {
          if (text[++at] != '\n') {
            child += text[at];
          }
        } else {
          child += c;
        }
      }
      return false;
    });
    run.subshells = std::move(subshells);
    return run;
  }

} // namespace architecture_check
