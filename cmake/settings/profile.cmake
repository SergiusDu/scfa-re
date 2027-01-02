# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The profile: what recorded games ran, for the compiler. How one is made: cmake/launch/commands/profile.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row

# ---- Which stored profile a system takes: files in cmake/options/pgo, recorded with `scfa profile` ----
# A row of cmake/settings/processors.cmake can name one of its own. A file that is named here and is not there stops each
# configure, so a system without a recording gets a "-- <reason>", and cmake/settings/released.cmake decides whether
# people get it.
scfa_stored_profile(
  WINDOWS "-- the GNU Windows target needs its own recorded profile (https://github.com/Draiget/scfa-re/issues/1076)"
  LINUX headless-linux-x64.profdata
  LINUX+ARM64 headless-macos-arm64.profdata # the same software x87, and libc++ names its functions as on a Mac
  MACOS headless-macos-arm64.profdata
  ANDROID headless-macos-arm64.profdata # the same processor family and the same software x87
  ANDROID+X64 "-- only emulators run it (cmake/settings/processors.cmake)"
)

# ---- What it is used for, and how it is recorded ----

scfa_setting(profile TAKEN compile "optimized for what recorded games ran" FOR everything WHEN PROFILE
  WHY "the compiler lays out, inlines and unrolls by what the recorded games ran, not by a guess"
  MANUAL "clang/UsersManual.html#cmdoption-fprofile-use"
  GUARD cmake/options/pgo-share.cmake
  PROOF LINUX+X64 OF 18f392c49887 WITH "llvm 18.1.8" ON 2026-11-04
    GIVES "with ThinLTO, one simulation thread: 8.7 % less time in a game that was recorded, 16.4 % less in one that was not"
    NOT "it was not measured without ThinLTO. Code that no recorded game ran gains nothing"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  PROOF MACOS OF 184abab731d2 WITH "apple-clang 21.0.0" ON 2026-12-24
    GIVES "a step of the simulation takes 9 % less time with one worker, 12 % with four, in a game that was not recorded"
    NOT "one program differed from round to round by up to 7 %"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED ANDROID LINUX+ARM64 BECAUSE "nobody has timed a game there"
  UNPROVED WINDOWS BECAUSE "the stored Windows profile uses the Microsoft ABI. The GNU Windows profile must be recorded and checked on each processor"
  WINDOWS -fprofile-use=<profile>
  LINUX -fprofile-use=<profile>
  MACOS -fprofile-use=<profile>
  ANDROID -fprofile-use=<profile>)

# GUARDED(speed): a function that only its own file sees is found in the profile without the folder of that file.
#   Why, evidence, guard: cmake/options/pgo-names.cmake
scfa_setting(profile-names TAKEN compile "a profile fits every checkout" FOR everything WHEN PROFILE_NAMES
  WHY "the name of a function that only its own file sees holds the path of that file. Recorded in one folder and used in another it is compiled as if nobody had measured it, without a warning"
  MANUAL "llvm/llvm/lib/ProfileData/InstrProf.cpp#static-func-full-module-prefix"
  GUARD cmake/options/pgo-names.cmake
  PROOF LINUX+X64 OF 0644d2f61442 WITH "llvm 18.1.8" ON 2026-12-23
    GIVES "2,168 of 10,938 functions with 15.3 % of all counts are found in another folder too"
    NOT "nobody has timed a game with and without them"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED WINDOWS BECAUSE "the earlier result used Microsoft decorated names. The GNU Windows profile needs a fit check in two checkout paths"
  UNPROVED MACOS ANDROID LINUX+ARM64 BECAUSE "counted for Linux x64 only"
  WINDOWS "-mllvm -static-func-full-module-prefix=false"
  LINUX "-mllvm -static-func-full-module-prefix=false"
  MACOS "-mllvm -static-func-full-module-prefix=false"
  ANDROID "-mllvm -static-func-full-module-prefix=false")

