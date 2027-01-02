include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The scripts of the workflows, by their types. GitHub loads them as they are, before anything is built, so they stay
# JavaScript: the compiler of TypeScript reads their types from the comments,
# https://www.typescriptlang.org/docs/handbook/jsdoc-supported-types.html
# Which program looks at which file, and what it needs:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md
function(scfa_define_javascript_lint)
  scfa_lint_files(".github/**.js" ".github/scripts/*.d.ts")
  # One script uses functions of another, so a change of one asks for all of them.
  scfa_lint_settings(.github/scripts/types.d.ts .github/scripts/pr-labels.js .github/scripts/pr-sim-impact.js)
  scfa_lint_archive(typescript)
  scfa_lint_check(typescript
    FINDING "^([^(]+)[(]([0-9]+),[0-9]+[)]: (.*)$"
    COMMAND <typescript>/package/lib/tsc --noEmit --allowJs --checkJs --strict --module nodenext --lib es2024
      --pretty false .github/scripts/types.d.ts)
endfunction()
