include_guard()
# The changed C++ lines, and the platform tests (#if) that the change adds, committed or not.
function(scfa_run_check_recipe)
scfa_check_command(format --check FOR "git clang-format")
scfa_check_job(platform-macros)
scfa_check_needs(TOOLCHAIN)
scfa_check_change_bounds(base head)
scfa_check_run(cmake -P cmake/engine/gates/check-sources.cmake platform-macros "${base}" "${head}")
endfunction()
