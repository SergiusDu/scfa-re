# The rules of the launch commands (launch/, cmake/launch/) and of what builds keep for the next one
# (cmake/cache/cache.cmake, cmake/options/compile/compiler-cache.cmake), and what the short output of the commands says of three logs.
# All of it reads and writes nothing; Rules.h says how to add a rule. Added from CMakeLists.txt.

add_executable(scfa_launch_tests EXCLUDE_FROM_ALL
  "${CMAKE_CURRENT_LIST_DIR}/ActionsCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/BuildRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CheckRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CleanRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CommandRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CompileProgramTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/CompilerCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/DisplayRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/EffectRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/EntryRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/FailuresTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/GateTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/GuideRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/KeyRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LinkerCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LineRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LintRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/LinuxRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/OptimizeRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/PartRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ProgramTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ReleaseRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ScriptRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SharedCacheRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SkipRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ThreadRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/ToolRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/UpdateRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/VersionRules.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/X87RegistersTests.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/MathCalls.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/engine/gates/X87Includes.cpp"
  "${PROJECT_SOURCE_DIR}/src/online/Json.cpp"
  "${PROJECT_SOURCE_DIR}/src/scfa/core/algorithms/SHA256.cpp"
  # The rules of the build, as their own program compiles them.
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/ends.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/files.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/forms.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/judge.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/least.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/marks.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/owners.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/read.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/rows.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/sources.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/uses.cpp"
  "${PROJECT_SOURCE_DIR}/cmake/base/tools/rules/ways.cpp")
