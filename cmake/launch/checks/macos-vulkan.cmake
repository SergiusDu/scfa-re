include_guard()
# The engine and SDL load the same Vulkan library on a Mac, what the engine asks of macOS itself is answered right, and
# the simulation's arithmetic, order and bytes are those of the other systems.
function(scfa_run_check_recipe)
scfa_check_job(library)
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_run(cmake -P cmake/launch/build-replays-program.cmake)
scfa_check_run(build/replays-tool/scfa_replays prewarm buckets
  --corpus tools/parity-data/corpus/3841.tsv.gz)
scfa_check_configure(macos-arm64-dev)
scfa_check_build(macos-arm64-dev --target scfa_vulkan_library_tests scfa_mac_quit_tests scfa_test_end_tests
  scfa_sim_math_tests scfa_math_types_tests scfa_x87_soft_tests scfa_x87_fast_tests scfa_x87_visible_tests
  scfa_x87_thinlto_tests scfa_nan_sign_tests scfa_sim_block_lane_tests scfa_jobstream_tests scfa_collector_pool_tests
  scfa_container_tests scfa_win32_shim_tests scfa_core_tests scfa_lua_tests scfa_online_tests scfa_netlink_tests
  scfa-linux-toolchain-check scfa_launch_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^vulkan_library")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^mac_quit")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^test_end$")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R
  "^sim_math$|^math_types$|^x87_soft$|^x87_fast$|^x87_visible$|^x87_thinlto$|^nan_sign$|^sim_block_lane$|^jobstream$|^collector_pool$|^containers$|^win32_shim_handles$|^core$|^lua$|^online_|^netlink|^linux_toolchain$")
# As on Linux and Windows: the check on the files behind each compiled object reads what this compiler and linker write.
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" -L "^Launch$")
# The released form, optimized across files, which else only the nightly release builds: there alone the linker drops an
# operator new or delete of the engine that C++'s library calls. cmake/engine/memory-functions.cmake looks at the link.
scfa_check_job(released)
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_configure(macos-clang-arm64-release)
scfa_check_build(macos-clang-arm64-release --target scfa_library_memory_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^library_memory$")
endfunction()
