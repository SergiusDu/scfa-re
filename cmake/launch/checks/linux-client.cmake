# The Linux client, the tests of the engine, and the versions of glibc that the client needs, as Linux players get them.
scfa_check_setup("apt-get install" "toolchain.sh --client")
scfa_check_job(build-and-test)
scfa_check_needs(SYSTEM linux TOOLCHAIN)
# A change that takes check-files.yml away does not start it. This job starts for that change, and this refuses it.
scfa_check_run(cmake -P cmake/launch/check-files.cmake)
scfa_check_configure(linux-clang-x64-release-plain -DSCFA_POSIX_CLIENT=ON)
# All programs, as the compiled code that this job stores serves the job `rules` of check-files too.
scfa_check_build(linux-clang-x64-release-plain --target scfa_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error
  --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -L "^Engine$") # no limit, see testPresets in CMakePresets.json
scfa_check_command(check --plan --graph "linux-x64=${SCFA_CHECK_BUILD}")
scfa_check_job(released-client)
scfa_check_needs(SYSTEM linux TOOLCHAIN)
scfa_check_configure(linux-clang-x64-release -DSCFA_POSIX_CLIENT=ON)
scfa_check_build(linux-clang-x64-release --target scfa_client)
# The oldest glibc that players have is the row LINUX oldest-glibc of cmake/settings/tools.cmake.
scfa_check_run(python3 tools/release/linux/elf_glibc_versions.py --report "${SCFA_CHECK_BUILD}/scfa_client")
scfa_check_only_on_github("here the checkout can have new files of your own" "git ls-files -o")
