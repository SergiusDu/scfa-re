# The rules of the launch commands (launch/, cmake/launch/) and of what builds keep for the next one
# (cmake/cache/cache.cmake, cmake/options/compile/compiler-cache.cmake), and what the short output of the commands says of three logs.
# All of it reads and writes nothing; Rules.h says how to add a rule. Added from CMakeLists.txt.

function(scfa_architecture_launch_compile_options)
  foreach(layer IN ITEMS core facts application yaml markdown readers families adapters)
    scfa_ours(architecture_guard_${layer})
    target_link_libraries(architecture_guard_${layer} PRIVATE "$<COMPILE_ONLY:scfa::codegen>")
  endforeach()
  scfa_compile_for(engine scfa_cmark_gfm)
endfunction()

function(scfa_tell_launch_tests_of_this_build)
  if(SCFA_PLATFORM_WINDOWS AND CMAKE_HOST_WIN32)
    add_dependencies(scfa_launch_tests scfa_gates)
  endif()
  scfa_path_for_tests(rules-program "${SCFA_RULES_PROGRAM}")
  # The cache in which this build found its compiler: a test starts CMake without the home in which it would look for one.
  scfa_cache_dir(cache)
  if(NOT cache)
    set(cache OFF)
  endif()
  scfa_path_for_tests(cache "${cache}")
  # The pinned release makes programs for Windows on every computer, and all its programs lie in one folder.
  cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH programs)
  scfa_path_for_tests(llvm-programs "${programs}")
endfunction()

function(scfa_link_launch_tests)
  scfa_architecture_link(scfa_launch_tests)
  scfa_add_flatbuffers()
  target_link_libraries(scfa_launch_tests PRIVATE scfa_checkout_for_tests gtest_main scfa_zlib scfa_zstd
    scfa_flatbuffers_parser
    $<$<PLATFORM_ID:Windows>:ws2_32> $<$<PLATFORM_ID:Windows>:ole32> $<$<PLATFORM_ID:Windows>:shell32>)
endfunction()

function(scfa_register_headless_sanitizer_import_test)
  scfa_windows_asan_import_library(import_library)
  scfa_test_cmake(headless_sanitizer_import LABEL Launch
    BREAKS "headless rejects its sanitizer DLL or allows it outside the memory build"
    READS tests/launch/headless-imports cmake/programs/headless-imports.cmake cmake/options/address-sanitizer.cmake
    COMMAND "-DBUILD=${PROJECT_BINARY_DIR}" "-DCOMPILER=${CMAKE_C_COMPILER}"
      "-DREADER=${SCFA_LLVM_ROOT}/bin/llvm-readobj${CMAKE_HOST_EXECUTABLE_SUFFIX}"
      "-DTARGET_TRIPLE=${CMAKE_CXX_COMPILER_TARGET}" "-DASAN_IMPORT_LIBRARY=${import_library}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/headless-imports/prove-sanitizer-import.cmake")
endfunction()

if(SCFA_PLATFORM_WINDOWS AND SCFA_ASAN)
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/options/address-sanitizer.cmake")
  scfa_register_headless_sanitizer_import_test()
endif()

include("${PROJECT_SOURCE_DIR}/tools/project-rules/tool-targets.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/cache/workflow-yaml.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/cache/markdown.cmake")
include("${PROJECT_SOURCE_DIR}/cmake/deps/flatbuffers/record-schema.cmake")
scfa_workflow_yaml("${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/include")
scfa_markdown_source(markdown "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/build/project-rules/markdown")
scfa_architecture_layers("${CMAKE_CURRENT_BINARY_DIR}/include" "${markdown}" "${markdown_RELEASE}")
scfa_architecture_launch_compile_options()

include("${CMAKE_CURRENT_LIST_DIR}/replay-player-in-launch-tests.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/script-tests-of-github-jobs.cmake")

