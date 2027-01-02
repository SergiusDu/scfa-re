// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "SheetComparison.h"

namespace benchmark_report
{

  /// Closes the sheet by the results: whatever has a hand in a build and is not in the sheet shows itself here, without
  /// being known.
  ///
  /// A command that both sides start with the same words, whose compiler gets the same and which reads the same bytes
  /// has to make the same bytes. When it does not, something had a hand in it that the sheet does not see (a clock, a
  /// variable of the environment, a name of a folder, the order of threads), and nothing starts. A file that comes out
  /// differently explains those that are made of it. One that differs so and changes none of them is told and stops
  /// nothing, as nothing of it is in the program. Whether it does, those tell that are made of it and have no other
  /// difference: a precompiled header has the times of its files, and the objects that use it come out equal. Without
  /// such a witness it stops.
  ///
  /// `verdict.unlike` has the commands with a difference of their own; this adds those that such a file explains.
  void CompareResults(
    const ProgramCommands& baseline,
    const ProgramCommands& candidate,
    const SideFolders& ofBaseline,
    const SideFolders& ofCandidate,
    SheetVerdict& verdict
  );

} // namespace benchmark_report
