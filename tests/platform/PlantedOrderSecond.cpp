// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The global that PlantedOrderFirst.cpp beside it reads too early. The number is made when the program starts, not by
// the compiler.

#include <cstdlib>

int gPlantedSecond = std::abs(std::rand()) + 1;
