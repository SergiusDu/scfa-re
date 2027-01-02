# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which suites take the tests of each folder or the named script tests.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

# ---- The C++ tests of each part ----

# scfa_tests_of(<part>... FOLDERS <folder of tests/>...). A folder that several parts are built of stands behind all of
# them. One that stands nowhere stops the configure (cmake/programs/test-programs.cmake).
scfa_tests_of(game server headless FOLDERS containers core lua memory platform reflection registry resource startup zip)
# A program without a source in tests/ stands there by its own name.
scfa_tests_of(server headless FOLDERS scfa_math_dump ai collision_allocator entity math_dump math_types sim sim_math x87_soft)
scfa_tests_of(game server FOLDERS net netcore netlink)
scfa_tests_of(server FOLDERS remote server)
scfa_tests_of(headless FOLDERS replay replay_sets)
scfa_tests_of(game FOLDERS ao app audio console diagnostics dxgi effect_scan environment featab font gal image_codec
  lighting lights linux macos mesh movie online particles postprocess prefs profiling render render_math renderscale
  scripted_decal shadow shell speed terrain touch tread_rotation ui view vulkan water)
scfa_tests_of(editor FOLDERS editor)
scfa_tests_of(tools FOLDERS launch netmodel plan release setup)
# Tests that ctest runs and that are scripts, by the name of the test.
# One that no part has stops the configure too.
scfa_tests_of(server headless NAMES x87_codegen_shape x87_codegen_shape_thinlto x87_compile_commands x87_fast x87_files x87_includes
  x87_layers x87_soft x87_thinlto x87_visible x87_workflow)
scfa_tests_of(tools NAMES bring_tools build_benchmark_suite build_info cache_entries clean_cache compiler_cache
  compiler_option configured data_folder engine_archive faf_client_linux input_capture_never_waits kept_edits launch_parts
  launch_raise_tools link_optimization lost_files macos_launcher names_of_tool_folders own_objects_closed_file_stops_the_link
  own_objects_commands_record own_objects_reads_only_what_changed own_objects_wrong_evidence_is_refused parts_of_programs
  passed_tests plan plan_paths profile record record_resource_compile red_job release_files release_notes replays_tool
  sanitizers_start setup system_link_inputs tool_report tool_updates whole_engine_closed_file_stops_the_link
  whole_engine_commands_record whole_engine_reads_only_what_changed whole_engine_wrong_evidence_is_refused
  with_pull_requests_clean with_pull_requests_ended_files with_pull_requests_ended_notes with_pull_requests_ended_person
  with_pull_requests_folder with_pull_requests_guide with_pull_requests_lines with_pull_requests_refused)
# They look at the build that a part is tested with.
scfa_tests_of(game server headless editor tools NAMES commit_reach made_files plan_is_good test_watch test_ends
  windows_crt_dll_families windows_crt_inventory_rows windows_crt_program_coverage)
scfa_tests_of(headless tools NAMES headless_sanitizer_import)