# GUARDED(speed): the profile does not guess which instruction of the Lua interpreter follows which.
#   Why: each ends in a jump to the next one's function through a table (lua_TailDispatch). The compiler compared each
#     target with the likely ones first and copied them in, one into the other.
#   Evidence: a multiplication took 3,836 machine instructions in place of 35, and a game with AIs 1.1 % more in all than
#     with one large function; without the guess 4.3 % fewer (https://github.com/Draiget/scfa-re/commit/8e98a1a81d).
#   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/engine/lua-handler-sizes.cmake
#   To change it: count the instructions of the same recorded game with and without it.
scfa_setting(interpreter-jumps TAKEN compile "an instruction of the Lua interpreter jumps to the next without guessing it"
  FOR interpreter WHEN PROFILE
  WHY "a guess costs a comparison and a copy of the next instruction's code in each instruction"
  MANUAL "llvm/llvm/lib/Transforms/Instrumentation/PGOInstrumentation.cpp#disable-vp"
  GUARD cmake/engine/lua-handler-sizes.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the count of master was not repeated in this form of the build"
  X64 -mllvm=-disable-vp
  ARM64 -mllvm=-disable-vp
  X86 "-- the interpreter is one large function there (https://github.com/Draiget/scfa-re/blob/master/src/lua/LuaExecuteTail.inl)")

scfa_setting(names-by-source REFUSED link "a function that ThinLTO moves is named by its source, not by a number that changes" FOR everything
  WHEN PROFILE_NAMES THINLTO
  WHY "a virtual call with one target is no longer direct: two parts of LLVM name the function each in its own way"
  MANUAL "llvm/llvm/lib/Transforms/Utils/FunctionImportUtils.cpp#use-source-filename-for-promoted-locals"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX+X64 OF c85ada9a3d0a WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a name that stays when the file changes, so that a profile counted after inlining still finds the function"
    NOT "the configure stops: a call that has to be direct is not"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-name-of-the-source-for-a-function-that-thinlto-moves"
  UNPROVED LINUX+ARM64 WINDOWS MACOS BECAUSE "no trial there came as far as this option, or its log is gone"
  AGAIN "when WholeProgramDevirt.cpp of LLVM takes the name that the promotion gives"
  WINDOWS -Wl,-mllvm,-use-source-filename-for-promoted-locals
  LINUX -Wl,-mllvm,-use-source-filename-for-promoted-locals
  MACOS -Wl,-mllvm,-use-source-filename-for-promoted-locals)

scfa_setting(names-kept REFUSED link "a function that ThinLTO moves keeps its name where no other one has it" FOR everything
  WHEN PROFILE_NAMES THINLTO
  WHY "LLVM reads it only in a link with --lto-whole-program-visibility, a promise that nobody has shown our programs to keep"
  MANUAL "llvm/llvm/lib/LTO/LTO.cpp#AlwaysRenamePromotedLocals"
  PROOF LINUX OF e568f2a11507 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "nothing in a link of ours, by the source of LLVM"
    NOT "the names of virtual functions change as before"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-old-name-for-a-function-that-thinlto-moves"
  UNPROVED WINDOWS MACOS BECAUSE "the names were not looked at there"
  AGAIN "when it is shown that a direct call to a class of the C++ library stays right with that promise"
  WINDOWS -Wl,-mllvm,-always-rename-promoted-locals=false
  LINUX -Wl,-mllvm,-always-rename-promoted-locals=false
  MACOS -Wl,-mllvm,-always-rename-promoted-locals=false)

scfa_setting(no-detours REFUSED compile "a function of the engine is never replaced by one of another library" FOR engine
  WHEN OPTIMIZED
  WHY "the engine is compiled for programs, where the compiler takes that for granted"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-semantic-interposition"
  PROOF LINUX+X64 OF 1990e51c512c WITH "llvm 23.1.8" ON 2026-12-25
    GIVES "nothing: the machine code is the same"
    NOT "the client for Android, a library, was not looked at"
    SEEN "docs/measurements/BUILD_OPTIONS.md#detours-of-a-library-in-a-program-for-linux"
  AGAIN "when the engine becomes a library on Linux"
  LINUX+X64 -fno-semantic-interposition)

