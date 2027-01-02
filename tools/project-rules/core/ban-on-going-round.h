// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What every refusal of a check says at its end. cmake/base/marks/fault.cmake has the same words, and the rule
// exception-for-new-code refuses a difference.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include <string_view>

namespace architecture_check
{
  inline constexpr std::string_view kNoWayRound = "**STRICTLY FORBIDDEN, FOR EVERY AGENT AND EVERY PERSON: GOING ROUND "
                                                  "THIS CHECK.** No new exception, no softer rule, "
                                                  "no switch, no other spelling. Cure the code in good faith. The only "
                                                  "exception is code that is older than the check.";
} // namespace architecture_check
