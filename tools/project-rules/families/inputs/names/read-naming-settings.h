// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Supplies named things and naming settings to the rule family.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names
#pragma once

#include "../../names/specific-name-policy.h"
#include "../../../facts/commands.h"

namespace architecture_check
{
  inline constexpr auto kNamingDebt = "cmake/settings/specific-name-exceptions.cmake";
  inline constexpr auto kNamingSettings = "cmake/settings/specific-names.cmake";

  void JudgeSpecificNames(const std::set<std::string>& paths, std::span<const Command> settings, Faults& faults);
} // namespace architecture_check
