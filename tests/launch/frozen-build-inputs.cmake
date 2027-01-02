include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Exercises the frozen-input admission of the benchmark with immutable Git fixtures.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#modes-what-may-differ-and-what-the-answer-may-claim
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/compare-frozen-build-inputs.cmake")

function(_scfa_expect_frozen_refusal reason)
  set(errors "")
  scfa_ask(refused WHY "a planted frozen difference must have a named refusal" ENDS 1
    COMMAND ${ARGN} ERROR_VARIABLE errors)
  if(NOT errors MATCHES "${reason}")
    scfa_fault(benchmark-frozen-difference FOUND "${errors}" NEEDED "a refusal naming ${reason}"
      NEXT "Check the frozen-input classification and admission")
  endif()
endfunction()

set(scratch "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}")
if(NOT IS_DIRECTORY "${scratch}" OR NOT DEFINED REPORT OR NOT EXISTS "${REPORT}")
  scfa_fault(benchmark-fixture-inputs FOUND "the report executable or scratch directory is missing"
    NEEDED "a benchmark reporter and an existing RAM-backed directory"
    NEXT "Supply REPORT and SCFA_BENCHMARK_TEST_SCRATCH")
endif()
string(RANDOM LENGTH 10 suffix)
set(work "${scratch}/own-build-source-${suffix}")
set(repo "${work}/objects.git")
set(import "${work}/revisions.fast-import")
scfa_made("${work}")
scfa_write("${import}" CONTENT [=[
commit refs/heads/baseline
mark :1
committer Fixture <fixture@example.invalid> 1 +0000
data <<MESSAGE
Baseline
MESSAGE
M 100644 inline src/unit.cpp
data <<FILE
int x = 1;
FILE
M 100644 inline cmake/settings/tools.cmake
data <<FILE
scfa_tool(WINDOWS llvm RELEASE 1)
scfa_library(ffmpeg RELEASE 1)
FILE
M 100644 inline cmake/deps/ffmpeg/generated/all/ffmpeg-sources.cmake
data <<FILE
set(SCFA_FFMPEG_COMPILE /clang:-O3)
FILE

commit refs/heads/build-only
committer Fixture <fixture@example.invalid> 2 +0000
data <<MESSAGE
An altered build with the same sources
MESSAGE
from :1
M 100644 inline docs/guide.md
data <<FILE
Only the guide changed.
FILE

commit refs/heads/source-change
committer Fixture <fixture@example.invalid> 3 +0000
data <<MESSAGE
One source byte changed
MESSAGE
from :1
M 100644 inline src/unit.cpp
data <<FILE
int x = 2;
FILE

commit refs/heads/compiler
committer Fixture <fixture@example.invalid> 4 +0000
data <<MESSAGE
Compiler pin
MESSAGE
from :1
M 100644 inline cmake/settings/tools.cmake
data <<FILE
scfa_tool(WINDOWS llvm RELEASE 2)
scfa_library(ffmpeg RELEASE 1)
FILE

commit refs/heads/dependency
committer Fixture <fixture@example.invalid> 5 +0000
data <<MESSAGE
Dependency pin
MESSAGE
from :1
M 100644 inline cmake/settings/tools.cmake
data <<FILE
scfa_tool(WINDOWS llvm RELEASE 1)
scfa_library(ffmpeg RELEASE 2)
FILE

commit refs/heads/ffmpeg-optimization
committer Fixture <fixture@example.invalid> 6 +0000
data <<MESSAGE
Unequal optimization inside a dependency
MESSAGE
from :1
M 100644 inline cmake/deps/ffmpeg/generated/all/ffmpeg-sources.cmake
data <<FILE
set(SCFA_FFMPEG_COMPILE -O2)
FILE

commit refs/heads/unowned
committer Fixture <fixture@example.invalid> 7 +0000
data <<MESSAGE
An input outside every known kind
MESSAGE
from :1
M 100644 inline recipe.input
data <<FILE
unowned contents
FILE

]=] WHY "one source change and one build change originate from the same immutable Git tree")
scfa_run(WHY "the source proof uses actual Git objects without creating an index"
  COMMAND git init --quiet --bare --template= "${repo}")
scfa_run(WHY "create bounded Git fixtures without materializing a checkout"
  COMMAND git -C "${repo}" fast-import --quiet INPUT_FILE "${import}")
foreach(side IN ITEMS baseline build-only source-change compiler dependency ffmpeg-optimization unowned)
  scfa_ask("${side}" WHY "freeze the fixture revision" ENDS 0 COMMAND git -C "${repo}" rev-parse --verify "refs/heads/${side}")
endforeach()
find_program(git_program NAMES git REQUIRED NO_CACHE)
set(preflight "${REPORT}" preflight "${git_program}" "${repo}" "${work}" "${baseline}")
scfa_compare_frozen_build_inputs(control "${REPORT}" "${repo}" "${work}" "${baseline}" "${build-only}" --same)
if(NOT control_END EQUAL 0)
  scfa_fault(benchmark-control FOUND "the frozen-input control was refused"
    NEEDED "a provisional pass for the unchanged source tree and a pending documentation file"
    NEXT "Check frozen-input admission")
endif()
set(planted_sides source-change ffmpeg-optimization unowned)
set(planted_faults "src/unit[.]cpp [^\n]+ was not declared" "optimization -O3 -> -O2 [^\n]+ was not declared"
  "recipe[.]input has no comparison label")
foreach(side fault IN ZIP_LISTS planted_sides planted_faults)
  _scfa_expect_frozen_refusal("${fault}" ${preflight} "${${side}}" --differs toolchain)
  _scfa_expect_frozen_refusal("${fault}" ${preflight} "${${side}}" --same)
  _scfa_expect_frozen_refusal("${fault}" ${preflight} "${${side}}" --option no-assert)
endforeach()
scfa_run(WHY "the compiler pin is in the toolchain group"
  COMMAND ${preflight} "${compiler}" --differs toolchain)
scfa_run(WHY "the dependency pin has its own scope inside the tool catalog"
  COMMAND ${preflight} "${dependency}" --differs dependencies:ffmpeg)
scfa_ask(rejected WHY "a dependency pin is outside the compiler declaration" ENDS 1
  COMMAND ${preflight} "${dependency}" --differs compiler)
scfa_ask(rejected WHY "a dependency label must never cover an optimization change" ENDS 1
  COMMAND ${preflight} "${ffmpeg-optimization}" --differs dependencies:ffmpeg)
scfa_run(WHY "the optimization row is the difference in the generated recipe"
  COMMAND ${preflight} "${ffmpeg-optimization}" --differs settings:optimize)
foreach(kind IN ITEMS sources compiler linker cxx-library c-runtime sdk dependencies build-tools build-files settings profile toolchain)
  _scfa_expect_frozen_refusal("${kind} has no difference" ${preflight} "${baseline}" --differs "${kind}")
endforeach()
scfa_delete("${work}" IN "${scratch}" WHY "the immutable source admission fixtures were checked")
