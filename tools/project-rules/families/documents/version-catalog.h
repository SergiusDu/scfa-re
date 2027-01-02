// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The tool catalog seen in documents and the names used for its pins.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

namespace architecture_check
{
  struct GuidePin
  {
    std::string name;
    std::string release;
    bool system;
    bool allSystems;
  };

  struct GuideCatalog
  {
    std::vector<GuidePin> pins;
    std::set<std::string> keys;
  };

  std::string GuideLower(std::string_view text);
  bool IsGuideRowWord(std::string_view text);
  GuideCatalog ReadGuideCatalog(const DocumentTree& tree);
} // namespace architecture_check
