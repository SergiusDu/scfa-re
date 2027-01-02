// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Finds comments and instructions lost behind sudo in commands people paste.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "paste.h"

namespace architecture_check
{
  void PasteBlock::Judge(
    const Facts& guide,
    Faults& faults
  )
  {
    const auto& file = guide.markdown;
    for (const auto& code : file.code) {
      if (!code.block || (code.language != "sh" && code.language != "bat")) {
        continue;
      }
      std::string_view text = code.text;
      bool behindSudo = false;
      for (int number = code.line + 1; !text.empty(); ++number) {
        const auto end = text.find('\n');
        const auto line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        if (behindSudo) {
          faults.push_back(
            {std::string(id),
             file.path,
             number,
             "sudo",
             "a line behind `sudo` in a block that people paste",
             "End the block with the line of `sudo`, and begin another one"}
          );
        } else if (line.starts_with('#') || line.contains(" #") || line.contains("\t#")) {
          faults.push_back(
            {std::string(id),
             file.path,
             number,
             "comment",
             "a comment in a block that people paste",
             "Say it in the text above the block, or mark the block `bash` when it is a script"}
          );
        }
        behindSudo = line.contains("sudo ");
      }
    }
  }
} // namespace architecture_check
