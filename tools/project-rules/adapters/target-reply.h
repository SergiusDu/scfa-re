// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Runs the generated-target policy on one CMake build folder.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#pragma once

#include <filesystem>
#include <iosfwd>

namespace architecture_check
{
  int CheckTargetReply(const std::filesystem::path& build, std::ostream& out);
} // namespace architecture_check
