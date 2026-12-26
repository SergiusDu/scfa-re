# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Options that nobody has tried here yet, with what would decide each. No build has one of them. When one was tried, its row
# goes to the file of its effect, TAKEN or REFUSED, with the proof.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row

scfa_setting(wrong-types UNDECIDED compile "memory that is read as another type is named where it happens" FOR everything
  WHY "the engine is compiled without the rule about types, and nobody knows how many places need that"
  MANUAL "clang/TypeSanitizer.html#usage"
  UNPROVED LINUX MACOS BECAUSE "nobody has tried it in this project"
  AGAIN "when the tests of the simulation ran with it"
  WINDOWS "-- clang-cl does not offer it (https://clang.llvm.org/docs/TypeSanitizer.html)"
  LINUX -fsanitize=type
  MACOS -fsanitize=type
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(warn-shadow UNDECIDED compile "a name that hides another one is a warning" FOR everything
  WHY "the reader sees the wrong one"
  MANUAL "clang/DiagnosticsReference.html#wshadow"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has counted how many places it names"
  WINDOWS -Wshadow
  LINUX -Wshadow
  MACOS -Wshadow
  ANDROID -Wshadow)

scfa_setting(warn-conversion UNDECIDED compile "a conversion that loses a part of the value is a warning" FOR everything
  WHY "where systems convert otherwise, the simulation differs"
  MANUAL "clang/DiagnosticsReference.html#wconversion"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has counted how many places it names"
  WINDOWS -Wconversion
  LINUX -Wconversion
  MACOS -Wconversion
  ANDROID -Wconversion)

scfa_setting(warn-double UNDECIDED compile "a float that becomes a double is a warning" FOR everything
  WHY "an operation is then rounded twice"
  MANUAL "clang/DiagnosticsReference.html#wdouble-promotion"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has counted how many places it names"
  WINDOWS -Wdouble-promotion
  LINUX -Wdouble-promotion
  MACOS -Wdouble-promotion
  ANDROID -Wdouble-promotion)

scfa_setting(cold-code-split UNDECIDED compile "the parts of a function that seldom run become functions of their own" FOR everything
  WHY "what runs often then lies closer together"
  MANUAL "llvm/llvm/lib/Passes/PassBuilderPipelines.cpp#hot-cold-split"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when recorded games were timed with and without it"
  WINDOWS "-mllvm -hot-cold-split=true"
  LINUX "-mllvm -hot-cold-split=true"
  MACOS "-mllvm -hot-cold-split=true"
  ANDROID "-mllvm -hot-cold-split=true")

scfa_setting(cache-shared UNDECIDED cache "objects are also kept where several computers take them"
  WHY "another computer would compile less"
  MANUAL "ccache#config_remote_storage"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when it is settled who may write there: an object from it goes into the simulation"
  WINDOWS remote_storage=<where>
  LINUX remote_storage=<where>
  MACOS remote_storage=<where>
  ANDROID remote_storage=<where>)

scfa_setting(cache-inodes UNDECIDED cache "a file with the same place, size and time is not read again"
  WHY "each header is read for each source"
  MANUAL "ccache#config_inode_cache"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has shown that no change of a file goes unnoticed"
  WINDOWS inode_cache=true
  LINUX inode_cache=true
  MACOS inode_cache=true
  ANDROID inode_cache=true)

scfa_setting(cache-compression UNDECIDED cache "objects are compressed harder"
  WHY "more of them fit into the same room"
  MANUAL "ccache#config_compression_level"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has timed it"
  WINDOWS compression_level=<n>
  LINUX compression_level=<n>
  MACOS compression_level=<n>
  ANDROID compression_level=<n>)

scfa_setting(sources-together UNDECIDED configure "several sources are compiled as one"
  WHY "each header is read once for all of them"
  MANUAL "cmake/variable/CMAKE_UNITY_BUILD.html#variable:CMAKE_UNITY_BUILD"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "never for the simulation without recorded games: the order of the initializers changes"
  WINDOWS CMAKE_UNITY_BUILD=ON
  LINUX CMAKE_UNITY_BUILD=ON
  MACOS CMAKE_UNITY_BUILD=ON
  ANDROID CMAKE_UNITY_BUILD=ON)

scfa_setting(tidy-analyzer UNDECIDED lint "the static analyzer looks for null pointers, leaks and values that nobody set"
  WHY "it follows the ways through a function, which no warning does"
  MANUAL "clang-tools/clang-tidy/checks/list.html#clang-tidy-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has looked through what it names"
  WINDOWS clang-analyzer-*
  LINUX clang-analyzer-*
  MACOS clang-analyzer-*
  ANDROID clang-analyzer-*)

scfa_setting(linter-beside-each-compile UNDECIDED configure "clang-tidy, cppcheck, cpplint or include-what-you-use looks at each source while it is compiled, and ldd at each program"
  WHY "what they name would stop at the source and not later"
  MANUAL "cmake/prop_tgt/LANG_CLANG_TIDY.html#prop_tgt:<LANG>_CLANG_TIDY"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "read in the manual: CMake starts the linter beside the compiler, so a source that the cache has is looked at again each time. Ours look only at changed files (cmake/launch/linters)"
  AGAIN "when a check of clang-tidy is to stop a build, and its verdict is kept beside the object"
  WINDOWS "CMAKE_<LANG>_CLANG_TIDY=<program>" "CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>" "CMAKE_<LANG>_CPPCHECK=<program>" "CMAKE_<LANG>_CPPLINT=<program>" "CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>" CMAKE_LINK_WHAT_YOU_USE=ON CMAKE_SKIP_LINTING=ON
  LINUX "CMAKE_<LANG>_CLANG_TIDY=<program>" "CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>" "CMAKE_<LANG>_CPPCHECK=<program>" "CMAKE_<LANG>_CPPLINT=<program>" "CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>" CMAKE_LINK_WHAT_YOU_USE=ON CMAKE_SKIP_LINTING=ON
  MACOS "CMAKE_<LANG>_CLANG_TIDY=<program>" "CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>" "CMAKE_<LANG>_CPPCHECK=<program>" "CMAKE_<LANG>_CPPLINT=<program>" "CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>" CMAKE_LINK_WHAT_YOU_USE=ON CMAKE_SKIP_LINTING=ON
  ANDROID "CMAKE_<LANG>_CLANG_TIDY=<program>" "CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>" "CMAKE_<LANG>_CPPCHECK=<program>" "CMAKE_<LANG>_CPPLINT=<program>" "CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>" CMAKE_LINK_WHAT_YOU_USE=ON CMAKE_SKIP_LINTING=ON)

scfa_setting(steps-by-their-inputs-alone UNDECIDED configure "a made file waits for its named inputs alone, and not for what the target needs"
  WHY "more steps could run at once at the start of a build"
  MANUAL "cmake/command/add_custom_command.html#command:add_custom_command"
    "cmake/prop_tgt/OPTIMIZE_DEPENDENCIES.html#prop_tgt:OPTIMIZE_DEPENDENCIES"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "read in the manual: the order that it drops is the one by which each step of ours waits for the gate"
  AGAIN "when the gate is an input of each step by its name, and somebody has timed the start of a build"
  WINDOWS CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON CMAKE_OPTIMIZE_DEPENDENCIES=ON DEPENDS_EXPLICIT_ONLY=ON
  LINUX CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON CMAKE_OPTIMIZE_DEPENDENCIES=ON DEPENDS_EXPLICIT_ONLY=ON
  MACOS CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON CMAKE_OPTIMIZE_DEPENDENCIES=ON DEPENDS_EXPLICIT_ONLY=ON
  ANDROID CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON CMAKE_OPTIMIZE_DEPENDENCIES=ON DEPENDS_EXPLICIT_ONLY=ON)

scfa_setting(headers-alone UNDECIDED configure "each header is compiled by itself"
  WHY "a header that needs another one before it breaks the next source that takes it first"
  MANUAL "cmake/prop_tgt/VERIFY_INTERFACE_HEADER_SETS.html#prop_tgt:VERIFY_INTERFACE_HEADER_SETS"
    "cmake/prop_tgt/VERIFY_PRIVATE_HEADER_SETS.html#prop_tgt:VERIFY_PRIVATE_HEADER_SETS"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it reads sets of headers, and no target of ours names one. Each source gets platform/PlatformDefines.h by an option, so a header alone needs that too"
  AGAIN "when the headers of a part are a set of its target"
  WINDOWS CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON PRIVATE_HEADER_SETS_TO_VERIFY=<sets>
  LINUX CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON PRIVATE_HEADER_SETS_TO_VERIFY=<sets>
  MACOS CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON PRIVATE_HEADER_SETS_TO_VERIFY=<sets>
  ANDROID CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON PRIVATE_HEADER_SETS_TO_VERIFY=<sets>)

scfa_setting(colours UNDECIDED configure "a warning has colours also when Ninja collects what a compiler says"
  WHY "the line that matters is found sooner"
  MANUAL "cmake/variable/CMAKE_COLOR_DIAGNOSTICS.html#variable:CMAKE_COLOR_DIAGNOSTICS"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the record and the failure that scfa shows read the text of the compiler, and nobody has tried them with the marks of colours in it"
  AGAIN "when cmake/launch/failures.cmake reads a coloured text"
  WINDOWS CMAKE_COLOR_DIAGNOSTICS=ON
  LINUX CMAKE_COLOR_DIAGNOSTICS=ON
  MACOS CMAKE_COLOR_DIAGNOSTICS=ON
  ANDROID CMAKE_COLOR_DIAGNOSTICS=ON)

scfa_setting(fewer-compiles-at-once UNDECIDED configure "some kinds of compiles run only a few at a time"
  WHY "a compile that needs much memory beside many others can take more than there is"
  MANUAL "cmake/variable/CMAKE_JOB_POOL_COMPILE.html#variable:CMAKE_JOB_POOL_COMPILE"
    "cmake/variable/CMAKE_JOB_POOL_PRECOMPILE_HEADER.html#variable:CMAKE_JOB_POOL_PRECOMPILE_HEADER"
    "cmake/command/add_custom_command.html#command:add_custom_command"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the number of jobs follows the memory of the computer (cmake/launch/steps.cmake), and nobody has seen a build that ran short by one kind of compile"
  AGAIN "when the record shows a compile that ran short of memory"
  WINDOWS CMAKE_JOB_POOL_COMPILE=<pool> CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool> JOB_SERVER_AWARE=ON
  LINUX CMAKE_JOB_POOL_COMPILE=<pool> CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool> JOB_SERVER_AWARE=ON
  MACOS CMAKE_JOB_POOL_COMPILE=<pool> CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool> JOB_SERVER_AWARE=ON
  ANDROID CMAKE_JOB_POOL_COMPILE=<pool> CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool> JOB_SERVER_AWARE=ON)

scfa_setting(link-lines-in-another-order UNDECIDED configure "CMake may put the libraries of a program in another order, and name each once"
  WHY "a shorter command, and fewer archives that the linker reads twice"
  MANUAL "cmake/variable/CMAKE_LINK_LIBRARIES_STRATEGY.html#variable:CMAKE_LINK_LIBRARIES_STRATEGY"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the order of the archives is that of the initializers, and with it that of the registrations of the engine (cmake/engine/start-order.cmake)"
  AGAIN "when a link is slow by what it reads twice, and the check of the order of initializers passes"
  WINDOWS CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY
  LINUX CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY
  MACOS CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY
  ANDROID CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY)

scfa_setting(test-under-a-program UNDECIDED test "CTest starts each test by a program of ours"
  WHY "a test that stands would be named by the one that started it"
  MANUAL "cmake/prop_tgt/TEST_LAUNCHER.html#prop_tgt:TEST_LAUNCHER"
    "cmake/prop_tgt/CROSSCOMPILING_EMULATOR.html#prop_tgt:CROSSCOMPILING_EMULATOR"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "one program watches ctest and all tests at once (tools/testwatch/TestWatch.cpp), which is one start and not one for each test. A phone has its emulator from cmake/base/marks/test.cmake"
  AGAIN "when a system needs a program before each test"
  WINDOWS CMAKE_TEST_LAUNCHER=<program> CMAKE_CROSSCOMPILING_EMULATOR=<program>
  LINUX CMAKE_TEST_LAUNCHER=<program> CMAKE_CROSSCOMPILING_EMULATOR=<program>
  MACOS CMAKE_TEST_LAUNCHER=<program> CMAKE_CROSSCOMPILING_EMULATOR=<program>
  ANDROID CMAKE_TEST_LAUNCHER=<program> CMAKE_CROSSCOMPILING_EMULATOR=<program>)

scfa_setting(tests-by-what-they-need UNDECIDED test "a test says how many processors, how much memory or which thing it needs for itself, and CTest starts others beside it by that"
  WHY "a test with many threads beside as many others is slow, and one that counts time can fail"
  MANUAL "cmake/prop_test/PROCESSORS.html#prop_test:PROCESSORS"
    "cmake/manual/ctest.1.html#resource-allocation"
    "cmake/prop_test/RESOURCE_LOCK.html#prop_test:RESOURCE_LOCK"
    "cmake/manual/ctest.1.html#cmdoption-ctest-test-load"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "read in the manual. In a run of 217 tests, ten at a time, none failed because of another one, and nobody has compared the times"
  AGAIN "when the record shows tests that were slow by each other, or one that fails only beside others"
  WINDOWS PROCESSORS=<n> PROCESSOR_AFFINITY=ON RUN_SERIAL=ON RESOURCE_LOCK=<name> RESOURCE_GROUPS=<what> RESOURCE_ERROR_ACTION=<what> --resource-spec-file --test-load
  LINUX PROCESSORS=<n> PROCESSOR_AFFINITY=ON RUN_SERIAL=ON RESOURCE_LOCK=<name> RESOURCE_GROUPS=<what> RESOURCE_ERROR_ACTION=<what> --resource-spec-file --test-load
  MACOS PROCESSORS=<n> PROCESSOR_AFFINITY=ON RUN_SERIAL=ON RESOURCE_LOCK=<name> RESOURCE_GROUPS=<what> RESOURCE_ERROR_ACTION=<what> --resource-spec-file --test-load
  ANDROID PROCESSORS=<n> PROCESSOR_AFFINITY=ON RUN_SERIAL=ON RESOURCE_LOCK=<name> RESOURCE_GROUPS=<what> RESOURCE_ERROR_ACTION=<what> --resource-spec-file --test-load)

scfa_setting(shared-jobs UNDECIDED build "a build inside a build, and the tests, take their jobs from one sum"
  WHY "else two of them start as many as the computer has processors, each"
  MANUAL "ninja/doc/manual.asciidoc#jobserver-auth"
    "cmake/manual/ctest.1.html#job-server-integration"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "read in the manuals: Ninja and CTest take jobs from such a sum and offer none, so somebody else has to"
  AGAIN "when a release of Ninja has --jobserver-pool, which offers the jobs (https://github.com/ninja-build/ninja/pull/2634, merged on 2026-09-03, not in 1.13)"
  WINDOWS "--jobserver-auth=<where>"
  LINUX "--jobserver-auth=<where>"
  MACOS "--jobserver-auth=<where>"
  ANDROID "--jobserver-auth=<where>")

scfa_setting(modules-of-the-standard-library UNDECIDED configure "the C++ library is compiled once as a module, and each source takes it by import std"
  WHY "each source reads thousands of lines of its headers again"
  MANUAL "cmake/manual/cmake-cxxmodules.7.html#import-std-support"
    "cmake/variable/CMAKE_CXX_STDLIB_MODULES_JSON.html#variable:CMAKE_CXX_STDLIB_MODULES_JSON"
    "cmake/variable/CMAKE_EXPORT_BUILD_DATABASE.html#variable:CMAKE_EXPORT_BUILD_DATABASE"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "each source would have to say import std in the place of its includes, and CMake then looks through each source for modules (row no-modules)"
  AGAIN "when ccache keeps a source that takes a module"
  WINDOWS CMAKE_CXX_STDLIB_MODULES_JSON=<file> CMAKE_EXPORT_BUILD_DATABASE=ON
  LINUX CMAKE_CXX_STDLIB_MODULES_JSON=<file> CMAKE_EXPORT_BUILD_DATABASE=ON
  MACOS CMAKE_CXX_STDLIB_MODULES_JSON=<file> CMAKE_EXPORT_BUILD_DATABASE=ON
  ANDROID CMAKE_CXX_STDLIB_MODULES_JSON=<file> CMAKE_EXPORT_BUILD_DATABASE=ON)

scfa_setting(faults-as-sarif UNDECIDED configure "what CMake finds wrong is also written in a form that GitHub reads"
  WHY "GitHub could show it at its line"
  MANUAL "cmake/variable/CMAKE_EXPORT_SARIF.html#variable:CMAKE_EXPORT_SARIF"
    "cmake/manual/cmake.1.html#cmdoption-cmake-sarif-output"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "GitHub takes such a file only from a workflow that may write into the security page of the project. A fault of ours stands in the log with file and line"
  AGAIN "when a job that may write there exists"
  WINDOWS CMAKE_EXPORT_SARIF=ON --sarif-output=<file>
  LINUX CMAKE_EXPORT_SARIF=ON --sarif-output=<file>
  MACOS CMAKE_EXPORT_SARIF=ON --sarif-output=<file>
  ANDROID CMAKE_EXPORT_SARIF=ON --sarif-output=<file>)

scfa_setting(programs-that-fail-stop UNDECIDED configure "a program that a configure starts and that fails ends the configure, unless the call takes its end"
  WHY "a call that says nothing about it goes on with what the program did not do"
  MANUAL "cmake/variable/CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL.html#variable:CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the rule program-unjudged finds such a call in the text, for all systems and before anything runs, so it would find nothing more in files of ours"
  AGAIN "when that rule goes"
  WINDOWS CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY
  LINUX CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY
  MACOS CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY
  ANDROID CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY)
