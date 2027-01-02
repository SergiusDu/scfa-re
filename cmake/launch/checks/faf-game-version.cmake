include_guard()
# FAF's game version against FAF's own, which needs a network.
function(scfa_run_check_recipe)
scfa_check_job(faf-game-version)
scfa_check_needs(TOOLCHAIN)
scfa_check_run(cmake -P cmake/engine/gates/check-sources.cmake faf-game)
endfunction()
