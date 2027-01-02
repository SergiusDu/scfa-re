// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <filesystem>
#include <iosfwd>

#include "core/Selection.h"

namespace scfa::performance
{

  /** Read one game's PR01 or preview JSONL performance recording and emit the selected records and a recovery summary.
   * `input` is a borrowed binary file, opened by the one opening owner for shared reading
   * (`platform::OpenSharedFile`), so a recording still being written stays readable.
   * After the session header, a refused record emits the valid prefix with a refused
   * summary and then throws; a legacy header refusal or an input read failure emits no
   * summary. `folder` is the recording's own folder: a stored companion replay name is
   * observed beside it, without reading the sibling's content. An empty `folder` means
   * the caller gave no recording location, so no sibling is looked for: the companion
   * observation stays `null` (the stored name stays in the replay reference) and in
   * particular the working directory is not searched; pass `.` to look there.
   */
  void
  Inspect(std::FILE* input, std::ostream& output, const Selection& selection, const std::filesystem::path& folder = {});
} // namespace scfa::performance
