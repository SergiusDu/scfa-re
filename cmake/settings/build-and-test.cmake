# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# CMake, CTest and Ninja: what every build and every test run is started with. The files that start them hold the same words
# (cmake/launch, CMakePresets.json, CMakeLists.txt), and cmake/launch/check-option-rows.cmake compares them.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row


scfa_setting(test-output TAKEN test "a test that fails shows what it printed"
  WHY "else its output is in a file of a computer that is gone when somebody reads the log"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-output-on-failure"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the manual"
  WINDOWS --output-on-failure
  LINUX --output-on-failure
  MACOS --output-on-failure
  ANDROID --output-on-failure)

scfa_setting(test-some TAKEN test "a choice that fits no test is a failure"
  WHY "a renamed test would be left out, and the run would be green"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-no-tests"
  GUARD cmake/launch/check-files.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the manual"
  WINDOWS --no-tests=error
  LINUX --no-tests=error
  MACOS --no-tests=error
  ANDROID --no-tests=error)

scfa_setting(test-side-by-side TAKEN test "as many tests at once as the computer has processors"
  WHY "each test is a program of its own, and most take less than a second"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-parallel"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the numbers"
  WINDOWS --parallel
  LINUX --parallel
  MACOS --parallel
  ANDROID --parallel)

scfa_setting(test-no-limit TAKEN test "no test is ended because of its time"
  WHY "a busy computer is slower, and a limit fails a test that is right. CTest has one of 25 minutes by itself"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-timeout"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "docs/rules/every-program-fails-early-loudly-and-never-stalls.md says why. Nobody has counted the tests that it ended"
  WINDOWS --timeout
  LINUX --timeout
  MACOS --timeout
  ANDROID --timeout)

scfa_setting(test-choice TAKEN test "which build folder, and which of its tests"
  WHY "a run names what it is about"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-test-dir"
    "cmake/manual/ctest.1.html#cmdoption-ctest-R"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it chooses tests, and changes none"
  WINDOWS --test-dir --preset -R -L -LE --rerun-failed --show-only --verbose
  LINUX --test-dir --preset -R -L -LE --rerun-failed --show-only --verbose
  MACOS --test-dir --preset -R -L -LE --rerun-failed --show-only --verbose
  ANDROID --test-dir --preset -R -L -LE --rerun-failed --show-only --verbose)

scfa_setting(build-goes-on TAKEN build "a build of the tests goes on after a file that does not compile"
  WHY "one run then names all faults"
  MANUAL "ninja/src/ninja.cc#failures_allowed"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the runs that it saved"
  WINDOWS -k
  LINUX -k
  MACOS -k
  ANDROID -k)

scfa_setting(standard-is-kept TAKEN configure "a compiler that does not know the standard of C++ stops the configure"
  WHY "CMake would take an older one without a word"
  MANUAL "cmake/variable/CMAKE_CXX_STANDARD_REQUIRED.html#variable:CMAKE_CXX_STANDARD_REQUIRED"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the manual"
  WINDOWS CMAKE_CXX_STANDARD_REQUIRED=ON
  LINUX CMAKE_CXX_STANDARD_REQUIRED=ON
  MACOS CMAKE_CXX_STANDARD_REQUIRED=ON
  ANDROID CMAKE_CXX_STANDARD_REQUIRED=ON)

scfa_setting(no-extensions-of-gnu TAKEN configure "no extension of GNU in the standard"
  WHY "each compiler then reads the sources alike"
  MANUAL "cmake/variable/CMAKE_CXX_EXTENSIONS.html#variable:CMAKE_CXX_EXTENSIONS"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the manual"
  WINDOWS CMAKE_CXX_EXTENSIONS=OFF
  LINUX CMAKE_CXX_EXTENSIONS=OFF
  MACOS CMAKE_CXX_EXTENSIONS=OFF
  ANDROID CMAKE_CXX_EXTENSIONS=OFF)

