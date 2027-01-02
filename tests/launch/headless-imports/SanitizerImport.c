// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// The fixture gives the game's import check a real PE descriptor from the sanitizer import library.
__declspec(dllimport) void __asan_init(void);

void ScfaSanitizerImportEntry(void);
void ScfaSanitizerImportEntry(void)
{
  __asan_init();
}
