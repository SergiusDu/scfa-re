include_guard()
# The linters and formatters of the scripts and workflows that changed.
function(scfa_run_check_recipe)
scfa_check_setup("scfa check --kinds" "git update-ref" "git fetch")
scfa_check_lint()
endfunction()
