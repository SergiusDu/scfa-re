include_guard()
# The tests of tools/simspeed.
function(scfa_run_check_recipe)
scfa_check_run(python3 -m unittest discover -s tools/simspeed -p test_*.py -v)
endfunction()
