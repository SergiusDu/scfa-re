include_guard()
# Which tools have a newer release or a known hole. The answers lie in tmp/tool-updates; the last report,
# before.md there, gives the rows whose source is silent today.
function(scfa_run_check_recipe)
scfa_check_job(advisories)
scfa_check_only_asked("it looks every day by itself")
scfa_check_run(cmake -DBEFORE=tmp/tool-updates/before.md -DREPORT=tmp/tool-updates/advisories.md
  -DNOTES=tmp/tool-updates/notes.md -P cmake/base/tools/advisories.cmake)
scfa_check_job(releases)
scfa_check_only_asked("it looks every day by itself")
scfa_check_run(cmake -DBEFORE=tmp/tool-updates/before.md -DREPORT=tmp/tool-updates/releases.md
  -DRAISES=tmp/tool-updates/raises.txt -P cmake/base/tools/updates.cmake)
endfunction()
