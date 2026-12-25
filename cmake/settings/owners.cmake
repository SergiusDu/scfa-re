# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Who answers for what: the layers from the bottom up, the build files outside of cmake/ and the people.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   scfa_layer(<folder of cmake/> FOR "<what it alone answers for>")          a layer uses itself and those before it
#   scfa_entry(<file, or folder/> LAYER <layer> KIND <kind> FOR "<what it is for>")     the longest path counts
#   scfa_sources(<folder/, or folder/*/ for each in it> FOR "<what lies there>")   where a source may lie, outside of cmake/
#   scfa_owner(<pattern of CODEOWNERS> <login>...)                             in the order of .github/CODEOWNERS
#   scfa_answer_for_build(<login>...)                                          who gets the work that the build finds
#
# A kind is entry, module, table or script:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#form-of-a-file

# ---- Layers ----

scfa_layer(settings FOR "rows: versions, options, systems, parts, limits")
scfa_layer(base FOR "what every layer needs")
scfa_layer(cache FOR "what checkouts share")
scfa_layer(options FOR "rows become options")
scfa_layer(deps FOR "libraries: our side of them")
scfa_layer(engine FOR "the engine's objects and what is made to compile them")
scfa_layer(assets FOR "files that the game reads when it runs")
scfa_layer(programs FOR "what somebody starts, and its packing")
scfa_layer(tests FOR "the table of tests")
scfa_layer(launch FOR "the command scfa, the steps of the workflows, showing the record")

# ---- Build files outside of cmake/ ----

scfa_entry(CMakeLists.txt LAYER launch KIND entry FOR "the project, for every system")
scfa_entry(CMakePresets.json LAYER launch KIND entry FOR "the names of the builds")
scfa_entry(scfa LAYER launch KIND entry FOR "the command on macOS and Linux")
scfa_entry(scfa.cmd LAYER launch KIND entry FOR "the command on Windows")
scfa_entry(build.ps1 LAYER launch KIND entry FOR "a build for FAF's folders on Windows")
scfa_entry(launch/ LAYER launch KIND entry FOR "the commands for a double-click")
scfa_entry(.github/ LAYER launch KIND entry FOR "workflows, and the actions that they share")
scfa_entry(src/ LAYER engine KIND entry FOR "the engine's sources and libraries")
scfa_entry(src/CMakeLists.txt LAYER programs KIND entry FOR "the engine and all its programs on Windows")
scfa_entry(src/editor/ LAYER programs KIND entry FOR "the map editor")
scfa_entry(src/headless/ LAYER programs KIND entry FOR "the game without a window")
scfa_entry(src/netlink/ LAYER programs KIND entry FOR "the relay of a game's connections")
scfa_entry(tests/ LAYER tests KIND entry FOR "the test programs of a folder")
scfa_entry(tests/launch/ LAYER launch KIND script FOR "the tests of the commands and what they start")
scfa_entry(tools/ LAYER programs KIND entry FOR "programs for people who work on the engine, each a project of its own")

# ---- Sources ----

scfa_sources(src/editor/ FOR "the map editor")
scfa_sources(src/headless/ FOR "the game without a window, and its measurements")
scfa_sources(src/legacy/ FOR "what the original took from its compiler and libraries: algorithms, containers, threads, math")
scfa_sources(src/lua/ FOR "the engine's own Lua")
scfa_sources(src/moho/ FOR "the game: simulation, units, drawing, interface, sound, net")
scfa_sources(src/netlink/ FOR "the relay of a game's connections")
scfa_sources(src/online/ FOR "FAF's services and what else is asked over the network")
scfa_sources(src/platform/ FOR "the system: windows, files, threads, input")
scfa_sources(src/remote/ FOR "a game that another computer reckons")
scfa_sources(src/scfa/ FOR "the core library and the layer above the graphics interface")
scfa_sources(src/server/ FOR "the dedicated server")
scfa_sources(src/update/ FOR "fetching the files of the game and of FAF")
scfa_sources(tests/*/ FOR "the tests of a part, each part in its folder")
scfa_sources(tools/*/ FOR "programs for people who work on the engine, each in its folder")
scfa_sources(android/app/ FOR "the Android app around the game")
scfa_sources(data/scfa/ FOR "the effects that the game compiles when it runs")
scfa_sources(scripts/ FOR "small helpers that no build makes")

# ---- People ----

scfa_answer_for_build(SergiusDu Draiget)

scfa_owner("*" Draiget)
scfa_owner(/android/ Draiget M3RT1N99)
scfa_owner(/cmake/base/toolchains/android-*.cmake Draiget M3RT1N99)
scfa_owner(/.github/workflows/android-*.yml Draiget M3RT1N99)
scfa_owner(/src/update/FaArchiveAndroid.cpp Draiget M3RT1N99)
scfa_owner(/tests/sim_math/known_android-*.txt Draiget M3RT1N99)
