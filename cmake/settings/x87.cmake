# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The software x87 (src/legacy/math/x87): options that its files have for themselves. The form of a row:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row
#
# GUARDED(speed): every row here, and that they are the source files' own.
#   Why: a source file's options follow the target's and the directory's, so they win whatever the build sets, and each
#     target that compiles the files gets the same: the game, its tests and the comparison with an Intel CPU.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings
#   Guard: x87_compile_commands names each option in its own list and reads the final command of every target:
#     https://github.com/Draiget/scfa-re/blob/master/cmake/engine/gates/check-x87-commands.cmake
#   To change it: compare the bits (scfa_x87_soft_digest, scfa_x87_fast_proof) and the time of every routine, then
#     update this file, the doc entry and the guard together.

scfa_setting(x87-optimize TAKEN compile "the software x87 is optimized for speed in every build but Debug" FOR x87 UNLESS AS_WRITTEN
  WHY "these are the most called routines of the simulation, so they are fast also where other files are built for looking for faults"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-O"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 31abf558d12b WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -O3
  LINUX -O3
  MACOS -O3
  ANDROID -O3)

scfa_setting(x87-errno TAKEN compile "no routine of the software x87 reads errno" FOR x87
  WHY "a square root needs no call beside its instruction. Other files keep errno"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-math-errno"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 7c4d73c10189 WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the kernels use builtins without errno, so the code is the same"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -fno-math-errno
  LINUX -fno-math-errno
  MACOS -fno-math-errno
  ANDROID -fno-math-errno)

scfa_setting(x87-align-functions TAKEN compile "each routine of the software x87 starts on a fetch boundary" FOR x87
  WHY "a routine then starts on a boundary that the processor fetches whole"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-falign-functions"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF fae7396b7f2e WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -falign-functions=64
  LINUX -falign-functions=64
  MACOS -falign-functions=64
  ANDROID -falign-functions=64)

scfa_setting(x87-align-loops TAKEN compile "each loop of the software x87 starts on a fetch boundary" FOR x87
  WHY "a loop then starts on a boundary that the processor fetches whole"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-falign-loops"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 2d136c17e1df WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the fast paths have no loops, and the exact model took the same time"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 "-- LLVM cannot write the table that unwinds the stack around an aligned place inside a function (https://github.com/llvm/llvm-project/issues/47432)"
  LINUX -falign-loops=32
  MACOS -falign-loops=32
  ANDROID -falign-loops=32)

scfa_setting(x87-unroll TAKEN compile "the loops of the exact model are unrolled" FOR x87
  WHY "for the loops of the exact model, on compilers that unroll less by themselves"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-funroll-loops"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF c2cd66839449 WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the fast paths have no loops, and the exact model took the same time"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -funroll-loops
  LINUX -funroll-loops
  MACOS -funroll-loops
  ANDROID -funroll-loops)

