include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The tests of the graphics layer on Windows, for both kinds of processor, with the shader compiler that players get.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_job(graphics)
scfa_check_needs(SYSTEM windows)
scfa_check_configure(windows-x64-dev)
scfa_check_build(windows-x64-dev --target scfa_gal_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^gal$")
scfa_check_configure(clang-x86-release)
scfa_check_build(clang-x86-release --target scfa_gal_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R "^gal$")
endfunction()
