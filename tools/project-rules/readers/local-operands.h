// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Literal values visible before a CMake command in its own file or function.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#pragma once

#include "../facts/operands.h"

namespace architecture_check
{
  std::vector<OperandBindings> ReadLocalOperands(const Commands& commands);
} // namespace architecture_check
