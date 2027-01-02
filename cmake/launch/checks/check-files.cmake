include_guard()
# Each workflow of a pull request has its file here, and the guards of that rule work.
function(scfa_run_check_recipe)
scfa_check_job(files)
# The rules of the build, before anything is built: docs/development/build/CHECKS.md. Their program is made here first.
scfa_check_run(cmake -P cmake/launch/check-rules.cmake)
# The rows of the options against those that the pull request starts from, and the pages that are made from them.
scfa_check_run(cmake -P cmake/launch/check-option-rows.cmake)
scfa_check_run(cmake -DCHECK=ON -P cmake/options/pages.cmake)
scfa_check_run(cmake -P cmake/launch/check-files.cmake)
# The real files with a mistake for each file, command and need, in memory: every one has to be found.
scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)
# The commit before a run by hand is asked of GitHub. On a computer Git knows it.
scfa_check_setup("gh api")
# Each place where a platform could change a result has its mark, and docs/platforms the tables of the marks.
scfa_check_run(python3 tools/docs/platforms.py check)
# Changes that weaken a check, and ordinary ones: pr-guards.yml has to decide each rightly.
scfa_check_run(node .github/scripts/pr-guards.js)
# Comments that spread malware, and ordinary ones: scam-comments.yml has to tell them apart.
scfa_check_run(node .github/scripts/scam-comments.js)
# The form for FAF Develop reports: each answer that gives a label.
scfa_check_run(node .github/scripts/label-faf-playtest-report.js)
scfa_check_run(node .github/scripts/shipped-form.js)
scfa_check_job(rules)
# Each test that needs no engine, the rules of tests/launch among them: red within minutes, while the Linux client still
# builds. That one runs the others, those with the label Engine. On another system all are part of `test`. There is no
# limit of time, see testPresets in CMakePresets.json.
scfa_check_setup("apt-get install" "toolchain.sh --client")
scfa_check_needs(SYSTEM linux TOOLCHAIN)
scfa_check_configure(linux-x64-dev)
scfa_check_build(linux-x64-dev --target scfa_quick_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -LE "^Engine$")
endfunction()