target_link_libraries(scfa_launch_tests PRIVATE scfa_checkout_for_tests gtest_main $<$<PLATFORM_ID:Windows>:ws2_32>)
target_include_directories(scfa_launch_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tools" "${PROJECT_SOURCE_DIR}")
target_compile_features(scfa_launch_tests PRIVATE cxx_std_23)

target_compile_definitions(scfa_launch_tests PRIVATE "SCFA_TEST_CMAKE=\"${CMAKE_COMMAND}\"")
# Each job of the workflows has a build folder of its own. Only the files that ask it are compiled again for another one.
set_property(SOURCE CheckRules.cpp CompilerCacheRules.cpp APPEND PROPERTY COMPILE_DEFINITIONS
  "SCFA_TEST_BUILD=\"${PROJECT_BINARY_DIR}\"")

# The list with which CompilerCacheRules.cpp compiles a few sources as the cache does, also in a build without it.
if(NOT SCFA_PLATFORM_WINDOWS)
  include("${PROJECT_SOURCE_DIR}/cmake/options/compile/compile-files.cmake")
  set(_scfa_profile "${SCFA_PGO_PROFILE_USED}") # the commands of a build with a profile name this one
  if(NOT _scfa_profile)
    set(_scfa_profile "${PROJECT_SOURCE_DIR}/cmake/options/pgo/headless-linux-x64.profdata")
  endif()
  scfa_write_compile_files("${PROJECT_BINARY_DIR}/CMakeFiles/ScfaCompileFilesOfTests.json" "${_scfa_profile}"
    "${PROJECT_BINARY_DIR}/${SCFA_PGO_NAMES_USED}")
  scfa_toolchain_links(_scfa_llvm _scfa_sdk)
  set_property(SOURCE CompilerCacheRules.cpp APPEND PROPERTY COMPILE_DEFINITIONS "SCFA_TEST_PROFILE=\"${_scfa_profile}\""
    "SCFA_TEST_LLVM=\"${_scfa_llvm}\"" "SCFA_TEST_SDK=\"${_scfa_sdk}\""
    "SCFA_TEST_COMPILE_FILES=\"${PROJECT_BINARY_DIR}/CMakeFiles/ScfaCompileFilesOfTests.json\"")
endif()

if(SCFA_PLATFORM_WINDOWS)
  target_compile_options(scfa_launch_tests PRIVATE /EHsc)
  target_compile_definitions(scfa_launch_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
set_target_properties(scfa_launch_tests PROPERTIES FOLDER "Tests/Toolchain")
# In a build that looks for wrong memory only these, which run code of this program: the compiler's launcher
# (cmake/options/compile/compile.h), the gates of a build (cmake/engine/gates), the reader of x87 registers and that of JSON. The others
# start CMake's scripts, which a sanitizer does not see: 970 s there. OptimizeRules.TheNativeCasesHaveTheirNames compares
# the names with the sources.
set(_scfa_native
  CompileProgram.KeepsWhatTheScriptKeeps
  CompileProgram.TakesAnObjectFromTheCache
  CompileProgram.TakesAnObjectOfAnotherComputer
  CompileProgram.KnowsTheListOfEachCMake
  CompileProgram.KeepsNothingWithoutOneCertainList
  CompileProgram.KeepsASourceThatAsksForAFile
  CompileProgram.KeepsNothingWhenAnAnswerChangedForAMoment
  CompileProgram.KeepsNothingWhenAFolderWasSwapped
  CompileProgram.KeepsNothingWhenAFolderCannotBeLookedAt
  CompileProgram.KeepsNothingWhenTheLookAtTheCheckoutFailedOnce
  CompileProgram.KeepsASourceWhenAFolderOfNoHeaderOfItsChanged
  CompileProgram.KeepsNothingWhenAFileOfTheTextAloneWasChanged
  CompileProgram.KeepsASourceOfTheBuildFolder
  CompileProgram.TakesNothingWithAListThatWasCut
  CompileProgram.LooksAtEachFileOnceBeforeAndOnceAfterTheCompile
  CompileProgram.KeepsNothingOfAFileWithoutAState
  CompileProgram.KeepsNothingOfAFileThatOnlyTheCompilerOpens
  CompileProgram.EveryWordAndEveryByteCounts
  CompileProgram.AnOptionThatOnlyTheCompilerGetsCounts
  CompileProgram.KeepsNothingWhenAFileChangedForAMoment
  CompileProgram.AnotherCheckoutFindsTheObject
  CompileProgram.CompilesWithoutTheCacheInTheSameWay
  CompileProgram.KeepsNothingThatDependsOnAFileThatNobodyReads
  CompileProgram.AMistakeIsTheCompilersToTell
  CompileProgram.TakesALongCommandFromAFile
  MathGate.LooksAtNothingTwice
  MathGate.LooksAtTheChangedObjectAloneAndRefusesItsCall
  MathGate.SeesOtherBytesOfTheSameSize
  MathGate.RefusesAgainWhatNobodyCured
  MathGate.ANewARenamedAndADeletedObject
  MathGate.AChangedListIsComparedWithEveryObjectAndReadsNone
  MathGate.AnotherProgramToolOrTargetLooksAtEverythingAgain
  MathGate.ACheckThatEndedHalfWayLeavesNothingThatCounts
  MathGate.FactsThatSomethingElseChangedCountForNothing
  MathGate.StopsWhenAnObjectChangesWhileItIsRead
  MathGate.APathMayHaveAColonAndABlank
  MathGate.TheListOfObjectsIsWholeOrNothing
  MathGate.StopsWhenItNoLongerSeesWhatIsPlanted
  MathGate.StopsWhenItSeesNoReviewedCallOrAnObjectIsMissing
  MathGate.MakesMachineCodeOfIntermediateCodeThatNamesAnOperation
  MathCalls.TheNamesOfTheLibrary
  MathCalls.AFunctionHasOneNameOnEachSystem
  MathCalls.OfAMachOObject
  MathCalls.OfAnElfObjectWithAProfile
  X87Includes.StayInTheirLayers
  X87Includes.EachSourceIsReadAndNoneMayBeMissing
  X87Registers.OfTheWrongShotAreFound
  X87Registers.AreFoundInEachKindOfRead
  X87Registers.AreFoundAfterEachCalculation
  X87Registers.AreNotAskedForAfterOtherInstructions
  X87Registers.AreRightOnceWritten
  X87Registers.AreFoundInThePartThatWasNotWritten
  X87Registers.AreNotFollowedOverAJump
  X87Registers.OfATextThatIsNoDisassemblyAreNotRead
  OptimizeRules.EachPresetStopsAtAnOptionThatNoFileReads
)
set(_scfa_only "")
if(SCFA_ASAN)
  list(JOIN _scfa_native ":" _scfa_only)
  set(_scfa_only "--gtest_filter=${_scfa_only}")
endif()
# In parts, so that ctest shares the cases between the processors: cmake/base/marks/test-parts.cmake. There are more parts
# than processors on GitHub's runners, because the cases are not equally long.
scfa_add_test_in_parts(launch 8 scfa_launch_tests ${_scfa_only})
foreach(_scfa_part RANGE 1 8)
  set_tests_properties(launch_${_scfa_part} PROPERTIES LABELS "Launch")
endforeach()
# That the parts have every case. Not in a part alone, where it would go with the part that is gone.
add_test(NAME launch_parts COMMAND scfa_launch_tests --gtest_filter=CheckRules.ThePartsOfLaunchHaveEachCase*)
set_tests_properties(launch_parts PROPERTIES LABELS "Launch" SCFA_EACH_RUN "it asks ctest for the tests of this build")

# `scfa ... with <pull requests>` with the real git on small repositories. It writes about 2 MB, into its own folder.
add_test(NAME with_pull_requests COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/with-test"
  -P "${CMAKE_CURRENT_LIST_DIR}/with.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/with.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
# The longest of all: before the others, else everything waits for it at the end.
set_tests_properties(with_pull_requests PROPERTIES LABELS "Launch" SKIP_REGULAR_EXPRESSION "skipped: " COST 1000)

# `scfa clean` on a small shared cache of its own. It writes about 30 MB, into its own folder.
add_test(NAME clean_cache COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/clean-cache-test"
  -P "${CMAKE_CURRENT_LIST_DIR}/clean-cache.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/clean-cache.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(clean_cache PROPERTIES LABELS "Launch")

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
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/engine-archive.cmake" "${PROJECT_BINARY_DIR}/CMakeCache.txt"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(engine_archive PROPERTIES LABELS "Launch")

# What the job of each night makes of the answers of servers.
add_test(NAME tool_updates COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/tool-updates.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/tool-updates.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(tool_updates PROPERTIES LABELS "Launch")

# A build tool that is missing or too old is fetched, from a folder in place of a server.
add_test(NAME bring_tools COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/bring-tools-test"
  -P "${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(bring_tools PROPERTIES LABELS "Launch")

# The compiler cache with the real ccache and compiler. It writes a few MB, into its own folder.
add_test(NAME compiler_cache COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}"
  "-DWORK=${PROJECT_BINARY_DIR}/compiler-cache-test" -P "${CMAKE_CURRENT_LIST_DIR}/compiler-cache.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/compiler-cache.cmake" "${PROJECT_BINARY_DIR}/CMakeCache.txt"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
set_tests_properties(compiler_cache PROPERTIES LABELS "Launch" SKIP_REGULAR_EXPRESSION "skipped: ")

# When `scfa` leaves CMake out, with the real git and CMake on a small repository in its own folder.
add_test(NAME configured COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/configured-test"
  "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_LIST_DIR}/configured.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/configured.cmake")
set_tests_properties(configured PROPERTIES LABELS "Launch")

# The record of a test run while others ask ctest or build in the same folder, with the real CMake on a project of its own.
add_test(NAME record COMMAND "${CMAKE_COMMAND}" "-DWORK=${PROJECT_BINARY_DIR}/record-test"
  "-DNINJA=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_LIST_DIR}/record.cmake"
  BUILD_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/record.cmake")
set_tests_properties(record PROPERTIES LABELS "Launch")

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

# From the root: CMake looks for a variable that nobody has set only in scripts below the folder in which it was started.
get_property(_scfa_launch_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${_scfa_launch_tests} PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
# The rules read every file of the checkout. A script starts the commands, which read all but the sources of the game.
foreach(_scfa_test IN LISTS _scfa_launch_tests)
  if(_scfa_test MATCHES "^launch_[0-9]+$")
    scfa_test_reads(${_scfa_test} .)
  elseif(NOT _scfa_test STREQUAL "launch_parts")
    scfa_test_reads(${_scfa_test} . !src !data !tests tests/launch)
  endif()
endforeach()
