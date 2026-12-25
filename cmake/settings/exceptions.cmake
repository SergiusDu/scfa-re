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

# ---- The form of a file ----
scfa_exception(form-name
  FILE cmake/deps/ffmpeg/Generate.cmake cmake/deps/ffmpeg/Makefiles.cmake cmake/deps/ffmpeg/Options.cmake
    cmake/deps/freetype/config/scfa_ftmodule.h cmake/deps/freetype/config/scfa_ftoption.h
    cmake/deps/imgui/scfa_imgui_hooks.cpp cmake/deps/imgui/scfa_imgui_hooks.h
    cmake/deps/libarchive/scfa_archive_config.h cmake/deps/libplum/scfa_plum_names.h
    cmake/deps/mbedtls/scfa_mbedtls_config.h cmake/engine/gates/Gates.cpp cmake/engine/gates/MathCalls.cpp cmake/engine/gates/MathCalls.h
    cmake/engine/gates/System.h cmake/engine/gates/X87Includes.cpp cmake/engine/gates/X87Includes.h
    cmake/launch/linters/PSScriptAnalyzerSettings.psd1
       cmake/options/try/Call.cpp
    cmake/options/try/First.cpp cmake/options/try/Library.c cmake/options/try/Second.cpp cmake/options/try/Shape.h cmake/options/try/Square.cpp
    cmake/options/try/Start.h src/editor/graph/presets/EmbedGraphs.cmake src/editor/tools/data/EmbedData.cmake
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
    cmake/deps/zstd/CMakeLists.txt cmake/engine/gates/CMakeLists.txt cmake/engine/gates/Gates.cpp cmake/engine/gates/MathCalls.cpp
    cmake/engine/gates/MathCalls.h cmake/engine/gates/System.h cmake/engine/gates/X87Includes.cpp cmake/engine/gates/X87Includes.h
    cmake/programs/headless-imports.cmake cmake/launch/change.cmake cmake/launch/check-files.cmake
    cmake/launch/checks/android-client.cmake cmake/launch/checks/android-sim.cmake
    cmake/launch/checks/build-settings.cmake cmake/launch/checks/cache-downloads.cmake
    cmake/launch/checks/change-plan.cmake cmake/launch/checks/check-files.cmake cmake/launch/checks/command.cmake
    cmake/launch/checks/commit-lint.cmake cmake/launch/checks/docs.cmake cmake/launch/checks/faf-game-version.cmake
    cmake/launch/checks/format-check.cmake cmake/launch/checks/game-hosting.cmake
    cmake/launch/checks/license-header.cmake cmake/launch/checks/linux-client.cmake
    cmake/launch/checks/macos-vulkan.cmake cmake/launch/checks/net-compat.cmake cmake/launch/checks/netmodel.cmake
    cmake/launch/checks/pr-guards.cmake cmake/launch/checks/pr-labels.cmake cmake/launch/checks/pr-sim-impact.cmake
    cmake/launch/checks/release-checks.cmake cmake/launch/checks/replay-check.cmake
    cmake/launch/checks/script-lint.cmake cmake/launch/checks/shared-fields.cmake cmake/launch/checks/simspeed.cmake
    cmake/launch/checks/tool-updates.cmake cmake/launch/checks/windows-commands.cmake
    cmake/launch/checks/x87-reference.cmake cmake/launch/commands/build.cmake cmake/launch/commands/check.cmake
    cmake/launch/commands/clean.cmake cmake/launch/commands/clean/all.cmake cmake/launch/commands/clean/cache.cmake
    cmake/launch/commands/clean/unused.cmake cmake/launch/commands/debug.cmake cmake/launch/commands/format.cmake
    cmake/launch/commands/health.cmake cmake/launch/commands/hooks.cmake cmake/launch/commands/package.cmake
    cmake/launch/commands/path.cmake cmake/launch/commands/perf.cmake cmake/launch/commands/play.cmake
    cmake/launch/commands/profile.cmake cmake/launch/commands/test.cmake cmake/launch/commands/test/coverage.cmake
    cmake/launch/commands/test/memory.cmake cmake/launch/commands/test/races.cmake
    cmake/launch/commands/test/replays.cmake cmake/launch/commands/test/scripts.cmake
    cmake/launch/commands/update.cmake cmake/launch/commands/upgrade.cmake cmake/launch/disk.cmake
    cmake/launch/failures.cmake cmake/launch/help.cmake cmake/launch/line.cmake cmake/launch/lint.cmake
    cmake/launch/linters/actions.cmake cmake/launch/linters/nothing.cmake cmake/launch/linters/powershell.cmake
    cmake/launch/linters/programs/yamlfmt.cmake cmake/launch/linters/python.cmake cmake/launch/linters/shell.cmake
    cmake/launch/linters/workflows.cmake cmake/launch/needs.cmake cmake/launch/packages.cmake cmake/launch/parts.cmake
    cmake/launch/plan.cmake cmake/launch/posix-path.cmake cmake/launch/profiles.cmake cmake/launch/progress.cmake
    cmake/launch/reference.cmake cmake/launch/release/android.cmake cmake/launch/release/linux.cmake
    cmake/launch/release/macos.cmake cmake/launch/release/windows.cmake cmake/launch/replays.cmake
    cmake/launch/scfa.cmake cmake/launch/steps.cmake cmake/launch/stretch.cmake cmake/launch/systems/linux-programs.sh
    cmake/launch/systems/linux-terminal.sh cmake/launch/systems/linux.cmake cmake/launch/systems/macos.cmake
    cmake/launch/systems/windows.cmake cmake/launch/systems/wsl-programs.sh cmake/launch/toolchain.cmake
    cmake/launch/with.cmake cmake/launch/workflows.cmake cmake/launch/wsl.cmake cmake/options/address-sanitizer.cmake
    cmake/options/apply-settings.cmake cmake/engine/build-info.cmake cmake/cache/build-once.cmake cmake/cache/build-once-run.cmake
    cmake/cache/cache.cmake cmake/cache/store.cmake cmake/engine/gates/check-nan-sign.cmake cmake/engine/gates/check-object-calls.cmake
    cmake/launch/check-presets.cmake cmake/options/check-settings.cmake cmake/engine/gates/check-x87-commands.cmake
    cmake/engine/gates/check-x87-layers.cmake cmake/engine/gates/check-x87-shape.cmake cmake/engine/codegen.cmake cmake/base/command-name.cmake
    cmake/options/compile/compile.cpp cmake/options/compile/compile.h cmake/options/compile/compile.sh cmake/options/compile/compile-files.cmake
    cmake/options/compile/compiler-cache.cmake cmake/options/compile/compiler-cache-windows.cmake cmake/assets/data-archive.cmake
    cmake/base/files/delete.cmake cmake/deps/dependencies.cmake cmake/cache/downloads.cmake cmake/deps/faf-uid-key.cmake
    cmake/cache/find-ccache.cmake cmake/engine/gates/gates.cmake cmake/base/git-variables.cmake cmake/base/files/glob.cmake
    cmake/cache/known-checks.cmake cmake/base/legacy-names.cmake cmake/programs/legacy-targets.cmake cmake/cache/link-cache.cmake
    cmake/cache/link-cached.cmake cmake/options/linux-libcxx.cmake cmake/base/files/lock.cmake cmake/base/long-lists.cmake
    cmake/cache/lost-files.cmake cmake/assets/lua-archive.cmake cmake/programs/macos-app.cmake cmake/engine/gates/math-check.cmake
    cmake/engine/memory-functions.cmake cmake/base/network.cmake cmake/options/pgo-names.cmake cmake/options/pgo-share.cmake
    cmake/base/platform.cmake cmake/programs/posix.cmake cmake/programs/posix-client.cmake cmake/engine/precompiled-headers.cmake
    cmake/options/compile/preprocess.sh cmake/options/settings.cmake cmake/engine/start-order.cmake cmake/cache/submodule-state.cmake
    cmake/programs/test-programs.cmake cmake/base/tools/updates.cmake cmake/options/try-settings.cmake cmake/assets/ui-fonts.cmake
    cmake/assets/ui-textures.cmake cmake/base/files/write-file.cmake cmake/engine/x87.cmake cmake/engine/x87-codegen.cmake
    cmake/engine/gates/x87-registers.cmake cmake/base/xcode.cmake cmake/settings/compatible.cmake cmake/settings/diagnose.cmake
    cmake/settings/dimensions.cmake cmake/settings/exact.cmake cmake/settings/fast.cmake cmake/settings/flags.cmake
    cmake/settings/language.cmake cmake/settings/modes.cmake cmake/settings/never.cmake cmake/settings/parts.cmake
    cmake/settings/points.cmake cmake/settings/processors.cmake cmake/settings/released.cmake
    cmake/settings/strict.cmake cmake/settings/support.cmake cmake/settings/tools.cmake
    cmake/base/toolchains/android-arm64.cmake cmake/base/toolchains/android-common.cmake cmake/base/toolchains/android-x64.cmake
    cmake/base/toolchains/clang-cl-common.cmake cmake/base/toolchains/clang-cl-x64.cmake cmake/base/toolchains/clang-cl-x86.cmake
    cmake/base/toolchains/linux-clang-tools.cmake cmake/base/toolchains/linux-clang-x64.cmake
    cmake/base/toolchains/macos-clang-arm64.cmake cmake/base/toolchains/ndk.cmake cmake/base/toolchains/scfa-legacy-names.cmake
    cmake/options/try/Call.cpp cmake/options/try/First.cpp cmake/options/try/Second.cpp cmake/options/try/Shape.h cmake/options/try/Square.cpp
    cmake/options/try/Start.h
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
    FILE cmake/engine/gates/CMakeLists.txt USES work=5 FILE cmake/launch/change.cmake USES work=2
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
    FILE cmake/launch/commands/path.cmake USES guard FILE cmake/launch/commands/perf.cmake USES guard work=2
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
    FILE cmake/launch/packages.cmake USES guard FILE cmake/launch/posix-path.cmake USES guard work=6
    FILE cmake/launch/profiles.cmake USES guard FILE cmake/launch/release/android.cmake USES guard
    FILE cmake/launch/release/linux.cmake USES guard FILE cmake/launch/release/macos.cmake USES guard
    FILE cmake/launch/release/windows.cmake USES guard FILE cmake/launch/replays.cmake USES guard
    FILE cmake/launch/steps.cmake USES guard FILE cmake/launch/stretch.cmake USES guard
    FILE cmake/launch/systems/linux.cmake USES guard work=4 FILE cmake/launch/systems/macos.cmake USES guard work=15
    FILE cmake/launch/systems/windows.cmake USES guard work=8 FILE cmake/launch/upgrade.cmake USES guard
    FILE cmake/launch/with.cmake USES guard work=2 FILE cmake/launch/workflows.cmake USES guard work=3
    FILE cmake/launch/wsl.cmake USES work=1 FILE cmake/options/address-sanitizer.cmake USES guard work=12
    FILE cmake/options/apply-settings.cmake USES guard work=153 FILE cmake/engine/codegen.cmake USES guard work=15
    FILE cmake/options/compile/compile-files.cmake USES guard FILE cmake/options/compile/compiler-cache.cmake USES guard work=55
    FILE cmake/options/compile/compiler-cache-windows.cmake USES guard work=17 FILE cmake/deps/faf-uid-key.cmake USES guard
    FILE cmake/cache/find-ccache.cmake USES guard work=1 FILE cmake/engine/gates/gates.cmake USES work=13
    FILE cmake/base/git-variables.cmake USES guard work=1 FILE cmake/base/legacy-names.cmake USES guard work=13
    FILE cmake/programs/legacy-targets.cmake USES guard work=25 FILE cmake/deps/library-folder.cmake USES guard
    FILE cmake/cache/link-cache.cmake USES guard FILE cmake/options/linux-libcxx.cmake USES guard work=13
    FILE cmake/base/files/lock.cmake USES guard work=7 FILE cmake/assets/lua-archive.cmake USES work=18
    FILE cmake/programs/macos-app.cmake USES guard work=70 FILE cmake/engine/gates/math-check.cmake USES guard
    FILE cmake/base/platform.cmake USES guard work=29 FILE cmake/programs/posix.cmake USES guard work=464
    FILE cmake/programs/posix-client.cmake USES guard work=323 FILE cmake/engine/precompiled-headers.cmake USES guard
    FILE cmake/options/settings.cmake USES work=42 FILE cmake/programs/test-programs.cmake USES guard
    FILE cmake/options/try-settings.cmake USES guard work=5 FILE cmake/assets/ui-fonts.cmake USES guard
    FILE cmake/assets/ui-textures.cmake USES work=31 FILE cmake/base/files/write-file.cmake USES guard work=10
    FILE cmake/engine/x87.cmake USES guard work=79 FILE cmake/engine/x87-codegen.cmake USES guard
    FILE cmake/settings/exact.cmake USES work=3 FILE cmake/settings/flags.cmake USES work=15
    FILE cmake/settings/never.cmake USES work=1 FILE cmake/settings/parts.cmake USES work=4
    FILE cmake/settings/points.cmake USES work=2 FILE cmake/settings/strict.cmake USES work=1
    FILE cmake/base/toolchains/android-arm64.cmake USES guard FILE cmake/base/toolchains/android-common.cmake USES guard work=12
    FILE cmake/base/toolchains/android-x64.cmake USES guard FILE cmake/base/toolchains/clang-cl-common.cmake USES guard work=60
    FILE cmake/base/toolchains/clang-cl-x64.cmake USES guard FILE cmake/base/toolchains/clang-cl-x86.cmake USES guard
    FILE cmake/base/toolchains/linux-clang-tools.cmake USES guard
    FILE cmake/base/toolchains/linux-clang-x64.cmake USES guard work=10
    FILE cmake/base/toolchains/macos-clang-arm64.cmake USES guard work=29 FILE cmake/base/toolchains/ndk.cmake USES guard work=2
    FILE cmake/base/toolchains/scfa-legacy-names.cmake USES guard work=3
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
    FILE cmake/launch/commands/perf.cmake USES constant=2 FILE cmake/launch/commands/profile.cmake USES constant=3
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
    FILE cmake/launch/wsl.cmake USES constant=5 FILE cmake/options/address-sanitizer.cmake USES constant=6
    FILE cmake/options/apply-settings.cmake USES constant=48 FILE cmake/engine/codegen.cmake USES constant=1
    FILE cmake/options/compile/compiler-cache.cmake USES constant=29 FILE cmake/options/compile/compiler-cache-windows.cmake USES constant=10
    FILE cmake/deps/faf-uid-key.cmake USES constant=2 FILE cmake/engine/gates/gates.cmake USES constant=6
    FILE cmake/base/git-variables.cmake USES constant=1 FILE cmake/base/legacy-names.cmake USES constant=10
    FILE cmake/programs/legacy-targets.cmake USES constant=9 FILE cmake/options/linux-libcxx.cmake USES constant=2
    FILE cmake/assets/lua-archive.cmake USES constant=9 FILE cmake/programs/macos-app.cmake USES constant=19
    FILE cmake/base/platform.cmake USES constant=31 FILE cmake/programs/posix.cmake USES constant=53
    FILE cmake/programs/posix-client.cmake USES constant=89 FILE cmake/engine/precompiled-headers.cmake USES constant=2
    FILE cmake/options/settings.cmake USES constant=21 FILE cmake/options/try-settings.cmake USES constant=6
    FILE cmake/assets/ui-fonts.cmake USES constant=1 FILE cmake/assets/ui-textures.cmake USES constant=24
    FILE cmake/base/files/write-file.cmake USES constant=4 FILE cmake/engine/x87.cmake USES constant=9
    FILE cmake/engine/x87-codegen.cmake USES constant=2 FILE cmake/base/toolchains/android-arm64.cmake USES constant=1
    FILE cmake/base/toolchains/android-common.cmake USES constant=5 FILE cmake/base/toolchains/android-x64.cmake USES constant=1
    FILE cmake/base/toolchains/clang-cl-common.cmake USES constant=32
    FILE cmake/base/toolchains/clang-cl-x64.cmake USES constant=5 FILE cmake/base/toolchains/clang-cl-x86.cmake USES constant=5
    FILE cmake/base/toolchains/linux-clang-tools.cmake USES constant=1
    FILE cmake/base/toolchains/linux-clang-x64.cmake USES constant=8
    FILE cmake/base/toolchains/macos-clang-arm64.cmake USES constant=22 FILE cmake/base/toolchains/ndk.cmake USES constant=1
    FILE cmake/base/toolchains/scfa-legacy-names.cmake USES constant=2 FILE src/editor/sources.cmake USES constant=1
    FILE src/headless/sources.cmake USES constant=2 FILE src/remote/sources.cmake USES constant=2
    FILE src/sim_sources.cmake USES constant=7 FILE src/sources.cmake USES constant=1
    FILE tests/memory/LuaArenaTests.cmake USES constant=3 FILE tools/difffuzz/dump.cmake USES constant=1
  BECAUSE "its constants are variables, and only the file that includes it first has them"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(form-length
  FILE cmake/engine/gates/MathCalls.cpp USES lines=600 FILE cmake/launch/check-files.cmake USES lines=1200
    FILE cmake/launch/commands/update.cmake USES lines=1000 FILE cmake/launch/disk.cmake USES lines=1100
    FILE cmake/launch/lint.cmake USES lines=1000 FILE cmake/launch/parts.cmake USES lines=700
    FILE cmake/launch/plan.cmake USES lines=700 FILE cmake/launch/steps.cmake USES lines=1200
    FILE cmake/launch/stretch.cmake USES lines=500 FILE cmake/launch/systems/windows.cmake USES lines=500
    FILE cmake/launch/with.cmake USES lines=600 FILE cmake/cache/bring-tools.cmake USES lines=500
    FILE cmake/cache/cache.cmake USES lines=700 FILE cmake/options/check-settings.cmake USES lines=600
    FILE cmake/options/compile/compile.cpp USES lines=700 FILE cmake/options/compile/compile.h USES lines=900
    FILE cmake/deps/dependencies.cmake USES lines=900 FILE cmake/programs/posix.cmake USES lines=1200
    FILE cmake/programs/posix-client.cmake USES lines=900 FILE cmake/options/settings.cmake USES lines=900
    FILE cmake/base/tools/updates.cmake USES lines=600 FILE cmake/settings/exceptions.cmake USES lines=600
    FILE cmake/settings/tools.cmake USES lines=900 FILE src/CMakeLists.txt USES lines
    FILE src/sources.cmake USES lines FILE tests/CMakeLists.txt USES lines FILE tests/launch/programs.cmake USES lines
    FILE tests/launch/with.cmake USES lines
  BECAUSE "the file answers for more than one thing"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")

# ---- Uses ----
scfa_exception(layer-upwards
    FILE cmake/programs/posix.cmake USES tests/launch/CMakeLists.txt tests/plan/CMakeLists.txt tests/reflection/AloneTests.cmake tests/setup/CMakeLists.txt
  BECAUSE "the file describes the whole build for Linux and macOS, its tests too"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE cmake/programs/test-programs.cmake USES cmake/launch/parts.cmake
  BECAUSE "the reader of the parts lies in launch still"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE cmake/options/try-settings.cmake USES cmake/engine/start-order.cmake
  BECAUSE "reading a program and its use for the engine are one file still"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE cmake/base/toolchains/macos-clang-arm64.cmake USES cmake/cache/bring-tools.cmake
  BECAUSE "a Mac has no compiler of its own that will do, so its toolchain file asks what scfa fetched"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(layer-upwards
  FILE tests/CMakeLists.txt USES tests/launch/CMakeLists.txt
  BECAUSE "on Windows this file adds each folder of tests"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(path-computed
  FILE cmake/deps/ffmpeg/Generate.cmake USES path=2 FILE cmake/launch/check-files.cmake USES path=2
    FILE cmake/launch/commands/check.cmake USES path=1 FILE cmake/launch/commands/package.cmake USES path=2
    FILE cmake/launch/commands/test.cmake USES path=1 FILE cmake/launch/lint.cmake USES path=1
    FILE cmake/launch/needs.cmake USES path=1 FILE cmake/launch/scfa.cmake USES path=2
    FILE cmake/launch/steps.cmake USES path=1 FILE cmake/launch/toolchain.cmake USES path=1
    FILE cmake/launch/with.cmake USES path=1 FILE cmake/engine/build-info.cmake USES path=1
    FILE cmake/cache/build-once.cmake USES path=3 FILE cmake/cache/build-once-run.cmake USES path=2
    FILE cmake/launch/check-presets.cmake USES path=2 FILE cmake/deps/dependencies.cmake USES path=1
  FILE cmake/base/files/lock.cmake USES path=1
    FILE cmake/programs/macos-app.cmake USES path=1 FILE cmake/engine/memory-functions.cmake USES path=1
    FILE cmake/options/pgo-share.cmake USES path=1
  FILE cmake/options/settings.cmake USES path=1
    FILE cmake/base/strict.cmake USES path=1
  FILE cmake/base/files/write-file.cmake USES path=1
  FILE cmake/engine/gates/x87-registers.cmake USES path=1 FILE cmake/base/toolchains/android-common.cmake USES path=1
  BECAUSE "a variable names the script or folder"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(path-computed
  FILE .github/actions/compiled/compiled.cmake USES path
  FILE tests/launch/bring-tools.cmake USES path FILE tests/launch/check-presets.cmake USES path
    FILE tests/launch/clean-cache.cmake USES path
  FILE tests/launch/configured.cmake USES path FILE tests/launch/on-windows.cmake USES path
    FILE tests/launch/progress.cmake USES path FILE tests/launch/rerun.cmake USES path
    FILE tests/launch/short-output.cmake USES path FILE tests/launch/tool-updates.cmake USES path
    FILE tests/launch/with.cmake USES path FILE tests/particles/upload_host/CMakeLists.txt USES path
  BECAUSE "a variable names the script or folder"
  ENDS "with step 6, in which the starts are sorted out")

# ---- Old ways ----
scfa_exception(way-find
  FILE cmake/cache/bring-tools.cmake USES find_program=2 FILE cmake/launch/job-tools.cmake USES find_program=2
  BECAUSE "CMake 3.22 runs this file too, to bring the right one, and takes OPTIONAL for the name of a program"
  ENDS "when no computer of ours has such a CMake any more")
scfa_exception(way-macro
  FILE cmake/base/strict.cmake USES scfa_add_library_folder=1
  BECAUSE "a library hands variables to the folder that adds it, and a function would keep them"
  ENDS "when no library is added as a folder any more")
scfa_exception(way-macro
  FILE cmake/base/run/run.cmake USES _scfa_read_program=1
  BECAUSE "only the function that was called sees its own words one by one, with the empty ones"
  ENDS "when CMake hands on the words of a call as they are")
scfa_exception(way-macro
  FILE cmake/options/pgo-names.cmake USES _scfa_avalanche=1 _scfa_mix16=1 _scfa_multiply=1 _scfa_read8=1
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
    FILE cmake/cache/build-once-run.cmake USES run_recipe=1 FILE cmake/engine/gates/check-x87-commands.cmake USES add_error=1
    FILE cmake/engine/gates/check-x87-shape.cmake USES scfa_x87_find_function=1
    FILE cmake/deps/dependencies.cmake USES _scfa_note_missing=1
    FILE cmake/cache/find-ccache.cmake USES _scfa_ask_ccache=1 FILE cmake/options/settings.cmake USES scfa_choose_mode=1
    FILE cmake/base/tools/updates.cmake USES _scfa_can_take=1
  BECAUSE "it reads and sets the variables of its caller"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(way-silence
  FILE CMakeLists.txt USES CMD_NON_TARGET_DIRECTIVE
  BECAUSE "options are given to whole folders still: the rows of way-option"
  ENDS "with the last of those rows")
scfa_exception(way-silence FILE cmake/base/run/environment.cmake USES CMD_UNINITIALIZED
  BECAUSE "one that is set to nothing is defined on Windows and stops when it is read" ENDS "when CMake reads it as empty")
scfa_exception(way-silence
  FILE cmake/base/strict.cmake USES CMD_UNINITIALIZED
  BECAUSE "the files of a library are not ours to change, and the function for them lies here still"
  ENDS "with step 7, which cuts the file and moves its parts into their layers")
scfa_exception(way-option
  FILE cmake/options/address-sanitizer.cmake USES add_compile_definitions add_link_options
    FILE cmake/options/apply-settings.cmake USES add_compile_definitions add_compile_options add_link_options link_libraries
    FILE cmake/options/compile/compiler-cache.cmake USES add_compile_options add_link_options
    FILE cmake/options/linux-libcxx.cmake USES link_directories FILE cmake/options/pgo-names.cmake USES add_compile_options
    FILE cmake/programs/posix.cmake USES CMAKE_EXE_LINKER_FLAGS FILE CMakeLists.txt USES add_compile_definitions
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
    FILE cmake/engine/gates/CMakeLists.txt USES add_executable=1
    FILE cmake/programs/headless-imports.cmake USES execute_process=1 message:FATAL_ERROR=2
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
    FILE cmake/options/address-sanitizer.cmake USES add_custom_command=1 add_custom_target=1
    FILE cmake/options/apply-settings.cmake USES configure_file=1 execute_process=2 file:WRITE=1 message:FATAL_ERROR=15
    FILE cmake/cache/bring-tools.cmake USES execute_process=5 file:REMOVE=5 file:REMOVE_RECURSE=3
    FILE cmake/engine/build-info.cmake USES add_custom_target=1 execute_process=9 message:FATAL_ERROR=1
    FILE cmake/cache/build-once.cmake USES add_custom_command=1 add_custom_target=3
    FILE cmake/cache/build-once-run.cmake USES execute_process=1 file:REMOVE_RECURSE=3 file:WRITE=1 message:FATAL_ERROR=2
    FILE cmake/cache/cache.cmake USES execute_process=16 message:FATAL_ERROR=1
    FILE cmake/cache/store.cmake USES execute_process=1 file:WRITE=1 message:FATAL_ERROR=2
    FILE cmake/engine/gates/check-nan-sign.cmake USES execute_process=2 message:FATAL_ERROR=9
    FILE cmake/engine/gates/check-object-calls.cmake USES execute_process=1 message:FATAL_ERROR=3
    FILE cmake/launch/check-presets.cmake USES execute_process=4 file:WRITE=3 message:FATAL_ERROR=6
    FILE cmake/options/check-settings.cmake USES message:FATAL_ERROR=22
    FILE cmake/engine/gates/check-x87-commands.cmake USES message:FATAL_ERROR=6
    FILE cmake/engine/gates/check-x87-layers.cmake USES message:FATAL_ERROR=1
    FILE cmake/engine/gates/check-x87-shape.cmake USES execute_process=2 message:FATAL_ERROR=8
    FILE cmake/engine/codegen.cmake USES add_custom_command=1 add_custom_target=1 add_library=2
    FILE cmake/options/compile/compile-files.cmake USES configure_file=1 execute_process=1
    FILE cmake/options/compile/compiler-cache.cmake USES execute_process=1 file:CONFIGURE=2 message:FATAL_ERROR=1
    FILE cmake/options/compile/compiler-cache-windows.cmake USES file:REMOVE=1 file:WRITE=2 message:FATAL_ERROR=2
    FILE cmake/assets/data-archive.cmake USES add_custom_command=1
  FILE cmake/deps/dependencies.cmake USES execute_process=9 file:REMOVE=2 file:REMOVE_RECURSE=8 file:WRITE=5 message:FATAL_ERROR=15
    FILE cmake/cache/downloads.cmake USES execute_process=6
    FILE cmake/deps/faf-uid-key.cmake USES file:WRITE=1 message:FATAL_ERROR=3
    FILE cmake/cache/find-ccache.cmake USES execute_process=1 file:CONFIGURE=1
    FILE cmake/engine/gates/gates.cmake USES add_custom_command=2 add_custom_target=1 add_executable=1 message:FATAL_ERROR=1
    FILE cmake/launch/job-tools.cmake USES execute_process=1 file:APPEND=2 message:FATAL_ERROR=5
    FILE cmake/cache/known-checks.cmake USES execute_process=2 file:WRITE=1
    FILE cmake/programs/legacy-targets.cmake USES add_custom_target=1
    FILE cmake/cache/link-cached.cmake USES file:REMOVE=1 message:FATAL_ERROR=1
    FILE cmake/options/linux-libcxx.cmake USES execute_process=2 message:FATAL_ERROR=1
    FILE cmake/base/files/lock.cmake USES execute_process=3 message:FATAL_ERROR=1
    FILE cmake/base/long-lists.cmake USES execute_process=2 FILE cmake/cache/lost-files.cmake USES file:WRITE=3
    FILE cmake/assets/lua-archive.cmake USES add_custom_command=1 add_custom_target=1 add_executable=1 message:FATAL_ERROR=1
    FILE cmake/programs/macos-app.cmake USES add_custom_target=1 configure_file=1 execute_process=6 file:REMOVE_RECURSE=4 message:FATAL_ERROR=6
    FILE cmake/engine/memory-functions.cmake USES add_custom_command=1 execute_process=1 message:FATAL_ERROR=2
    FILE cmake/options/pgo-names.cmake USES execute_process=3 file:REMOVE=2 file:WRITE=3 message:FATAL_ERROR=8
    FILE cmake/options/pgo-share.cmake USES execute_process=2 file:REMOVE_RECURSE=2 file:WRITE=3 message:FATAL_ERROR=8
    FILE cmake/base/platform.cmake USES message:FATAL_ERROR=2
    FILE cmake/programs/posix.cmake USES add_custom_command=4 add_executable=64 add_library=5 add_test=60 file:WRITE=1 message:FATAL_ERROR=5
    FILE cmake/programs/posix-client.cmake USES add_custom_command=3 add_custom_target=2 add_executable=29 add_library=8 add_test=29 execute_process=2 file:WRITE=1 message:FATAL_ERROR=1
    FILE cmake/options/settings.cmake USES execute_process=3 message:FATAL_ERROR=4
    FILE cmake/engine/start-order.cmake USES add_custom_command=1 execute_process=2 message:FATAL_ERROR=4
    FILE cmake/programs/test-programs.cmake USES add_custom_target=2 add_executable=3 add_test=1 file:CONFIGURE=2 message:FATAL_ERROR=1
    FILE cmake/base/tools/advisories.cmake USES execute_process=4 file:WRITE=2 message:FATAL_ERROR=1 message:SEND_ERROR=2
    FILE cmake/base/tools/raise.cmake USES execute_process=2 file:WRITE=4 message:FATAL_ERROR=7
    FILE cmake/base/tools/versions.cmake USES execute_process=2 file:WRITE=1 message:FATAL_ERROR=7
    FILE cmake/base/tools/updates.cmake USES execute_process=1 file:REMOVE=4 file:WRITE=2 message:FATAL_ERROR=2
    FILE cmake/programs/tracy-profiler.cmake USES file:REMOVE_RECURSE=1 file:WRITE=1 message:FATAL_ERROR=1
    FILE cmake/options/try-settings.cmake USES execute_process=1 file:REMOVE_RECURSE=1 message:FATAL_ERROR=6
    FILE cmake/assets/ui-textures.cmake USES add_custom_command=1 add_custom_target=1 execute_process=1 message:FATAL_ERROR=2
    FILE cmake/base/files/write-file.cmake USES execute_process=2 message:FATAL_ERROR=1
    FILE cmake/engine/x87.cmake USES add_executable=10 add_library=3 add_test=4 file:CONFIGURE=2
    FILE cmake/engine/x87-codegen.cmake USES add_custom_target=1 add_executable=2 add_test=6 file:CONFIGURE=2
    FILE cmake/engine/gates/x87-registers.cmake USES add_custom_command=1 add_executable=1 execute_process=2 message:FATAL_ERROR=2
    FILE cmake/base/xcode.cmake USES execute_process=1
    FILE cmake/base/toolchains/android-common.cmake USES message:FATAL_ERROR=2
    FILE cmake/base/toolchains/clang-cl-common.cmake USES execute_process=2 message:FATAL_ERROR=4
    FILE cmake/base/toolchains/linux-clang-tools.cmake USES execute_process=2
    FILE cmake/base/toolchains/linux-clang-x64.cmake USES message:FATAL_ERROR=1
    FILE cmake/base/toolchains/macos-clang-arm64.cmake USES execute_process=2 message:FATAL_ERROR=1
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
    FILE tests/launch/CMakeLists.txt USES add_executable add_test
    FILE tests/launch/compiler-cache.cmake USES execute_process file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
    FILE tests/launch/configured-checkout.cmake USES execute_process file:CONFIGURE file:WRITE message:FATAL_ERROR
    FILE tests/launch/configured.cmake USES execute_process file:APPEND file:CONFIGURE file:REMOVE file:REMOVE_RECURSE file:WRITE message:FATAL_ERROR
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
