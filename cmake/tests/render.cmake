# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the picture: effects and their patches, light, water, ground, textures: one row for each program, read
# on every system. cmake/base/marks/test.cmake says what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(profiler_facade PROGRAM scfa_profiler_tests LABEL Existing ENGINE none
  BREAKS "the profiler's marks no longer pair, so its picture of a frame lies"
  SOURCES tests/profiling/ProfilerFacadeTests.cpp)

scfa_test(post_process_shaders PROGRAM scfa_postprocess_tests LABEL Render ENGINE none
  BREAKS "the smoothing of edges or another pass over the finished picture draws something else than it should"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/postprocess/PostProcessTests.cpp
  LIBRARIES d3d11 d3dcompiler
  ONLY windows BECAUSE "its shaders run on the software device of Direct3D")

scfa_test(render_share LABEL Render ENGINE none
  BREAKS "a new profile draws the 3D picture at the wrong share of the window, or smaller than Full HD"
  SOURCES tests/renderscale/RenderShareTests.cpp)

scfa_test(render_scale PROGRAM scfa_renderscale_tests LABEL Render ENGINE none
  BREAKS "a picture drawn smaller and scaled up is shifted, blurred or outside its limits"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/renderscale/RenderScaleTests.cpp
  LIBRARIES d3d11 d3dcompiler
  ONLY windows BECAUSE "its shaders run on the software device of Direct3D")

scfa_test(height_diff LABEL Render ENGINE none
  BREAKS "after a jump in a replay parts of the ground keep the light of another moment"
  SOURCES tests/terrain/HeightDiffTests.cpp)

scfa_test(adapter_pick LABEL Render ENGINE none
  BREAKS "the game draws on the weak graphics card of a computer that has a strong one"
  SOURCES tests/gal/AdapterPickTests.cpp)

scfa_test(repeated_state LABEL Render ENGINE none
  BREAKS "a state that the graphics card does not have is taken for set, and a frame is drawn with the old one"
  SOURCES tests/gal/RepeatedStateTests.cpp)

scfa_test(dynamic_resolution LABEL Render ENGINE none
  BREAKS "the resolution that follows the frame rate swings, or leaves its limits"
  SOURCES tests/gal/DynamicResolutionTests.cpp)

scfa_test(slow_frame LABEL Render ENGINE none
  BREAKS "the log says that a slow frame waited for something else than it did"
  SOURCES tests/gal/SlowFrameTests.cpp)

scfa_test(long_frame LABEL Render ENGINE none
  BREAKS "the log of long frames is silent or floods, or the thread that frees textures holds up a frame"
  SOURCES tests/gal/LongFrameTests.cpp src/scfa/gal/LongFrameLines.cpp)

scfa_test(shadow_stable_fit PROGRAM scfa_shadow_fit_tests LABEL Render ENGINE none
  BREAKS "shadows crawl while the camera moves, or are cut off at the edge of the view"
  SOURCES tests/render/ShadowStableFitTests.cpp tests/render/ShadowCasterRegionTests.cpp)

scfa_test(hidden_units LABEL Render ENGINE none
  BREAKS "units behind a hill are not shown, or shown where none is"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/render/HiddenUnitsTests.cpp
  ON windows SOURCES tests/render/HiddenUnitsShaderTests.cpp LIBRARIES d3d11 d3dcompiler BECAUSE
    "its shaders run on the software device of Direct3D")

scfa_test(ray_points LABEL Render ENGINE none
  BREAKS "the light traced for some points of the view lands on the wrong pixels"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/render/RayPointsGridTests.cpp
  ON windows SOURCES tests/render/RayPointsTests.cpp LIBRARIES d3d11 d3dcompiler BECAUSE
    "its shaders run on the software device of Direct3D")

scfa_test(light_layer LABEL Render ENGINE none
  BREAKS "the lights are drawn twice, not at all or on another call of the view"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/render/LightLayerPlanTests.cpp
  ON windows SOURCES tests/render/LightLayerTests.cpp LIBRARIES d3d11 d3dcompiler BECAUSE
    "its shaders run on the software device of Direct3D")

scfa_test(frame_chain LABEL Render ENGINE none
  BREAKS "a cheaper pass over the whole view draws another picture than the pass whose place it takes"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/render/SkyRowsTests.cpp
  ON windows SOURCES tests/render/FrameChainShaderTests.cpp LIBRARIES d3d11 d3dcompiler BECAUSE
    "its shaders run on the software device of Direct3D")