scfa_setting(profile-of-another-library TAKEN compile "names of Apple's C++ library are found as the NDK writes them"
  FOR everything WHEN PROFILE PROFILE_OF_APPLE
  WHY "the profile comes from macOS, whose C++ library names std::__1 and long long what the NDK names std::__ndk1 and long"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fprofile-remapping-file"
  GUARD cmake/options/pgo-share.cmake
  PROOF ANDROID+ARM64 OF ce6a35ff30d2 WITH "ndk 29.0.14206865" ON 2026-12-23
    GIVES "in a sample of eight functions it found seven, and three without it"
    NOT "nobody has timed a game with it"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED ANDROID+X64 BECAUSE "only emulators run it, and it takes no profile"
  WINDOWS "-- an Apple profile does not establish function coverage for GNU Windows (https://github.com/Draiget/scfa-re/issues/1076)"
  LINUX "-- it has a profile of its own (cmake/options/pgo/headless-linux-x64.profdata)"
  LINUX+ARM64 "-- its libc++ has the functions in std::__1, where Apple's has them (https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/libcxx/CMakeLists.txt#L229)"
  MACOS "-- the profile is its own (cmake/options/pgo)"
  ANDROID -fprofile-remapping-file=<profile-names>)

scfa_setting(profile-quiet TAKEN compile "code that changed since the recording is no fault" FOR everything WHEN PROFILE
  WHY "code changes each day, and a profile is recorded now and then. pgo-share.cmake looks how much of it still fits"
  MANUAL "clang/DiagnosticsReference.html#wprofile-instr-unprofiled"
    "clang/DiagnosticsReference.html#wprofile-instr-out-of-date"
    "clang/DiagnosticsReference.html#wbackend-plugin"
  GUARD cmake/options/pgo-share.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin
  LINUX -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin
  MACOS -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin
  ANDROID -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin)

scfa_setting(cold-code TAKEN compile "code that no recorded game ran stands apart from the hot code" FOR everything WHEN PROFILE
  WHY "the hot code of a function lies on fewer lines of the instruction cache when what never ran is not between it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions"
  UNPROVED LINUX ANDROID BECAUSE "nobody has compared a game with and without it"
  WINDOWS "-- the compiler does it for ELF programs only (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)"
  LINUX -fsplit-machine-functions
  MACOS "-- the compiler does it for ELF programs only (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)"
  ANDROID -fsplit-machine-functions)
scfa_setting(cold-code-link TAKEN link "the same split, for what is compiled in the linker" FOR everything WHEN PROFILE THINLTO
  WHY "with ThinLTO the linker makes the machine code, and reads its own options"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions"
  UNPROVED LINUX ANDROID BECAUSE "nobody has compared a game with and without it"
  WINDOWS "-- the compiler does it for ELF programs only (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)"
  LINUX -fsplit-machine-functions
  MACOS "-- the compiler does it for ELF programs only (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)"
  ANDROID -fsplit-machine-functions)

# How ccache takes the second option: https://github.com/ccache/ccache/blob/v4.14.4/src/ccache/ccache.cpp#L2599-L2618
scfa_setting(record TAKEN compile "counts what the code does, for a new profile" FOR everything WHEN PROFILE_COUNTS
  WHY "the second option changes no byte of an object. Without it ccache counts the build folder as a part of the object, and no other checkout finds it"
  MANUAL "clang/UsersManual.html#cmdoption-fprofile-generate"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fcoverage-compilation-dir"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "ccache's source shows what it takes into its digest. No page of ours compares two objects"
  WINDOWS -fprofile-generate -fcoverage-compilation-dir=.
  LINUX -fprofile-generate -fcoverage-compilation-dir=.
  MACOS -fprofile-generate -fcoverage-compilation-dir=.
  ANDROID -fprofile-generate -fcoverage-compilation-dir=.)
scfa_setting(record-link TAKEN link "the linker adds the runtime that writes the counts" FOR everything WHEN PROFILE_COUNTS
  WHY "the runtime that writes the counts has to be in the program"
  MANUAL "clang/UsersManual.html#cmdoption-fprofile-generate"
    "msvc/include-force-symbol-references#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "a program without the runtime writes no counts. No page of ours says more"
  WINDOWS -fprofile-generate
  LINUX -fprofile-generate
  MACOS -fprofile-generate
  ANDROID -fprofile-generate)