add_executable(scfa_launch_tests EXCLUDE_FROM_ALL
  "${CMAKE_CURRENT_LIST_DIR}/BenchmarkRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/BuildRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CheckRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CleanRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ClockRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CodeCompareTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CommandRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CompilerCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/DisplayRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/EffectRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/EntryRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/FailuresTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/FramesToolTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/GateTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/KeyRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LinkerCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LineRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LintRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LinuxRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LogRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/OptimizeRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/PartRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/PingRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ProgramTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReleaseCheckTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReleaseNotesTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReleaseRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReplayRunnerTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReplaySaveRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReplayToolTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SamplerTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ScriptRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ServerGameTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SharedCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SignalRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SkipRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SyncRulesTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ThreadRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SourceGateTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ToolRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/UpdateRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/UploadRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/VersionRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/FinishedWindowsImageTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/WorkflowReaderTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/X87RegistersTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/project-rules/SavedVerdictTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/simulation-includes/configured-commands/ReadNinjaCompileCommandsTests.cpp"
  "${PROJECT_SOURCE_DIR}/tools/project-rules/adapters/simulation-includes/configured-commands/read-ninja-compile-commands.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/function-spelling.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/MathCalls.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/math-call-reading.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/X87Includes.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/BuiltProgram.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/FilesRead.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/ResultClosure.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/PairedRatio.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/MachineCode.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/ProgramCommands.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/ResultFile.cpp"
  "${PROJECT_SOURCE_DIR}/tools/benchmark-report/SheetComparison.cpp"
  "${PROJECT_SOURCE_DIR}/tools/code-compare/Compare.cpp"
  "${PROJECT_SOURCE_DIR}/tools/frames/Frames.cpp"
  "${PROJECT_SOURCE_DIR}/tools/sampler/Calls.cpp"
  "${PROJECT_SOURCE_DIR}/src/online/Json.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/faf-game-version-check.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/license-line-check.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/nothrow-new-check.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/platform-macro-check.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/shared-field-check.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/source-file-lines.cpp"
  "${PROJECT_SOURCE_DIR}/src/scfa/core/algorithms/SHA256.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/EmbeddedData.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/FafNotes.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/GlibcVersions.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/Manifest.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/Notes.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/ParityGate.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/ProgramVersion.cpp"
  "${PROJECT_SOURCE_DIR}/tools/release/check/ReleaseNotes.cpp")
