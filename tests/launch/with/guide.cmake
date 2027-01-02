# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# A part of tests/launch/with.cmake: each line of docs/development/COMMANDS.md, "Pull requests that are not merged
# yet", runs, so that none grows old.
#
#   cmake -DWORK=<folder> -P tests/launch/with/guide.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/base/repositories.cmake")
begin_part(11/alice)
file(READ "${SOURCE}/docs/development/COMMANDS.md" guide)
string(REGEX REPLACE "^.*\n## Pull requests that are not merged yet\n" "" guide "${guide}")
string(REGEX REPLACE "\n## .*$" "" guide "${guide}")
string(REPLACE ";" "," guide "${guide}")
string(REGEX MATCHALL "[`\n]scfa [^`\n]* with [^`\n]*" lines "${guide}")
list(LENGTH lines count)
if(count LESS 11)
  wrong("only ${count} lines of docs/development/COMMANDS.md were found")
endif()
foreach(line IN LISTS lines)
  string(REGEX REPLACE "^.scfa " "" line "${line}")
  string(REPLACE " " ";" words "${line}")
  string(REGEX MATCH "^[a-z]+" command "${line}")
  string(REGEX MATCH " with ([0-9]+( [0-9]+)*)" _ "${line}")
  set(numbers "${CMAKE_MATCH_1}") # MATCHES below sets it anew
  scfa(${words})
  if(line MATCHES "--dry-run")
    expect("docs/development/COMMANDS.md: ${line}" 0 "#947" "They merge" "!INNER")
  else()
    expect("docs/development/COMMANDS.md: ${line}" 0 "with=${numbers}\n" "INNER [${command}]")
  endif()
endforeach()
end_part()