scfa_setting(commands-are-written TAKEN configure "every command that compiles is written into compile_commands.json"
  WHY "the gate judges them (cmake/options/check-settings.cmake), and editors read them"
  MANUAL "cmake/variable/CMAKE_EXPORT_COMPILE_COMMANDS.html#variable:CMAKE_EXPORT_COMPILE_COMMANDS"
  GUARD cmake/options/check-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the gate stops without the file"
  WINDOWS CMAKE_EXPORT_COMPILE_COMMANDS=ON
  LINUX CMAKE_EXPORT_COMPILE_COMMANDS=ON
  MACOS CMAKE_EXPORT_COMPILE_COMMANDS=ON
  ANDROID CMAKE_EXPORT_COMPILE_COMMANDS=ON)

scfa_setting(no-modules TAKEN configure "no source is looked through for modules of C++"
  WHY "the engine has none, and the look is one more program for each source"
  MANUAL "cmake/variable/CMAKE_CXX_SCAN_FOR_MODULES.html#variable:CMAKE_CXX_SCAN_FOR_MODULES"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has timed the look"
  WINDOWS CMAKE_CXX_SCAN_FOR_MODULES=OFF
  LINUX CMAKE_CXX_SCAN_FOR_MODULES=OFF
  MACOS CMAKE_CXX_SCAN_FOR_MODULES=OFF
  ANDROID CMAKE_CXX_SCAN_FOR_MODULES=OFF)

scfa_setting(no-precompiled-headers TAKEN configure "no precompiled header in a build with the compiler cache"
  WHY "the cache compares the whole text of a source, and with such a header the compiler would read that in the place of the headers"
  MANUAL "cmake/variable/CMAKE_DISABLE_PRECOMPILE_HEADERS.html#variable:CMAKE_DISABLE_PRECOMPILE_HEADERS"
  PROOF MACOS OF 542a0bca3dbc WITH "apple-clang unknown" ON 2026-12-23
    GIVES "the same bytes: 41 of 41 sources of the simulation"
    NOT "a source that is not in the cache takes 0.4 s more of processor time"
    SEEN "docs/reference/SWITCHES.md#compiler-cache"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "the page does not say on which system the bytes were compared"
  WINDOWS CMAKE_DISABLE_PRECOMPILE_HEADERS=ON
  LINUX CMAKE_DISABLE_PRECOMPILE_HEADERS=ON
  MACOS CMAKE_DISABLE_PRECOMPILE_HEADERS=ON
  ANDROID CMAKE_DISABLE_PRECOMPILE_HEADERS=ON)

scfa_setting(links-one-by-one TAKEN configure "a release links one program at a time"
  WHY "that of ThinLTO uses every processor, and two may not fit the memory of GitHub's Mac"
  MANUAL "cmake/variable/CMAKE_JOB_POOLS.html#variable:CMAKE_JOB_POOLS"
    "cmake/variable/CMAKE_JOB_POOL_LINK.html#variable:CMAKE_JOB_POOL_LINK"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared memory and time of two links at once"
  WINDOWS CMAKE_JOB_POOLS=link=1 CMAKE_JOB_POOL_LINK=link
  LINUX CMAKE_JOB_POOLS=link=1 CMAKE_JOB_POOL_LINK=link
  MACOS CMAKE_JOB_POOLS=link=1 CMAKE_JOB_POOL_LINK=link
  ANDROID CMAKE_JOB_POOLS=link=1 CMAKE_JOB_POOL_LINK=link)

scfa_setting(warnings-of-cmake-stop TAKEN configure "what CMake warns of ends the run: an old way, a warning for the author, an option for a whole folder, a variable that nobody has set"
  WHY "in a script such a warning went by, and the script ended well. A CMake that is newer than ours only warns, as it calls more things old"
  MANUAL "cmake/command/cmake_diagnostic.html#command:cmake_diagnostic"
    "cmake/manual/cmake-diagnostics.7.html#diagnostic:CMD_AUTHOR"
  GUARD tests/launch/BuildRules.cpp
  PROOF MACOS OF a797d274a85e WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "a script that warns ends with 1, and ended with 0"
    NOT "a script still goes on to its last line before it ends"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-cmake-warns-of"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  WINDOWS CMD_AUTHOR=SEND_ERROR CMD_UNINITIALIZED=SEND_ERROR
  LINUX CMD_AUTHOR=SEND_ERROR CMD_UNINITIALIZED=SEND_ERROR
  MACOS CMD_AUTHOR=SEND_ERROR CMD_UNINITIALIZED=SEND_ERROR
  ANDROID CMD_AUTHOR=SEND_ERROR CMD_UNINITIALIZED=SEND_ERROR)

