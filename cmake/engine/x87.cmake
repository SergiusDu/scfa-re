# The x87 math of the POSIX builds: which implementation the simulation takes, and what checks the software one.
# Included by CMakeLists.txt after scfa_sim exists.
#
# It has its own file so that .github/workflows/x87-reference.yml can start on a change here and not on every change
# to the build: https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#checks

include_guard(GLOBAL)

# --- Selection --------------------------------------------------------------------------
# The 64-bit half of legacy/math/X87Math.cpp (the msvc8_x87_* routines, legacy/math/X87Routines.h): on x86-64 the
# x87 unit runs them, in GNU syntax for System V; without one (ARM64) they are software, with Intel's bits
# (legacy/math/X87Soft.h).
# Declares the software implementation, its checks and tools, and links what the simulation takes of them.
function(scfa_x87_targets)
option(SCFA_SOFT_X87 "Run legacy/math's x87 routines in software even where an x87 unit exists" OFF)
if(SCFA_ARCH_X87)
  enable_language(ASM)
endif()
# Its files, and how they are compiled.
include("${PROJECT_SOURCE_DIR}/cmake/engine/x87-codegen.cmake")
scfa_x87_codegen_options()
scfa_x87_soft_sources(_soft_sources)

# sim_FmaMath on an x86-64: the routines of legacy/math/X87Fma.h get the software's fast paths and its model.
# - The test x87_fma (cmake/tests/sim.cmake): the hard cases with Intel's outputs, and a sample of every set.
# - scfa_x87_fma_check, a tool: every case of every set against Intel's digests, or against this processor's x87 unit.
# Sets <hard_cases_out> to the folder with the hard cases' header, which the test of the software compiles in.
function(scfa_x87_fma_setup hard_cases_out)
  if(SCFA_ARCH_X87 AND NOT SCFA_SOFT_X87 AND SCFA_ARCH_X64)
    target_link_libraries(scfa_sim PUBLIC scfa_x87_soft)
    target_compile_definitions(scfa_sim_settings INTERFACE SCFA_X87_KERNELS=1)
  endif()
  if(SCFA_ARCH_X64)
    scfa_target(scfa_x87_fma_check KIND EXECUTABLE FOR "compares the routines of sim_FmaMath with the x87 unit, every case"
      SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87FmaCheck.cpp"
        "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Math64.S" EXCLUDE_FROM_ALL)
    target_link_libraries(scfa_x87_fma_check PRIVATE scfa_x87_cases)
  endif()
  scfa_x87_hard_cases_header(hard_cases)
  target_include_directories(scfa_x87_soft_tests PRIVATE "${hard_cases}")
  set(${hard_cases_out} "${hard_cases}" PARENT_SCOPE)
endfunction()

# Compiled once: the checks below link the very objects the simulation runs.
scfa_target(scfa_x87_soft KIND STATIC FOR "the software x87 routines of legacy/math that the simulation links"
  SOURCES ${_soft_sources} EXCLUDE_FROM_ALL)
target_include_directories(scfa_x87_soft PUBLIC "${PROJECT_SOURCE_DIR}/src")
scfa_target_takes(scfa_x87_soft PRIVATE compile platform-header)
target_link_libraries(scfa_x87_soft PUBLIC scfa_codegen)
if(SCFA_ARCH_X87 AND NOT SCFA_SOFT_X87)
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Math64.S")
else()
  target_link_libraries(scfa_sim PUBLIC scfa_x87_soft)
  # It defines the routines' msvc8_x87_* names, which X87Math64.S has otherwise.
  target_compile_definitions(scfa_x87_soft PRIVATE SCFA_SOFT_X87=1)
  target_compile_definitions(scfa_sim_settings INTERFACE SCFA_SOFT_X87=1)
endif()

