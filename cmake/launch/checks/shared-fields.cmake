include_guard()
# Who writes the simulation's shared fields.
function(scfa_run_check_recipe)
scfa_check_job(shared-fields)
scfa_check_needs(TOOLCHAIN)
scfa_check_run(cmake -P cmake/engine/gates/check-sources.cmake shared-fields)
scfa_check_run(cmake -P cmake/engine/gates/check-sources.cmake nothrow-new)
endfunction()
