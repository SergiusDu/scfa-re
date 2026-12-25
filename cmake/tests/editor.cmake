# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the map editor: one row for each program, read on every system. cmake/base/marks/test.cmake says what
# the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(editor_field LABEL Editor ENGINE none
  BREAKS "the map editor makes another landscape from the same settings"
  SOURCES tests/editor/FieldTests.cpp tests/editor/FieldLandTests.cpp tests/editor/FieldInteropTests.cpp
    tests/editor/ErosionTests.cpp tests/editor/MapTexturesTests.cpp src/editor/tools/EdMapTextures.cpp
    tests/editor/FieldStackTests.cpp src/editor/tools/EdFieldStack.cpp tests/editor/GroundKindTests.cpp
    src/editor/tools/EdGroundKind.cpp tests/editor/MaskGenTests.cpp src/editor/tools/EdMaskGen.cpp
    tests/editor/RecipeTests.cpp src/editor/tools/EdRecipes.cpp tests/editor/RoundSixFieldTests.cpp
    tests/editor/RoundSevenFieldTests.cpp tests/editor/RoundEightFieldTests.cpp tests/editor/RoundNineFieldTests.cpp
    tests/editor/TextureSetsTests.cpp src/editor/tools/EdTexScale.cpp src/editor/tools/EdTextureSets.cpp
    tests/editor/SlopeRulesTests.cpp tests/editor/ErosionSuiteTests.cpp src/editor/tools/EdErosionSuite.cpp
    tests/editor/ScToolsTests.cpp src/editor/tools/EdScTools.cpp tests/editor/TerrainChecksTests.cpp
    src/editor/tools/EdTerrainChecks.cpp tests/editor/MapLayoutTests.cpp src/editor/tools/EdMapLayout.cpp
    tests/editor/LayoutMarkersTests.cpp src/editor/tools/EdLayoutMarkers.cpp tests/editor/AlphaGenTests.cpp
    src/editor/tools/EdAlphaGen.cpp tests/editor/MissionTests.cpp src/editor/tools/EdMission.cpp
    tests/editor/ModProjectTests.cpp src/editor/doc/EdModProject.cpp tests/editor/EffectMergeTests.cpp
    src/editor/doc/EdEffectMerge.cpp src/editor/doc/EdEmitter.cpp tests/editor/UnitLabTests.cpp
    src/editor/tools/EdUnitLab.cpp tests/editor/EditorModsTests.cpp src/editor/doc/EdEditorMods.cpp
    tests/editor/UnitIconTests.cpp src/editor/tools/EdUnitIcon.cpp tests/editor/RoundTwoFieldTests.cpp
    src/editor/tools/EdKeptPaths.cpp src/editor/doc/EdJsonTree.cpp src/editor/tools/EdSkeleton.cpp
    src/editor/tools/EdDetailPass.cpp src/editor/tools/EdMissionImport.cpp tests/editor/SelectModesTests.cpp
    src/editor/tools/EdSelectModes.cpp tests/editor/ViewMenuTests.cpp src/editor/ui/EdViewMenu.cpp
    tests/editor/ScenarioInfoTests.cpp src/editor/doc/EdScenarioInfo.cpp tests/editor/AssetCatalogTests.cpp
    src/editor/tools/EdAssetCatalog.cpp tests/editor/TerrainGraphTests.cpp
    "${PROJECT_BINARY_DIR}/generated/EdTerrainGraphFiles.cpp" src/editor/graph/EdTerrainGraph.cpp
    src/editor/graph/EdTerrainNodes.cpp src/editor/graph/EdNodeGraph.cpp src/editor/doc/EdJson.cpp
    src/editor/terrain/EdErosion.cpp src/editor/terrain/EdFieldEro2.cpp src/editor/terrain/EdFieldCore.cpp
    src/editor/terrain/EdFieldFilt.cpp src/editor/terrain/EdFieldGen.cpp src/editor/terrain/EdFieldLand.cpp
    src/editor/terrain/EdFieldSc.cpp src/editor/terrain/EdFieldPath.cpp src/editor/terrain/EdFieldInterop.cpp
  DEFINES "SCFA_FIELD_CASES=\"${PROJECT_SOURCE_DIR}/tests/editor/data/field_cases.lua\""
    "SCFA_EROSION_CASES=\"${PROJECT_SOURCE_DIR}/tests/editor/data/erosion_cases.lua\""
    "SCFA_TERRAIN_GRAPHS=\"${PROJECT_SOURCE_DIR}/tests/editor/data/graphs\""
  ONLY windows BECAUSE "the map editor is built on Windows alone")

