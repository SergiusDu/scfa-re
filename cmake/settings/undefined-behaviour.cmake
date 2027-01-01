# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which kinds of what C++ leaves undefined the memory tests look for, and which not yet. None of it is in a released game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row

# The four parts that are left out name 31 places that the tests reach. Each part comes when its places are cured:
# https://github.com/Draiget/scfa-re/blob/master/docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined
scfa_setting(undefined-behaviour TAKEN compile "stops where a program does what C++ leaves undefined: a number that is too large for \
its type, a shift past the end, a wrong enum, a call by a pointer to another kind of function" FOR everything WHEN ASAN
  WHY "a compiler may compute anything there, another one on each system. It is no form of its own, as the memory tests run the same code"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#usage"
    "clang/UndefinedBehaviorSanitizer.html#available-checks"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF c7518e70f9ee WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "nine planted faults are named, and 50 places in 20 files were. 217 of 218 tests pass with those known"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  PROOF MACOS OF 613a0b941c91 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "nine planted faults are named"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED WINDOWS BECAUSE "the earlier planted faults ran under the Microsoft ABI. The GNU Windows diagnostic build still needs a native run"
  UNPROVED ANDROID BECAUSE "no preset runs the tests under a sanitizer there (CMakePresets.json)"
  WINDOWS -fsanitize=undefined -fsanitize-trap=undefined
  LINUX -fsanitize=undefined -fno-sanitize-recover=undefined
  MACOS -fsanitize=undefined -fno-sanitize-recover=undefined
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")
scfa_setting(undefined-behaviour-link TAKEN link "the linker adds the runtime of the look at undefined behaviour" FOR everything WHEN ASAN
  WHY "the runtime has to be in the program, and says what was undefined and where"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#usage"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 962b74133152 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "the report says what was undefined, with its function and line"
    NOT "what it costs"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF e497c4b7b809 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "the report says what was undefined, with its function and line"
    NOT "what it costs"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  WINDOWS "-- nobody has linked its runtime beside that of AddressSanitizer there. The program stops by an instruction and says no reason (docs/measurements/BUILD_OPTIONS.md)"
  LINUX -fsanitize=undefined
  MACOS -fsanitize=undefined
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-float-division REFUSED compile "stops where a number with a fraction is divided by zero" FOR everything WHEN ASAN
  WHY "clang defines the result, infinity, and the arithmetic of the simulation needs it"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  PROOF LINUX OF 90dbf7d9a98d WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "ten places divide so on purpose"
    NOT "a place where it was a mistake"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "nobody has tried it there. The places are in sources that every system compiles"
  AGAIN "when no source divides by zero on purpose any more"
  WINDOWS -fsanitize=float-divide-by-zero
  LINUX -fsanitize=float-divide-by-zero
  MACOS -fsanitize=float-divide-by-zero
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-classes UNDECIDED compile "stops where an object is used as a class that it is not" FOR everything WHEN ASAN
  WHY "it names true faults, and 56 programs do not link with it"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  PROOF LINUX OF 4f073f1d3b93 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "it names the global of issue 900 in 19 tests"
    NOT "what 70 of 218 tests do, as their programs did not link"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "nobody has tried it there"
  AGAIN "when issues 900 and 1016 are cured and a source makes the type information of moho::UserEntity"
  WINDOWS -fsanitize=vptr
  LINUX -fsanitize=vptr
  MACOS -fsanitize=vptr
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-local-arrays UNDECIDED compile "stops at an index past the end of an array whose size the compiler sees only while it optimizes" FOR everything WHEN ASAN
  WHY "it was tried beside undefined-classes, whose faults ended most tests first"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "on Linux no test stopped for it, and 89 of 218 did not come to their cases. No test plants one"
  AGAIN "when it runs without undefined-classes, with a planted fault"
  WINDOWS -fsanitize=local-bounds
  LINUX -fsanitize=local-bounds
  MACOS -fsanitize=local-bounds
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-null-words UNDECIDED compile "stops where a pointer that is declared never to be null is null" FOR everything WHEN ASAN
  WHY "it reads words as _Nonnull, and no source of ours has one"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it can find nothing without these words"
  AGAIN "when a header of ours declares pointers with _Nonnull"
  WINDOWS -fsanitize=nullability
  LINUX -fsanitize=nullability
  MACOS -fsanitize=nullability
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")
