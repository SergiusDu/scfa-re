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
# A kind is entry, module, table or script. Only the root project is an orchestrator:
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

scfa_entry(CMakeLists.txt KIND orchestrator FOR "the project, for every system")
scfa_entry(CMakePresets.json LAYER launch KIND entry FOR "the names of the builds")
scfa_entry(scfa LAYER launch KIND entry FOR "the command on macOS and Linux")
scfa_entry(scfa.cmd LAYER launch KIND entry FOR "the command on Windows")
scfa_entry(build.ps1 LAYER launch KIND entry FOR "a build for FAF's folders on Windows")
scfa_entry(launch/ LAYER launch KIND entry FOR "the commands for a double-click")
scfa_entry(.github/ LAYER launch KIND entry FOR "workflows, and the actions that they share")
scfa_entry(src/ LAYER engine KIND entry FOR "the engine's sources and libraries")
scfa_entry(src/CMakeLists.txt LAYER programs KIND entry FOR "the folder in which Windows makes the engine's objects and the programs that link them")
scfa_entry(src/editor/ LAYER programs KIND entry FOR "the map editor")
scfa_entry(src/headless/ LAYER programs KIND entry FOR "the game without a window")
scfa_entry(tests/ LAYER tests KIND entry FOR "the test programs of a folder")
scfa_entry(tests/launch/ LAYER launch KIND script FOR "the tests of the commands and what they start")
scfa_entry(tools/architecture-guard/ LAYER base KIND entry FOR "the host program that checks the build before configure")
scfa_entry(tools/ LAYER programs KIND entry FOR "programs for people who work on the engine, each a project of its own")
scfa_entry(tools/made-for-this-computer/CMakeLists.txt LAYER base KIND entry FOR "a program of a build for another system, on its own, for the computer that builds")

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
scfa_sources(src/steampipe/ FOR "the files of the player's own game from Steam")
scfa_sources(src/update/ FOR "fetching the files of the game and of FAF")
scfa_sources(tests/*/ FOR "the tests of a part, each part in its folder")
scfa_sources(tools/*/ FOR "programs for people who work on the engine, each in its folder")
scfa_sources(android/app/ FOR "the Android app around the game")
scfa_sources(data/scfa/ FOR "the effects that the game compiles when it runs")
scfa_sources(scripts/ FOR "small helpers that no build makes")

# ---- People ----

scfa_answer_for_build(SergiusDu Draiget)

scfa_owner("*" Draiget)
scfa_owner(/tools/architecture-guard/ Draiget)
scfa_owner(/android/ Draiget M3RT1N99)
scfa_owner(/cmake/base/toolchains/android-*.cmake Draiget M3RT1N99)
scfa_owner(/.github/workflows/android-*.yml Draiget M3RT1N99)
scfa_owner(/src/update/FaArchiveAndroid.cpp Draiget M3RT1N99)
scfa_owner(/tests/sim_math/known_android-*.txt Draiget M3RT1N99)

# ---- Computed dispatch ----
# scfa_dispatch(<file> CALLS <commands>... [EVAL <exact opaque templates>...] BECAUSE "<why these calls are selected at run time>")
scfa_dispatch(cmake/base/tools/versions.cmake
  CALLS scfa_linux_clang scfa_android_ndk_revision
  BECAUSE "the reader depends on the kind of installed tool")
scfa_dispatch(cmake/options/check-rows.cmake
  CALLS _scfa_manual_again _scfa_never_again _scfa_never_with_a_plus _scfa_only_planted _scfa_setting_again
    scfa_setting scfa_never scfa_written_by_others scfa_processor
  BECAUSE "the case chooses which kind of setting row to try")
scfa_dispatch(cmake/launch/change.cmake
  CALLS scfa_changed_for_replays scfa_changed_for_workflow
    scfa_changed_for_extended_replays scfa_changed_for_label scfa_changed_for_lint scfa_changed_simulation scfa_changed_code
  BECAUSE "the reason depends on the part being checked")
scfa_dispatch(tests/launch/with/base/ended-in-between.cmake
  CALLS leave_before leave_empty leave_without_link leave_half_written leave_half_written_on_windows leave_half_deleted
  BECAUSE "each test names the states in which it leaves the folder")
scfa_dispatch(cmake/launch/packages.cmake
  CALLS _scfa_lint_install _scfa_lint_unpack _scfa_format_fetch
  BECAUSE "the package installer owns how the staged folder is made")
scfa_dispatch(cmake/launch/scfa.cmake
  CALLS scfa_benchmark scfa_build scfa_check scfa_clean scfa_clean_all scfa_clean_cache scfa_clean_unused scfa_debug scfa_fetch
    scfa_format scfa_health scfa_hooks scfa_package scfa_path scfa_perf scfa_play scfa_profile scfa_command_test
    scfa_test_coverage scfa_test_memory scfa_test_races scfa_test_replays scfa_test_scripts scfa_update
  BECAUSE "the command line selects an entry from the command modules")
scfa_dispatch(cmake/launch/commands/test.cmake
  CALLS scfa_test_coverage scfa_test_memory scfa_test_races scfa_test_replays scfa_test_scripts
  BECAUSE "the test table selects the special test driver")
