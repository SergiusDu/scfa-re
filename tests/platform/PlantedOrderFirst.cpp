// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A planted fault: this file is made before PlantedOrderSecond.cpp, whose global it reads. For
// PlantedFaultDeathTest.AGlobalThatIsReadBeforeItIsMadeIsNamed in PlantedFaultTests.cpp beside it.

extern int gPlantedSecond;

int gPlantedFirst = gPlantedSecond + 1;
