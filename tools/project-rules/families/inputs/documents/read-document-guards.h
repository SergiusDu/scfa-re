// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Extracts test declarations and named rule pages from the source of guards.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../../facts/document-guards.h"

namespace architecture_check
{
  GuardSource ReadDocumentGuard(std::string_view path, std::string_view text);
} // namespace architecture_check
