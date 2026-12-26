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
