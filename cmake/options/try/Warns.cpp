// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// For cmake/options/try-warnings.cmake: a warning that every compiler of ours says, and code for a linker to take.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#warning "planted"

extern "C" int scfa_try_warns();
extern "C" int scfa_try_warns()
{
  return 0;
}
