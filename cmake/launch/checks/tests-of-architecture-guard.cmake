include_guard()
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Whether the program that holds modules to their architecture still finds each fault, and builds on each system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_run_check_recipe)
scfa_check_job(tests)
scfa_check_run(cmake -P tests/architecture-guard/run-tests.cmake)
scfa_check_job(modules)
scfa_check_run(cmake -P tools/architecture-guard/check-declared-architecture.cmake)
endfunction()
