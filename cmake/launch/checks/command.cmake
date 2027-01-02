include_guard()
# `scfa` as a person types it, on macOS, Linux and Windows.
function(scfa_run_check_recipe)
scfa_check_setup("brew install fish" "apt-get install -y fish zsh")
scfa_check_job(typed)
scfa_check_run_on_github("it changes the user's PATH, so it needs a computer of its own"
  cmake -P tests/launch/on-each-system.cmake)
# `scfa ... with <pull requests>` moves and deletes folders with the system's own git: on small repositories, 3 MB for
# each of eight parts.
scfa_check_run(cmake -DWORK=build/with-test -P tests/launch/with.cmake)
endfunction()
