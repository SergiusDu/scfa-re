include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Refreshes data/fa-lua from FAForever/fa for the nightly release, and says in its summary what differs from the commit's.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_job(fa-lua)
scfa_check_needs(SYSTEM linux PROGRAMS git)
scfa_check_run(cmake "-DFA=${SCFA_ROOT}/${SCFA_CHECK_FOLDER}/fa" -P tools/fa-lua/refresh-nightly.cmake)
endfunction()
