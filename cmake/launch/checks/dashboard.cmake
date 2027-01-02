include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The dashboard's build checks the TypeScript types, then builds all three pages with Vite.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_job(build)
scfa_check_needs(PROGRAMS npm)
scfa_check_step(npm --prefix tools/dashboard ci --ignore-scripts --no-audit --no-fund)
scfa_check_run(npm --prefix tools/dashboard run build)
endfunction()