scfa_dispatch(tests/launch/with.cmake
  CALLS leave_before leave_half_written leave_half_written_on_windows leave_empty leave_without_link leave_half_deleted
  BECAUSE "the same state is planted before each recovery path")
scfa_dispatch(tests/launch/marks.cmake
  CALLS function message endfunction
  EVAL [=[function(${command})\n  message(\"${command}: \${ARGV}\")\nendfunction()]=]
  BECAUSE "the fixture defines stub commands to observe marks without building anything")
scfa_dispatch(tests/launch/programs.cmake
  CALLS function set endfunction
  EVAL [=[function(${nothing})\nendfunction()]=]
    [=[function(${empty} out)\nset(\${out} \"\" PARENT_SCOPE)\nendfunction()]=]
  BECAUSE "the fixture defines empty probes of which tool was found")
scfa_dispatch(tests/launch/windows.cmake
  CALLS function string set endfunction
  EVAL [[${launcher}endfunction()]]
  BECAUSE "the fixture reads the existing Lua path quoting function")
scfa_dispatch(cmake/launch/check-words.cmake
  EVAL [[function(scfa_run_check_recipe)\n${FILE_${name}}\nendfunction()]]
  CALLS scfa_check_job scfa_check_run scfa_check_step scfa_check_build scfa_check_configure scfa_check_setup
    scfa_check_built_by scfa_check_command scfa_check_lint scfa_check_step_that_downloads scfa_check_only_asked scfa_check_only_on_github scfa_check_run_on_github
    scfa_check_needs scfa_check_check scfa_check_test scfa_check_games scfa_check_review scfa_check_check_manifest
  BECAUSE "the workflow summary reads the rows of the selected check")

scfa_dispatch(cmake/base/run/run.cmake
  CALLS execute_process
  EVAL [=[execute_process(${code} RESULTS_VARIABLE _found)]=]
    [=[execute_process(${code} OUTPUT_VARIABLE _said RESULTS_VARIABLE _found OUTPUT_STRIP_TRAILING_WHITESPACE)]=]
  BECAUSE "the runner keeps empty arguments and semicolons intact when starting a program")

scfa_dispatch(cmake/base/marks/target.cmake
  CALLS add_custom_command cmake_parse_arguments
  EVAL [=[cmake_parse_arguments(it \"\" \"DOES;BECAUSE;AFTER;READS\" \"IN;OUT\" ${before})]=]
    [=[add_custom_command(TARGET ${it_AFTER} POST_BUILD
      \${clear} ${code} \${prove} \${made} COMMENT \"\${it_DOES}\" WORKING_DIRECTORY \"\${PROJECT_SOURCE_DIR}\" VERBATIM)]=]
    [=[add_custom_command(OUTPUT \${it_OUT}
    \${clear} ${code} \${prove} DEPENDS \${it_IN} \${reads} COMMENT \"\${it_DOES}\"
    WORKING_DIRECTORY \"\${PROJECT_SOURCE_DIR}\" VERBATIM)]=]
  BECAUSE "the step expands its marked outputs and passes each program argument intact")

scfa_dispatch(cmake/launch/steps.cmake
  CALLS execute_process
  EVAL [=[execute_process(COMMAND ${arguments} WORKING_DIRECTORY \"\${SCFA_ROOT}\"
        RESULT_VARIABLE status ${output})]=]
    [=[execute_process(COMMAND \"\${bin}/ctest\" --show-only ${arguments}
    WORKING_DIRECTORY \"\${folder}\" RESULT_VARIABLE status OUTPUT_QUIET ERROR_VARIABLE text)]=]
  BECAUSE "the launcher preserves the boundaries of the command and test options")

scfa_dispatch(cmake/launch/configured.cmake
  CALLS execute_process
  EVAL [=[execute_process(COMMAND \"\${CMAKE_COMMAND}\" ${arguments}
    \"-DTOOLCHAIN=\${SCFA_ROOT}/\${toolchain}\" \"-DBUILD=\${scratch}\" -P \"\${SCFA_ROOT}/cmake/launch/toolchain.cmake\"
    WORKING_DIRECTORY \"\${SCFA_ROOT}\" RESULT_VARIABLE result OUTPUT_VARIABLE said ERROR_VARIABLE complained)]=]
  BECAUSE "the configure preserves the boundaries of the arguments in its record")

scfa_dispatch(cmake/cache/link-cached.cmake
  CALLS execute_process
  EVAL [=[execute_process(
  COMMAND ${command} \${with}
  RESULT_VARIABLE status OUTPUT_VARIABLE text ERROR_VARIABLE text)]=]
    [=[execute_process(COMMAND ${command} RESULT_VARIABLE status)]=]
  BECAUSE "the linker receives the original recipe arguments in their original order")

scfa_dispatch(cmake/cache/build-once-run.cmake
  CALLS execute_process
  EVAL [=[execute_process(COMMAND_ERROR_IS_FATAL ANY WORKING_DIRECTORY \"\${PLACE}\" COMMAND ${code})]=]
  BECAUSE "the recorded build receives the original argument boundaries")

scfa_dispatch(tools/release/windows/scfa-launch.cmake
  CALLS execute_process
  EVAL [=[execute_process(COMMAND ${command} RESULT_VARIABLE status)]=]
  BECAUSE "the portable launcher gives the program its original arguments")
