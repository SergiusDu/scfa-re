// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What a function is called on each system, so that one list of reviewed calls serves all.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md
#pragma once

#include <string>
#include <string_view>

namespace scfa::gates::math
{
  /**
   * A function's name without demangler spacing differences, the NDK inline namespace or a cold-clone suffix.
   */
  [[nodiscard]] std::string Normalized(std::string_view function);

  /**
   * Expands the reviewed signature's ABI placeholders for the compiler target, which is empty for a native LP64 build.
   */
  [[nodiscard]] std::string ReviewedSpelling(std::string_view function, std::string_view target);
} // namespace scfa::gates::math
