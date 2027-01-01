include_guard()
# A change of what guards the project waits for a maintainer.
function(scfa_run_check_recipe)
scfa_check_only_on_github("a maintainer answers it with a label, and it judges the pull request, not the code")
endfunction()
