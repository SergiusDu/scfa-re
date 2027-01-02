include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Checks the frozen benchmark question's pair count, case selection and comparison declaration.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/question-in-a-commit.cmake")

if(BOUNDARY STREQUAL "invalid-letter")
  scfa_write_benchmark_question(message 4 "optimize=-DVALUE=[wrong]" "" "")
  return()
elseif(BOUNDARY STREQUAL "read")
  scfa_read_benchmark_question("benchmark\n\npairs=${COUNT}\nwords=--same" pairs option same builds differs)
  return()
elseif(BOUNDARY STREQUAL "write")
  scfa_write_benchmark_question(message "${COUNT}" "" ON "")
  return()
endif()

scfa_write_benchmark_question(message 4294967294 "" ON "")
scfa_read_benchmark_question("benchmark\n\n${message}" pairs option same builds differs)
if(NOT pairs STREQUAL "4294967294" OR NOT same)
  scfa_fault(benchmark-question FOUND "the largest even pair count came back as ${pairs}"
    NEEDED "the exact representable count and control mode" NEXT "Check the commit question writer and reader")
endif()

foreach(boundary IN ITEMS read write)
  foreach(count IN ITEMS 3 4294967296 100000000000000000000000000000000000)
    scfa_ask(reply WHY "a benchmark question must refuse a pair count it cannot schedule" ENDS 0 1
      COMMAND "${CMAKE_COMMAND}" "-DBOUNDARY=${boundary}" "-DCOUNT=${count}"
        -P "${CMAKE_CURRENT_LIST_DIR}/benchmark-question-pairs.cmake"
      ERROR_VARIABLE diagnostic)
    if(NOT reply_END EQUAL 1 OR NOT diagnostic MATCHES "positive even unsigned 32-bit count")
      scfa_fault(benchmark-question FOUND "the question ${boundary} gave ${reply_END} for ${count} pairs: ${diagnostic}"
        NEEDED "a refusal naming the pair count" NEXT "Check the commit question's pair validation")
    endif()
  endforeach()
endforeach()

set(benchmark_subject build)
set(benchmark_form release)
set(benchmark_cases source,uncached)
scfa_write_benchmark_question(message 4 "" "" "toolchain;dependencies:dxsdk" alpha beta)
unset(benchmark_subject)
unset(benchmark_form)
unset(benchmark_cases)
scfa_read_benchmark_question("benchmark\n\n${message}" pairs option same revisions differs)
if(NOT pairs STREQUAL "4" OR NOT revisions STREQUAL "alpha;beta" OR NOT benchmark_subject STREQUAL "build"
    OR NOT benchmark_form STREQUAL "release" OR NOT benchmark_cases STREQUAL "source,uncached" OR NOT differs STREQUAL "toolchain;dependencies:dxsdk")
  scfa_fault(benchmark-question FOUND "the commit lost fields from the build question"
    NEEDED "the original subject, form, revisions, cases and declared kinds" NEXT "Check the carrier writer and reader")
endif()
scfa_ask(invalid WHY "an unreadable question must be refused before it can become a commit" ENDS 0 1
  COMMAND "${CMAKE_COMMAND}" -DBOUNDARY=invalid-letter -P "${CMAKE_CURRENT_LIST_DIR}/benchmark-question-pairs.cmake"
  ERROR_VARIABLE diagnostic)
if(NOT invalid_END EQUAL 1 OR NOT diagnostic MATCHES "cannot be read back from a commit")
  scfa_fault(benchmark-question FOUND "the writer accepted a letter the reader refuses: ${diagnostic}"
    NEEDED "a refusal before the commit is made" NEXT "Check the carrier field validation")
endif()
message(STATUS "Build benchmark question verified")