scfa_test(editor_height_brush PROGRAM scfa_editor_brush_tests LABEL Editor ENGINE none
  BREAKS "a brush of the map editor breaks the symmetry of a map, or undo does not bring it back"
  SOURCES tests/editor/HeightBrushTests.cpp tests/editor/HeightHistoryTests.cpp tests/editor/SymmetryCheckTests.cpp
    tests/editor/HeightFileTests.cpp tests/editor/NewMapTests.cpp src/editor/doc/EdNewMap.cpp
    tests/editor/PreviewTests.cpp src/editor/doc/EdPreview.cpp tests/editor/MaskBrushTests.cpp
    tests/editor/MaskEncodingTests.cpp tests/editor/MaskBrushOptionsTests.cpp src/editor/tools/EdMaskBrush.cpp
    tests/editor/BrushLibraryTests.cpp src/editor/tools/EdBrushLibrary.cpp tests/editor/SymmetryFollowTests.cpp
    src/editor/tools/EdSymmetryFollow.cpp tests/editor/ArrangeTests.cpp src/editor/tools/EdArrange.cpp
    tests/editor/FindReplaceTests.cpp src/editor/tools/EdFindReplace.cpp tests/editor/ScatterTests.cpp
    src/editor/tools/EdScatter.cpp tests/editor/ModalTransformTests.cpp src/editor/tools/EdModalTransform.cpp
    tests/editor/LooksTests.cpp src/editor/doc/EdLooks.cpp tests/editor/WaterMaskTests.cpp
    src/editor/tools/EdWaterMasks.cpp tests/editor/InteropTests.cpp src/editor/tools/EdInterop.cpp
    tests/editor/ShaderProfileTests.cpp src/editor/tools/EdShaderProfiles.cpp tests/editor/LayerConvertTests.cpp
    src/editor/tools/EdLayerConvert.cpp tests/editor/SymmetrizeTests.cpp src/editor/tools/EdSymmetrize.cpp
    src/editor/terrain/EdFieldSc.cpp tests/editor/SaveFileTests.cpp src/editor/doc/EdSaveFile.cpp
    tests/editor/MarkerTests.cpp src/editor/tools/EdMarkers.cpp tests/editor/CameraFrameTests.cpp
    src/editor/tools/EdCameraFrame.cpp tests/editor/ResizeTests.cpp src/editor/tools/EdResize.cpp
    tests/editor/TerrainPathTests.cpp src/editor/tools/EdTerrainPath.cpp tests/editor/TextureFilesTests.cpp
    src/editor/tools/EdTextureFiles.cpp tests/editor/ScmTests.cpp src/editor/tools/EdScm.cpp
    tests/editor/DecalShapeTests.cpp src/editor/tools/EdDecalShape.cpp tests/editor/UnitTests.cpp
    src/editor/doc/EdUnits.cpp tests/editor/UnitFateTests.cpp src/editor/doc/EdUnitFate.cpp
    tests/editor/GroupOptionsTests.cpp src/editor/doc/EdGroupOptions.cpp tests/editor/LuaSyntaxTests.cpp
    src/editor/doc/EdLuaSyntax.cpp tests/editor/ViewStateTests.cpp src/editor/doc/EdViewState.cpp
    tests/editor/AdaptiveModelTests.cpp src/editor/doc/EdAdaptiveModel.cpp tests/editor/CheckTests.cpp
    src/editor/tools/EdChecks.cpp tests/editor/ShaderSlotTests.cpp src/editor/tools/EdShaderSlots.cpp
    tests/editor/NodeGraphTests.cpp src/editor/graph/EdNodeGraph.cpp tests/editor/EmitterTests.cpp
    src/editor/doc/EdEmitter.cpp tests/editor/EffectGraphTests.cpp src/editor/graph/EdEffectGraph.cpp
    tests/editor/TextureGraphTests.cpp src/editor/graph/EdTextureGraph.cpp tests/editor/PathingTests.cpp
    src/editor/tools/EdPathing.cpp tests/editor/PackageTests.cpp src/editor/doc/EdPackage.cpp
    tests/editor/WaterPresetTests.cpp src/editor/doc/EdWaterPreset.cpp src/editor/doc/EdJson.cpp
    tests/editor/LightingTests.cpp tests/editor/ColourTextTests.cpp src/editor/doc/EdLighting.cpp
    tests/editor/MarkerPresetTests.cpp src/editor/doc/EdMarkerPreset.cpp tests/editor/UnitPresetTests.cpp
    src/editor/doc/EdUnitPreset.cpp tests/editor/LayerPresetTests.cpp src/editor/doc/EdLayerPreset.cpp
    tests/editor/PropPaintTests.cpp src/editor/doc/EdPropPaint.cpp tests/editor/SkyboxTests.cpp
    src/editor/doc/EdSkybox.cpp tests/editor/WaveTests.cpp src/editor/tools/EdWaves.cpp
    tests/editor/TerrainTypeTests.cpp src/editor/tools/EdTerrainTypes.cpp tests/editor/ImageChunkTests.cpp
    src/editor/doc/EdImageChunks.cpp tests/editor/ViewAidTests.cpp src/editor/tools/EdViewAids.cpp
    tests/editor/ArmySlotTests.cpp src/editor/tools/EdArmySlots.cpp tests/editor/AdaptiveTablesTests.cpp
    src/editor/doc/EdAdaptiveTables.cpp tests/editor/RecentMapsTests.cpp src/editor/doc/EdRecentMaps.cpp
    tests/editor/VaultTests.cpp src/editor/doc/EdVault.cpp tests/editor/FafApiTests.cpp src/editor/doc/EdFafApi.cpp
    tests/editor/CommandsTests.cpp src/editor/ui/EdCommands.cpp src/editor/ui/EdWindowChrome.cpp
    tests/editor/KeymapTests.cpp src/editor/ui/EdKeymap.cpp tests/editor/RoundSixTests.cpp
    src/editor/doc/EdStrataThemes.cpp tests/editor/RoundSevenTests.cpp tests/editor/RoundEightTests.cpp
    tests/editor/RoundNineTests.cpp src/editor/ui/EdPerf.cpp tests/editor/WorkspacesTests.cpp
    src/editor/ui/EdWorkspaces.cpp tests/editor/StatusTests.cpp src/editor/ui/EdStatus.cpp
    tests/editor/SettingsTests.cpp src/editor/ui/EdSettings.cpp tests/editor/TerrainExtrasTests.cpp
    tests/editor/MeshImportTests.cpp src/editor/tools/EdMeshImport.cpp tests/editor/RoundTwoAssetTests.cpp
    src/editor/doc/EdLuaTable.cpp src/editor/doc/EdJsonTree.cpp src/editor/tools/EdUnitWizard.cpp
    src/editor/tools/EdScaAnim.cpp src/editor/tools/EdMeshData.cpp src/editor/tools/EdMeshScan.cpp
    tests/editor/BuildersTests.cpp src/editor/tools/EdBuilders.cpp tests/editor/ObjectsExtrasTests.cpp
    src/editor/tools/EdMapStats.cpp tests/editor/EnvironmentExtrasTests.cpp src/editor/doc/EdLookMoods.cpp
    tests/editor/ShellExtrasTests.cpp src/editor/doc/EdUserFiles.cpp src/editor/ui/EdFramePacing.cpp
    src/editor/ui/EdTipTally.cpp tests/editor/HomeModelTests.cpp src/editor/ui/EdHomeModel.cpp
    tests/editor/AutosaveTests.cpp src/editor/doc/EdAutosave.cpp tests/editor/HistoryTests.cpp
    src/editor/ui/EdHistory.cpp tests/editor/HelpTopicsTests.cpp src/editor/ui/EdHelpTopics.cpp
    tests/editor/ProblemsTests.cpp src/editor/ui/EdProblems.cpp tests/editor/CanvasFitTests.cpp
    src/editor/ui/EdCanvasFit.cpp tests/editor/DdsSizeTests.cpp tests/editor/LuaApiTests.cpp
    src/editor/doc/EdLuaApi.cpp tests/editor/DebugRulesTests.cpp src/editor/EdDebugRules.cpp
    tests/editor/UnitCatalogTests.cpp src/editor/ui/EdUnitCatalog.cpp tests/editor/LayoutTests.cpp
    tests/editor/WaterBodiesEditTests.cpp src/editor/doc/EdWaterBodies.cpp src/editor/doc/EdLuaText.cpp
    src/moho/sim/WaterBodies.cpp src/moho/sim/WaterRivers.cpp src/editor/tools/EdHeightBrush.cpp
    src/editor/tools/EdSymmetryCheck.cpp src/editor/terrain/EdErosion.cpp src/editor/terrain/EdFieldCore.cpp
    src/editor/tools/EdHeightFile.cpp src/editor/undo/EdHeightHistory.cpp
  LIBRARIES scfa_online ole32 windowscodecs scfa_zlib winhttp crypt32 shell32
  DEFINES "SCFA_UNITWIZ_DATA=\"${PROJECT_SOURCE_DIR}/src/editor/tools/data/unitwizdata.lua\""
    "SCFA_THEMES_DATA=\"${PROJECT_SOURCE_DIR}/src/editor/tools/data/envlib_themes.lua\""
  ONLY windows BECAUSE "the map editor is built on Windows alone")

scfa_test(editor_texture_bake PROGRAM scfa_editor_bake_tests LABEL Editor ENGINE client
  BREAKS "a texture that the map editor saves is damaged"
  SOURCES tests/editor/TextureBakeTests.cpp tests/editor/SoundMuteTests.cpp src/editor/graph/EdTextureBake.cpp
    src/editor/graph/EdTextureGraph.cpp src/editor/graph/EdNodeGraph.cpp src/editor/doc/EdJson.cpp
    tests/editor/ThemeTests.cpp src/editor/ui/EdTheme.cpp
  ONLY windows client BECAUSE "the map editor is built on Windows alone")
