include_guard()
# The licence line at the top of each C and C++ file.
function(scfa_run_check_recipe)
scfa_check_job(license-header)
scfa_check_needs(TOOLCHAIN)
scfa_check_run(cmake -P cmake/engine/gates/check-sources.cmake license-line)
endfunction()
