// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads the effective retry options of download commands.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "download-retries.h"

#include "started-commands.h"

namespace architecture_check
{
  namespace
  {
    bool PositiveRetry(
      std::string_view count
    )
    {
      return !count.empty() && std::ranges::all_of(count, AsciiDigit) && count.find_first_not_of('0') != count.npos;
    }

    bool DownloadLacksRetry(
      std::span<const Word> words
    )
    {
      const auto call = WorkflowArgument(words.front());
      std::string program(call.substr(call.find_last_of("/\\") + 1));
      for (char& c : program) {
        if (c >= 'A' && c <= 'Z') {
          c += 'a' - 'A';
        }
      }
      constexpr std::array powerShell{"invoke-webrequest", "invoke-restmethod", "iwr", "irm"};
      if (std::ranges::contains(powerShell, program)) {
        return words.size() > 1;
      }
      if ((program != "curl" && program != "curl.exe") || words.size() < 2) {
        return false;
      }
      bool retries = false;
      bool allErrors = false;
      bool options = true;
      bool loopback = false;
      bool remote = false;
      for (std::size_t i = 1; i < words.size(); ++i) {
        auto value = WorkflowArgument(words[i]);
        if (options && value == "--") {
          options = false;
        } else if (options && value == "--retry") {
          retries = i + 1 < words.size() && PositiveRetry(WorkflowArgument(words[++i]));
        } else if (options && value.starts_with("--retry=")) {
          retries = PositiveRetry(value.substr(8));
        } else if (options && (value == "--retry-all-errors" || value == "--no-retry-all-errors")) {
          allErrors = value == "--retry-all-errors";
        } else if (value.starts_with("https://") || value.starts_with("http://")) {
          value.remove_prefix(value.find("://") + 3);
          const auto host = value.substr(0, value.find_first_of(":/?#"));
          loopback |= host == "127.0.0.1";
          remote |= host != "127.0.0.1";
        }
      }
      return !(retries && allErrors) && (!loopback || remote);
    }
  } // namespace

  void WorkflowDownloadRetries::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
      if (VisitWorkflowCommands(step, DownloadLacksRetry)) {
        faults.push_back(
          {std::string(id),
           file.path,
           step.run->script.line,
           {},
           "a download lacks retry on all errors",
           "Use curl --retry with a positive count and --retry-all-errors"}
        );
      }
    });
  }
} // namespace architecture_check
