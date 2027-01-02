# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The manuals of the build tools, by a short name that the rows of this folder begin their MANUAL with: <name>/<page>#<section>.
# Each is of the release that tools.cmake names, so a raise moves every link. In a manual that is a source file, which has no
# sections, what follows # is a word of that file.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row
#
# scfa_manual(<name> <address: <release>, or <docs> for the first release of its minor version, or <minor> for that version>
#   <system> <tool> of tools.cmake, LIBRARY <library> for one of its libraries "<what it is>")

scfa_manual(clang https://releases.llvm.org/<docs>/tools/clang/docs LINUX llvm "the compiler, and its drivers clang and clang-cl")
scfa_manual(clang-tools https://releases.llvm.org/<docs>/tools/clang/tools/extra/docs LINUX llvm "clang-tidy")
scfa_manual(libcxx https://releases.llvm.org/<docs>/projects/libcxx/docs LINUX llvm "the C++ library of LLVM")
scfa_manual(llvm https://github.com/llvm/llvm-project/blob/llvmorg-<release> LINUX llvm
  "the sources of compiler and linkers, for what no page describes")
scfa_manual(msvc https://learn.microsoft.com/en-us/cpp/build/reference LINUX llvm
  "Microsoft's options, whose meaning clang-cl and lld-link take over")
scfa_manual(ld-apple https://keith.github.io/xcode-man-pages/ld.1.html LINUX llvm "Apple's linker, which comes with Xcode")
scfa_manual(sanitizers https://github.com/google/sanitizers/wiki LINUX llvm "what the sanitizers read when a program starts")
scfa_manual(ccache https://ccache.dev/manual/<release>.html ALL ccache "the compiler cache")
scfa_manual(cmake https://cmake.org/cmake/help/v<minor> ALL cmake "CMake and CTest")
scfa_manual(ninja https://github.com/ninja-build/ninja/blob/v<release> ALL ninja "the sources of Ninja, whose manual does not name each option")
scfa_manual(googletest https://github.com/google/googletest/blob/v<release> LIBRARY googletest "the guide of GoogleTest")