scfa_link_launch_tests()
target_include_directories(scfa_launch_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tools" "${PROJECT_SOURCE_DIR}")
target_compile_features(scfa_launch_tests PRIVATE cxx_std_23)

scfa_add_replay_player_to_launch_tests("${CMAKE_CURRENT_LIST_DIR}/StandInHeadless.cpp")
scfa_tell_launch_tests_of_this_build()

if(SCFA_PLATFORM_WINDOWS)
  target_compile_definitions(scfa_launch_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
set_target_properties(scfa_launch_tests PROPERTIES FOLDER "Tests/Toolchain")
include("${CMAKE_CURRENT_LIST_DIR}/launch-sanitizer-cases.cmake")
scfa_launcher_sanitizer_filter(_scfa_only)
# In parts, so that ctest shares the cases between the processors: cmake/base/marks/test-parts.cmake. There are more parts
# than processors on GitHub's runners, because the cases are not equally long.
scfa_add_test_in_parts(launch 8 scfa_launch_tests ${_scfa_only})
foreach(_scfa_part RANGE 1 8)
  set_tests_properties(launch_${_scfa_part} PROPERTIES LABELS "Launch")
endforeach()
# That the parts have every case. Not in a part alone, where it would go with the part that is gone.
add_test(NAME launch_parts COMMAND scfa_launch_tests --gtest_filter=CheckRules.ThePartsOfLaunchHaveEachCase*)
set_tests_properties(launch_parts PROPERTIES LABELS "Launch" SCFA_EACH_RUN "it asks ctest for the tests of this build")

# `scfa ... with <pull requests>` with the real git on small repositories: a test for each part, as none hangs on
# another. Each writes about 3 MB into its own folder.
file(GLOB _scfa_with_parts CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/with/*.cmake")
foreach(_scfa_part IN LISTS _scfa_with_parts)
  cmake_path(GET _scfa_part STEM _scfa_name)
  string(REPLACE "-" "_" _scfa_name "with_pull_requests_${_scfa_name}")
  add_test(NAME ${_scfa_name} COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/with-test" -P "${_scfa_part}"
    BUILD_DEPENDS "${_scfa_part}")
  # The second is for a part that forgets end_part(), too.
  set_tests_properties(${_scfa_name} PROPERTIES LABELS "Launch" SKIP_REGULAR_EXPRESSION "skipped: "
    FAIL_REGULAR_EXPRESSION "WRONG: ")
endforeach()

# A library that the build makes once, with the real Ninja, after a header of it is gone. It writes a few kB.
add_test(NAME lost_files COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}"
  "-DWORK=${PROJECT_BINARY_DIR}/lost-files-test" -P "${CMAKE_CURRENT_LIST_DIR}/lost-files.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/lost-files.cmake" "${PROJECT_BINARY_DIR}/CMakeCache.txt"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(lost_files PROPERTIES LABELS "Launch")

# The archive from which the tests link the engine, with the real tools of this build on an engine of three files. It
# compiles for a second and writes less than 1 MB, into its own folder.
add_test(NAME engine_archive COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}"
  "-DWORK=${PROJECT_BINARY_DIR}/engine-archive-test" -P "${CMAKE_CURRENT_LIST_DIR}/engine-archive.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/engine-archive.cmake" "${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake"
    "${PROJECT_BINARY_DIR}/CMakeCache.txt"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(engine_archive PROPERTIES LABELS "Launch")

# The commit and the version that a build reports, with the real git on a checkout of its own.
add_test(NAME build_info COMMAND "${CMAKE_COMMAND}" "-DSCFA_ROOT=${PROJECT_SOURCE_DIR}"
  "-DWORK=${PROJECT_BINARY_DIR}/build-info-test" -P "${PROJECT_SOURCE_DIR}/tests/release/BuildInfoTests.cmake"
  BUILD_DEPENDS "${PROJECT_SOURCE_DIR}/tests/release/BuildInfoTests.cmake" "${PROJECT_SOURCE_DIR}/cmake/engine/build-info.cmake")
set_tests_properties(build_info PROPERTIES LABELS "Launch")

# What the job of each night makes of the answers of servers.
add_test(NAME tool_updates COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/tool-updates.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/tool-updates.cmake" "${CMAKE_CURRENT_LIST_DIR}/tool-answers.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(tool_updates PROPERTIES LABELS "Launch")
add_test(NAME tool_report COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/tool-report-test" -P "${CMAKE_CURRENT_LIST_DIR}/tool-report.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/tool-report.cmake" "${CMAKE_CURRENT_LIST_DIR}/tool-answers.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(tool_report PROPERTIES LABELS "Launch")

# A build tool that is missing or too old is fetched, from a folder in place of a server.
add_test(NAME bring_tools COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/bring-tools-test"
  -P "${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(bring_tools PROPERTIES LABELS "Launch")

include(register-release-checks.cmake)
scfa_register_release_checks()
include(input-module/register-input-module-tests.cmake)
scfa_register_input_module_tests()
if(DEFINED SCFA_SIMULATION_INCLUDES_PROGRAM) # only Ninja keeps what the compiler has read
  include(simulation-includes/register-simulation-includes-tests.cmake)
  scfa_register_simulation_includes_tests()
endif()

include(register-tests-of-caches.cmake)
scfa_register_tests_of_caches()
include(register-tests-of-player-launchers.cmake)
scfa_register_tests_of_player_launchers()
include(register-tests-of-built-files.cmake)
scfa_register_tests_of_built_files()

# When `scfa` leaves CMake out, with the real git and CMake on a small repository in its own folder.
add_test(NAME configured COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/configured-test"
  "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_LIST_DIR}/configured.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/configured.cmake" "${CMAKE_CURRENT_LIST_DIR}/configured-checkout.cmake")
set_tests_properties(configured PROPERTIES LABELS "Launch")

# The record of a test run while others ask ctest or build in the same folder, with the real CMake on a project of its own.
add_test(NAME record COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/record-test"
  "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_LIST_DIR}/record.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/record.cmake")
set_tests_properties(record PROPERTIES LABELS "Launch")
scfa_test_cmake(record_resource_compile LABEL Launch
  BREAKS "Windows resource compilation enters ccache accounting"
  READS cmake/base/record/caches.cmake cmake/base/record/times.cmake tests/launch/marks.cmake
  COMMAND "-DCASE=resource compile cache accounting" -P "${CMAKE_CURRENT_LIST_DIR}/marks.cmake")

# Which tests are left out, as nothing of them changed, with the real ctest and git on a project of its own.
add_test(NAME passed_tests COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/passed-tests-test"
  "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_LIST_DIR}/passed-tests.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/passed-tests.cmake")
set_tests_properties(passed_tests PROPERTIES LABELS "Launch")

# `scfa profile`, with the real git and a compiler and games that are made up.
add_test(NAME profile COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/profile-test"
  -P "${CMAKE_CURRENT_LIST_DIR}/profile.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/profile.cmake")
set_tests_properties(profile PROPERTIES LABELS "Launch")

function(scfa_launch_benchmark_suite)
  if(SCFA_PLATFORM_WINDOWS)
    target_sources(scfa_launch_tests PRIVATE "${PROJECT_SOURCE_DIR}/tools/benchmark-report/BuildProcessWindows.cpp")
  else()
    target_sources(scfa_launch_tests PRIVATE "${PROJECT_SOURCE_DIR}/tools/benchmark-report/BuildProcess.cpp")
  endif()
  add_subdirectory("${PROJECT_SOURCE_DIR}/tools/benchmark-report" benchmark-report EXCLUDE_FROM_ALL)
  scfa_ours(benchmark_read_record benchmark_report benchmark_build_evidence_tests)
  foreach(helper IN ITEMS benchmark_read_record benchmark_report benchmark_build_evidence_tests)
    target_link_libraries(${helper} PRIVATE scfa_codegen)
  endforeach()
  add_dependencies(scfa_launch_tests benchmark_report benchmark_build_evidence_tests)
  target_link_libraries(scfa_launch_tests PRIVATE benchmark_read_record)
  include("${CMAKE_CURRENT_LIST_DIR}/benchmark-suite.cmake")
  scfa_register_build_benchmark_suite("${PROJECT_SOURCE_DIR}")
endfunction()
scfa_launch_benchmark_suite()

# From the root: CMake looks for a variable that nobody has set only in scripts below the folder in which it was started.
get_property(_scfa_launch_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${_scfa_launch_tests} PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/with/base/reads.cmake")
scfa_with_reads(_scfa_with_reads)
# The rules read every file of the checkout. A script starts the commands, which read all but the sources of the game.
foreach(_scfa_test IN LISTS _scfa_launch_tests)
  if(_scfa_test MATCHES "^launch_[0-9]+$")
    scfa_test_reads(${_scfa_test} .)
  elseif(_scfa_test IN_LIST _scfa_with_tests)
    scfa_test_reads(${_scfa_test} ${_scfa_with_reads} tests/launch/with docs/development/COMMANDS.md)
  elseif(NOT _scfa_test STREQUAL "launch_parts" AND NOT _scfa_test STREQUAL "build_benchmark_suite")
    scfa_test_reads(${_scfa_test} . !src !data !tests tests/launch tests/release)
  endif()
endforeach()

scfa_add_script_tests_of_github_jobs()
