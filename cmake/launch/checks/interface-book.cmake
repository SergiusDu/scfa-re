include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The interface book draws each of its screens and parts for every faction, without a browser.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_run(node tools/interface-book/check.js)
endfunction()
