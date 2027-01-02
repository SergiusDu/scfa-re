// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Proves the game's import checker recognizes each CRT provider family in the linked image.
__declspec(dllimport) void ScfaCrtProviderFixture(void);

void ScfaCrtProviderImportEntry(void);
void ScfaCrtProviderImportEntry(void)
{
  ScfaCrtProviderFixture();
}
