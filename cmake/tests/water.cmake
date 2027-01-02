# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the drawn water: its effect, banks, rivers and falls: one row for each program, read on every system.
# cmake/base/marks/test.cmake says what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(water_effect_patch PROGRAM scfa_water_tests LABEL Render ENGINE none
  BREAKS "the patch of the water effect no longer fits, and the sea looks wrong or the effect does not compile"
  EACH_RUN "the water noise fixture asks the system for a Direct3D device"
  READS data/scfa/effects/water_hd.fx
  SOURCES tests/water/WaterEffectPatchTests.cpp tests/water/WaterInViewTests.cpp tests/water/UnderWaterTests.cpp tests/water/BedHeightsTests.cpp src/moho/terrain/water/WaterEffectPatch.cpp
    src/moho/terrain/water/WaterReflectionPatch.cpp tests/water/WaterNoiseTests.cpp
  ON windows LIBRARIES d3d11 d3dcompiler BECAUSE "the water noise tests run HLSL")

scfa_test(river_flow LABEL Render ENGINE none
  BREAKS "a river's waves run against its stream, or its effect does not compile"
  READS data/scfa/effects/water_hd.fx
  SOURCES tests/water/RiverFlowTests.cpp src/moho/terrain/water/RiverFlowPatch.cpp)

scfa_test(water_banks PROGRAM scfa_water_bank_tests LABEL Render ENGINE none
  BREAKS "the bank of a river shows holes, or water stands on land"
  READS data/scfa/effects/water_hd.fx
  SOURCES tests/water/WaterBankTests.cpp src/moho/terrain/water/WaterBankGrowth.cpp
    src/moho/terrain/water/WaterBankPatch.cpp src/moho/terrain/water/RiverFlowPatch.cpp)

scfa_test(water_detail_patch LABEL Render ENGINE client
  BREAKS "the detailed water loses its relief, or its effect does not compile"
  READS data/scfa/effects/water_hd.fx
  SOURCES tests/water/WaterDetailPatchTests.cpp
  ONLY client)

scfa_test(terrain_water_levels PROGRAM scfa_terrain_water_tests LABEL Render ENGINE none
  BREAKS "the colour of the ground under water is wrong on a map with several waters"
  SOURCES tests/water/TerrainWaterLevelTests.cpp src/moho/terrain/water/TerrainWaterLevelPatch.cpp)

scfa_test(water_body_tracker LABEL Render ENGINE none
  BREAKS "the waves of a still ship go on, or those of a moving one stop"
  SOURCES tests/water/WaterBodyTrackerTests.cpp)

scfa_test(water_domains PROGRAM scfa_water_domain_tests LABEL Render ENGINE none
  BREAKS "the waves of one lake show up in another"
  SOURCES tests/water/WaterDomainTests.cpp)

scfa_test(water_waterfalls PROGRAM scfa_waterfall_tests LABEL Render ENGINE none
  BREAKS "a waterfall is missing, in a wrong place or costs too much"
  SOURCES tests/water/WaterfallTests.cpp src/moho/terrain/water/WaterfallPlan.cpp src/moho/sim/WaterRivers.cpp)
