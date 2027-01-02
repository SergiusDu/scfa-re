// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The document policies evaluated by the architecture checker.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../core/evaluation.h"
#include "example-commands.h"
#include "guards.h"
#include "link-targets.h"
#include "names.h"
#include "paste.h"
#include "page-shape.h"
#include "source-copies.h"
#include "version-uses.h"

namespace architecture_check
{
  using DocumentRules = RuleList<
    FileRule<PasteBlock>,
    TreeRule<GuideCommand>,
    TreeRule<DocumentRuleName>,
    TreeRule<DocumentGuard>,
    TreeRule<RuleDocumentShape>,
    TreeRule<DocumentLinkTarget>,
    TreeRule<DocumentSourceCopy>,
    TreeRule<LegacyTestPlant>,
    TreeRule<DocumentVersions>,
    TreeRule<DocumentRowWord>>;
} // namespace architecture_check
