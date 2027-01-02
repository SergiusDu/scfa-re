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
  PROOF LINUX OF 93f793e37bfb WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "nothing for the engine: the first program of the build that ran, a small one of ours, filled the log with 718 MB about an array that is set as a whole"
    NOT "a test of the engine was not reached. By the manual this finder is wrong about variables that are set as a whole"
    SEEN "docs/measurements/BUILD_OPTIONS.md#memory-that-is-read-as-another-type"
  UNPROVED MACOS BECAUSE "a small program ran with it, and nobody has built the engine so"
  AGAIN "when the manual no longer names such variables among its limits"
  WINDOWS "-- clang does not offer it for Windows (https://clang.llvm.org/docs/TypeSanitizer.html)"
  LINUX -fsanitize=type
  MACOS -fsanitize=type
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(warn-shadow UNDECIDED compile "a name that hides another one is a warning" FOR everything
  WHY "the reader sees the wrong one"
  MANUAL "clang/DiagnosticsReference.html#wshadow"
  PROOF LINUX OF 1ab87c1ef540 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "44 places in 30 files of the engine"
    NOT "whether one of them is a mistake: nobody has read them"
    SEEN "docs/measurements/BUILD_OPTIONS.md#every-warning-of-the-compiler"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "the engine was counted for Linux alone"
  AGAIN "when somebody has read the places"
  WINDOWS -Wshadow
  LINUX -Wshadow
  MACOS -Wshadow
  ANDROID -Wshadow)

scfa_setting(warn-conversion UNDECIDED compile "a conversion that loses a part of the value is a warning" FOR everything
  WHY "where systems convert otherwise, the simulation differs"
  MANUAL "clang/DiagnosticsReference.html#wconversion"
  PROOF LINUX OF ac7d0c732f1e WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "553 places in 156 files where the sign changes, and 144 where a part of a number can be lost"
    NOT "whether one of them is a mistake: nobody has read them"
    SEEN "docs/measurements/BUILD_OPTIONS.md#every-warning-of-the-compiler"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "the engine was counted for Linux alone"
  AGAIN "when somebody has read the places"
  WINDOWS -Wconversion -Wsign-conversion
  LINUX -Wconversion -Wsign-conversion
  MACOS -Wconversion -Wsign-conversion
  ANDROID -Wconversion -Wsign-conversion)

scfa_setting(warn-double UNDECIDED compile "a float that becomes a double is a warning, and so is a comparison with == of two of them" FOR everything
  WHY "an operation is then rounded twice, and two numbers that should be equal are often not"
  MANUAL "clang/DiagnosticsReference.html#wdouble-promotion"
    "clang/DiagnosticsReference.html#wfloat-equal"
  PROOF LINUX OF 118d4f01ae08 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "851 places in 132 files where a float becomes a double, and 275 in 114 with =="
    NOT "whether one of them is a mistake: nobody has read them"
    SEEN "docs/measurements/BUILD_OPTIONS.md#every-warning-of-the-compiler"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "the engine was counted for Linux alone"
  AGAIN "when somebody has read the places"
  WINDOWS -Wdouble-promotion -Wfloat-equal
  LINUX -Wdouble-promotion -Wfloat-equal
  MACOS -Wdouble-promotion -Wfloat-equal
  ANDROID -Wdouble-promotion -Wfloat-equal)

scfa_setting(cold-code-split UNDECIDED link "the parts of a function that seldom run become functions of their own" FOR everything
  WHEN THINLTO
  WHY "what runs often then lies closer together. ThinLTO does it in the link: the compiler's own switch leaves each object as it was"
  MANUAL "llvm/llvm/lib/Passes/PassBuilderPipelines.cpp#hot-cold-split"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when recorded games were timed with and without it"
  WINDOWS -Wl,-mllvm,-hot-cold-split=true
  LINUX -Wl,-mllvm,-hot-cold-split=true
  MACOS -Wl,-mllvm,-hot-cold-split=true
  ANDROID -Wl,-mllvm,-hot-cold-split=true)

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
  PROOF LINUX OF 9f32a71113fc WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "324 places in 139 files, by 21 of its checks, in five of six parts of the engine"
    NOT "the sixth part was not looked at, and nobody has read the places"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-static-analyzer"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "the engine was counted for Linux alone"
  AGAIN "when somebody has looked through what it names"
  WINDOWS clang-analyzer-*
  LINUX clang-analyzer-*
  MACOS clang-analyzer-*
  ANDROID clang-analyzer-*)