scfa_test(vision_cover LABEL Render ENGINE none
  BREAKS "the fog of war shows or hides ground that a unit's circle of vision should decide"
  SOURCES tests/render/VisionCoverTests.cpp)

scfa_test(append_capped LABEL Render ENGINE none
  BREAKS "a part of the interface is missing or drawn twice when many quads go to the graphics card at once"
  SOURCES tests/render/AppendCappedTests.cpp)

scfa_test(shield_ripple_math PROGRAM scfa_shield_ripple_tests LABEL Render ENGINE none
  BREAKS "a ripple on a shield runs on inside the dome that overlaps it"
  SOURCES tests/render/ShieldRippleMathTests.cpp)

scfa_test(visual_preset LABEL Render ENGINE none
  BREAKS "a weak graphics card starts with the settings of a strong one, or a preset is not recognised as itself"
  SOURCES tests/render/VisualPresetTests.cpp src/moho/render/VisualPreset.cpp)

scfa_test(device_class LABEL Render ENGINE none
  BREAKS "a new profile starts with settings that its device cannot draw fast enough"
  SOURCES tests/render/DeviceClassTests.cpp src/moho/render/DeviceClass.cpp src/moho/render/VisualPreset.cpp)

scfa_test(visual_preset_registry LABEL Render ENGINE client
  BREAKS "an entry of the video options shows a wrong state, default or preset"
  SOURCES tests/render/VisualPresetRegistryTests.cpp
  ONLY client)

scfa_test(sfd_header_parser PROGRAM scfa_sfd_parser_tests LABEL Movie ENGINE none
  BREAKS "a movie of the original game is refused, or a damaged one crashes the game"
  SOURCES tests/movie/SfdHeaderParserTests.cpp src/moho/movie/sfd/SfdHeaderParser.cpp)

scfa_test(effect_scan LABEL Existing ENGINE none
  BREAKS "an effect file is read in another way than by the patterns that were replaced, and a unit looks wrong"
  SOURCES tests/effect_scan/EffectScanTests.cpp)

scfa_test(scripted_decal_placement PROGRAM scfa_scripted_decal_tests LABEL Render ENGINE none
  BREAKS "a decal that a script turns moves away from its place"
  SOURCES tests/scripted_decal/PlacementTests.cpp)

scfa_test(image_codec LABEL Existing ENGINE client
  BREAKS "a texture that the engine writes is damaged, or looks different from the one Direct3D makes"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/image_codec/ImageCodecTests.cpp tests/image_codec/BlockCompressionCodecTests.cpp
    tests/image_codec/BlockCompressionWarpTests.cpp tests/image_codec/D3dx11TextureTests.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/vulkan/include"
  ONLY windows client BECAUSE "it compares with the texture library of Direct3D 11")

scfa_test(texture_quality LABEL Existing ENGINE none
  BREAKS "a texture is loaded with sizes that its format does not allow"
  SOURCES tests/image_codec/TextureQualityTests.cpp)

scfa_test(gal LABEL Gal ENGINE client
  BREAKS "an effect of the original game is translated into a shader that draws something else"
  EACH_RUN "it asks the registry, and the compiler of shaders that Windows has"
  SOURCES tests/gal/GalTestSupport.cpp tests/gal/EffectTextTests.cpp tests/gal/EffectDescriptionTests.cpp
    tests/gal/ModernHlslTests.cpp tests/gal/EffectParametersTests.cpp tests/gal/EffectRuntimeTests.cpp
    tests/gal/EffectSourceD3D11Tests.cpp tests/gal/ShaderCompilerTests.cpp tests/gal/D3DErrorTests.cpp
    tests/gal/GalMathTests.cpp tests/gal/BackendHelperTests.cpp tests/gal/CopyRegionTests.cpp
    tests/gal/PipelineDeferTests.cpp tests/gal/WindowsCursorTests.cpp
  BESIDE "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxcompiler.dll"
    "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxil.dll"
  ONLY windows client BECAUSE "the backends of Direct3D and the pointer in the registry are only there")

# A program of its own: the device is one for the whole process. Its window is never shown.
scfa_test(fit_pass LABEL Gal ENGINE client
  BREAKS "a picture of another size than its window is cut off, shifted or black"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/gal/FitPassTests.cpp
  BESIDE "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxcompiler.dll"
    "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxil.dll"
  ONLY windows client BECAUSE "it draws with Direct3D too, on the software device of Windows")

