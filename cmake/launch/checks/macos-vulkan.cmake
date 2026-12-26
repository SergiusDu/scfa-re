# The engine and SDL load the same Vulkan library on a Mac, and what the engine asks of macOS itself is answered right.
scfa_check_job(library)
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_configure(macos-arm64-dev)
scfa_check_build(macos-arm64-dev --target scfa_vulkan_library_tests scfa_mac_quit_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^vulkan_library")
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^mac_quit")
# The released form, optimized across files, which else only the nightly release builds: there alone the linker drops an
# operator new or delete of the engine that C++'s library calls. cmake/engine/memory-functions.cmake looks at the link.
scfa_check_job(released)
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_configure(macos-clang-arm64-release)
scfa_check_build(macos-clang-arm64-release --target scfa_library_memory_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^library_memory$")