scfa_setting(tests-that-end-early UNDECIDED test "a program of tests that ends before its last case leaves a file behind"
  WHY "a case that calls exit(0) ends the others too, and the program says that all is well"
  MANUAL "googletest/docs/advanced.md#TEST_PREMATURE_EXIT_FILE"
  PROOF LINUX OF a5c94073f1bb WITH "googletest 1.18.0" ON 2026-12-25
    GIVES "none of the 183 programs with GoogleTest leaves the file, so none ends early today"
    NOT "ctest does not look for the file: something of ours would have to"
    SEEN "docs/measurements/BUILD_OPTIONS.md#a-program-that-ends-before-its-cases-do"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "the programs were run so on Linux alone"
  AGAIN "when a program ends early once, or ctest looks for the file"
  WINDOWS TEST_PREMATURE_EXIT_FILE=<file>
  LINUX TEST_PREMATURE_EXIT_FILE=<file>
  MACOS TEST_PREMATURE_EXIT_FILE=<file>
  ANDROID TEST_PREMATURE_EXIT_FILE=<file>)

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

scfa_setting(programs-that-fail-stop UNDECIDED configure "a program that a configure starts and that fails ends the configure, unless the call takes its end"
  WHY "a call that says nothing about it goes on with what the program did not do"
  MANUAL "cmake/variable/CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL.html#variable:CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the rule program-unjudged finds such a call in the text, for all systems and before anything runs, so it would find nothing more in files of ours"
  AGAIN "when that rule goes"
  WINDOWS CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY
  LINUX CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY
  MACOS CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY
  ANDROID CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY)

scfa_setting(unset-memory UNDECIDED compile "a value that nobody has set is named where a decision hangs on it" FOR everything
  WHY "the program does something else each time, and on each system"
  MANUAL "clang/MemorySanitizer.html#handling-external-code"
  UNPROVED LINUX BECAUSE "read in the manual: every library in the program has to be compiled with it, the one of C++ too, else it names what is right"
  AGAIN "when the memory tests have a C++ library of their own that is compiled with it"
  WINDOWS "-- it is for Linux and BSD alone (https://clang.llvm.org/docs/MemorySanitizer.html#supported-platforms)"
  LINUX -fsanitize=memory
  MACOS "-- it is for Linux and BSD alone (https://clang.llvm.org/docs/MemorySanitizer.html#supported-platforms)"
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(waiting-in-a-hurry UNDECIDED compile "a function that may not wait, and asks for memory or a lock, is named" FOR everything
  WHY "the sound breaks off when its thread waits"
  MANUAL "llvm/clang/docs/RealtimeSanitizer.md#usage"
  UNPROVED LINUX MACOS BECAUSE "read in the manual: it looks only at functions with the attribute nonblocking, and none of ours has it"
  AGAIN "when the function that fills the sound has that attribute"
  WINDOWS "-- the manual names no Windows (https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/docs/RealtimeSanitizer.md)"
  LINUX -fsanitize=realtime
  MACOS -fsanitize=realtime
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(calls-to-the-wrong-kind UNDECIDED compile "a call or a cast to an object of another class ends the program" FOR everything
  WHY "old casts of the engine could hide one"
  MANUAL "clang/ControlFlowIntegrity.html#bad-cast-checking"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "read in the manual: it needs a link across all files. The look at undefined behaviour (row undefined-behaviour) names a wrong class at each call and each cast down to a class with virtual functions"
  AGAIN "when somebody plants a wrong cast that the look at undefined behaviour does not name"
  WINDOWS -fsanitize=cfi
  LINUX -fsanitize=cfi
  MACOS -fsanitize=cfi
  ANDROID -fsanitize=cfi)

scfa_setting(memory-by-tags UNDECIDED compile "memory that is not the program's is found by a tag in the address" FOR everything
  WHY "it takes less memory than AddressSanitizer, so a whole game on a phone could run with it"
  MANUAL "clang/HardwareAssistedAddressSanitizerDesign.html#comparison-with-addresssanitizer"
  UNPROVED ANDROID BECAUSE "read in the manual: it is for ARM64 with Android or Linux, and no preset runs our tests there"
  AGAIN "when the tests run on a phone or its emulator"
  WINDOWS "-- it puts tags into the addresses of ARM64, and has another way with less use on x64 (https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html#supported-architectures)"
  LINUX "-- it puts tags into the addresses of ARM64, and has another way with less use on x64 (https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html#supported-architectures)"
  MACOS "-- it puts tags into the addresses of ARM64, and has another way with less use on x64 (https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html#supported-architectures)"
  ANDROID -fsanitize=hwaddress)

scfa_setting(inputs-that-nobody-wrote UNDECIDED compile "a program of its own calls a reader of files with ever new inputs, and keeps those that reach new code" FOR everything
  WHY "a replay, a map or a mod comes from a stranger, and its reader may not break"
  MANUAL "llvm/llvm/docs/LibFuzzer.md#fuzz-target"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "read in the manual: each reader needs a program of its own, and no reader of ours has one"
  AGAIN "when the reader of recorded games has such a program"
  WINDOWS -fsanitize=fuzzer
  LINUX -fsanitize=fuzzer
  MACOS -fsanitize=fuzzer
  ANDROID -fsanitize=fuzzer)