scfa_test(render_math LABEL Render ENGINE client
  BREAKS "the camera, the cutting of polygons or the search for what is in view is wrong"
  SOURCES tests/render_math/MathTests.cpp tests/render_math/GeomCameraTests.cpp tests/render_math/SpatialDbTests.cpp
    tests/render_math/MeshPoseTests.cpp tests/render_math/CartographicTests.cpp tests/render_math/TesselatorTests.cpp
  ONLY client)

scfa_test(allied_range_filter LABEL Render ENGINE client
  BREAKS "a range ring is drawn for the wrong kind of unit"
  SOURCES tests/render/AlliedRangeFilterTests.cpp
  ONLY client)

scfa_test(msdf_font_cook PROGRAM scfa_msdf_cook_tests LABEL Existing ENGINE none MAIN own
  BREAKS "letters of the interface are drawn with holes or wrong edges"
  EACH_RUN "it reads a font of the system"
  SOURCES tests/font/MsdfFontCookTests.cpp src/moho/render/font/MsdfFontCook.cpp
  LIBRARIES scfa_freetype scfa_msdfgen scfa_zstd
  ONLY client)

scfa_test(msdf_font_safety PROGRAM scfa_msdf_safety_tests LABEL Existing ENGINE none MAIN own
  BREAKS "the font of a mod can crash the game or fill its memory"
  EACH_RUN "it reads a font of the system"
  SOURCES tests/font/MsdfFontSafetyTests.cpp src/moho/render/font/MsdfFontCheck.cpp
    src/moho/render/font/MsdfFontCook.cpp
  LIBRARIES scfa_freetype scfa_msdfgen scfa_zstd
  ONLY windows client BECAUSE "without a folder of fonts it reads those of Windows")

scfa_test(water_effect_patch PROGRAM scfa_water_tests LABEL Render ENGINE none
  BREAKS "the patch of the water effect no longer fits, and the sea looks wrong or the effect does not compile"
  READS data/scfa/effects/water_hd.fx
  SOURCES tests/water/WaterEffectPatchTests.cpp src/moho/terrain/water/WaterEffectPatch.cpp
    src/moho/terrain/water/WaterReflectionPatch.cpp)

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

scfa_test(dynamic_lights PROGRAM scfa_light_tests LABEL Render ENGINE none MAIN own
  BREAKS "the moving lights of units and shots are lost, or cost too much"
  SOURCES tests/lights/LightCollectorTests.cpp tests/lights/LightGridTests.cpp tests/lights/LightEffectPatchTests.cpp
    tests/lights/LightTextureTests.cpp tests/lights/LightMeshEmissionTests.cpp tests/lights/LightWaterLevelTests.cpp
    src/moho/render/lights/LightCollector.cpp src/moho/render/lights/LightGrid.cpp
    src/moho/render/lights/LightEffectPatch.cpp src/moho/render/lights/WreckGlowPatch.cpp
    src/moho/render/lights/LightTexture.cpp src/moho/render/lights/LightMeshEmission.cpp
    src/moho/terrain/water/WaterEffectPatch.cpp)

scfa_test(shadow_filter_patch PROGRAM scfa_shadow_tests LABEL Render ENGINE none MAIN own
  BREAKS "the filter of the shadows no longer fits, and its effect does not compile"
  SOURCES tests/shadow/ShadowEffectPatchTests.cpp src/moho/render/shadow/ShadowEffectPatch.cpp
    src/moho/render/lights/LightEffectPatch.cpp)

scfa_test(modern_lighting_patch PROGRAM scfa_modern_lighting_tests LABEL Render ENGINE none
  BREAKS "the patch of the light no longer fits, and units and ground are lit wrongly"
  SOURCES tests/lighting/ModernLightingPatchTests.cpp tests/lighting/SkyIrradianceTests.cpp
    src/moho/render/lighting/ModernLightingPatch.cpp src/moho/render/lighting/SkyIrradiance.cpp
    src/moho/render/lights/LightTexture.cpp src/moho/render/shadow/ShadowEffectPatch.cpp
    src/moho/render/lights/LightEffectPatch.cpp src/moho/terrain/water/TerrainWaterLevelPatch.cpp
    src/moho/terrain/water/WaterEffectPatch.cpp)

