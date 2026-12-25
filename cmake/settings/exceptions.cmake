# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The only place where a rule of the build may be broken. The list only gets shorter: a row that nothing needs stops, and so
# does a file that breaks its rule once more than its row allows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#one-source
#
#   scfa_exception(<rule>
#     FILE <file, or folder/>... [USES <what>[=<how often>]...]    can be repeated, for files with one reason
#     [LAYER <layer>]                                              which answers for a file that lies in none
#     BECAUSE "<why it is so>" ENDS "<what ends it>")
#   scfa_exception(<rule> BECAUSE "..." ENDS "..." UNTIL <year>-<month>-<day>)    turns a rule off in haste; each run tells
#
# The steps are those of https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#order-of-building-it

# ---- Where a file lies ----
scfa_exception(file-owner
  FILE cmake/ScfaCommandName.cmake cmake/ScfaDelete.cmake cmake/ScfaGitVariables.cmake cmake/ScfaGlob.cmake
    cmake/ScfaLegacyNames.cmake cmake/ScfaLock.cmake cmake/ScfaLongLists.cmake cmake/ScfaNetwork.cmake
    cmake/ScfaPlatform.cmake cmake/ScfaStrict.cmake cmake/ScfaTools.cmake cmake/ScfaWriteFile.cmake
    cmake/ScfaXcode.cmake cmake/toolchains/
  LAYER base BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/ScfaBringTools.cmake cmake/ScfaBuildOnce.cmake cmake/ScfaBuildOnceRun.cmake cmake/ScfaCache.cmake
    cmake/ScfaCacheStore.cmake cmake/ScfaDownloads.cmake cmake/ScfaFindCcache.cmake cmake/ScfaKnownChecks.cmake
    cmake/ScfaLinkCache.cmake cmake/ScfaLinkCached.cmake cmake/ScfaLostFiles.cmake cmake/ScfaSubmoduleState.cmake
  LAYER cache BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/pgo/ cmake/ScfaAddressSanitizer.cmake cmake/ScfaApplySettings.cmake cmake/ScfaCheckSettings.cmake
    cmake/ScfaCompile.cpp cmake/ScfaCompile.h cmake/ScfaCompile.sh cmake/ScfaCompileFiles.cmake
    cmake/ScfaCompileFiles.json.in cmake/ScfaCompilerCache.cmake cmake/ScfaCompilerCacheWindows.cmake
    cmake/ScfaLinuxLibcxx.cmake cmake/ScfaPgoNames.cmake cmake/ScfaPgoShare.cmake cmake/ScfaPreprocess.sh
    cmake/ScfaSettings.cmake cmake/ScfaTrySettings.cmake cmake/try/
  LAYER options BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/ScfaDependencies.cmake cmake/ScfaFafUidKey.cmake cmake/ScfaLibraryFolder.cmake cmake/ScfaSources.cmake
  LAYER deps BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/gates/ cmake/ScfaBuildInfo.cmake cmake/ScfaCheckNanSign.cmake cmake/ScfaCheckObjectCalls.cmake
    cmake/ScfaCheckX87Commands.cmake cmake/ScfaCheckX87Layers.cmake cmake/ScfaCheckX87Shape.cmake
    cmake/ScfaCodegen.cmake cmake/ScfaGates.cmake cmake/ScfaMathCheck.cmake cmake/ScfaMemoryFunctions.cmake
    cmake/ScfaPrecompiledHeaders.cmake cmake/ScfaStartOrder.cmake cmake/ScfaX87.cmake cmake/ScfaX87Codegen.cmake
    cmake/ScfaX87Registers.cmake
  LAYER engine BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/ScfaDataArchive.cmake cmake/ScfaLuaArchive.cmake cmake/ScfaUiFonts.cmake cmake/ScfaUiTextures.cmake
  LAYER assets BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/HeadlessImports.cmake cmake/ScfaLegacyTargets.cmake cmake/ScfaMacosApp.cmake cmake/ScfaPosix.cmake
    cmake/ScfaPosixClient.cmake cmake/ScfaTracyProfiler.cmake
  LAYER programs BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/ScfaTests.cmake
  LAYER tests BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(file-owner
  FILE cmake/ScfaCheckPresets.cmake cmake/ScfaJobTools.cmake cmake/ScfaToolAdvisories.cmake cmake/ScfaToolRaise.cmake
    cmake/ScfaToolUpdates.cmake
  LAYER launch BECAUSE "the file is older than the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")

# ---- The form of a file ----
scfa_exception(form-name
  FILE cmake/deps/ffmpeg/Generate.cmake cmake/deps/ffmpeg/Makefiles.cmake cmake/deps/ffmpeg/Options.cmake
    cmake/deps/freetype/config/scfa_ftmodule.h cmake/deps/freetype/config/scfa_ftoption.h
    cmake/deps/imgui/scfa_imgui_hooks.cpp cmake/deps/imgui/scfa_imgui_hooks.h
    cmake/deps/libarchive/scfa_archive_config.h cmake/deps/libplum/scfa_plum_names.h
    cmake/deps/mbedtls/scfa_mbedtls_config.h cmake/gates/Gates.cpp cmake/gates/MathCalls.cpp cmake/gates/MathCalls.h
    cmake/gates/System.h cmake/gates/X87Includes.cpp cmake/gates/X87Includes.h cmake/HeadlessImports.cmake
    cmake/launch/linters/PSScriptAnalyzerSettings.psd1 cmake/ScfaAddressSanitizer.cmake cmake/ScfaApplySettings.cmake
    cmake/ScfaBringTools.cmake cmake/ScfaBuildInfo.cmake cmake/ScfaBuildOnce.cmake cmake/ScfaBuildOnceRun.cmake
    cmake/ScfaCache.cmake cmake/ScfaCacheStore.cmake cmake/ScfaCheckNanSign.cmake cmake/ScfaCheckObjectCalls.cmake
    cmake/ScfaCheckPresets.cmake cmake/ScfaCheckSettings.cmake cmake/ScfaCheckX87Commands.cmake
    cmake/ScfaCheckX87Layers.cmake cmake/ScfaCheckX87Shape.cmake cmake/ScfaCodegen.cmake cmake/ScfaCommandName.cmake
    cmake/ScfaCompile.cpp cmake/ScfaCompile.h cmake/ScfaCompile.sh cmake/ScfaCompileFiles.cmake
    cmake/ScfaCompileFiles.json.in cmake/ScfaCompilerCache.cmake cmake/ScfaCompilerCacheWindows.cmake
    cmake/ScfaDataArchive.cmake cmake/ScfaDelete.cmake cmake/ScfaDependencies.cmake cmake/ScfaDownloads.cmake
    cmake/ScfaFafUidKey.cmake cmake/ScfaFindCcache.cmake cmake/ScfaGates.cmake cmake/ScfaGitVariables.cmake
    cmake/ScfaGlob.cmake cmake/ScfaJobTools.cmake cmake/ScfaKnownChecks.cmake cmake/ScfaLegacyNames.cmake
    cmake/ScfaLegacyTargets.cmake cmake/ScfaLibraryFolder.cmake cmake/ScfaLinkCache.cmake cmake/ScfaLinkCached.cmake
    cmake/ScfaLinuxLibcxx.cmake cmake/ScfaLock.cmake cmake/ScfaLongLists.cmake cmake/ScfaLostFiles.cmake
    cmake/ScfaLuaArchive.cmake cmake/ScfaMacosApp.cmake cmake/ScfaMathCheck.cmake cmake/ScfaMemoryFunctions.cmake
    cmake/ScfaNetwork.cmake cmake/ScfaPgoNames.cmake cmake/ScfaPgoShare.cmake cmake/ScfaPlatform.cmake
    cmake/ScfaPosix.cmake cmake/ScfaPosixClient.cmake cmake/ScfaPrecompiledHeaders.cmake cmake/ScfaPreprocess.sh
    cmake/ScfaSettings.cmake cmake/ScfaSources.cmake cmake/ScfaStartOrder.cmake cmake/ScfaStrict.cmake
    cmake/ScfaSubmoduleState.cmake cmake/ScfaTests.cmake cmake/ScfaToolAdvisories.cmake cmake/ScfaToolRaise.cmake
    cmake/ScfaTools.cmake cmake/ScfaToolUpdates.cmake cmake/ScfaTracyProfiler.cmake cmake/ScfaTrySettings.cmake
    cmake/ScfaUiFonts.cmake cmake/ScfaUiTextures.cmake cmake/ScfaWriteFile.cmake cmake/ScfaX87.cmake
    cmake/ScfaX87Codegen.cmake cmake/ScfaX87Registers.cmake cmake/ScfaXcode.cmake cmake/try/Call.cpp
    cmake/try/First.cpp cmake/try/Library.c cmake/try/Second.cpp cmake/try/Shape.h cmake/try/Square.cpp
    cmake/try/Start.h src/editor/graph/presets/EmbedGraphs.cmake src/editor/tools/data/EmbedData.cmake
    src/sim_sources.cmake tests/memory/LuaArenaTests.cmake tests/reflection/AloneTests.cmake
    tests/release/BuildInfoTests.cmake
  BECAUSE "the file has its name from before the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(form-head
  FILE cmake/deps/directxtex/CMakeLists.txt cmake/deps/freetype/CMakeLists.txt
    cmake/deps/freetype/config/scfa_ftmodule.h cmake/deps/freetype/config/scfa_ftoption.h
    cmake/deps/googletest/CMakeLists.txt cmake/deps/imgui/CMakeLists.txt cmake/deps/imgui/scfa_imgui_hooks.cpp
    cmake/deps/imgui/scfa_imgui_hooks.h cmake/deps/libarchive/CMakeLists.txt
    cmake/deps/libarchive/scfa_archive_config.h cmake/deps/libdatachannel/CMakeLists.txt
    cmake/deps/libjuice/CMakeLists.txt cmake/deps/libplum/CMakeLists.txt cmake/deps/libplum/scfa_plum_names.h
    cmake/deps/lunasvg/CMakeLists.txt cmake/deps/mbedtls/CMakeLists.txt cmake/deps/mbedtls/scfa_mbedtls_config.h
    cmake/deps/meshoptimizer/CMakeLists.txt cmake/deps/monocypher/CMakeLists.txt cmake/deps/msdfgen/CMakeLists.txt
    cmake/deps/sdl3/CMakeLists.txt cmake/deps/xz/CMakeLists.txt cmake/deps/zlib/CMakeLists.txt
    cmake/deps/zstd/CMakeLists.txt cmake/gates/CMakeLists.txt cmake/gates/Gates.cpp cmake/gates/MathCalls.cpp
    cmake/gates/MathCalls.h cmake/gates/System.h cmake/gates/X87Includes.cpp cmake/gates/X87Includes.h
    cmake/HeadlessImports.cmake cmake/launch/change.cmake cmake/launch/check-files.cmake
    cmake/launch/checks/android-client.cmake cmake/launch/checks/android-sim.cmake
    cmake/launch/checks/build-settings.cmake cmake/launch/checks/cache-downloads.cmake
    cmake/launch/checks/change-plan.cmake
    cmake/launch/checks/check-files.cmake cmake/launch/checks/command.cmake cmake/launch/checks/commit-lint.cmake
    cmake/launch/checks/docs.cmake cmake/launch/checks/faf-game-version.cmake cmake/launch/checks/format-check.cmake
    cmake/launch/checks/game-hosting.cmake cmake/launch/checks/license-header.cmake
    cmake/launch/checks/linux-client.cmake cmake/launch/checks/macos-vulkan.cmake cmake/launch/checks/net-compat.cmake
    cmake/launch/checks/netmodel.cmake cmake/launch/checks/pr-guards.cmake cmake/launch/checks/pr-labels.cmake
    cmake/launch/checks/pr-sim-impact.cmake cmake/launch/checks/release-checks.cmake
    cmake/launch/checks/replay-check.cmake cmake/launch/checks/script-lint.cmake
    cmake/launch/checks/shared-fields.cmake cmake/launch/checks/simspeed.cmake
    cmake/launch/checks/tool-updates.cmake
    cmake/launch/checks/windows-commands.cmake cmake/launch/checks/x87-reference.cmake
    cmake/launch/commands/build.cmake cmake/launch/commands/check.cmake cmake/launch/commands/clean.cmake
    cmake/launch/commands/clean/all.cmake cmake/launch/commands/clean/cache.cmake
    cmake/launch/commands/clean/unused.cmake cmake/launch/commands/debug.cmake cmake/launch/commands/format.cmake
    cmake/launch/commands/health.cmake cmake/launch/commands/hooks.cmake cmake/launch/commands/package.cmake
    cmake/launch/commands/path.cmake cmake/launch/commands/perf.cmake cmake/launch/commands/play.cmake
    cmake/launch/commands/profile.cmake cmake/launch/commands/test.cmake cmake/launch/commands/test/coverage.cmake
    cmake/launch/commands/test/memory.cmake cmake/launch/commands/test/races.cmake
    cmake/launch/commands/test/replays.cmake cmake/launch/commands/test/scripts.cmake
    cmake/launch/commands/update.cmake cmake/launch/commands/upgrade.cmake cmake/launch/disk.cmake
    cmake/launch/failures.cmake cmake/launch/help.cmake cmake/launch/line.cmake
    cmake/launch/lint.cmake cmake/launch/linters/actions.cmake cmake/launch/linters/nothing.cmake
    cmake/launch/linters/powershell.cmake cmake/launch/linters/programs/yamlfmt.cmake
    cmake/launch/linters/python.cmake cmake/launch/linters/shell.cmake cmake/launch/linters/workflows.cmake
    cmake/launch/needs.cmake cmake/launch/packages.cmake cmake/launch/parts.cmake cmake/launch/plan.cmake
    cmake/launch/posix-path.cmake cmake/launch/profiles.cmake cmake/launch/progress.cmake cmake/launch/reference.cmake
    cmake/launch/release/android.cmake cmake/launch/release/linux.cmake cmake/launch/release/macos.cmake
    cmake/launch/release/windows.cmake cmake/launch/replays.cmake cmake/launch/scfa.cmake cmake/launch/steps.cmake
    cmake/launch/stretch.cmake cmake/launch/systems/linux-programs.sh cmake/launch/systems/linux-terminal.sh
    cmake/launch/systems/linux.cmake cmake/launch/systems/macos.cmake cmake/launch/systems/windows.cmake
    cmake/launch/systems/wsl-programs.sh cmake/launch/toolchain.cmake cmake/launch/with.cmake
    cmake/launch/workflows.cmake cmake/launch/wsl.cmake cmake/ScfaAddressSanitizer.cmake cmake/ScfaApplySettings.cmake
    cmake/ScfaBuildInfo.cmake cmake/ScfaBuildOnce.cmake cmake/ScfaBuildOnceRun.cmake cmake/ScfaCache.cmake
    cmake/ScfaCacheStore.cmake cmake/ScfaCheckNanSign.cmake cmake/ScfaCheckObjectCalls.cmake
    cmake/ScfaCheckPresets.cmake cmake/ScfaCheckSettings.cmake cmake/ScfaCheckX87Commands.cmake
    cmake/ScfaCheckX87Layers.cmake cmake/ScfaCheckX87Shape.cmake cmake/ScfaCodegen.cmake cmake/ScfaCommandName.cmake
    cmake/ScfaCompile.cpp cmake/ScfaCompile.h cmake/ScfaCompile.sh cmake/ScfaCompileFiles.cmake
    cmake/ScfaCompilerCache.cmake cmake/ScfaCompilerCacheWindows.cmake cmake/ScfaDataArchive.cmake
    cmake/ScfaDelete.cmake cmake/ScfaDependencies.cmake cmake/ScfaDownloads.cmake cmake/ScfaFafUidKey.cmake
    cmake/ScfaFindCcache.cmake cmake/ScfaGates.cmake cmake/ScfaGitVariables.cmake cmake/ScfaGlob.cmake
    cmake/ScfaKnownChecks.cmake cmake/ScfaLegacyNames.cmake cmake/ScfaLegacyTargets.cmake cmake/ScfaLinkCache.cmake
    cmake/ScfaLinkCached.cmake cmake/ScfaLinuxLibcxx.cmake cmake/ScfaLock.cmake cmake/ScfaLongLists.cmake
    cmake/ScfaLostFiles.cmake cmake/ScfaLuaArchive.cmake cmake/ScfaMacosApp.cmake cmake/ScfaMathCheck.cmake
    cmake/ScfaMemoryFunctions.cmake cmake/ScfaNetwork.cmake cmake/ScfaPgoNames.cmake cmake/ScfaPgoShare.cmake
    cmake/ScfaPlatform.cmake cmake/ScfaPosix.cmake cmake/ScfaPosixClient.cmake cmake/ScfaPrecompiledHeaders.cmake
    cmake/ScfaPreprocess.sh cmake/ScfaSettings.cmake cmake/ScfaStartOrder.cmake cmake/ScfaStrict.cmake
    cmake/ScfaSubmoduleState.cmake cmake/ScfaTests.cmake cmake/ScfaToolUpdates.cmake cmake/ScfaTrySettings.cmake
    cmake/ScfaUiFonts.cmake cmake/ScfaUiTextures.cmake cmake/ScfaWriteFile.cmake cmake/ScfaX87.cmake
    cmake/ScfaX87Codegen.cmake cmake/ScfaX87Registers.cmake cmake/ScfaXcode.cmake cmake/settings/compatible.cmake
    cmake/settings/diagnose.cmake cmake/settings/dimensions.cmake cmake/settings/exact.cmake cmake/settings/fast.cmake
    cmake/settings/flags.cmake cmake/settings/language.cmake cmake/settings/modes.cmake cmake/settings/never.cmake
    cmake/settings/parts.cmake cmake/settings/points.cmake cmake/settings/processors.cmake
    cmake/settings/released.cmake cmake/settings/strict.cmake cmake/settings/support.cmake cmake/settings/tools.cmake
    cmake/toolchains/android-arm64.cmake cmake/toolchains/android-common.cmake cmake/toolchains/android-x64.cmake
    cmake/toolchains/clang-cl-common.cmake cmake/toolchains/clang-cl-x64.cmake cmake/toolchains/clang-cl-x86.cmake
    cmake/toolchains/linux-clang-tools.cmake cmake/toolchains/linux-clang-x64.cmake
    cmake/toolchains/macos-clang-arm64.cmake cmake/toolchains/ndk.cmake cmake/toolchains/scfa-legacy-names.cmake
    cmake/try/Call.cpp cmake/try/First.cpp cmake/try/Second.cpp cmake/try/Shape.h cmake/try/Square.cpp
    cmake/try/Start.h
  BECAUSE "its head is older than the pages of the design"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(form-head
  FILE CMakeLists.txt src/CMakeLists.txt src/editor/CMakeLists.txt src/editor/graph/presets/EmbedGraphs.cmake
    src/editor/sources.cmake src/editor/tools/data/EmbedData.cmake src/headless/sources.cmake
    src/netlink/CMakeLists.txt src/online/CMakeLists.txt src/remote/net/CMakeLists.txt src/remote/sources.cmake
    src/sim_sources.cmake src/sources.cmake src/update/CMakeLists.txt tests/CMakeLists.txt
    tests/containers/CMakeLists.txt tests/core/CMakeLists.txt tests/diagnostics/CMakeLists.txt
    tests/gal/CMakeLists.txt tests/launch/again.cmake tests/launch/asked.cmake tests/launch/cache-rights.cmake
    tests/launch/check-presets.cmake tests/launch/clean-cache.cmake tests/launch/CMakeLists.txt
    tests/launch/compiler-cache.cmake tests/launch/format.cmake tests/launch/formatter.cmake tests/launch/line.cmake
    tests/launch/lost-files.cmake tests/launch/mode.cmake tests/launch/on-each-system.cmake
    tests/launch/on-windows.cmake tests/launch/print-and-fail.cmake tests/launch/programs.cmake
    tests/launch/progress.cmake tests/launch/recipe.cmake tests/launch/rerun.cmake tests/launch/short-output.cmake
    tests/launch/table.cmake tests/launch/unbuilt.cmake tests/launch/windows.cmake tests/launch/with.cmake
    tests/launch/words.cmake tests/lua/CMakeLists.txt tests/memory/CMakeLists.txt
    tests/memory/lua_arena/CMakeLists.txt tests/memory/LuaArenaTests.cmake tests/netcore/CMakeLists.txt
    tests/particles/upload_host/CMakeLists.txt tests/plan/CMakeLists.txt tests/reflection/AloneTests.cmake
    tests/reflection/CMakeLists.txt tests/release/BuildInfoTests.cmake tests/remote/CMakeLists.txt
    tests/render_math/CMakeLists.txt tests/setup/CMakeLists.txt tests/startup/CMakeLists.txt
    tests/tread_rotation/CMakeLists.txt tests/vulkan/CMakeLists.txt tools/difffuzz/dump.cmake
    tools/fa-lua/CMakeLists.txt tools/plan/CMakeLists.txt tools/release-sign/CMakeLists.txt
    tools/release/windows/scfa-launch.cmake tools/setup/CMakeLists.txt tools/sfd-inspect/CMakeLists.txt
  BECAUSE "its head is older than the pages of the design"
  ENDS "with the next change of the file that is more than a line")
scfa_exception(form-kind
  FILE cmake/deps/directxtex/CMakeLists.txt USES work=8 FILE cmake/deps/ffmpeg/CMakeLists.txt USES work=28
    FILE cmake/deps/ffmpeg/Makefiles.cmake USES guard FILE cmake/deps/ffmpeg/Options.cmake USES guard work=1
    FILE cmake/deps/freetype/CMakeLists.txt USES work=12 FILE cmake/deps/googletest/CMakeLists.txt USES work=9
    FILE cmake/deps/imgui/CMakeLists.txt USES work=23 FILE cmake/deps/libarchive/CMakeLists.txt USES work=14
    FILE cmake/deps/libdatachannel/CMakeLists.txt USES work=34 FILE cmake/deps/libjuice/CMakeLists.txt USES work=15
    FILE cmake/deps/libplum/CMakeLists.txt USES work=16 FILE cmake/deps/lunasvg/CMakeLists.txt USES work=15
    FILE cmake/deps/mbedtls/CMakeLists.txt USES work=16 FILE cmake/deps/meshoptimizer/CMakeLists.txt USES work=10
    FILE cmake/deps/monocypher/CMakeLists.txt USES work=8 FILE cmake/deps/msdfgen/CMakeLists.txt USES work=8
    FILE cmake/deps/sdl3/CMakeLists.txt USES work=15 FILE cmake/deps/xz/CMakeLists.txt USES work=18
    FILE cmake/deps/zlib/CMakeLists.txt USES work=9 FILE cmake/deps/zstd/CMakeLists.txt USES work=9
    FILE cmake/gates/CMakeLists.txt USES work=5 FILE cmake/launch/change.cmake USES work=2
    FILE cmake/launch/checks/android-client.cmake USES guard work
    FILE cmake/launch/checks/android-sim.cmake USES guard work
    FILE cmake/launch/checks/build-settings.cmake USES guard work
    FILE cmake/launch/checks/cache-downloads.cmake USES guard work
    FILE cmake/launch/checks/change-plan.cmake USES guard work
    FILE cmake/launch/checks/check-files.cmake USES guard work FILE cmake/launch/checks/command.cmake USES guard work
    FILE cmake/launch/checks/commit-lint.cmake USES guard work FILE cmake/launch/checks/docs.cmake USES guard work
    FILE cmake/launch/checks/faf-game-version.cmake USES guard work
    FILE cmake/launch/checks/format-check.cmake USES guard work
    FILE cmake/launch/checks/game-hosting.cmake USES guard work
    FILE cmake/launch/checks/license-header.cmake USES guard work
    FILE cmake/launch/checks/linux-client.cmake USES guard work
    FILE cmake/launch/checks/macos-vulkan.cmake USES guard work
    FILE cmake/launch/checks/net-compat.cmake USES guard work FILE cmake/launch/checks/netmodel.cmake USES guard work
    FILE cmake/launch/checks/pr-guards.cmake USES guard work FILE cmake/launch/checks/pr-labels.cmake USES guard work
    FILE cmake/launch/checks/pr-sim-impact.cmake USES guard work
    FILE cmake/launch/checks/release-checks.cmake USES guard work
    FILE cmake/launch/checks/replay-check.cmake USES guard work
    FILE cmake/launch/checks/script-lint.cmake USES guard work
    FILE cmake/launch/checks/shared-fields.cmake USES guard work
    FILE cmake/launch/checks/simspeed.cmake USES guard work
    FILE cmake/launch/checks/tool-updates.cmake USES guard work
    FILE cmake/launch/checks/windows-commands.cmake USES guard work
    FILE cmake/launch/checks/x87-reference.cmake USES guard work FILE cmake/launch/commands/build.cmake USES guard
    FILE cmake/launch/commands/check.cmake USES guard FILE cmake/launch/commands/clean.cmake USES guard
    FILE cmake/launch/commands/clean/all.cmake USES guard FILE cmake/launch/commands/clean/cache.cmake USES guard
    FILE cmake/launch/commands/clean/unused.cmake USES guard FILE cmake/launch/commands/debug.cmake USES guard
    FILE cmake/launch/commands/format.cmake USES guard FILE cmake/launch/commands/health.cmake USES guard
    FILE cmake/launch/commands/hooks.cmake USES guard FILE cmake/launch/commands/package.cmake USES guard
    FILE cmake/launch/commands/path.cmake USES guard FILE cmake/launch/commands/perf.cmake USES guard
    FILE cmake/launch/commands/play.cmake USES guard FILE cmake/launch/commands/profile.cmake USES guard
    FILE cmake/launch/commands/test.cmake USES guard work=3 FILE cmake/launch/commands/test/coverage.cmake USES guard
    FILE cmake/launch/commands/test/memory.cmake USES guard FILE cmake/launch/commands/test/races.cmake USES guard
    FILE cmake/launch/commands/test/replays.cmake USES guard FILE cmake/launch/commands/test/scripts.cmake USES guard
    FILE cmake/launch/commands/update.cmake USES guard FILE cmake/launch/commands/upgrade.cmake USES guard
    FILE cmake/launch/help.cmake USES guard FILE cmake/launch/line.cmake USES guard
    FILE cmake/launch/lint.cmake USES work=2 FILE cmake/launch/linters/actions.cmake USES guard work
    FILE cmake/launch/linters/nothing.cmake USES guard work FILE cmake/launch/linters/powershell.cmake USES guard work
    FILE cmake/launch/linters/programs/yamlfmt.cmake USES guard work
    FILE cmake/launch/linters/python.cmake USES guard work FILE cmake/launch/linters/shell.cmake USES guard work
    FILE cmake/launch/linters/workflows.cmake USES guard work FILE cmake/launch/needs.cmake USES guard
    FILE cmake/launch/packages.cmake USES guard FILE cmake/launch/posix-path.cmake USES guard work=4
    FILE cmake/launch/profiles.cmake USES guard FILE cmake/launch/release/android.cmake USES guard
    FILE cmake/launch/release/linux.cmake USES guard FILE cmake/launch/release/macos.cmake USES guard
    FILE cmake/launch/release/windows.cmake USES guard FILE cmake/launch/replays.cmake USES guard
    FILE cmake/launch/steps.cmake USES guard FILE cmake/launch/stretch.cmake USES guard
    FILE cmake/launch/systems/linux.cmake USES guard work=2 FILE cmake/launch/systems/macos.cmake USES guard work=14
    FILE cmake/launch/systems/windows.cmake USES guard work=5 FILE cmake/launch/upgrade.cmake USES guard
    FILE cmake/launch/with.cmake USES guard work=2 FILE cmake/launch/workflows.cmake USES guard work=3
    FILE cmake/launch/wsl.cmake USES work=1 FILE cmake/ScfaAddressSanitizer.cmake USES guard work=12
    FILE cmake/ScfaApplySettings.cmake USES guard work=153 FILE cmake/ScfaCodegen.cmake USES guard work=15
    FILE cmake/ScfaCompileFiles.cmake USES guard FILE cmake/ScfaCompilerCache.cmake USES guard work=55
    FILE cmake/ScfaCompilerCacheWindows.cmake USES guard work=17 FILE cmake/ScfaFafUidKey.cmake USES guard
    FILE cmake/ScfaFindCcache.cmake USES guard work=1 FILE cmake/ScfaGates.cmake USES work=13
    FILE cmake/ScfaGitVariables.cmake USES guard work=1 FILE cmake/ScfaLegacyNames.cmake USES guard work=13
    FILE cmake/ScfaLegacyTargets.cmake USES guard work=25 FILE cmake/ScfaLibraryFolder.cmake USES guard
    FILE cmake/ScfaLinkCache.cmake USES guard FILE cmake/ScfaLinuxLibcxx.cmake USES guard work=13
    FILE cmake/ScfaLock.cmake USES guard work=7 FILE cmake/ScfaLuaArchive.cmake USES work=18
    FILE cmake/ScfaMacosApp.cmake USES guard work=70 FILE cmake/ScfaMathCheck.cmake USES guard
    FILE cmake/ScfaPlatform.cmake USES guard work=29 FILE cmake/ScfaPosix.cmake USES guard work=465
    FILE cmake/ScfaPosixClient.cmake USES guard work=323 FILE cmake/ScfaPrecompiledHeaders.cmake USES guard
    FILE cmake/ScfaSettings.cmake USES work=42 FILE cmake/ScfaTests.cmake USES guard
    FILE cmake/ScfaTrySettings.cmake USES guard work=5 FILE cmake/ScfaUiFonts.cmake USES guard
    FILE cmake/ScfaUiTextures.cmake USES work=31 FILE cmake/ScfaWriteFile.cmake USES guard work=10
    FILE cmake/ScfaX87.cmake USES guard work=79 FILE cmake/ScfaX87Codegen.cmake USES guard
    FILE cmake/settings/exact.cmake USES work=3 FILE cmake/settings/flags.cmake USES work=15
    FILE cmake/settings/never.cmake USES work=1 FILE cmake/settings/parts.cmake USES work=4
    FILE cmake/settings/points.cmake USES work=2 FILE cmake/settings/strict.cmake USES work=1
    FILE cmake/toolchains/android-arm64.cmake USES guard FILE cmake/toolchains/android-common.cmake USES guard work=12
    FILE cmake/toolchains/android-x64.cmake USES guard FILE cmake/toolchains/clang-cl-common.cmake USES guard work=60
    FILE cmake/toolchains/clang-cl-x64.cmake USES guard FILE cmake/toolchains/clang-cl-x86.cmake USES guard
    FILE cmake/toolchains/linux-clang-tools.cmake USES guard
    FILE cmake/toolchains/linux-clang-x64.cmake USES guard work=10
    FILE cmake/toolchains/macos-clang-arm64.cmake USES guard work=29 FILE cmake/toolchains/ndk.cmake USES guard work=2
    FILE cmake/toolchains/scfa-legacy-names.cmake USES guard work=3
  BECAUSE "the file works when it is included, as all did before the layers"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(form-kind
  FILE CMakeLists.txt USES work FILE src/CMakeLists.txt USES work FILE src/editor/CMakeLists.txt USES work
    FILE src/editor/graph/presets/EmbedGraphs.cmake USES guard FILE src/editor/sources.cmake USES guard
    FILE src/editor/tools/data/EmbedData.cmake USES guard FILE src/headless/sources.cmake USES guard
    FILE src/netlink/CMakeLists.txt USES work FILE src/online/CMakeLists.txt USES work
    FILE src/remote/net/CMakeLists.txt USES work FILE src/remote/sources.cmake USES guard
    FILE src/sim_sources.cmake USES guard work FILE src/sources.cmake USES guard
    FILE src/update/CMakeLists.txt USES work FILE tests/CMakeLists.txt USES work
    FILE tests/containers/CMakeLists.txt USES work FILE tests/core/CMakeLists.txt USES work
    FILE tests/diagnostics/CMakeLists.txt USES work FILE tests/gal/CMakeLists.txt USES work
    FILE tests/launch/CMakeLists.txt USES work FILE tests/launch/recipe.cmake USES guard work
    FILE tests/lua/CMakeLists.txt USES work FILE tests/memory/CMakeLists.txt USES work
    FILE tests/memory/lua_arena/CMakeLists.txt USES work FILE tests/memory/LuaArenaTests.cmake USES guard work
    FILE tests/netcore/CMakeLists.txt USES work FILE tests/particles/upload_host/CMakeLists.txt USES work
    FILE tests/plan/CMakeLists.txt USES work FILE tests/reflection/AloneTests.cmake USES guard work
    FILE tests/reflection/CMakeLists.txt USES work FILE tests/remote/CMakeLists.txt USES work
    FILE tests/render_math/CMakeLists.txt USES work FILE tests/setup/CMakeLists.txt USES work
    FILE tests/startup/CMakeLists.txt USES work FILE tests/tread_rotation/CMakeLists.txt USES work
    FILE tests/vulkan/CMakeLists.txt USES work FILE tools/difffuzz/dump.cmake USES guard work
    FILE tools/fa-lua/CMakeLists.txt USES work FILE tools/plan/CMakeLists.txt USES work
    FILE tools/release-sign/CMakeLists.txt USES work FILE tools/setup/CMakeLists.txt USES work
    FILE tools/sfd-inspect/CMakeLists.txt USES work
  BECAUSE "targets are declared by hand there, and a new test still has to be"
  ENDS "with step 4, after which scfa_test and scfa_target declare them")
scfa_exception(form-constant
  FILE cmake/deps/ffmpeg/Options.cmake USES constant=2 FILE cmake/launch/change.cmake USES constant=1
    FILE cmake/launch/commands/check.cmake USES constant=2 FILE cmake/launch/commands/debug.cmake USES constant=1
    FILE cmake/launch/commands/hooks.cmake USES constant=1 FILE cmake/launch/commands/package.cmake USES constant=2
    FILE cmake/launch/commands/perf.cmake USES constant=1 FILE cmake/launch/commands/profile.cmake USES constant=3
    FILE cmake/launch/commands/test.cmake USES constant=2
    FILE cmake/launch/commands/test/coverage.cmake USES constant=1
    FILE cmake/launch/commands/test/memory.cmake USES constant=2
    FILE cmake/launch/commands/test/races.cmake USES constant=3
    FILE cmake/launch/commands/test/replays.cmake USES constant=1
    FILE cmake/launch/commands/test/scripts.cmake USES constant=2
    FILE cmake/launch/commands/update.cmake USES constant=4 FILE cmake/launch/disk.cmake USES constant=1
    FILE cmake/launch/help.cmake USES constant=1 FILE cmake/launch/line.cmake USES constant=1
    FILE cmake/launch/lint.cmake USES constant=3 FILE cmake/launch/parts.cmake USES constant=5
    FILE cmake/launch/plan.cmake USES constant=3 FILE cmake/launch/posix-path.cmake USES constant=6
    FILE cmake/launch/release/android.cmake USES constant=1 FILE cmake/launch/release/linux.cmake USES constant=1
    FILE cmake/launch/release/macos.cmake USES constant=1 FILE cmake/launch/release/windows.cmake USES constant=2
    FILE cmake/launch/steps.cmake USES constant=12 FILE cmake/launch/stretch.cmake USES constant=2
    FILE cmake/launch/systems/linux.cmake USES constant=22 FILE cmake/launch/systems/macos.cmake USES constant=18
    FILE cmake/launch/systems/windows.cmake USES constant=33 FILE cmake/launch/with.cmake USES constant=2
    FILE cmake/launch/wsl.cmake USES constant=5 FILE cmake/ScfaAddressSanitizer.cmake USES constant=6
    FILE cmake/ScfaApplySettings.cmake USES constant=48 FILE cmake/ScfaCodegen.cmake USES constant=1
    FILE cmake/ScfaCompilerCache.cmake USES constant=29 FILE cmake/ScfaCompilerCacheWindows.cmake USES constant=10
    FILE cmake/ScfaFafUidKey.cmake USES constant=2 FILE cmake/ScfaGates.cmake USES constant=6
    FILE cmake/ScfaGitVariables.cmake USES constant=1 FILE cmake/ScfaLegacyNames.cmake USES constant=10
    FILE cmake/ScfaLegacyTargets.cmake USES constant=9 FILE cmake/ScfaLinuxLibcxx.cmake USES constant=2
    FILE cmake/ScfaLuaArchive.cmake USES constant=9 FILE cmake/ScfaMacosApp.cmake USES constant=19
    FILE cmake/ScfaPlatform.cmake USES constant=31 FILE cmake/ScfaPosix.cmake USES constant=54
    FILE cmake/ScfaPosixClient.cmake USES constant=89 FILE cmake/ScfaPrecompiledHeaders.cmake USES constant=2
    FILE cmake/ScfaSettings.cmake USES constant=21 FILE cmake/ScfaTrySettings.cmake USES constant=6
    FILE cmake/ScfaUiFonts.cmake USES constant=1 FILE cmake/ScfaUiTextures.cmake USES constant=24
    FILE cmake/ScfaWriteFile.cmake USES constant=4 FILE cmake/ScfaX87.cmake USES constant=9
    FILE cmake/ScfaX87Codegen.cmake USES constant=2 FILE cmake/toolchains/android-arm64.cmake USES constant=1
    FILE cmake/toolchains/android-common.cmake USES constant=5 FILE cmake/toolchains/android-x64.cmake USES constant=1
    FILE cmake/toolchains/clang-cl-common.cmake USES constant=32
    FILE cmake/toolchains/clang-cl-x64.cmake USES constant=5 FILE cmake/toolchains/clang-cl-x86.cmake USES constant=5
    FILE cmake/toolchains/linux-clang-tools.cmake USES constant=1
    FILE cmake/toolchains/linux-clang-x64.cmake USES constant=8
    FILE cmake/toolchains/macos-clang-arm64.cmake USES constant=22 FILE cmake/toolchains/ndk.cmake USES constant=1
    FILE cmake/toolchains/scfa-legacy-names.cmake USES constant=2 FILE src/editor/sources.cmake USES constant=1
    FILE src/headless/sources.cmake USES constant=2 FILE src/remote/sources.cmake USES constant=2
    FILE src/sim_sources.cmake USES constant=7 FILE src/sources.cmake USES constant=1
    FILE tests/memory/LuaArenaTests.cmake USES constant=3 FILE tools/difffuzz/dump.cmake USES constant=1
  BECAUSE "its constants are variables, and only the file that includes it first has them"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(form-length
  FILE cmake/gates/MathCalls.cpp USES lines=600 FILE cmake/launch/check-files.cmake USES lines=1200
    FILE cmake/launch/commands/update.cmake USES lines=1000
    FILE cmake/launch/disk.cmake USES lines=1100 FILE cmake/launch/lint.cmake USES lines=1000
    FILE cmake/launch/parts.cmake USES lines=700 FILE cmake/launch/plan.cmake USES lines=700
    FILE cmake/launch/steps.cmake USES lines=1200 FILE cmake/launch/stretch.cmake USES lines=500
    FILE cmake/launch/systems/windows.cmake USES lines=500 FILE cmake/launch/with.cmake USES lines=600
    FILE cmake/ScfaBringTools.cmake USES lines=500 FILE cmake/ScfaCache.cmake USES lines=700
    FILE cmake/ScfaCheckSettings.cmake USES lines=600 FILE cmake/ScfaCompile.cpp USES lines=700
    FILE cmake/ScfaCompile.h USES lines=900 FILE cmake/ScfaDependencies.cmake USES lines=800
    FILE cmake/ScfaPosix.cmake USES lines=1200 FILE cmake/ScfaPosixClient.cmake USES lines=900
    FILE cmake/ScfaSettings.cmake USES lines=900 FILE cmake/ScfaToolUpdates.cmake USES lines=600
    FILE cmake/settings/exceptions.cmake USES lines=700 FILE cmake/settings/tools.cmake USES lines=900
    FILE src/CMakeLists.txt USES lines FILE src/sources.cmake USES lines FILE tests/CMakeLists.txt USES lines
    FILE tests/launch/programs.cmake USES lines FILE tests/launch/with.cmake USES lines
  BECAUSE "the file answers for more than one thing"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")

# ---- Uses ----
scfa_exception(layer-upwards

    FILE cmake/ScfaPosix.cmake USES tests/launch/CMakeLists.txt tests/plan/CMakeLists.txt tests/reflection/AloneTests.cmake tests/setup/CMakeLists.txt
  BECAUSE "the file describes the whole build for Linux and macOS, its tests too"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE cmake/ScfaTests.cmake USES cmake/launch/parts.cmake
  BECAUSE "the reader of the parts lies in launch still"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE cmake/ScfaTrySettings.cmake USES cmake/ScfaStartOrder.cmake
  BECAUSE "reading a program and its use for the engine are one file still"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE cmake/toolchains/macos-clang-arm64.cmake USES cmake/ScfaBringTools.cmake
  BECAUSE "a Mac has no compiler of its own that will do, so its toolchain file asks what scfa fetched"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE tests/CMakeLists.txt USES tests/launch/CMakeLists.txt
  BECAUSE "on Windows this file adds each folder of tests"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(path-computed
  FILE cmake/deps/ffmpeg/Generate.cmake USES path=2 FILE cmake/launch/check-files.cmake USES path=2
    FILE cmake/launch/commands/check.cmake USES path=1 FILE cmake/launch/commands/package.cmake USES path=2
    FILE cmake/launch/commands/test.cmake USES path=1
    FILE cmake/launch/lint.cmake USES path=1 FILE cmake/launch/needs.cmake USES path=1
    FILE cmake/launch/scfa.cmake USES path=2 FILE cmake/launch/steps.cmake USES path=1
    FILE cmake/launch/toolchain.cmake USES path=1 FILE cmake/launch/with.cmake USES path=1
    FILE cmake/ScfaBuildInfo.cmake USES path=1 FILE cmake/ScfaBuildOnce.cmake USES path=3
    FILE cmake/ScfaBuildOnceRun.cmake USES path=2 FILE cmake/ScfaCheckPresets.cmake USES path=2
    FILE cmake/ScfaDependencies.cmake USES path=1 FILE cmake/ScfaLinkCache.cmake USES path=1
    FILE cmake/ScfaLock.cmake USES path=1 FILE cmake/ScfaMacosApp.cmake USES path=1
    FILE cmake/ScfaMemoryFunctions.cmake USES path=1 FILE cmake/ScfaPgoShare.cmake USES path=1
    FILE cmake/ScfaPosix.cmake USES path=15 FILE cmake/ScfaPosixClient.cmake USES path=3
    FILE cmake/ScfaSettings.cmake USES path=1 FILE cmake/ScfaStrict.cmake USES path=1
    FILE cmake/ScfaUiTextures.cmake USES path=2 FILE cmake/ScfaWriteFile.cmake USES path=1
    FILE cmake/ScfaX87.cmake USES path=1 FILE cmake/ScfaX87Registers.cmake USES path=1
    FILE cmake/toolchains/android-common.cmake USES path=1
  BECAUSE "a variable names the script or folder"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(path-computed
  FILE .github/actions/compiled/compiled.cmake USES path FILE CMakeLists.txt USES path
    FILE src/CMakeLists.txt USES path FILE tests/CMakeLists.txt USES path
    FILE tests/launch/bring-tools.cmake USES path FILE tests/launch/check-presets.cmake USES path
    FILE tests/launch/clean-cache.cmake USES path FILE tests/launch/CMakeLists.txt USES path
    FILE tests/launch/configured.cmake USES path=2
    FILE tests/launch/on-windows.cmake USES path FILE tests/launch/progress.cmake USES path
    FILE tests/launch/rerun.cmake USES path FILE tests/launch/short-output.cmake USES path
    FILE tests/launch/tool-updates.cmake USES path FILE tests/launch/with.cmake USES path
    FILE tests/particles/upload_host/CMakeLists.txt USES path
  BECAUSE "a variable names the script or folder"
  ENDS "with step 6, in which the starts are sorted out")

# ---- Old ways ----
scfa_exception(way-find
  FILE cmake/ScfaBringTools.cmake USES find_program=2 FILE cmake/ScfaJobTools.cmake USES find_program=2
  BECAUSE "CMake 3.22 runs this file too, to bring the right one, and takes OPTIONAL for the name of a program"
  ENDS "when no computer of ours has such a CMake any more")
scfa_exception(way-macro
  FILE cmake/ScfaStrict.cmake USES scfa_add_library_folder=1
  BECAUSE "a library hands variables to the folder that adds it, and a function would keep them"
  ENDS "when no library is added as a folder any more")
scfa_exception(way-macro
  FILE cmake/base/run/run.cmake USES _scfa_read_program=1
  BECAUSE "only the function that was called sees its own words one by one, with the empty ones"
  ENDS "when CMake hands on the words of a call as they are")
scfa_exception(way-macro
  FILE cmake/ScfaPgoNames.cmake USES _scfa_avalanche=1 _scfa_mix16=1 _scfa_multiply=1 _scfa_read8=1
  BECAUSE "each sets both halves of a number of 64 bits for its caller"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(way-macro
  FILE tests/launch/cache-rights.cmake USES execute_process=1
    FILE tests/launch/line.cmake USES expect=1 expect_refusal=1 scfa_read_line=2
    FILE tests/launch/programs.cmake USES file=2 scfa_exit=2 scfa_tool_of=2
    FILE tests/launch/with.cmake USES same=1 there_is=1
  BECAUSE "it stands in for a command or function that sets the variables of its caller or ends it"
  ENDS "when these tests have another way to do so")
scfa_exception(way-macro
  FILE cmake/launch/check-files.cmake USES scfa_check_configure=1
    FILE cmake/launch/commands/test.cmake USES scfa_choose_cpp=1
    FILE cmake/launch/failures.cmake USES _scfa_end_failure=1
    FILE cmake/launch/stretch.cmake USES scfa_read_points_settings=1
    FILE cmake/launch/systems/windows.cmake USES scfa_system_programs=1
    FILE cmake/ScfaBuildOnceRun.cmake USES run_recipe=1 FILE cmake/ScfaCheckX87Commands.cmake USES add_error=1
    FILE cmake/ScfaCheckX87Shape.cmake USES scfa_x87_find_function=1
    FILE cmake/ScfaDependencies.cmake USES _scfa_note_missing=1
    FILE cmake/ScfaFindCcache.cmake USES _scfa_ask_ccache=1 FILE cmake/ScfaSettings.cmake USES scfa_choose_mode=1
    FILE cmake/ScfaToolUpdates.cmake USES _scfa_can_take=1
  BECAUSE "it reads and sets the variables of its caller"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(way-silence
  FILE CMakeLists.txt USES CMD_NON_TARGET_DIRECTIVE
  BECAUSE "options are given to whole folders still: the rows of way-option"
  ENDS "with the last of those rows")
scfa_exception(way-silence
  FILE cmake/ScfaStrict.cmake USES CMD_UNINITIALIZED
  BECAUSE "the files of a library are not ours to change, and the function for them lies here still"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(way-option
  FILE cmake/ScfaAddressSanitizer.cmake USES add_compile_definitions add_link_options
    FILE cmake/ScfaApplySettings.cmake USES add_compile_definitions add_compile_options add_link_options link_libraries
    FILE cmake/ScfaCompilerCache.cmake USES add_compile_options add_link_options
    FILE cmake/ScfaLinuxLibcxx.cmake USES link_directories FILE cmake/ScfaPgoNames.cmake USES add_compile_options
    FILE cmake/ScfaPosix.cmake USES CMAKE_EXE_LINKER_FLAGS FILE CMakeLists.txt USES add_compile_definitions
    FILE src/CMakeLists.txt USES link_libraries
    FILE tests/memory/lua_arena/CMakeLists.txt USES add_compile_options add_link_options
  BECAUSE "the rows of cmake/settings reach the libraries too, which have no line of ours for each target"
  ENDS "with the next part of step 3, which gives them to each target")

# ---- Marks ----
scfa_exception(mark-missing
  FILE tests/launch/marks.cmake USES BECAUSE=1 BREAKS=1 ENDS=1 FOR=1 IN=1 NEXT=1 RIGHT_BECAUSE=1 WHY=3
  BECAUSE "the tests of the functions call each of them wrongly on purpose"
  ENDS "when these tests have another way to do so")
scfa_exception(mark-empty
  FILE tests/launch/marks.cmake USES FOR=1 NEEDED=1 WHY=1
  BECAUSE "the tests of the functions call each of them wrongly on purpose"
  ENDS "when these tests have another way to do so")
scfa_exception(mark-private
  FILE tests/launch/marks.cmake USES WHY=1
  BECAUSE "the tests of the functions call each of them wrongly on purpose"
  ENDS "when these tests have another way to do so")

# ---- Bare commands ----
scfa_exception(bare-command
  FILE cmake/base/record/times.cmake USES file:APPEND=1
    FILE cmake/base/tools/tool-of.cmake USES file:APPEND=1 message:FATAL_ERROR=6
    FILE cmake/deps/directxtex/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/ffmpeg/CMakeLists.txt USES add_library=3 configure_file=1 file:CONFIGURE=1 message:FATAL_ERROR=2
    FILE cmake/deps/ffmpeg/Generate.cmake USES execute_process=1 file:CONFIGURE=2 file:REMOVE_RECURSE=2 file:WRITE=1 message:FATAL_ERROR=4
    FILE cmake/deps/ffmpeg/Makefiles.cmake USES message:FATAL_ERROR=2
    FILE cmake/deps/freetype/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=2
    FILE cmake/deps/googletest/CMakeLists.txt USES message:FATAL_ERROR=1
    FILE cmake/deps/imgui/CMakeLists.txt USES add_library=3
    FILE cmake/deps/libarchive/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/libdatachannel/CMakeLists.txt USES add_library=2 message:FATAL_ERROR=1
    FILE cmake/deps/libjuice/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/libplum/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/lunasvg/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/mbedtls/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/meshoptimizer/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/monocypher/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/msdfgen/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/sdl3/CMakeLists.txt USES message:FATAL_ERROR=1
    FILE cmake/deps/xz/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/zlib/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/deps/zstd/CMakeLists.txt USES add_library=1 message:FATAL_ERROR=1
    FILE cmake/gates/CMakeLists.txt USES add_executable=1
    FILE cmake/HeadlessImports.cmake USES execute_process=1 message:FATAL_ERROR=2
    FILE cmake/launch/change.cmake USES execute_process=5 message:FATAL_ERROR=2
    FILE cmake/launch/check-files.cmake USES execute_process=2 message:FATAL_ERROR=2
    FILE cmake/launch/commands/format.cmake USES message:FATAL_ERROR=1
    FILE cmake/launch/commands/health.cmake USES execute_process=6
    FILE cmake/launch/commands/hooks.cmake USES execute_process=1 file:WRITE=1
    FILE cmake/launch/commands/package.cmake USES execute_process=1
    FILE cmake/launch/commands/profile.cmake USES execute_process=3 file:WRITE=1
    FILE cmake/launch/commands/test/races.cmake USES execute_process=1
    FILE cmake/launch/commands/update.cmake USES execute_process=9 file:CONFIGURE=1 file:WRITE=1
    FILE cmake/launch/disk.cmake USES execute_process=8
    FILE cmake/launch/lint.cmake USES execute_process=9 file:CONFIGURE=1 file:WRITE=4 message:FATAL_ERROR=4
    FILE cmake/launch/packages.cmake USES execute_process=2 FILE cmake/launch/parts.cmake USES file:WRITE=2
    FILE cmake/launch/plan.cmake USES execute_process=5 file:APPEND=1 file:WRITE=7
    FILE cmake/launch/posix-path.cmake USES execute_process=3 file:APPEND=2 file:WRITE=1 message:FATAL_ERROR=3
    FILE cmake/launch/profiles.cmake USES execute_process=1 file:WRITE=2 message:FATAL_ERROR=1
    FILE cmake/launch/progress.cmake USES execute_process=3 FILE cmake/launch/reference.cmake USES file:CONFIGURE=1
    FILE cmake/launch/release/windows.cmake USES execute_process=1 file:CONFIGURE=1
    FILE cmake/launch/replays.cmake USES execute_process=2 file:WRITE=2
    FILE cmake/launch/scfa.cmake USES execute_process=1 message:FATAL_ERROR=2
    FILE cmake/launch/steps.cmake USES execute_process=3 file:WRITE=5 message:FATAL_ERROR=2
    FILE cmake/launch/systems/linux.cmake USES execute_process=2
    FILE cmake/launch/systems/macos.cmake USES execute_process=5
    FILE cmake/launch/systems/windows.cmake USES execute_process=11 file:CONFIGURE=2
    FILE cmake/launch/upgrade.cmake USES file:WRITE=1 FILE cmake/launch/with.cmake USES execute_process=1
    FILE cmake/launch/wsl.cmake USES execute_process=10
    FILE cmake/ScfaAddressSanitizer.cmake USES add_custom_command=1 add_custom_target=1
    FILE cmake/ScfaApplySettings.cmake USES configure_file=1 execute_process=2 file:WRITE=1 message:FATAL_ERROR=15
    FILE cmake/ScfaBringTools.cmake USES execute_process=5 file:REMOVE=5 file:REMOVE_RECURSE=3
    FILE cmake/ScfaBuildInfo.cmake USES add_custom_target=1 execute_process=9 message:FATAL_ERROR=1
    FILE cmake/ScfaBuildOnce.cmake USES add_custom_command=1 add_custom_target=3
    FILE cmake/ScfaBuildOnceRun.cmake USES execute_process=1 file:REMOVE_RECURSE=3 file:WRITE=1 message:FATAL_ERROR=2
    FILE cmake/ScfaCache.cmake USES execute_process=16 message:FATAL_ERROR=1
    FILE cmake/ScfaCacheStore.cmake USES execute_process=1 file:WRITE=1 message:FATAL_ERROR=2
    FILE cmake/ScfaCheckNanSign.cmake USES execute_process=2 message:FATAL_ERROR=9
    FILE cmake/ScfaCheckObjectCalls.cmake USES execute_process=1 message:FATAL_ERROR=3
    FILE cmake/ScfaCheckPresets.cmake USES execute_process=4 file:REMOVE_RECURSE=2 file:WRITE=3 message:FATAL_ERROR=6
    FILE cmake/ScfaCheckSettings.cmake USES message:FATAL_ERROR=22
    FILE cmake/ScfaCheckX87Commands.cmake USES message:FATAL_ERROR=6
    FILE cmake/ScfaCheckX87Layers.cmake USES message:FATAL_ERROR=1
    FILE cmake/ScfaCheckX87Shape.cmake USES execute_process=2 message:FATAL_ERROR=8
    FILE cmake/ScfaCodegen.cmake USES add_custom_command=1 add_custom_target=1 add_library=2
    FILE cmake/ScfaCompileFiles.cmake USES configure_file=1 execute_process=1
    FILE cmake/ScfaCompilerCache.cmake USES execute_process=1 file:CONFIGURE=2 message:FATAL_ERROR=1
    FILE cmake/ScfaCompilerCacheWindows.cmake USES file:REMOVE=1 file:WRITE=2 message:FATAL_ERROR=2
    FILE cmake/ScfaDataArchive.cmake USES add_custom_command=1 FILE cmake/ScfaDelete.cmake USES file:REMOVE_RECURSE=2
    FILE cmake/ScfaDependencies.cmake USES execute_process=9 file:REMOVE=2 file:REMOVE_RECURSE=8 file:WRITE=5 message:FATAL_ERROR=15
    FILE cmake/ScfaDownloads.cmake USES execute_process=6
    FILE cmake/ScfaFafUidKey.cmake USES file:WRITE=1 message:FATAL_ERROR=3
    FILE cmake/ScfaFindCcache.cmake USES execute_process=1 file:CONFIGURE=1
    FILE cmake/ScfaGates.cmake USES add_custom_command=2 add_custom_target=1 add_executable=1 message:FATAL_ERROR=1
    FILE cmake/ScfaJobTools.cmake USES execute_process=1 file:APPEND=2 message:FATAL_ERROR=5
    FILE cmake/ScfaKnownChecks.cmake USES execute_process=2 file:WRITE=1
    FILE cmake/ScfaLegacyTargets.cmake USES add_custom_target=1
    FILE cmake/ScfaLinkCached.cmake USES file:REMOVE=1 message:FATAL_ERROR=1
    FILE cmake/ScfaLinuxLibcxx.cmake USES execute_process=2 message:FATAL_ERROR=1
    FILE cmake/ScfaLock.cmake USES execute_process=3 message:FATAL_ERROR=1
    FILE cmake/ScfaLongLists.cmake USES execute_process=2 FILE cmake/ScfaLostFiles.cmake USES file:WRITE=3
    FILE cmake/ScfaLuaArchive.cmake USES add_custom_command=1 add_custom_target=1 add_executable=1 message:FATAL_ERROR=1
    FILE cmake/ScfaMacosApp.cmake USES add_custom_target=1 configure_file=1 execute_process=6 file:REMOVE_RECURSE=4 message:FATAL_ERROR=6
    FILE cmake/ScfaMemoryFunctions.cmake USES add_custom_command=1 execute_process=1 message:FATAL_ERROR=2
    FILE cmake/ScfaPgoNames.cmake USES execute_process=3 file:REMOVE=2 file:WRITE=3 message:FATAL_ERROR=8
    FILE cmake/ScfaPgoShare.cmake USES execute_process=2 file:REMOVE_RECURSE=2 file:WRITE=3 message:FATAL_ERROR=8
    FILE cmake/ScfaPlatform.cmake USES message:FATAL_ERROR=2
    FILE cmake/ScfaPosix.cmake USES add_custom_command=4 add_executable=64 add_library=5 add_test=60 file:WRITE=1 message:FATAL_ERROR=5
    FILE cmake/ScfaPosixClient.cmake USES add_custom_command=3 add_custom_target=2 add_executable=29 add_library=8 add_test=29 execute_process=2 file:WRITE=1 message:FATAL_ERROR=1
    FILE cmake/ScfaSettings.cmake USES execute_process=3 message:FATAL_ERROR=4
    FILE cmake/ScfaStartOrder.cmake USES add_custom_command=1 execute_process=2 message:FATAL_ERROR=4
    FILE cmake/ScfaTests.cmake USES add_custom_target=2 add_executable=3 add_test=1 file:CONFIGURE=2 message:FATAL_ERROR=1
    FILE cmake/ScfaToolAdvisories.cmake USES execute_process=4 file:WRITE=2 message:FATAL_ERROR=1 message:SEND_ERROR=2
    FILE cmake/ScfaToolRaise.cmake USES execute_process=2 file:WRITE=4 message:FATAL_ERROR=7
    FILE cmake/ScfaTools.cmake USES execute_process=2 file:WRITE=1 message:FATAL_ERROR=7
    FILE cmake/ScfaToolUpdates.cmake USES execute_process=1 file:REMOVE=4 file:WRITE=2 message:FATAL_ERROR=2
    FILE cmake/ScfaTracyProfiler.cmake USES file:REMOVE_RECURSE=1 file:WRITE=1 message:FATAL_ERROR=1
    FILE cmake/ScfaTrySettings.cmake USES execute_process=1 file:REMOVE_RECURSE=1 message:FATAL_ERROR=6
    FILE cmake/ScfaUiTextures.cmake USES add_custom_command=1 add_custom_target=1 execute_process=1 message:FATAL_ERROR=2
    FILE cmake/ScfaWriteFile.cmake USES execute_process=2 file:REMOVE=1 file:WRITE=1 message:FATAL_ERROR=1
    FILE cmake/ScfaX87.cmake USES add_executable=10 add_library=3 add_test=4 file:CONFIGURE=2
    FILE cmake/ScfaX87Codegen.cmake USES add_custom_target=1 add_executable=2 add_test=6 file:CONFIGURE=2
    FILE cmake/ScfaX87Registers.cmake USES add_custom_command=1 add_executable=1 execute_process=2 message:FATAL_ERROR=2
    FILE cmake/ScfaXcode.cmake USES execute_process=1
    FILE cmake/toolchains/android-common.cmake USES message:FATAL_ERROR=2
    FILE cmake/toolchains/clang-cl-common.cmake USES execute_process=2 message:FATAL_ERROR=4
    FILE cmake/toolchains/linux-clang-tools.cmake USES execute_process=2
    FILE cmake/toolchains/linux-clang-x64.cmake USES message:FATAL_ERROR=1
    FILE cmake/toolchains/macos-clang-arm64.cmake USES execute_process=2 message:FATAL_ERROR=1
  BECAUSE "it is older than the functions that ask for the marks"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(bare-command

    FILE .github/actions/compiled/compiled.cmake USES execute_process file:APPEND file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE .github/actions/tidy-compiled/tidy.cmake USES execute_process FILE CMakeLists.txt USES message:FATAL_ERROR
    FILE src/CMakeLists.txt USES add_custom_command add_custom_target add_executable add_library file:CONFIGURE message:FATAL_ERROR
    FILE src/editor/CMakeLists.txt USES add_executable
    FILE src/editor/graph/presets/EmbedGraphs.cmake USES configure_file file:WRITE
    FILE src/editor/tools/data/EmbedData.cmake USES configure_file file:WRITE
    FILE src/netlink/CMakeLists.txt USES add_library FILE src/online/CMakeLists.txt USES add_executable add_library
    FILE src/remote/net/CMakeLists.txt USES add_library FILE src/update/CMakeLists.txt USES add_library
    FILE tests/CMakeLists.txt USES add_custom_command add_custom_target add_executable add_library add_test
    FILE tests/containers/CMakeLists.txt USES add_executable add_test
    FILE tests/core/CMakeLists.txt USES add_executable add_test
    FILE tests/diagnostics/CMakeLists.txt USES add_executable add_test
    FILE tests/gal/CMakeLists.txt USES add_custom_command add_executable add_test
    FILE tests/launch/again.cmake USES message:FATAL_ERROR
    FILE tests/launch/bring-tools.cmake USES execute_process file:APPEND file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR message:SEND_ERROR
    FILE tests/launch/cache-rights.cmake USES file:REMOVE_RECURSE file:WRITE
    FILE tests/launch/check-presets.cmake USES configure_file execute_process file:REMOVE_RECURSE file:WRITE
    FILE tests/launch/clean-cache.cmake USES execute_process file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/configured.cmake USES execute_process file:APPEND file:CONFIGURE file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/configured-checkout.cmake USES execute_process file:CONFIGURE file:WRITE message:FATAL_ERROR
    FILE tests/launch/CMakeLists.txt USES add_executable add_test
    FILE tests/launch/compiler-cache.cmake USES execute_process file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/formatter.cmake USES execute_process file:WRITE
    FILE tests/launch/lost-files.cmake USES execute_process file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR message:SEND_ERROR
    FILE tests/launch/marks.cmake USES message:FATAL_ERROR
    FILE tests/launch/on-each-system.cmake USES execute_process file:CONFIGURE file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/on-windows.cmake USES execute_process file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/print-and-fail.cmake USES execute_process
    FILE tests/launch/programs.cmake USES file:REMOVE message:FATAL_ERROR
    FILE tests/launch/progress.cmake USES execute_process message:FATAL_ERROR
    FILE tests/launch/rerun.cmake USES file:WRITE FILE tests/launch/short-output.cmake USES file:WRITE
    FILE tests/launch/tool-updates.cmake USES execute_process message:SEND_ERROR
    FILE tests/launch/unbuilt.cmake USES file:WRITE
    FILE tests/launch/with.cmake USES execute_process file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/words.cmake USES message:FATAL_ERROR FILE tests/lua/CMakeLists.txt USES add_executable add_test
    FILE tests/memory/CMakeLists.txt USES add_executable add_test
    FILE tests/memory/lua_arena/CMakeLists.txt USES message:FATAL_ERROR
    FILE tests/memory/LuaArenaTests.cmake USES add_executable add_test
    FILE tests/netcore/CMakeLists.txt USES add_executable add_test
    FILE tests/particles/upload_host/CMakeLists.txt USES add_custom_command add_custom_target add_executable add_library add_test message:FATAL_ERROR
    FILE tests/plan/CMakeLists.txt USES add_executable add_test FILE tests/reflection/AloneTests.cmake USES add_test
    FILE tests/reflection/CMakeLists.txt USES add_executable add_test
    FILE tests/release/BuildInfoTests.cmake USES execute_process file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR message:SEND_ERROR
    FILE tests/remote/CMakeLists.txt USES add_executable add_test
    FILE tests/render_math/CMakeLists.txt USES add_executable add_test
    FILE tests/setup/CMakeLists.txt USES add_executable add_test
    FILE tests/startup/CMakeLists.txt USES add_executable add_test
    FILE tests/tread_rotation/CMakeLists.txt USES add_executable add_test
    FILE tests/vulkan/CMakeLists.txt USES add_executable add_test
    FILE tools/difffuzz/dump.cmake USES add_custom_command add_executable add_test
    FILE tools/fa-lua/CMakeLists.txt USES add_executable FILE tools/plan/CMakeLists.txt USES add_executable
    FILE tools/release-sign/CMakeLists.txt USES add_executable
    FILE tools/release/windows/scfa-launch.cmake USES execute_process file:WRITE message:FATAL_ERROR
    FILE tools/setup/CMakeLists.txt USES add_executable add_library message:FATAL_ERROR
    FILE tools/sfd-inspect/CMakeLists.txt USES add_executable add_library add_test message:FATAL_ERROR
  BECAUSE "a test with the engine has no function yet, and scripts of tests make faults on purpose"
  ENDS "with step 4 for the targets and tests, with step 7 for the scripts")
