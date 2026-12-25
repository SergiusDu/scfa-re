# The commands themselves on a real Windows, and their tests there.
scfa_check_job(commands)
scfa_check_needs(SYSTEM windows)
scfa_check_run_on_github("it changes the user's PATH and starts and ends programs, so it needs a computer of its own"
  cmake -P tests/launch/on-windows.cmake)
scfa_check_configure(windows-x64-test)
scfa_check_build(windows-x64-test --target scfa_launch_tests scfa_keyframe_file_tests scfa_test_watch_tests
  scfa_keyboard_read_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" -R "^launch_")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^keyframe_file$")
# `test` starts ctest through this program, which has code of its own for each system.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^test_watch$")
# It presses real keys only in the workflow, which says SCFA_KEYS_NEEDED.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^keyboard_read$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^compiler_cache$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^configured$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^clean_cache$")
# Its link fails when an SSE register lives on over an x87 calculation: cmake/engine/gates/x87-registers.cmake.
scfa_check_configure(clang-x86-release)
scfa_check_build(clang-x86-release --target scfa_x87_block_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^x87_block$")
