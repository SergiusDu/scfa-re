include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Fetches the stock effects that the tests on the code people download need, into the job's own folder.
# The simulation's tests on the code that people download run in .github/workflows/shipped-tests.yml: with the recorded
# profile and with optimization across files.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_setup("apt-get install" "toolchain.sh --client")
scfa_check_job(effects)
scfa_check_run(cmake "-DFOLDER=${SCFA_ROOT}/${SCFA_CHECK_FOLDER}/effects" -P cmake/assets/faf-effects-for-tests.cmake)
scfa_check_only_on_github("its build takes an hour and more: scfa test shipped headless does it here" "test shipped")
endfunction()
