include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Compares both modes against a disposable Git checkout.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")

function(_run mode out stats)
  scfa_ask(verdict WHY "judges the proof checkout in ${mode} mode" ENDS 0 1
    COMMAND git ls-files -z --cached --others --exclude-standard
    COMMAND "${PROGRAM}" "${mode}" "${WORK}" --jobs=1 ${ARGN}
    WORKING_DIRECTORY "${WORK}" ERROR_VARIABLE count)
  if(NOT verdict_ENDS STREQUAL "0;1")
    scfa_fault(files-judged FOUND "The Git inventory and the expected planted faults must both be seen: ${verdict_ENDS}\n${verdict}"
      NEEDED "the inventory and the expected planted faults" NEXT "Read both program verdicts")
  endif()
  set(${out} "${verdict}" PARENT_SCOPE)
  set(${stats} "${count}" PARENT_SCOPE)
endfunction()

function(_prove name reads judged)
  _run(changed changed count "--store=${WORK}/.git/facts")
  _run(all all ignored)
  if(NOT changed STREQUAL all)
    scfa_fault(files-judged FOUND "${name}: the verdicts differ\nCHANGED\n${changed}\nALL\n${all}"
      NEEDED "equal verdicts in both modes" NEXT "Check which source facts were reused")
  endif()
  if(NOT reads STREQUAL "")
    string(FIND "${count}" "Files read ${reads};" actual)
    if(actual LESS 0)
      scfa_fault(files-judged FOUND "${name}: expected ${reads} reads; got ${count}"
        NEEDED "the expected count of source reads" NEXT "Check which source states changed")
    endif()
  endif()
  if(NOT judged STREQUAL "")
    string(FIND "${count}" "files judged by file rules ${judged}\n" actual)
    if(actual LESS 0)
      scfa_fault(files-judged FOUND "${name}: expected ${judged} files judged; got ${count}"
        NEEDED "the expected count of file-rule evaluations" NEXT "Check the cached findings")
    endif()
  endif()
  if(NOT WORKER)
    message(STATUS "equal verdicts: ${name}")
  endif()
endfunction()

