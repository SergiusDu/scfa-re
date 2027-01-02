# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Which tools have a newer release or a known hole. The answers lie in tmp/tool-updates; the last report,
# before.md there, gives the rows whose source is silent today.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include_guard()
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
