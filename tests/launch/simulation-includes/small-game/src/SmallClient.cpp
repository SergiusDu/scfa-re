// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A file of the small client: it may read the module that is closed to the simulation.
#include "input/ClientOnly.h"

int client()
{
  return CLIENT_ONLY_BYTE;
}