function(_cases)
  file(MAKE_DIRECTORY "${WORK}/cmake/base" "${WORK}/cmake/settings" "${WORK}/tests/launch")
  if(WORKFLOW)
    file(MAKE_DIRECTORY "${WORK}/.github/workflows")
    set(prefix ".github/workflows/")
    set(suffix ".yml")
    set(clean "name: Fixture\non: workflow_dispatch\njobs: {windows: {if: true}}\n")
    set(breach [=[name: Fixture
on: workflow_dispatch
jobs:
  windows:
    if: "(github.event_name == 'workflow_dispatch' || always()) && false"
    steps:
      - if: inputs.read_logs == true
        run: Get-ChildItem tmp/logs/*.log
]=])
    set(rule workflow-log-guard)
  else()
    set(prefix "tests/launch/")
    set(suffix ".cpp")
    set(clean "// Fixture\n")
    set(breach "#include <regex>\n")
    set(rule check-regex)
  endif()
  set(proof "${prefix}Proof${suffix}")
  set(new "${prefix}New${suffix}")
  set(renamed "${prefix}Renamed${suffix}")
  scfa_run(WHY "makes the proof checkout" COMMAND git init -q WORKING_DIRECTORY "${WORK}")
  scfa_write("${WORK}/cmake/settings/rules.cmake" CONTENT "scfa_rule(${rule} BORDER all HOME text PAGE \"CHECKS.md\" REASON \"proof\")
scfa_rule(include-capitals BORDER all HOME text PAGE \"CHECKS.md\" REASON \"proof\")
scfa_rule(shared-input-includes BORDER all HOME text PAGE \"CHECKS.md\" REASON \"proof\")"
    WHY "plants a known input in the proof checkout")
  scfa_write("${WORK}/cmake/settings/owners.cmake" CONTENT [[scfa_layer(settings)
scfa_layer(base)
]] WHY "gives the proof checkout layers")
  scfa_write("${WORK}/cmake/settings/marks.cmake" CONTENT [[scfa_marks(scfa_notice GIVEN WHY)]] WHY "plants a known input in the proof checkout")
  scfa_write("${WORK}/cmake/settings/exceptions.cmake" CONTENT "# None\n" WHY "plants a known input in the proof checkout")
  scfa_write("${WORK}/cmake/base/entry.cmake" CONTENT "set(proof ON)\n" WHY "plants a known input in the proof checkout")
  scfa_write("${WORK}/${proof}" CONTENT "${clean}" WHY "plants a known input in the proof checkout")
  scfa_run(WHY "adds the original files to the proof inventory" COMMAND git add . WORKING_DIRECTORY "${WORK}")
  _prove(cold 6 "")
  _prove(warm 0 0)

  scfa_write("${WORK}/${new}" CONTENT "${breach}" WHY "plants a known input in the proof checkout")
  _prove(new 1 1)
  scfa_run(WHY "plants a deletion that is still in the index" COMMAND git add "${new}" WORKING_DIRECTORY "${WORK}")
  file(RENAME "${WORK}/${new}" "${WORK}/.git/deleted")
  _prove(deleted 0 0)

  file(RENAME "${WORK}/${proof}" "${WORK}/${renamed}")
  _prove(renamed 1 1)
  scfa_run(WHY "puts the renamed source in the index" COMMAND git add "${renamed}" WORKING_DIRECTORY "${WORK}")
  scfa_run(WHY "marks the source that Git is allowed to assume unchanged"
    COMMAND git update-index --assume-unchanged "${renamed}" WORKING_DIRECTORY "${WORK}")
  scfa_write("${WORK}/${renamed}" CONTENT "${breach}" WHY "plants a known input in the proof checkout")
  _prove(changed 1 1)

  # A source that only include-capitals reads: its includes are kept, and no file rule judges it.
  set(source "${WORK}/src/engine/Planted.cpp")
  scfa_write("${source}" CONTENT "#include <Windows.h>\n" WHY "plants a header of Windows with a capital letter")
  _prove("capital header" 1 0)
  _run(changed verdict count "--store=${WORK}/.git/facts")
  string(FIND "${verdict}" "src/engine/Planted.cpp:1: include-capitals: it includes <Windows.h>" capital)
  if(capital LESS 0)
    scfa_fault(files-judged FOUND "The planted capital letter is not refused"
      NEEDED "the fault of include-capitals" NEXT "Check which sources the rule reads")
  endif()
  _prove("capital header kept" 0 0)
  scfa_write("${source}" CONTENT "#include <windows.h>\n" WHY "cures the letters of the header")
  _prove("cured header" 1 0)
  _run(changed verdict count "--store=${WORK}/.git/facts")
  if(verdict MATCHES "include-capitals")
    scfa_fault(files-judged FOUND "The cured header is refused"
      NEEDED "a verdict without include-capitals" NEXT "Check how the kept includes are replaced")
  endif()
  file(RENAME "${source}" "${WORK}/.git/cured")
  _prove("deleted source" 0 0)

  # The same reading gives what a file of the input module takes from outside: it is kept beside the includes.
  set(source "${WORK}/src/input/Planted.cpp")
  scfa_write("${source}" CONTENT "#include \"engine/Window.h\"\n" WHY "plants a header of the engine in the input module")
  _prove("engine header in the input module" 1 0)
  _prove("engine header in the input module kept" 0 0)
  _run(changed verdict count "--store=${WORK}/.git/facts")
  string(FIND "${verdict}" "src/input/Planted.cpp:1: shared-input-includes: the shared input core includes engine/Window.h" engine)
  if(engine LESS 0)
    scfa_fault(files-judged FOUND "The planted engine header is not refused\n${verdict}"
      NEEDED "the fault of shared-input-includes" NEXT "Check which uses of a source are kept")
  endif()
  scfa_write("${source}" CONTENT "#include <vector>\n" WHY "takes the header of the engine out again")
  _prove("input module without the engine" 1 0)
  _run(changed verdict count "--store=${WORK}/.git/facts")
  if(verdict MATCHES "shared-input-includes: the shared")
    scfa_fault(files-judged FOUND "The cured input module is refused"
      NEEDED "a verdict without shared-input-includes" NEXT "Check how the kept uses are replaced")
  endif()
  file(RENAME "${source}" "${WORK}/.git/input")
  _prove("deleted file of the input module" 0 0)

  if(WORKFLOW)
    # Force the TreeRule to run again with the unchanged workflow loaded from the store.
    scfa_write("${WORK}/cmake/base/entry.cmake" CONTENT "set(proof OFF)\n" WHY "keeps the workflow in the saved generation")
    _prove("condition tree restored from store" 1 1)
    _run(all verdict ignored)
    string(FIND "${verdict}" "workflow-fork-guide: `Fixture` is missing in the list" condition_fault)
    if(condition_fault LESS 0)
      scfa_fault(files-judged FOUND "The expected workflow-fork-guide fault is absent"
        NEEDED "the fault for the omitted workflow" NEXT "Check the restored expression and its operands")
    endif()
  endif()
  file(READ "${WORK}/cmake/settings/rules.cmake" rows)
  scfa_write("${WORK}/cmake/settings/rules.cmake" CONTENT
    "${rows}\nscfa_rule(file-owner BORDER all HOME text PAGE \"CHECKS.md\" REASON \"a changed rule\")\n"
    WHY "changes the rule catalog")
  _prove(rule 1 "")
  scfa_write("${WORK}/cmake/settings/exceptions.cmake" CONTENT "scfa_exception(${rule} FILE ${renamed} BECAUSE \"planted row\")\n" WHY "plants a known input in the proof checkout")
  _prove(row 1 "")

  set(PROGRAM "${OTHER_PROGRAM}")
  _prove(program 6 "")

  set(store "${WORK}/.git/facts")
  file(STRINGS "${store}" version LIMIT_COUNT 1)
  scfa_write("${store}" CONTENT "${version}\npartial content" WHY "truncates the store while keeping its current version")
  _prove(broken 6 "")
  scfa_write("${store}" CONTENT "scfa-project-rules-generation-0\n" WHY "plants a known input in the proof checkout")
  _prove(version 6 "")

  file(RENAME "${store}" "${WORK}/.git/old-facts")
  set(worker "${CMAKE_COMMAND}" "-DWORK=${WORK}" "-DPROGRAM=${PROGRAM}" -DWORKER=ON -P "${CMAKE_CURRENT_LIST_DIR}/findings-kept-between-checks.cmake")
  scfa_run(WHY "both workers start with the same missing store" COMMAND ${worker} COMMAND ${worker})
  _prove(concurrent 0 0)

  file(SHA256 "${store}" before)
  scfa_write("${WORK}/.git/partial-names" CONTENT "cmake/settings/rules.cmake" WHY "plants a known input in the proof checkout")
  scfa_ask(stopped WHY "starts a check with an interrupted inventory stream" ENDS 2
    COMMAND "${PROGRAM}" changed "${WORK}" "--store=${store}" INPUT_FILE "${WORK}/.git/partial-names")
  file(SHA256 "${store}" after)
  if(NOT before STREQUAL after)
    scfa_fault(files-judged FOUND "An interrupted check replaced the last complete generation"
      NEEDED "the last complete generation after interruption" NEXT "Check when the store is published")
  endif()
  file(MAKE_DIRECTORY "${WORK}/.git/.rules-interrupted")
  scfa_write("${WORK}/.git/.rules-interrupted/generation" CONTENT "scfa-project-rules-generation-2\nincomplete" WHY "plants a known input in the proof checkout")
  _prove(interrupted 0 0)
endfunction()

if(WORKER)
  _prove(worker "" "")
else()
  _cases()
endif()
