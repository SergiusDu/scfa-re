# The simulation's arithmetic built for Android. Its programs run on a Linux with the same processor.
scfa_check_setup("install -d" "chmod +x") # Android's folder for temporary files; an artifact keeps no right to run
scfa_check_job(build-arm64)
scfa_check_needs(ANDROID)
scfa_check_configure(android-arm64-release -DSCFA_ANDROID_STATIC_EXECUTABLES=ON)
# The preset names the targets. headless also has its machine code checked for ARM64: cmake/engine/gates/check-x87-shape.cmake,
# cmake/engine/gates/check-nan-sign.cmake.
scfa_check_build(android-arm64-release)
# Fails when the profile, which was recorded on macOS, fits too few functions here: docs/reference/SWITCHES.md, "Your own
# profile".
scfa_check_run(cmake "-DBUILD=${SCFA_CHECK_BUILD}" -P cmake/options/pgo-share.cmake)
scfa_check_job(test-arm64)
scfa_check_needs(SYSTEM linux MACHINE arm64)
scfa_check_built_by(build-arm64)
scfa_check_run("${SCFA_CHECK_BUILD}/scfa-linux-toolchain-check")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_sim_math_tests" "${SCFA_ROOT}/tests/sim_math/golden.txt")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_soft_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_fast_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_visible_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_thinlto_tests")
# The job stream's atomics on a weakly ordered CPU: every job runs once, many rounds over.
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_jobstream_tests" --gtest_repeat=20)
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_nan_sign_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_path_reached_nodes_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_task_stage_tests")
# The others read the game's Lua files, which are not on GitHub.
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_lua_tests" --gtest_fail_if_no_test_selected "--gtest_filter=*LuaNanSign*")
scfa_check_job(build-x64)
scfa_check_only_asked("builds for x64 after a merge, not for a pull request")
scfa_check_needs(ANDROID SYSTEM linux MACHINE x64)
scfa_check_configure(android-x64-release -DSCFA_ANDROID_STATIC_EXECUTABLES=ON)
scfa_check_build(android-x64-release)
scfa_check_run("${SCFA_CHECK_BUILD}/scfa-linux-toolchain-check")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_sim_math_tests" "${SCFA_ROOT}/tests/sim_math/golden.txt")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_soft_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_fast_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_visible_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_x87_thinlto_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_jobstream_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_nan_sign_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_path_reached_nodes_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_task_stage_tests")
scfa_check_run("${SCFA_CHECK_BUILD}/scfa_lua_tests")
