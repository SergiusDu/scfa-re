# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Options that nobody has tried here yet, with what would decide each. No build has one of them. When one was tried, its row
# goes to the file of its effect, TAKEN or REFUSED, with the proof.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row


scfa_setting(undefined-behaviour UNDECIDED compile "what C++ leaves undefined is named where it happens" FOR everything
  WHY "a compiler may compute anything there, another one on each system"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#usage"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when a mode of its own ran the tests of the simulation with it"
  WINDOWS -fsanitize=undefined
  LINUX -fsanitize=undefined
  MACOS -fsanitize=undefined
  ANDROID -fsanitize=undefined)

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

scfa_setting(missing-dependencies UNDECIDED build "what a source reads of made files, and Ninja does not know, is named"
  WHY "such a source is not compiled again when the file changes"
  MANUAL "ninja/doc/manual.asciidoc#missingdeps"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when it ran in a finished build folder"
  WINDOWS "-t missingdeps"
  LINUX "-t missingdeps"
  MACOS "-t missingdeps"
  ANDROID "-t missingdeps")

scfa_setting(tidy-analyzer UNDECIDED lint "the static analyzer looks for null pointers, leaks and values that nobody set"
  WHY "it follows the ways through a function, which no warning does"
  MANUAL "clang-tools/clang-tidy/checks/list.html#clang-tidy-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has tried it in this project"
  AGAIN "when somebody has looked through what it names"
  WINDOWS clang-analyzer-*
  LINUX clang-analyzer-*
  MACOS clang-analyzer-*
  ANDROID clang-analyzer-*)
