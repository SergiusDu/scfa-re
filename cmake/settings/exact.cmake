# Equal results: every player's computer computes the same simulation, bit for bit. One other bit on one of them is a
# desync for all. The form of a row is explained in docs/development/BUILDING.md, "Settings".
#
# GUARDED(sim-parity): every row here, and cmake/settings/never.cmake.
#   Why: another rounding, contraction or library call gives another bit on one player's computer.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/CONTRIBUTING.md#sim-parity-the-rule-that-decides-most-reviews
#   Guard: cmake/options/check-settings.cmake compares each build's commands with the rows, and takes each row out once.
#   To change it: recorded games on every system that the row names, in a pull request of its own.

scfa_setting(no-configuration-file TAKEN compile "the compiler reads no options from a file of this computer" FOR everything
  WHY "clang adds what stands in clang.cfg or clang-cl.cfg to each command, and nobody is told. One option there gives another bit in the simulation, and the compiler cache would hand that object to others"
  MANUAL "clang/UsersManual.html#configuration-files"
  GUARD cmake/options/try-settings.cmake
  PROOF WINDOWS LINUX ANDROID OF 460bde300e32 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a file with -fdenormal-fp-math=positive-zero no longer turns the smallest numbers into zero"
    NOT "without the option it does, on each of the six targets"
    SEEN "docs/measurements/BUILD_OPTIONS.md#a-configuration-file-of-the-compiler"
  WINDOWS --no-default-config
  LINUX --no-default-config
  MACOS "-- the toolchain file gives it with the name of the compiler (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID --no-default-config)

scfa_setting(no-configuration-file-at-link TAKEN link "the compiler reads no such file when it starts the linker" FOR everything
  WHY "-ffast-math in one makes clang link crtfastmath.o, which sets the processor to compute without the smallest numbers"
  MANUAL "clang/UsersManual.html#configuration-files"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX ANDROID OF c1393c67bb59 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "the options of such a file are gone from the command of the link"
    NOT "nobody has linked a game with such a file and compared"
    SEEN "docs/measurements/BUILD_OPTIONS.md#a-configuration-file-of-the-compiler"
  WINDOWS "-- the linker is started by its own name, and reads no such file (cmake/base/toolchains/clang-cl-common.cmake)"
  LINUX --no-default-config
  MACOS "-- the toolchain file gives it with the name of the compiler (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID --no-default-config)

scfa_setting(floating-point TAKEN compile "each operation is done and rounded as it is written" FOR engine
  WHY "fast math may reorder, which gives another last bit on another system"
  MANUAL "clang/UsersManual.html#cmdoption-ffp-model"
    "msvc/fp-specify-floating-point-behavior#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /fp:precise
  LINUX -ffp-model=precise
  MACOS -ffp-model=precise
  ANDROID -ffp-model=precise)

scfa_setting(no-contraction TAKEN compile "a product and a sum round twice, also where the processor could do both at once"
  FOR engine
  WHY "a fused operation rounds once. A processor that has it would compute another bit than one without"
  MANUAL "clang/UsersManual.html#cmdoption-ffp-contract"
  GUARD cmake/options/check-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-ffp-contract=off
  LINUX -ffp-contract=off
  MACOS -ffp-contract=off
  ANDROID -ffp-contract=off)

# The functions of the math library that clang would compute itself, or replace, when the argument is a constant.
set(_scfa_math acos asin atan atan2 cos cosh sin sinh tan tanh exp exp2 expm1 log log10 log1p log2 logb pow cbrt hypot
  erf erfc tgamma lgamma)
list(TRANSFORM _scfa_math REPLACE "(.+)" "-fno-builtin-\\1;-fno-builtin-\\1f;-fno-builtin-\\1l" OUTPUT_VARIABLE _scfa_math)
list(TRANSFORM _scfa_math PREPEND "/clang:" OUTPUT_VARIABLE _scfa_math_windows)
scfa_setting(math-calls TAKEN compile "sin of a constant is computed by the library at run time, as every other sin" FOR engine
  WHY "the compiler's own library rounds otherwise than the one that the game calls. A constant argument would give another bit than the same number from a variable"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-builtin"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS ${_scfa_math_windows}
  # sqrt too: under the x87 control word of the simulation it has to stay a call.
  WINDOWS+X86 ${_scfa_math_windows} /clang:-fno-builtin-sqrt /clang:-fno-builtin-sqrtf /clang:-fno-builtin-sqrtl
  LINUX ${_scfa_math}
  MACOS ${_scfa_math}
  ANDROID ${_scfa_math})

scfa_setting(math-errno TAKEN compile "libc++'s spelling of the same functions stays a call too" FOR engine
  WHY "libc++ writes __builtin_sinf, which -fno-builtin does not reach. Without errno clang takes it for pure: std::sin(0.5f) became a constant, and std::pow(x, 2.0f) became x*x"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fmath-errno"
  UNPROVED LINUX MACOS ANDROID BECAUSE "seen with Apple's clang 17, and no page of ours shows how. It costs a look at the argument of sqrt"
  WINDOWS "-- clang-cl uses Microsoft's library, which calls them by their own names"
  LINUX -fmath-errno
  MACOS -fmath-errno
  ANDROID -fmath-errno)

scfa_setting(aliasing TAKEN compile "memory that is read as another type is read, not assumed" FOR engine
  WHY "the optimizer takes memory of two types for two places, and may go on with an old value"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-strict-aliasing"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fno-strict-aliasing
  LINUX -fno-strict-aliasing
  MACOS -fno-strict-aliasing
  ANDROID -fno-strict-aliasing)

scfa_setting(integer-overflow TAKEN compile "an integer that overflows wraps" FOR engine
  WHY "the language leaves such an overflow open, and the optimizer may drop a check that only an overflow makes true"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fwrapv"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fwrapv
  LINUX -fwrapv
  MACOS -fwrapv
  ANDROID -fwrapv)

scfa_setting(pointer-overflow TAKEN compile "a check whether a pointer went over the end of memory stays" FOR engine
  WHY "since clang 20 -fwrapv leaves pointers out, and the optimizer may drop such a check"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fwrapv-pointer"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fwrapv-pointer
  LINUX -fwrapv-pointer
  MACOS -fwrapv-pointer
  ANDROID -fwrapv-pointer)

scfa_setting(null-checks TAKEN compile "a check for null stays, also behind a use" FOR engine
  WHY "the optimizer takes a pointer that was used for one that is not null, and drops a later check"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-delete-null-pointer-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fno-delete-null-pointer-checks
  LINUX -fno-delete-null-pointer-checks
  MACOS -fno-delete-null-pointer-checks
  ANDROID -fno-delete-null-pointer-checks)

scfa_setting(float-to-integer TAKEN compile "a float outside its integer's range gives the nearest one, and NaN 0" FOR engine
  WHY "the language leaves the result open, and each processor gives another one"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-strict-float-cast-overflow"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fno-strict-float-cast-overflow
  LINUX -fno-strict-float-cast-overflow
  MACOS -fno-strict-float-cast-overflow
  ANDROID -fno-strict-float-cast-overflow)

scfa_setting(endless-loops TAKEN compile "a loop is not assumed to end" FOR engine
  WHY "the optimizer may take out a loop without an effect, and go on behind one that waits"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-finite-loops"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fno-finite-loops
  LINUX -fno-finite-loops
  MACOS -fno-finite-loops
  ANDROID -fno-finite-loops)

scfa_setting(missing-return TAKEN compile "code behind a missing return stays as it is" FOR engine LANGUAGES CXX
  WHY "the optimizer may let a function without its return run into the next one"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fno-strict-return"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS /clang:-fno-strict-return
  LINUX -fno-strict-return
  MACOS -fno-strict-return
  ANDROID -fno-strict-return)

scfa_setting(signed-char TAKEN compile "a char has a sign" FOR engine
  WHY "on ARM a char has none by the rules of the system, and the data of the game are read as signed"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsigned-char"
  UNPROVED LINUX MACOS ANDROID BECAUSE "recorded games come out equal with all options of this file together. What this one alone keeps out was never tried"
  WINDOWS "-- clang-cl gives it one on each processor"
  LINUX -fsigned-char
  MACOS -fsigned-char
  ANDROID -fsigned-char)

scfa_setting(volatile TAKEN compile "volatile orders what threads see, as Microsoft's compiler has it" FOR own
  WHY "the code counts on the order that Microsoft's compiler gives them on x86, and ARM has a weaker one"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fms-volatile"
    "msvc/volatile-volatile-keyword-interpretation#remarks"
  UNPROVED WINDOWS+ARM64 LINUX MACOS ANDROID BECAUSE "a missing order shows only now and then, and nobody has caught one"
  WINDOWS "-- clang-cl does so by itself for x86 and x64"
  WINDOWS+ARM64 /volatile:ms # Microsoft's own is off there
  LINUX -fms-volatile
  MACOS -fms-volatile
  ANDROID -fms-volatile)

scfa_setting(sqrt-call TAKEN compile "sqrt stays a call under the x87 control word of the simulation" FOR own
  WHY "under the control word of the simulation the call rounds to 24 bits, and the instruction that the compiler writes in its place does not"
  MANUAL "msvc/fi-name-forced-include-file#remarks"
  PROOF WINDOWS+X86 OF 630f499850ee WITH "msvc unknown" ON 2026-09-02
    GIVES "the same 24 bits in every build. Without it each of 2,000,000 inputs gave another result"
    NOT "under 53 bits there was no difference"
    SEEN "src/platform/X87SqrtCall.h"
  WINDOWS "-- only x86 computes under that control word"
  WINDOWS+X86 /FIplatform/X87SqrtCall.h
  LINUX "-- as Windows x64"
  MACOS "-- as Windows x64"
  ANDROID "-- as Windows x64")

scfa_setting(x87-digest TAKEN link "equal code gives an equal program that compares the software x87" FOR x87-digest
  WHY "symbols, debug lines and a build id change with a comment or a rename. The workflow would play the full check for it"
  MANUAL "llvm/lld/ELF/Options.td#strip_all"
    "llvm/lld/ELF/Options.td#build_id"
  UNPROVED ANDROID BECAUSE "the workflow compares the programs each time. No page of ours shows two that are equal"
  WINDOWS "-- the workflow compares the build for Android"
  LINUX "-- the workflow compares the build for Android"
  MACOS "-- the workflow compares the build for Android"
  ANDROID -Wl,--strip-all -Wl,--build-id=none)