# --- Checks -----------------------------------------------------------------------------
# scfa_x87_cases: the software with the inputs, digests and files every check shares (tools/x87-oracle/X87Cases.h).
scfa_x87_testing_sources(_testing_sources)
scfa_target(scfa_x87_cases KIND OBJECT FOR "the software with the inputs, digests and files every x87 check shares"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87Cases.cpp" ${_testing_sources} EXCLUDE_FROM_ALL)
target_include_directories(scfa_x87_cases PUBLIC "${PROJECT_SOURCE_DIR}/tools/x87-oracle")
scfa_target_takes(scfa_x87_cases PUBLIC compile platform-header)
target_link_libraries(scfa_x87_cases PUBLIC scfa_x87_soft -pthread)

# How the two recorders below write what took them hours, and its test on files in memory. Neither is a part of the
# comparison, so a change here does not start the workflow.
scfa_target(scfa_x87_files KIND STATIC FOR "how the two x87 recorders write what took them hours"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87Files.cpp" EXCLUDE_FROM_ALL)
target_link_libraries(scfa_x87_files PUBLIC scfa_x87_cases)
scfa_target(scfa_x87_files_tests KIND EXECUTABLE FOR "the recorders' writing and its test on files in memory"
  SOURCES "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87FilesTests.cpp" EXCLUDE_FROM_ALL)
target_link_libraries(scfa_x87_files_tests PRIVATE scfa_x87_files scfa_x87_cases gtest_main)
scfa_test_binary(x87_files PROGRAM scfa_x87_files_tests LABEL Sim
  BREAKS "a recording of Intel's results that took hours is stored wrong or not at all")
set_target_properties(scfa_x87_files_tests PROPERTIES FOLDER "Tests/Sim")

# In every build: known results, special values, and the hard cases with Intel's outputs.
scfa_target(scfa_x87_soft_tests KIND EXECUTABLE FOR "the software x87 routines against known results and the hard cases"
  SOURCES "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87SoftTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87HardCaseTests.cpp" EXCLUDE_FROM_ALL)
target_link_libraries(scfa_x87_soft_tests PRIVATE scfa_x87_cases gtest_main)
# The hard cases go into the program, which CI also runs on machines without the sources. CMake writes
# the header: the oldest compilers of cmake/settings/tools.cmake have no #embed.
include("${PROJECT_SOURCE_DIR}/cmake/engine/hard-cases-header.cmake")
scfa_x87_fma_setup(_scfa_x87_hard_cases)
set(_scfa_x87_hard_cases "${_scfa_x87_hard_cases}" PARENT_SCOPE)
scfa_test_binary(x87_soft PROGRAM scfa_x87_soft_tests LABEL Sim
  BREAKS "a processor without an x87 unit computes other numbers than the original game, and the players' games part")

# In every build: the fast paths against the model, each helper against exact integer arithmetic
# (tests/x87_soft/X87Reference.h), and the simulation's functions in front of them. Not in the full check, which
# compares the same routines with Intel, so a change of these tests does not start it.
scfa_target(scfa_x87_fast_tests KIND EXECUTABLE FOR "the fast paths against the model and exact integer arithmetic"
  SOURCES "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87FastTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87SoftDivisionTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/HeightInterpolationTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87RoundingTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87DoubleTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87MicroOpsTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87RegisterTests.cpp"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/X87IntegerTests.cpp" EXCLUDE_FROM_ALL)
target_link_libraries(scfa_x87_fast_tests PRIVATE gtest_main)
scfa_test_binary(x87_fast PROGRAM scfa_x87_fast_tests LABEL Sim
  BREAKS "a fast path of the software x87 rounds otherwise than its model, and the players' games part")

# Tools for a change of the software (docs/development/X87_MATH.md, Checks):
# - scfa_x87_fast_proof: every float of the one-operand routines, a corpus and a search next to the rounding midpoints
#   for the rest, fast paths against the model.
# - scfa_x87_helper_sweep: the helpers of the tests above over their whole domain.
# - scfa_x87_stage_bench: the cost of each stage (reduction, evaluation, rounding decision, model, whole routine).
scfa_target(scfa_x87_fast_proof KIND EXECUTABLE FOR "every float of the one-operand routines against the model, a corpus and a search"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87FastProof.cpp" EXCLUDE_FROM_ALL)
scfa_target(scfa_x87_helper_sweep KIND EXECUTABLE FOR "the helpers of the fast tests over their whole domain"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87HelperSweep.cpp" EXCLUDE_FROM_ALL)
scfa_target(scfa_x87_stage_bench KIND EXECUTABLE FOR "the cost of each stage of the fast paths"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87StageBench.cpp" EXCLUDE_FROM_ALL)
foreach(_target scfa_x87_fast_tests scfa_x87_fast_proof scfa_x87_helper_sweep scfa_x87_stage_bench)
  target_sources(${_target} PRIVATE ${_testing_sources})
  target_include_directories(${_target} PRIVATE "${PROJECT_SOURCE_DIR}")
  scfa_target_takes(${_target} PRIVATE compile platform-header)
  target_link_libraries(${_target} PRIVATE scfa_x87_soft -pthread)
endforeach()
# These also run X87Math.cpp on the software, where the simulation of this build uses the x87 unit too.
foreach(_target scfa_x87_fast_tests scfa_x87_helper_sweep)
  target_sources(${_target} PRIVATE
    "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Math.cpp" "${PROJECT_SOURCE_DIR}/src/legacy/math/Libm.cpp")
  target_compile_definitions(${_target} PRIVATE SCFA_SOFT_X87=1)
endforeach()

# On any CPU: every input against the digests an Intel CPU gave.
scfa_target(scfa_x87_soft_digest KIND EXECUTABLE FOR "every input against the digests an Intel CPU gave"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87SoftDigest.cpp" EXCLUDE_FROM_ALL)
target_link_libraries(scfa_x87_soft_digest PRIVATE scfa_x87_cases)
# Without symbols, debug lines and a build id, equal code gives an equal program. The workflow compares the program with
# the base's, to skip the full check after a comment or a rename.
if(SCFA_PLATFORM_ANDROID)
  scfa_options_for(_options link x87-digest)
  target_link_options(scfa_x87_soft_digest PRIVATE ${_options})
endif()

# Chooses the inputs of the hard cases.
scfa_target(scfa_x87_hard_cases KIND EXECUTABLE FOR "chooses the inputs of the hard cases"
  SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87HardCases.cpp" EXCLUDE_FROM_ALL)
target_link_libraries(scfa_x87_hard_cases PRIVATE scfa_x87_files scfa_x87_cases)

# On an Intel CPU, which the stored hard cases prove it to be: records the digests and the hard cases' outputs.
if(SCFA_ARCH_X87 AND NOT SCFA_SOFT_X87)
  scfa_target(scfa_x87_oracle KIND EXECUTABLE FOR "records the digests and the hard cases' outputs on an Intel CPU"
    SOURCES "${PROJECT_SOURCE_DIR}/tools/x87-oracle/X87Oracle.cpp"
      "${PROJECT_SOURCE_DIR}/src/legacy/math/X87Math64.S" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_x87_oracle PRIVATE scfa_x87_files scfa_x87_cases)
  target_include_directories(scfa_x87_oracle PRIVATE "${_scfa_x87_hard_cases}")
endif()

set_target_properties(scfa_x87_soft_tests scfa_x87_fast_tests PROPERTIES FOLDER "Tests/Sim")
endfunction()
