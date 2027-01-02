// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads what a source uses of other files and of the native input.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "find-source-uses.h"

#include "../facts/native-input-names.h"
#include "includes-with-capital-letters.h"
#include "read-build-text.h"

namespace architecture_check
{
  namespace
  {
    bool IsWordLetter(
      const char letter
    )
    {
      return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') ||
        letter == '_';
    }

    /** One pass over the text, comments and strings included: only a source that has such a word is read as C++. */
    bool MentionsNativeInput(
      const std::string_view text
    )
    {
      for (std::size_t at = 0; at < text.size();) {
        if (!IsWordLetter(text[at])) {
          ++at;
          continue;
        }
        const auto begin = at;
        while (at < text.size() && IsWordLetter(text[at])) {
          ++at;
        }
        if (IsNativeInputName(text.substr(begin, at - begin))) {
          return true;
        }
      }
      return false;
    }

    void Add(
      GameModuleUses& uses,
      const std::string_view word,
      const int line,
      const GameModuleUseKind kind
    )
    {
      uses.rows.push_back(
        {static_cast<std::uint32_t>(uses.words.size()),
         static_cast<std::uint32_t>(word.size()),
         static_cast<std::uint32_t>(line),
         kind}
      );
      uses.words += word;
    }
  } // namespace

  SourceUses ReadSourceUses(
    const std::string_view file,
    const std::string_view text
  )
  {
    const auto includes = ReadCpp(file, text, CppDetail::Includes).includes;
    SourceUses result{KeepCapitalIncludes(includes), {}};
    const bool engine = file.starts_with(kEngineSources);
    const bool guarded =
      file.starts_with(kSharedInput) || file.starts_with(kTelemetry) || file.starts_with(kTelemetryAnalysis);
    for (const auto& include : includes) {
      // From outside, a header of the telemetry is reached by the name of its folder alone.
      if (guarded || (engine && include.path.contains("telemetry"))) {
        Add(
          result.modules,
          include.path,
          include.line,
          include.quoted ? GameModuleUseKind::QuotedInclude : GameModuleUseKind::AngledInclude
        );
      }
    }
    if (engine && MentionsNativeInput(text)) {
      for (const auto& name : ReadCpp(file, text).names) {
        if (IsNativeInputName(name.text)) {
          Add(result.modules, name.text, name.line, GameModuleUseKind::NativeInputName);
        }
      }
    }
    return result;
  }
} // namespace architecture_check