scfa_setting(unread-options-stop TAKEN configure "an option -D that no file reads stops the configure"
  WHY "a misspelt one would change nothing, and give another build than somebody asked for"
  MANUAL "cmake/manual/cmake-presets.7.html#cmakepresets-configurepresets-errors-unusedcli"
  GUARD tests/launch/OptimizeRules.cpp
  PROOF MACOS OF ec423d1a070c WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "the configure ends with 1 and names the option"
    NOT "the same words a second time pass, as the folder has kept the value: `scfa` lets CMake forget it first"
    SEEN "docs/measurements/BUILD_OPTIONS.md#an-option-that-no-file-reads"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  WINDOWS unusedCli=true
  LINUX unusedCli=true
  MACOS unusedCli=true
  ANDROID unusedCli=true)

scfa_setting(no-circles TAKEN configure "static libraries that need each other in a circle stop the configure"
  WHY "CMake lets them pass. A layer of the engine could then use one above it, and nobody would see it"
  MANUAL "cmake/prop_gbl/GLOBAL_DEPENDS_NO_CYCLES.html#prop_gbl:GLOBAL_DEPENDS_NO_CYCLES"
  PROOF MACOS OF 980c055dbf79 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "two planted libraries in a circle end the configure, which names both"
    NOT "the project has none, so nothing had to be cured"
    SEEN "docs/measurements/BUILD_OPTIONS.md#libraries-in-a-circle"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  WINDOWS GLOBAL_DEPENDS_NO_CYCLES=ON
  LINUX GLOBAL_DEPENDS_NO_CYCLES=ON
  MACOS GLOBAL_DEPENDS_NO_CYCLES=ON
  ANDROID GLOBAL_DEPENDS_NO_CYCLES=ON)

scfa_setting(made-files-are-inputs TAKEN build "a source that reads a made file, and does not name it as an input, fails a test"
  WHY "it is not compiled again when that file changes, or is compiled before it is there"
  MANUAL "ninja/doc/manual.asciidoc#missingdeps"
  GUARD cmake/programs/test-programs.cmake
  PROOF MACOS OF d4d0efa08d36 WITH "ninja 1.13.2" ON 2026-12-25
    GIVES "a planted reader is named, and Ninja ends with 3"
    NOT "it knows only what this folder has compiled. In the 2526 steps of the tests for macOS there was none"
    SEEN "docs/measurements/BUILD_OPTIONS.md#made-files-that-nobody-names"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "the test made_files looks there too, and nobody has planted one"
  WINDOWS "-t missingdeps"
  LINUX "-t missingdeps"
  MACOS "-t missingdeps"
  ANDROID "-t missingdeps")

scfa_setting(tests-without-a-case TAKEN test "a program of GoogleTest that has no case, or whose filter names none, fails"
  WHY "a case with another name, or whose file is no longer linked, would pass without having run"
  MANUAL "googletest/docs/advanced.md#GTEST_FAIL_IF_NO_TEST_LINKED"
    "googletest/docs/advanced.md#GTEST_FAIL_IF_NO_TEST_SELECTED"
  GUARD tests/launch/PartRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the guard plants it in the text of our file. No page of ours shows a program that failed by it"
  WINDOWS GTEST_FAIL_IF_NO_TEST_LINKED=1 GTEST_FAIL_IF_NO_TEST_SELECTED=1
  LINUX GTEST_FAIL_IF_NO_TEST_LINKED=1 GTEST_FAIL_IF_NO_TEST_SELECTED=1
  MACOS GTEST_FAIL_IF_NO_TEST_LINKED=1 GTEST_FAIL_IF_NO_TEST_SELECTED=1
  ANDROID GTEST_FAIL_IF_NO_TEST_LINKED=1 GTEST_FAIL_IF_NO_TEST_SELECTED=1)