scfa_setting(x87-visibility TAKEN compile "calls between the routines of the software x87 stay direct" FOR x87
  WHY "in a library each call between the files would go through a table"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fvisibility"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 6b819dde6c0b WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "in an executable the code is the same"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 "-- a function is hidden there unless it is exported (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  LINUX -fvisibility=hidden
  MACOS -fvisibility=hidden
  ANDROID -fvisibility=hidden)

scfa_setting(x87-no-stack-guard TAKEN compile "the software x87 has no check of buffers that it does not have" FOR x87
  WHY "a distribution or the NDK turns it on, for a store and a compare in each call. The files handle numbers only, and have no buffer that input could overrun"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-stack-protector"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 01c66ecc0a12 WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -fno-stack-protector
  LINUX -fno-stack-protector
  MACOS -fno-stack-protector
  ANDROID -fno-stack-protector)

scfa_setting(x87-no-fill TAKEN compile "the software x87 does not fill a variable that it sets anyway" FOR x87
  WHY "a distribution or the NDK may fill each local before its first use. The files handle numbers only"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ftrivial-auto-var-init"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 9ae0c6ab6577 WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing that could be measured on an Apple M4"
    NOT "the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -ftrivial-auto-var-init=uninitialized
  LINUX -ftrivial-auto-var-init=uninitialized
  MACOS -ftrivial-auto-var-init=uninitialized
  ANDROID -ftrivial-auto-var-init=uninitialized)

scfa_setting(x87-inline TAKEN compile "the exact model of the software x87 is in few functions" FOR x87
  WHY "with the limit of the compiler the exact model is many functions that call each other"
  MANUAL "llvm/llvm/lib/Analysis/InlineCost.cpp#inline-threshold"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 8a38ec1debcd WITH "apple-clang unknown" ON 2026-12-24
    GIVES "the exact routines with a transcendental instruction take 4 to 11 % fewer cycles"
    NOT "the fast paths: nothing. A limit of 2500 gains less, one of 10000 no more"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 "-mllvm -inline-threshold=5000"
  LINUX "-mllvm -inline-threshold=5000"
  MACOS "-mllvm -inline-threshold=5000"
  ANDROID "-mllvm -inline-threshold=5000")

scfa_setting(x87-outline TAKEN compile "no piece of a fast path becomes a call" FOR x87
  WHY "the compiler may move equal pieces of several routines into one function, and call it from inside the fast path"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-moutline"
  GUARD cmake/engine/gates/check-x87-shape.cmake
  PROOF MACOS OF c6d5a98c5abd WITH "apple-clang unknown" ON 2026-12-24
    GIVES "parts of five rare cases stay where they are, which Apple's clang moved into ten shared functions"
    NOT "the fast paths: nothing that could be measured"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX+ARM64 ANDROID+ARM64 BECAUSE "measured on an Apple M4 only"
  UNPROVED WINDOWS+ARM64 BECAUSE "no program of this build runs there yet"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -mno-outline
  LINUX "-- it is for ARM64 only (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  LINUX+ARM64 -mno-outline
  MACOS -mno-outline
  ANDROID -mno-outline
  ANDROID+X64 "-- it is for ARM64 only (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)")

scfa_setting(x87-interposition TAKEN compile "a routine of the software x87 may be inlined into another" FOR x87
  WHY "in a library for ELF another one could replace the function, so the compiler does not inline it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsemantic-interposition"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  UNPROVED LINUX ANDROID BECAUSE "the page of the software x87 calls the effect none, and does not say on which system"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 "-- the compiler does it for ELF programs only (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  LINUX -fno-semantic-interposition
  MACOS "-- the compiler does it for ELF programs only (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  ANDROID -fno-semantic-interposition)

scfa_setting(x87-plt TAKEN compile "the software x87 calls the compiler runtime directly" FOR x87
  WHY "a call of the compiler runtime through the table of a library costs a jump more"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fplt"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  UNPROVED LINUX+X64 ANDROID+X64 BECAUSE "the page of the software x87 calls it not measured"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 "-- the compiler does it for ELF programs only (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  LINUX -fno-plt
  LINUX+ARM64 "-- a call there would load an address first (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  MACOS "-- the compiler does it for ELF programs only (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  ANDROID "-- a call there would load an address first (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  ANDROID+X64 -fno-plt)

# ---- Tried, and left out ----

scfa_setting(x87-fused-constants REFUSED compile "a constant is loaded, not built from up to five instructions" FOR x87
  WHY "it is a name inside the compiler, and the aligned tables of the sources cure the same"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-Xclang"
  PROOF MACOS OF 964b158167c4 WITH "apple-clang unknown" ON 2026-12-24
    GIVES "nothing with the tables"
    NOT "without the tables it cures the constants as well"
    SEEN "docs/development/X87_MATH.md#left-out"
  AGAIN "when the tables go"
  MACOS "-Xclang -target-feature -Xclang -fuse-literals")
scfa_setting(x87-own-processor REFUSED compile "the files of the software x87 are compiled for a processor of their own" FOR x87
  WHY "ThinLTO inlines a function only into one with the same options for the processor, so the routines stay calls"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-mcpu"
  PROOF MACOS OF 7e05ac31b0eb WITH "llvm unknown" ON 2026-12-24
    GIVES "nothing that was seen"
    NOT "six routines stay calls, with 13 to 18 instructions more for each call"
    SEEN "docs/development/X87_MATH.md#left-out"
  AGAIN "when all files of the simulation have the same processor"
  MACOS -mcpu=apple-m1)
scfa_setting(x87-align-jumps REFUSED compile "the target of a jump starts on a fetch boundary" FOR x87
  WHY "clang knows the option and does nothing with it"
  MANUAL "llvm/clang/include/clang/Options/Options.td#falign_jumps_EQ"
  PROOF MACOS OF cc8fd47969ba WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "nothing: it stands in the group of options of GCC that clang ignores"
    NOT "clang warns of it (-Wignored-optimization-argument), which would stop the build"
    SEEN "https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/include/clang/Options/Options.td#L7493"
  AGAIN "when it leaves that group"
  MACOS -falign-jumps=32)
