include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Fetches the stock effects that the tests on the code people download need, into the job's own folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_job(effects)
scfa_check_run(cmake "-DFOLDER=${SCFA_ROOT}/${SCFA_CHECK_FOLDER}/effects" -P cmake/assets/faf-effects-for-tests.cmake)
endfunction()
