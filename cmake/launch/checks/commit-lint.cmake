include_guard()
# The titles of the commits.
function(scfa_run_check_recipe)
scfa_check_run(node .github/scripts/commit-lint.js --range "${SCFA_CHANGE_BASE}..HEAD")
endfunction()
