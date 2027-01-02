include_guard()
# The labels of a pull request.
function(scfa_run_check_recipe)
scfa_check_only_on_github("it sets the labels of the pull request, and no change can fail it")
endfunction()