scfa_test(environment_model PROGRAM scfa_environment_tests LABEL Render ENGINE none
  BREAKS "the light, the weather or the fog of an hour of the day is wrong"
  SOURCES tests/environment/EnvironmentModelTests.cpp src/moho/render/environment/EnvironmentModel.cpp
    src/moho/render/environment/EnvironmentSpec.cpp)

scfa_test(terrain_decal_patch PROGRAM scfa_terrain_decal_tests LABEL Render ENGINE none
  BREAKS "traces and craters vanish, or the ground's effect does not compile"
  SOURCES tests/terrain/TerrainDecalPatchTests.cpp src/moho/terrain/TerrainDecalPatch.cpp
    src/moho/render/lighting/ModernLightingPatch.cpp src/moho/render/lights/LightTexture.cpp
    src/moho/render/shadow/ShadowEffectPatch.cpp src/moho/render/lights/LightEffectPatch.cpp
    src/moho/terrain/water/TerrainWaterLevelPatch.cpp src/moho/terrain/water/WaterEffectPatch.cpp)

scfa_test(terrain_strata_patch PROGRAM scfa_terrain_strata_tests LABEL Render ENGINE none
  BREAKS "layers of the ground are missing, or its effect does not compile"
  SOURCES tests/terrain/TerrainStrataPatchTests.cpp src/moho/terrain/TerrainStrataPatch.cpp
    src/moho/terrain/TerrainDecalPatch.cpp src/moho/render/lighting/ModernLightingPatch.cpp
    src/moho/render/lights/LightTexture.cpp src/moho/render/shadow/ShadowEffectPatch.cpp
    src/moho/render/lights/LightEffectPatch.cpp src/moho/terrain/water/TerrainWaterLevelPatch.cpp
    src/moho/terrain/water/WaterEffectPatch.cpp)

scfa_test(ambient_occlusion PROGRAM scfa_ao_tests LABEL Render ENGINE none MAIN own
  BREAKS "the shade in corners and under units is wrong or flickers"
  EACH_RUN "the driver of the graphics card draws, and no file says which one is there"
  SOURCES tests/ao/AmbientOcclusionTests.cpp
  LIBRARIES d3d11 d3dcompiler
  ONLY windows BECAUSE "its shaders run on the software device of Direct3D")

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

scfa_test(splat_budget LABEL Terrain ENGINE simulation
  BREAKS "tracks and traces of a long game fill the memory"
  SOURCES tests/terrain/splat_budget/SplatBudgetTests.cpp)

scfa_test(occupation_manager LABEL Sim ENGINE simulation
  BREAKS "units stand in each other, or a place stays taken after they have gone"
  SOURCES tests/collision_allocator/OccupationManagerTests.cpp
  ON linux android DEFINES SCFA_OCCUPATION_DELETE_TRACE=1 LINK_OPTIONS
    LINKER:--wrap=_Znwm,--wrap=_Znam,--wrap=_ZdlPv,--wrap=_ZdaPv BECAUSE
    "the linker of Apple and of Windows cannot wrap a function")

scfa_test(slab_tests PROGRAM scfa_slab_tests LABEL Sim ENGINE simulation
  BREAKS "the allocator for small objects hands out one place twice"
  SOURCES tests/entity/FixedSlabPoolTests.cpp)

scfa_test(dxgi_swap_chain_policy PROGRAM scfa_dxgi_tests LABEL Existing ENGINE none
  BREAKS "the window tears or lags, as its images were made with wrong settings"
  SOURCES tests/dxgi/SwapChainPolicyTests.cpp
  ONLY windows BECAUSE "DXGI is a part of Windows")

scfa_test(particle_effect_patch PROGRAM scfa_particle_tests LABEL Render ENGINE none
  BREAKS "smoke and fire vanish or are cut off hard, or their effect does not compile"
  SOURCES tests/particles/ParticleEffectPatchTests.cpp src/moho/particles/ParticleEffectPatch.cpp)

scfa_test(effect_cover_patch PROGRAM scfa_effect_cover_tests LABEL Render ENGINE none
  BREAKS "bright effects hide the units behind them, or their effect does not compile"
  SOURCES tests/render/EffectCoverPatchTests.cpp src/moho/render/EffectCoverPatch.cpp
    src/moho/particles/ParticleEffectPatch.cpp)

scfa_test(stratum_mask_size PROGRAM scfa_stratum_mask_tests LABEL Render ENGINE none
  BREAKS "a map with large masks of its ground is loaded with wrong sizes"
  SOURCES tests/terrain/StratumMaskSizeTests.cpp)

