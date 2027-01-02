include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Git's opt-in clean filter puts flat check recipes in their callable form during a merge.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/check-recipe.cmake")

scfa_run(WHY "reads the recipe Git is normalizing" COMMAND "${CMAKE_COMMAND}" -E cat -- - OUTPUT_VARIABLE source)
scfa_wrap_flat_check_recipe(recipe "${source}")
scfa_run(WHY "gives Git the canonical recipe" COMMAND "${CMAKE_COMMAND}" -E echo_append "${recipe}")
