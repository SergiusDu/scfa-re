// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A file of the small simulation. Its build says whether it includes Bridge.h.
#if SIM_ORDINARY
#include "Bridge.h"
#else
constexpr int ordinary = 0;
#endif

int simulation()
{
  return ordinary + from_every_file;
}
