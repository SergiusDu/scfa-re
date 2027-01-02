include_guard()
# The commands themselves on a real Windows, and their tests there.
function(scfa_run_check_recipe)
scfa_check_job(commands)
scfa_check_needs(SYSTEM windows)
scfa_check_run_on_github("it changes the user's PATH and starts and ends programs, so it needs a computer of its own"
  cmake -P tests/launch/on-windows.cmake)
scfa_check_configure(windows-x64-dev)
scfa_check_build(windows-x64-dev --target scfa_launch_tests scfa_plan_tests scfa_keyframe_file_tests
  scfa_test_watch_tests scfa_test_end_tests scfa_keyboard_read_tests scfa_speed_tests scfa_nan_sign_tests
  scfa_draw_thread_tests scfa_map_picture_tests
  scfa_startup_tests scfa_initializers_in_link_order_tests
  scfa_lua_tests scfa_call_that_may_fault_tests scfa_reflection_tests scfa_windows_crt_byte_probe)
# By their label, so that a new test of the commands runs here without a line of its own.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" -L "^Launch$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^keyframe_file$")
# `test` starts ctest through this program, which has code of its own for each system.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^test_watch$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^test_end$")
# It presses real keys only in the workflow, which says SCFA_KEYS_NEEDED.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^keyboard_read$")
# Windows says only since 2022 what a program asked of it, so this computer reads the requests back.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^speed$")
# The texts of numbers, against Windows' own functions: the other systems are held to the same table.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^nan_sign$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^draw_thread$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^map_picture$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^startup$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^initializers_in_link_order$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^lua$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^call_that_may_fault$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^reflection$")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_windows_crt_byte_probe.exe")
# scfa_difffuzz compares our mathematics with the original game's. Nobody has the original here, so it is only built: a
# source it takes that was renamed or lost a function fails.
# Its link fails when an SSE register lives on over an x87 calculation: cmake/engine/gates/x87-registers.cmake.
scfa_check_configure(clang-x86-release)
scfa_check_build(clang-x86-release --target scfa_x87_block_tests scfa_nan_sign_tests scfa_difffuzz scfa_startup_tests
  scfa_draw_thread_tests scfa_map_picture_tests
  scfa_initializers_in_link_order_tests scfa_lua_tests scfa_call_that_may_fault_tests scfa_reflection_tests
  scfa_windows_crt_byte_probe)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^x87_block$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^nan_sign$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^draw_thread$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^map_picture$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^startup$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^initializers_in_link_order$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^lua$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^call_that_may_fault$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^reflection$")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_windows_crt_byte_probe.exe")
endfunction()
