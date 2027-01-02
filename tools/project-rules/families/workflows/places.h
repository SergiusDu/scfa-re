// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The files that declare the project’s workflow conditions and caches.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include <string_view>

namespace architecture_check
{
  inline constexpr auto kCheckCondition = "cmake/launch/workflows.cmake";
  inline constexpr std::string_view kForkGuide = "CONTRIBUTING.md";

  inline constexpr auto kCacheStores = "cmake/settings/github-cache-entries.cmake";
  inline constexpr std::string_view kCacheAttributes = ".gitattributes";
} // namespace architecture_check
