// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Readers used by the program and by the tests.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../facts/commands.h"
#include "../facts/cpp.h"

#include <optional>
#include <span>

namespace architecture_check
{
  /** Comment text borrows from the caller's input, one fact for each line of a comment. */
  Commands ReadCMake(const std::string& file, const std::string& text, std::vector<CMakeComment>* comments = nullptr);
  Commands ReadShell(const std::string& file, const std::string& text);

  /** The facts borrow the caller's path and text. */
  CppFile ReadCpp(std::string_view file, std::string_view text, CppDetail detail = CppDetail::Names);
  std::vector<Name> ReadMutableNamespaceObjects(std::span<const Name> tokens);
  std::vector<Name> ReadCppTypes(std::span<const Name> tokens);
  std::vector<RuleTest> ReadRuleTests(std::span<const Name> tokens, std::vector<Name>* earlyReturns = nullptr);
  std::optional<std::string> ReadPresetMinimum(std::string_view text);
  std::vector<PresetPath> ReadPresetPaths(const std::string& text);

  /** The names of all presets, also of those for a build and a test. */
  std::vector<std::string> ReadPresetNames(const std::string& text);
} // namespace architecture_check
