include_guard()
# What the planner says of the change, in shadow mode: it decides nothing yet.
function(scfa_run_check_recipe)
scfa_check_setup("git fetch" "apt-get install" "tools/linux/toolchain.sh" "gh api")
scfa_check_command(check --plan FOR "./scfa check --plan")
scfa_check_only_on_github("it names what happened to the jobs before it" "test \"$RESULT\" = success")
endfunction()