scfa_setting(names-in-a-report TAKEN test "a report of a sanitizer names the function and the line of each address"
  WHY "bare addresses tell nobody where the fault is, and are others in each build"
  MANUAL "clang/AddressSanitizer.html#symbolizing-the-reports"
  GUARD tests/launch/PartRules.cpp
  PROOF LINUX OF 72a502c15982 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "each line of a report has its function, file and line. Without it 22 reports had bare addresses only"
    NOT "what it costs: a report ends the test"
    SEEN "docs/measurements/BUILD_OPTIONS.md#names-in-a-report"
  WINDOWS "-- the runtime asks the system there (https://github.com/llvm/llvm-project/blob/main/compiler-rt/lib/sanitizer_common/sanitizer_symbolizer_win.cpp)"
  LINUX ASAN_SYMBOLIZER_PATH=<llvm-symbolizer> TSAN_SYMBOLIZER_PATH=<llvm-symbolizer>
  MACOS "-- the runtime finds atos of the system by itself (https://github.com/llvm/llvm-project/blob/main/compiler-rt/lib/sanitizer_common/sanitizer_symbolizer_posix_libcdep.cpp)"
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(tests-not-again TAKEN test "ctest gets the names of the tests that have not passed with what they would read now, and writes down how each \
one ends, with all that it printed"
  WHY "a test that passed would say again what it has said. What it read is known by its content, in a record of our own: tests-passed.txt"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-tests-from-file"
    "cmake/manual/ctest.1.html#cmdoption-ctest-output-junit"
    "cmake/manual/ctest.1.html#cmdoption-ctest-test-output-size-passed"
  GUARD tests/launch/passed-tests.cmake
  PROOF MACOS OF 491a454a1711 WITH "cmake 4.5.2" ON 2026-12-26
    GIVES "with nothing changed 31 of 225 tests run, in 6 s. All of them take 256 s"
    NOT "a change of the engine: all programs that have it link again, so their tests run"
    SEEN "docs/measurements/BUILD_OPTIONS.md#tests-that-passed"
  UNPROVED WINDOWS LINUX BECAUSE "the test passed_tests shows there that it leaves the right ones out, and no second run was timed"
  UNPROVED ANDROID BECAUSE "no preset runs the tests there"
  WINDOWS "--tests-from-file <file>" "--output-junit <file>" "--test-output-size-passed 0"
  LINUX "--tests-from-file <file>" "--output-junit <file>" "--test-output-size-passed 0"
  MACOS "--tests-from-file <file>" "--output-junit <file>" "--test-output-size-passed 0"
  ANDROID "--tests-from-file <file>" "--output-junit <file>" "--test-output-size-passed 0")

scfa_setting(tests-by-their-stamps REFUSED test "ctest itself leaves out each test whose stamp is newer than the files of its row"
  WHY "a test that failed last time can be left out, as its stamp is there too. Row tests-not-again does it by the content"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-out-of-date"
  PROOF MACOS OF 8006617f8865 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "a test passes, fails in the next run, and is left out of the third one, which says that no test was found"
    NOT "stamps read no file, and ours reads all of them, which takes less than a second"
    SEEN "docs/measurements/BUILD_OPTIONS.md#tests-that-passed"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "ctest is the same there, and nobody has run it"
  AGAIN "ctest writes a stamp only for a test that passed, and compares contents"
  WINDOWS --out-of-date
  LINUX --out-of-date
  MACOS --out-of-date
  ANDROID --out-of-date)

scfa_setting(searches-must-find REFUSED configure "each find_program and find_library stops when it finds nothing"
  WHY "our rule way-find says it for our own files"
  MANUAL "cmake/variable/CMAKE_FIND_REQUIRED.html#variable:CMAKE_FIND_REQUIRED"
  PROOF MACOS OF db8ce2ecec39 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "a configure stops in a file of CMake, which looks for a program that macOS does not have"
    NOT "whether other modules stop too was not looked at"
    SEEN "docs/measurements/BUILD_OPTIONS.md#searches-that-must-find-something"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  AGAIN "when the modules of CMake say OPTIONAL where they may find nothing"
  WINDOWS CMAKE_FIND_REQUIRED=ON
  LINUX CMAKE_FIND_REQUIRED=ON
  MACOS CMAKE_FIND_REQUIRED=ON
  ANDROID CMAKE_FIND_REQUIRED=ON)

scfa_setting(libraries-are-targets REFUSED configure "a library that is no target stops the configure"
  WHY "a misspelt target is found by CMake and not by the linker"
  MANUAL "cmake/variable/CMAKE_LINK_LIBRARIES_ONLY_TARGETS.html#variable:CMAKE_LINK_LIBRARIES_ONLY_TARGETS"
  PROOF MACOS OF ca3f6efb3d41 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "five calls stop, all of them for libraries of macOS that are there"
    NOT "no fault of ours was among them, and the linker names a misspelt one too"
    SEEN "docs/measurements/BUILD_OPTIONS.md#libraries-that-are-no-targets"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  AGAIN "when each library of the systems has a target of ours"
  WINDOWS CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON
  LINUX CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON
  MACOS CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON
  ANDROID CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON)

scfa_setting(environment-by-digest REFUSED configure "a folder that was configured with another compiler, SDK or variable is started anew by CMake"
  WHY "our own look at the compiler (scfa_other_compiler) could go"
  MANUAL "cmake/variable/CMAKE_SYSTEM_ENVIRONMENT_ID.html#variable:CMAKE_SYSTEM_ENVIRONMENT_ID"
  PROOF MACOS OF 02ae33a9bca6 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "the new start loses each option -D, and a configure that Ninja starts warns"
    NOT "what it gives a folder without options was not looked at"
    SEEN "docs/measurements/BUILD_OPTIONS.md#a-digest-of-the-environment"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  AGAIN "when a new start keeps the options -D of the folder"
  WINDOWS CMAKE_SYSTEM_ENVIRONMENT_ID=<digest> CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON
  LINUX CMAKE_SYSTEM_ENVIRONMENT_ID=<digest> CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON
  MACOS CMAKE_SYSTEM_ENVIRONMENT_ID=<digest> CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON
  ANDROID CMAKE_SYSTEM_ENVIRONMENT_ID=<digest> CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON)

scfa_setting(wrappers-of-the-compiler REFUSED configure "the program before the compiler or the linker is a wrapper and no launcher"
  WHY "the plan of Ninja could become smaller"
  MANUAL "cmake/prop_tgt/COMPILE_WRAPPERS.html#prop_tgt:COMPILE_WRAPPERS"
    "cmake/prop_tgt/INTERFACE_COMPILE_WRAPPERS.html#prop_tgt:INTERFACE_COMPILE_WRAPPERS"
  PROOF MACOS OF 1f2832d5ff41 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "it stands in the plan once for each source, as a launcher does"
    NOT "the time of a build was not measured, as the plan is the same"
    SEEN "docs/measurements/BUILD_OPTIONS.md#wrappers-of-the-compiler"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  AGAIN "when two programs have to stand before one compiler"
  WINDOWS "CMAKE_COMPILE_WRAPPER_<NAME>=<program>" "CMAKE_LINK_WRAPPER_<NAME>=<program>" "COMPILE_WRAPPERS=<name>" "LINK_WRAPPERS=<name>"
    "INTERFACE_COMPILE_WRAPPERS=<name>" "INTERFACE_LINK_WRAPPERS=<name>"
  LINUX "CMAKE_COMPILE_WRAPPER_<NAME>=<program>" "CMAKE_LINK_WRAPPER_<NAME>=<program>" "COMPILE_WRAPPERS=<name>" "LINK_WRAPPERS=<name>"
    "INTERFACE_COMPILE_WRAPPERS=<name>" "INTERFACE_LINK_WRAPPERS=<name>"
  MACOS "CMAKE_COMPILE_WRAPPER_<NAME>=<program>" "CMAKE_LINK_WRAPPER_<NAME>=<program>" "COMPILE_WRAPPERS=<name>" "LINK_WRAPPERS=<name>"
    "INTERFACE_COMPILE_WRAPPERS=<name>" "INTERFACE_LINK_WRAPPERS=<name>"
  ANDROID "CMAKE_COMPILE_WRAPPER_<NAME>=<program>" "CMAKE_LINK_WRAPPER_<NAME>=<program>" "COMPILE_WRAPPERS=<name>" "LINK_WRAPPERS=<name>"
    "INTERFACE_COMPILE_WRAPPERS=<name>" "INTERFACE_LINK_WRAPPERS=<name>")

scfa_setting(short-names-of-objects REFUSED configure "an object is called by a digest and not by the path of its source"
  WHY "the plan is smaller, and no name reaches the longest that Windows allows"
  MANUAL "cmake/variable/CMAKE_INTERMEDIATE_DIR_STRATEGY.html#variable:CMAKE_INTERMEDIATE_DIR_STRATEGY"
  PROOF WINDOWS OF d7bf98cd4a43 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "a configure writes the plan in 7.8 s, and in 9.9 s with the long names. Ninja reads both in 0.12 s"
    NOT "a fault of the compiler, the gates of the arithmetic and the profile would name a digest, and nobody could tell the source"
    SEEN "docs/measurements/BUILD_OPTIONS.md#short-names-of-objects"
  UNPROVED LINUX MACOS ANDROID BECAUSE "only the system with the longest names and the slowest plan was measured"
  AGAIN "when a name comes near 250 signs: today the longest has 193"
  WINDOWS CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT
  LINUX CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT
  MACOS CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT
  ANDROID CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT)

scfa_setting(linker-by-a-word-of-cmake REFUSED configure "CMake chooses the linker of LLVM by its own word, and not by an option in the flags"
  WHY "the flags would name one thing less"
  MANUAL "cmake/variable/CMAKE_LINKER_TYPE.html#variable:CMAKE_LINKER_TYPE"
  PROOF LINUX OF ff004e933214 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "nothing that was seen. By its source CMake writes the word that the flags have, -fuse-ld=lld"
    NOT "the trials of the rows read only the flags, take the linker of the system, and the configure stops"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-linker-by-a-word-of-cmake"
  AGAIN "when no link of ours is put together outside the targets of CMake"
  WINDOWS "-- its toolchain file names lld-link as CMAKE_LINKER (cmake/base/toolchains/clang-cl-common.cmake)"
  LINUX CMAKE_LINKER_TYPE=LLD
  MACOS "-- Xcode gives the linker (cmake/settings/tools.cmake)"
  ANDROID "-- the NDK asks for it by itself (cmake/base/toolchains/ndk.cmake)")

scfa_setting(faults-as-sarif REFUSED configure "what CMake finds wrong is also written in a form that GitHub reads"
  WHY "a fault of a configure would stand beside its line in a pull request"
  MANUAL "cmake/variable/CMAKE_EXPORT_SARIF.html#variable:CMAKE_EXPORT_SARIF"
  PROOF MACOS OF fd9ab060f63d WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "the file has each fault with all its words"
    NOT "each of ours has the same place in it, the line of cmake/base/marks/fault.cmake that ends the run"
    SEEN "docs/measurements/BUILD_OPTIONS.md#a-file-of-faults-for-github"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has tried it there, and it is CMake itself that does it"
  AGAIN "when a message of CMake can name the place that it is about"
  WINDOWS CMAKE_EXPORT_SARIF=ON --sarif-output=<file>
  LINUX CMAKE_EXPORT_SARIF=ON --sarif-output=<file>
  MACOS CMAKE_EXPORT_SARIF=ON --sarif-output=<file>
  ANDROID CMAKE_EXPORT_SARIF=ON --sarif-output=<file>)

scfa_setting(tests-in-another-order UNDECIDED test "the tests, and the cases in each program, run in another order each time"
  WHY "a case that passes only behind another one hides a fault, in itself or in the engine"
  MANUAL "cmake/manual/ctest.1.html#cmdoption-ctest-schedule-random"
  PROOF LINUX OF 5f020647e623 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "in three orders two of 209 tests fail, render_math and netlink, which pass in the order of their files"
    NOT "an order shows only a part: 11 and 3333 show one of the two, 222 shows both"
    SEEN "docs/measurements/BUILD_OPTIONS.md#tests-in-another-order"
  PROOF MACOS OF 90c45a5a3288 WITH "cmake 4.5.2" ON 2026-12-25
    GIVES "in two of four orders netlink fails"
    NOT "render_math passes here in all four"
    SEEN "docs/measurements/BUILD_OPTIONS.md#tests-in-another-order"
  UNPROVED WINDOWS ANDROID BECAUSE "nobody has tried it there"
  AGAIN "when the two programs that it names pass in any order"
  WINDOWS --schedule-random "--schedule-random-seed <number>" GTEST_SHUFFLE=1
  LINUX --schedule-random "--schedule-random-seed <number>" GTEST_SHUFFLE=1
  MACOS --schedule-random "--schedule-random-seed <number>" GTEST_SHUFFLE=1
  ANDROID --schedule-random "--schedule-random-seed <number>" GTEST_SHUFFLE=1)