scfa_test(prim_clip LABEL Render ENGINE simulation
  BREAKS "a scrolled list draws over its edge"
  SOURCES tests/render/PrimClipTests.cpp)

scfa_test(mesh_auto_lod LABEL Render ENGINE none
  BREAKS "a model seen from afar loses parts or seams, or a wrong size is picked"
  SOURCES tests/mesh/MeshAutoLodTests.cpp src/moho/mesh/MeshAutoLod.cpp src/moho/mesh/MeshBatchKey.cpp
  LIBRARIES scfa_meshoptimizer
  ONLY client)

scfa_test(mesh_bone_patch LABEL Render ENGINE none
  BREAKS "the patch for many bones no longer fits, and units are drawn crumpled"
  SOURCES tests/mesh/MeshBoneEffectPatchTests.cpp src/moho/mesh/MeshBoneEffectPatch.cpp)

scfa_test(team_colour_mask LABEL Render ENGINE none
  BREAKS "a unit far away loses its team colour, or a near one takes it from a texture that has none"
  SOURCES tests/mesh/TeamColourMaskTests.cpp src/moho/mesh/TeamColourMask.cpp)

scfa_test(geometry_debug_text PROGRAM scfa_geometry_debug_tests LABEL Render ENGINE none
  BREAKS "the panel that explains a frame's geometry shows wrong numbers"
  SOURCES tests/render/GeometryDebugTextTests.cpp src/moho/render/GeometryDebugText.cpp)

# The performance panel: its numbers and words, the history behind its tab Network, its reading as JSON, and what a closed
# panel costs. The last one's tests stand counters in the place of PerformancePanel.cpp, which no test links.
scfa_test(performance_reading LABEL Render ENGINE none
  BREAKS "the performance panel shows a wrong number or word, or costs time while it is closed"
  SOURCES tests/render/PerformanceReadingTests.cpp tests/render/PerformanceNetworkTests.cpp
    tests/render/PerformanceHooksTests.cpp tests/render/PerformanceJsonTests.cpp tests/render/DisplayedFramesTests.cpp
    src/moho/render/PerformanceReading.cpp src/moho/render/PerformanceNetwork.cpp src/moho/render/PerformanceJson.cpp
    src/netlink/Json.cpp src/platform/Processors.cpp
  READS docs/playing/PERFORMANCE_PANEL.md src
  ON windows SOURCES src/platform/windows/ProcessorsWindows.cpp BECAUSE "each system counts its processors by its own calls"
  ON macos SOURCES src/platform/macos/ProcessorsMacos.cpp BECAUSE "each system counts its processors by its own calls"
  ON linux android SOURCES src/platform/linux/ProcessorsLinux.cpp BECAUSE "Android has the kernel of Linux")

scfa_test(glass_blur LABEL Render ENGINE none
  BREAKS "the panels of the interface stand on a picture that is not blurred, or on a black one"
  SOURCES tests/renderscale/GlassBlurTests.cpp
  ON windows LIBRARIES d3dcompiler BECAUSE "its shader is compiled there too, as the game does it")

scfa_test(block_compression LABEL Render ENGINE none
  BREAKS "on a device without compressed textures units and ground have wrong colours"
  SOURCES tests/image_codec/BlockCompressionTests.cpp src/scfa/gal/backends/common/BlockCompression.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx"
  ONLY client)

scfa_test(spirv_reflect LABEL Render ENGINE none
  BREAKS "the Vulkan renderer binds textures and constants to wrong places of a shader"
  SOURCES tests/gal/SpirvReflectTests.cpp src/scfa/gal/effects/SpirvReflect.cpp)

scfa_test(pipeline_list LABEL Render ENGINE none
  BREAKS "the list of what a player's games have drawn is damaged, and the first fight stutters"
  SOURCES tests/gal/PipelineListTests.cpp src/scfa/gal/PipelineList.cpp)

scfa_test(pipeline_build_watch LABEL Render ENGINE none
  BREAKS "nobody learns that the driver builds shaders in the middle of a game"
  SOURCES tests/gal/PipelineBuildWatchTests.cpp src/scfa/gal/PipelineBuildWatch.cpp)

scfa_test(shader_job_queue LABEL Render ENGINE none
  BREAKS "shaders that a frame waits for are made after those that nobody needs yet"
  SOURCES tests/gal/ShaderJobQueueTests.cpp)
