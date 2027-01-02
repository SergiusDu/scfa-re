// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
// Writes the paths that a linker is given in one spelling, so that a kept link is found again.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

#pragma once

namespace scfa::gates
{
  /**
   * Reads the linker's input paths from the standard input, a line each, and writes them with the aliases of disks
   * expanded, in their order and UTF-8 spelling. False when a line could not be read or written.
   */
  bool WriteCanonicalLinkPaths();
} // namespace scfa::gates
