// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the commands visible in a CMake dispatch.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../facts/check-inventory.h"

namespace architecture_check
{
  void ReadDispatch(const Commands& file, const Rows& rows, Commands& visible, Commands& opaque);
}
