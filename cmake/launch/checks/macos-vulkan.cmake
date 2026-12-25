# The engine and SDL load the same Vulkan library on a Mac.
scfa_check_job(library)
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_configure(macos-arm64-test)
scfa_check_build(macos-arm64-test --target scfa_vulkan_library_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^vulkan_library")
# The released form, optimized across files, which else only the nightly release builds: there alone the linker drops an
# operator new or delete of the engine that C++'s library calls. cmake/engine/memory-functions.cmake looks at the link.
scfa_check_job(released)
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_configure(macos-clang-arm64-release)
scfa_check_build(macos-clang-arm64-release --target scfa_library_memory_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^library_memory$")
