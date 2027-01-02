<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of the compiler

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### no-min-max-macros

**TAKEN** · windows.h leaves the names min and max alone

| Where | Option |
|---|---|
| WINDOWS | `-DNOMINMAX` |
| LINUX | none: it has no windows.h |
| MACOS | none: it has no windows.h |
| ANDROID | none: it has no windows.h |

- **For:** ours
- **Why:** with the macros std::max( does not compile, and no check on another system sees that. So it holds for the tools and tests too
- **Manual:** [cmdoption-clang-D-macro](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-D-macro)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: it follows from windows.h. No page of ours shows the failure

### platform-header

**TAKEN** · SCFA_PLATFORM_LINUX and the other names, in every file

| Where | Option |
|---|---|
| WINDOWS | `-include platform/PlatformDefines.h` |
| LINUX | `-include platform/PlatformDefines.h` |
| MACOS | `-include platform/PlatformDefines.h` |
| ANDROID | `-include platform/PlatformDefines.h` |

- **For:** own
- **Why:** a file that forgets the header would take the name of a platform for one that is not there, and leave its code out without a word
- **Manual:** [cmdoption-clang-include](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-include)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has built without it since the names exist

### windows-names

**TAKEN** · the Windows names that the shared code uses

| Where | Option |
|---|---|
| WINDOWS | none: it has them |
| LINUX | `-include platform/PosixCompat.h` |
| MACOS | `-include platform/PosixCompat.h` |
| ANDROID | `-include platform/PosixCompat.h` |

- **For:** own
- **Why:** the engine was written with the types of windows.h. One header gives them to every file, in place of an include in each
- **Manual:** [cmdoption-clang-include](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-include)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: the engine does not compile without it, which no page of ours shows

### microsoft-extensions

**TAKEN** · the extensions of Microsoft's compiler that the shared code uses

| Where | Option |
|---|---|
| WINDOWS | `-fms-extensions` |
| LINUX | `-fms-extensions` |
| MACOS | none: src/platform/PlatformDefines.h defines the spellings instead |
| ANDROID | `-fms-extensions` |

- **For:** own
- **Why:** the shared code is written with them. On macOS src/platform/PlatformDefines.h defines the spellings
- **Manual:** [cmdoption-clang-fms-extensions](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fms-extensions)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, ANDROID: nobody has written down which files need it
- **Not shown** for WINDOWS: the row had no option there until the systems got one compiler, and nobody has tried it alone since

### sized-delete

**TAKEN** · a delete is told how large the block was

| Where | Option |
|---|---|
| WINDOWS | `-fsized-deallocation` |
| LINUX | none: clang's default ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)) |
| MACOS | none: clang's default ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)) |
| ANDROID | none: clang's default ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)) |

- **For:** everything
- **Why:** the standard has had it since C++14, and clang leaves it out for mingw-w64 alone. An operator delete of ours with a size and an alignment is then not found
- **Manual:** [cmdoption-clang-fsized-deallocation](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: without it src/moho/unit/core/Unit.h does not compile, and no page of ours says more

### oldest-windows

**TAKEN** · the headers of Windows show the functions of Windows 10

| Where | Option |
|---|---|
| WINDOWS | `-D_WIN32_WINNT=0x0A00` |
| LINUX | none: it has no windows.h |
| MACOS | none: it has no windows.h |
| ANDROID | none: it has no windows.h |

- **For:** everything
- **Why:** the game calls some of them, as GetDpiForWindow. The system layer shows those of Windows 7 when nobody asks
- **Manual:** [cmdoption-clang-D-macro](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-D-macro), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/modifying-winver-and-win32-winnt#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: without it src/scfa/gal/backends/common/WindowsCursor.cpp does not compile, and no page of ours says more

### threads

**TAKEN** · the threads of the C library

| Where | Option |
|---|---|
| WINDOWS | none: nothing to ask for |
| LINUX | `-pthread` |
| MACOS | `-pthread` |
| ANDROID | `-pthread` |

- **For:** own
- **Why:** it gives the definitions and the library that the threads of the C library need
- **Manual:** [cmdoption-clang-pthread](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-pthread)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: nobody has tried whether the C libraries of today still need it

### effects11

**TAKEN** · Microsoft's Effects 11 is compiled as its own project does

| Where | Option |
|---|---|
| WINDOWS | `-std=c++17` `-fdelayed-template-parsing` `-fms-compatibility` `-fms-compatibility-version=19.44` `-fgnuc-version=4.2.1` `-w` `--include=platform/windows/Effects11SystemNames.h` |
| LINUX | none: Direct3D is on Windows only |
| MACOS | none: Direct3D is on Windows only |
| ANDROID | none: Direct3D is on Windows only |

- **For:** effects11
- **Why:** the library is Microsoft's, and is compiled with the options of its own project
- **Manual:** [cmdoption-clang-std](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-std), [cmdoption-clang-fdelayed-template-parsing](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fdelayed-template-parsing), [cmdoption-clang-fms-compatibility-version](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fms-compatibility-version), [cmdoption-clang-fgnuc-version](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fgnuc-version)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: without them its sources do not compile: they jump over initializations and read names of templates late. The version of GCC is said again, as the headers of the system layer ask for it. No page of ours says more

### no-configuration-file

**TAKEN** · the compiler reads no options from a file of this computer

| Where | Option |
|---|---|
| WINDOWS | none: the toolchain file gives it with the name of the compiler ([`cmake/base/toolchains/windows-clang-common.cmake`](../../../cmake/base/toolchains/windows-clang-common.cmake)) |
| LINUX | `--no-default-config` |
| MACOS | none: the toolchain file gives it with the name of the compiler ([`cmake/base/toolchains/macos-clang-arm64.cmake`](../../../cmake/base/toolchains/macos-clang-arm64.cmake)) |
| ANDROID | `--no-default-config` |

- **For:** everything
- **Why:** clang adds what stands in clang.cfg to each command, and nobody is told. One option there gives another bit in the simulation, and the compiler cache would hand that object to others
- **Manual:** [configuration-files](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#configuration-files)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX, ANDROID (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#a-configuration-file-of-the-compiler)
  - gives: a file with -fdenormal-fp-math=positive-zero no longer turns the smallest numbers into zero
  - does not: without the option it does, on each of the six targets

### floating-point

**TAKEN** · each operation is done and rounded as it is written

| Where | Option |
|---|---|
| WINDOWS | `-ffp-model=precise` |
| LINUX | `-ffp-model=precise` |
| MACOS | `-ffp-model=precise` |
| ANDROID | `-ffp-model=precise` |

- **For:** engine
- **Why:** fast math may reorder, which gives another last bit on another system
- **Manual:** [cmdoption-ffp-model](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-ffp-model), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### no-contraction

**TAKEN** · a product and a sum round twice, also where the processor could do both at once

| Where | Option |
|---|---|
| WINDOWS | `-ffp-contract=off` |
| LINUX | `-ffp-contract=off` |
| MACOS | `-ffp-contract=off` |
| ANDROID | `-ffp-contract=off` |

- **For:** engine
- **Why:** a fused operation rounds once. A processor that has it would compute another bit than one without
- **Manual:** [cmdoption-ffp-contract](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-ffp-contract)
- **Its effect is looked at by:** [`cmake/options/check-settings.cmake`](../../../cmake/options/check-settings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### math-calls

**TAKEN** · sin of a constant is computed by the library at run time, as every other sin

| Where | Option |
|---|---|
| WINDOWS | `-fno-builtin-acos` `-fno-builtin-acosf` `-fno-builtin-acosl` `-fno-builtin-asin` `-fno-builtin-asinf` `-fno-builtin-asinl` and so on, 75 in all |
| WINDOWS, X86 | `-fno-builtin-acos` `-fno-builtin-acosf` `-fno-builtin-acosl` `-fno-builtin-asin` `-fno-builtin-asinf` `-fno-builtin-asinl` and so on, 78 in all |
| LINUX | `-fno-builtin-acos` `-fno-builtin-acosf` `-fno-builtin-acosl` `-fno-builtin-asin` `-fno-builtin-asinf` `-fno-builtin-asinl` and so on, 75 in all |
| MACOS | `-fno-builtin-acos` `-fno-builtin-acosf` `-fno-builtin-acosl` `-fno-builtin-asin` `-fno-builtin-asinf` `-fno-builtin-asinl` and so on, 75 in all |
| ANDROID | `-fno-builtin-acos` `-fno-builtin-acosf` `-fno-builtin-acosl` `-fno-builtin-asin` `-fno-builtin-asinf` `-fno-builtin-asinl` and so on, 75 in all |

- **For:** engine
- **Why:** the compiler's own library rounds otherwise than the one that the game calls. A constant argument would give another bit than the same number from a variable
- **Manual:** [cmdoption-clang-fno-builtin](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-builtin)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### math-errno

**TAKEN** · libc++'s spelling of the same functions stays a call too

| Where | Option |
|---|---|
| WINDOWS | `-fmath-errno` |
| LINUX | `-fmath-errno` |
| MACOS | `-fmath-errno` |
| ANDROID | `-fmath-errno` |

- **For:** engine
- **Why:** libc++ writes __builtin_sinf, which -fno-builtin does not reach. Without errno clang takes it for pure: std::sin(0.5f) became a constant, and std::pow(x, 2.0f) became x*x
- **Manual:** [cmdoption-clang-fmath-errno](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fmath-errno)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: seen with Apple's clang 17, and no page of ours shows how. It costs a look at the argument of sqrt
- **Not shown** for WINDOWS: the row had no option there until the systems got one compiler, and nobody has tried it alone since

### aliasing

**TAKEN** · memory that is read as another type is read, not assumed

| Where | Option |
|---|---|
| WINDOWS | `-fno-strict-aliasing` |
| LINUX | `-fno-strict-aliasing` |
| MACOS | `-fno-strict-aliasing` |
| ANDROID | `-fno-strict-aliasing` |

- **For:** everything
- **Why:** the optimizer takes memory of two types for two places, and may go on with an old value
- **Manual:** [cmdoption-clang-fno-strict-aliasing](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-strict-aliasing)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### integer-overflow

**TAKEN** · an integer that overflows wraps

| Where | Option |
|---|---|
| WINDOWS | `-fwrapv` |
| LINUX | `-fwrapv` |
| MACOS | `-fwrapv` |
| ANDROID | `-fwrapv` |

- **For:** everything
- **Why:** the language leaves such an overflow open, and the optimizer may drop a check that only an overflow makes true
- **Manual:** [cmdoption-clang-fwrapv](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fwrapv)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### pointer-overflow

**TAKEN** · a check whether a pointer went over the end of memory stays

| Where | Option |
|---|---|
| WINDOWS | `-fwrapv-pointer` |
| LINUX | `-fwrapv-pointer` |
| MACOS | `-fwrapv-pointer` |
| ANDROID | `-fwrapv-pointer` |

- **For:** engine
- **Why:** since clang 20 -fwrapv leaves pointers out, and the optimizer may drop such a check
- **Manual:** [cmdoption-clang-fwrapv-pointer](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fwrapv-pointer)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### null-checks

**TAKEN** · a check for null stays, also behind a use

| Where | Option |
|---|---|
| WINDOWS | `-fno-delete-null-pointer-checks` |
| LINUX | `-fno-delete-null-pointer-checks` |
| MACOS | `-fno-delete-null-pointer-checks` |
| ANDROID | `-fno-delete-null-pointer-checks` |

- **For:** engine
- **Why:** the optimizer takes a pointer that was used for one that is not null, and drops a later check
- **Manual:** [cmdoption-clang-fno-delete-null-pointer-checks](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-delete-null-pointer-checks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### float-to-integer

**TAKEN** · a float outside its integer's range gives the nearest one, and NaN 0

| Where | Option |
|---|---|
| WINDOWS | `-fno-strict-float-cast-overflow` |
| LINUX | `-fno-strict-float-cast-overflow` |
| MACOS | `-fno-strict-float-cast-overflow` |
| ANDROID | `-fno-strict-float-cast-overflow` |

- **For:** engine
- **Why:** the language leaves the result open, and each processor gives another one
- **Manual:** [cmdoption-clang-fno-strict-float-cast-overflow](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-strict-float-cast-overflow)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### endless-loops

**TAKEN** · a loop is not assumed to end

| Where | Option |
|---|---|
| WINDOWS | `-fno-finite-loops` |
| LINUX | `-fno-finite-loops` |
| MACOS | `-fno-finite-loops` |
| ANDROID | `-fno-finite-loops` |

- **For:** engine
- **Why:** the optimizer may take out a loop without an effect, and go on behind one that waits
- **Manual:** [cmdoption-clang-fno-finite-loops](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-finite-loops)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### missing-return

**TAKEN** · code behind a missing return stays as it is

| Where | Option |
|---|---|
| WINDOWS | `-fno-strict-return` |
| LINUX | `-fno-strict-return` |
| MACOS | `-fno-strict-return` |
| ANDROID | `-fno-strict-return` |

- **For:** engine
- **Why:** the optimizer may let a function without its return run into the next one
- **Manual:** [cmdoption-clang-fno-strict-return](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-strict-return)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried

### signed-char

**TAKEN** · a char has a sign

| Where | Option |
|---|---|
| WINDOWS | `-fsigned-char` |
| LINUX | `-fsigned-char` |
| MACOS | `-fsigned-char` |
| ANDROID | `-fsigned-char` |

- **For:** engine
- **Why:** on ARM a char has none by the rules of the system, and the data of the game are read as signed
- **Manual:** [cmdoption-clang-fsigned-char](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsigned-char)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: recorded games come out equal with all options of this file together. What this one alone keeps out was never tried
- **Not shown** for WINDOWS: the row had no option there until the systems got one compiler, and nobody has tried it alone since

### volatile

**TAKEN** · volatile orders what threads see, as Microsoft's compiler has it

| Where | Option |
|---|---|
| WINDOWS | `-fms-volatile` |
| LINUX | `-fms-volatile` |
| MACOS | `-fms-volatile` |
| ANDROID | `-fms-volatile` |

- **For:** everything
- **Why:** the code counts on the order that Microsoft's compiler gives them on x86, and ARM has a weaker one
- **Manual:** [cmdoption-clang-fms-volatile](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fms-volatile), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/volatile-volatile-keyword-interpretation#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: a missing order shows only now and then, and nobody has caught one

### sqrt-call

**TAKEN** · sqrt stays a call under the x87 control word of the simulation

| Where | Option |
|---|---|
| WINDOWS | none: only x86 computes under that control word |
| WINDOWS, X86 | `-include platform/X87SqrtCall.h` |
| LINUX | none: as Windows x64 |
| MACOS | none: as Windows x64 |
| ANDROID | none: as Windows x64 |

- **For:** own
- **Why:** under the control word of the simulation the call rounds to 24 bits, and the instruction that the compiler writes in its place does not
- **Manual:** [cmdoption-clang-include](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-include)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS X86: it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems

### optimize

**TAKEN** · the compiler optimizes for speed

| Where | Option |
|---|---|
| WINDOWS | `-O3` |
| LINUX | `-O3` |
| MACOS | `-O3` |
| ANDROID | `-O3` |

- **For:** everything, with OPTIMIZED
- **Why:** the highest level that keeps the arithmetic of the standard
- **Manual:** [cmdoption-clang-O](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-O)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Not shown** for LINUX, MACOS, ANDROID: nobody has compared it with the level below
- **Not shown** for WINDOWS: it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems

### no-assert

**TAKEN** · no assert of the C library is in the program

| Where | Option |
|---|---|
| WINDOWS | `-DNDEBUG` |
| LINUX | `-DNDEBUG` |
| MACOS | `-DNDEBUG` |
| ANDROID | `-DNDEBUG` |

- **For:** everything, with OPTIMIZED
- **Why:** an assert costs a branch wherever it stands
- **Manual:** [cmdoption-clang-D-macro](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-D-macro), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/d-preprocessor-definitions#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has timed a game with them

### function-sections

**TAKEN** · each function apart, so that the linker drops what nobody calls

| Where | Option |
|---|---|
| WINDOWS | `-ffunction-sections` |
| LINUX | `-ffunction-sections` |
| MACOS | `-ffunction-sections` |
| ANDROID | `-ffunction-sections` |

- **For:** everything
- **Why:** the linker drops and folds whole sections only
- **Manual:** [cmdoption-clang-ffunction-sections](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ffunction-sections), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/gy-enable-function-level-linking#remarks)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the size of the programs

### data-sections

**TAKEN** · each variable apart, so that the linker drops what nobody reads

| Where | Option |
|---|---|
| WINDOWS | `-fdata-sections` |
| LINUX | `-fdata-sections` |
| MACOS | `-fdata-sections` |
| ANDROID | `-fdata-sections` |

- **For:** everything
- **Why:** the linker drops whole sections only
- **Manual:** [cmdoption-clang-fdata-sections](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fdata-sections), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/gw-optimize-global-data#remarks)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the size of the programs

### thinlto

**TAKEN** · optimized across files

| Where | Option |
|---|---|
| WINDOWS | `-flto=thin` |
| LINUX | `-flto=thin` |
| MACOS | `-flto=thin` |
| ANDROID | `-flto=thin` |

- **For:** everything, with THINLTO
- **Why:** a function can be inlined into a caller of another file. Full LTO would compile the program in one piece, for each change anew
- **Manual:** [introduction](https://releases.llvm.org/23.1.0/tools/clang/docs/ThinLTO.html#introduction)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-12-11, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: with the profile, one simulation thread: 5.3 % and 4.7 % less time in two games
  - does not: nobody has measured it without the profile, or beside full LTO
- **Not shown** for WINDOWS: the comparison used the Microsoft ABI and its recorded profile. The current GNU Windows links pass without establishing the effect in a game
- **Not shown** for MACOS, ANDROID, LINUX ARM64: nobody has timed a game there with and without it

### direct-calls

**TAKEN** · a virtual call with one target in the program is a direct one, and can be inlined

| Where | Option |
|---|---|
| WINDOWS | `-fwhole-program-vtables` |
| LINUX | `-fwhole-program-vtables` |
| MACOS | `-fwhole-program-vtables` |
| ANDROID | `-fwhole-program-vtables` |

- **For:** everything, with THINLTO, VTABLES
- **Why:** a call through the table of a class cannot be inlined
- **Manual:** [cmdoption-clang-fwhole-program-vtables](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fwhole-program-vtables), [lto-visibility](https://releases.llvm.org/23.1.0/tools/clang/docs/LTOVisibility.html#lto-visibility)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-12-11, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: four runs each with one simulation thread: 1.05 % and 0.9 % less time in two games
  - does not: each object was split into two then, which the row split-units has switched off since
- **Not shown** for WINDOWS, MACOS, ANDROID, LINUX ARM64: the trial of the configure sees the direct call. Nobody has timed a game

### library-classes-stay-open

**TAKEN** · no virtual call into the C++ library is made a direct one

| Where | Option |
|---|---|
| WINDOWS | `-Xclang=-flto-visibility-public-std` |
| LINUX | none: the library marks its classes as seen from outside, and ELF keeps that. The library joins the game there with https://github.com/Draiget/scfa-re/issues/1076 ([page](https://clang.llvm.org/docs/LTOVisibility.html)) |
| MACOS | none: the library marks its classes as seen from outside, and Mach-O keeps that. The library joins the game there with https://github.com/Draiget/scfa-re/issues/1076 ([page](https://clang.llvm.org/docs/LTOVisibility.html)) |
| ANDROID | none: the library marks its classes as seen from outside, and ELF keeps that. The library joins the game there with https://github.com/Draiget/scfa-re/issues/1076 ([page](https://clang.llvm.org/docs/LTOVisibility.html)) |

- **For:** everything, with THINLTO, VTABLES
- **Why:** a link that takes the library's machine code sees its classes in our objects alone: std::cout wrote through the code of std::ofstream and ended the program. With its bitcode each direct call was right, and nothing would tell when that is missing
- **Manual:** [lto-visibility](https://releases.llvm.org/23.1.0/tools/clang/docs/LTOVisibility.html#lto-visibility)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for WINDOWS (llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7, 2026-12-27), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#classes-of-the-library-and-direct-calls)
  - gives: a program that opens a file and prints: 16 direct calls into std::ofstream become 1, on x64 and x86 alike
  - does not: how much slower a stream is. The game prints with others

### split-units

**TAKEN** · static initializers run in the order of the link

| Where | Option |
|---|---|
| WINDOWS | `-fno-split-lto-unit` |
| LINUX | `-fno-split-lto-unit` |
| MACOS | `-fno-split-lto-unit` |
| ANDROID | `-fno-split-lto-unit` |

- **For:** everything, with THINLTO, VTABLES
- **Why:** the linker puts the halves of all split files in front, so their registrations run before the others. The client can then ask for a type that is not there yet
- **Manual:** [cmdoption-clang-fsplit-lto-unit](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-lto-unit)
- **Its effect is looked at by:** [`cmake/engine/start-order.cmake`](../../../cmake/engine/start-order.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the configure stops without it when it looks at the order. No page of ours says what was measured

### hidden

**TAKEN** · no library adds a class to the program, unless it is exported

| Where | Option |
|---|---|
| WINDOWS | none: a class is hidden there unless it is exported ([page](https://clang.llvm.org/docs/LTOVisibility.html)) |
| LINUX | `-fvisibility=hidden` |
| MACOS | `-fvisibility=hidden` |
| ANDROID | `-fvisibility=hidden` |

- **For:** everything, with THINLTO, VTABLES
- **Why:** a class that another library could extend has no last implementation, so its calls stay virtual
- **Manual:** [cmdoption-clang-fvisibility](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fvisibility), [lto-visibility](https://releases.llvm.org/23.1.0/tools/clang/docs/LTOVisibility.html#lto-visibility)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Not shown** for LINUX, MACOS, ANDROID: the trial of the configure sees the direct call. Nobody has timed a game with and without it

### profile

**TAKEN** · optimized for what recorded games ran

| Where | Option |
|---|---|
| WINDOWS | `-fprofile-use=<profile>` |
| LINUX | `-fprofile-use=<profile>` |
| MACOS | `-fprofile-use=<profile>` |
| ANDROID | `-fprofile-use=<profile>` |

- **For:** everything, with PROFILE
- **Why:** the compiler lays out, inlines and unrolls by what the recorded games ran, not by a guess
- **Manual:** [cmdoption-fprofile-use](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-fprofile-use)
- **Its effect is looked at by:** [`cmake/options/pgo-share.cmake`](../../../cmake/options/pgo-share.cmake)
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-11-04, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: with ThinLTO, one simulation thread: 8.7 % less time in a game that was recorded, 16.4 % less in one that was not
  - does not: it was not measured without ThinLTO. Code that no recorded game ran gains nothing
- **Shown** for MACOS (apple-clang 21.0.0, 2026-12-24, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: a step of the simulation takes 9 % less time with one worker, 12 % with four, in a game that was not recorded
  - does not: one program differed from round to round by up to 7 %
- **Not shown** for ANDROID, LINUX ARM64: nobody has timed a game there
- **Not shown** for WINDOWS: the stored Windows profile uses the Microsoft ABI. The GNU Windows profile must be recorded and checked on each processor

### profile-names

**TAKEN** · a profile fits every checkout

| Where | Option |
|---|---|
| WINDOWS | `-mllvm -static-func-full-module-prefix=false` |
| LINUX | `-mllvm -static-func-full-module-prefix=false` |
| MACOS | `-mllvm -static-func-full-module-prefix=false` |
| ANDROID | `-mllvm -static-func-full-module-prefix=false` |

- **For:** everything, with PROFILE_NAMES
- **Why:** the name of a function that only its own file sees holds the path of that file. Recorded in one folder and used in another it is compiled as if nobody had measured it, without a warning
- **Manual:** [`static-func-full-module-prefix`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/ProfileData/InstrProf.cpp)
- **Its effect is looked at by:** [`cmake/options/pgo-names.cmake`](../../../cmake/options/pgo-names.cmake)
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-12-23, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: 2,168 of 10,938 functions with 15.3 % of all counts are found in another folder too
  - does not: nobody has timed a game with and without them
- **Not shown** for WINDOWS: the earlier result used Microsoft decorated names. The GNU Windows profile needs a fit check in two checkout paths
- **Not shown** for MACOS, ANDROID, LINUX ARM64: counted for Linux x64 only

### interpreter-jumps

**TAKEN** · an instruction of the Lua interpreter jumps to the next without guessing it

| Where | Option |
|---|---|
| X64 | `-mllvm=-disable-vp` |
| ARM64 | `-mllvm=-disable-vp` |
| X86 | none: the interpreter is one large function there ([page](https://github.com/Draiget/scfa-re/blob/master/src/lua/LuaExecuteTail.inl)) |

- **For:** interpreter, with PROFILE
- **Why:** a guess costs a comparison and a copy of the next instruction's code in each instruction
- **Manual:** [`disable-vp`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/Transforms/Instrumentation/PGOInstrumentation.cpp)
- **Its effect is looked at by:** [`cmake/engine/lua-handler-sizes.cmake`](../../../cmake/engine/lua-handler-sizes.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the count of master was not repeated in this form of the build

### profile-of-another-library

**TAKEN** · names of Apple's C++ library are found as the NDK writes them

| Where | Option |
|---|---|
| WINDOWS | none: an Apple profile does not establish function coverage for GNU Windows ([page](https://github.com/Draiget/scfa-re/issues/1076)) |
| LINUX | none: it has a profile of its own ([`cmake/options/pgo/headless-linux-x64.profdata`](../../../cmake/options/pgo/headless-linux-x64.profdata)) |
| ARM64, LINUX | none: its libc++ has the functions in std::__1, where Apple's has them ([page](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/libcxx/CMakeLists.txt#L229)) |
| MACOS | none: the profile is its own ([`cmake/options/pgo`](../../../cmake/options/pgo)) |
| ANDROID | `-fprofile-remapping-file=<profile-names>` |

- **For:** everything, with PROFILE, PROFILE_OF_APPLE
- **Why:** the profile comes from macOS, whose C++ library names std::__1 and long long what the NDK names std::__ndk1 and long
- **Manual:** [cmdoption-clang-fprofile-remapping-file](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fprofile-remapping-file)
- **Its effect is looked at by:** [`cmake/options/pgo-share.cmake`](../../../cmake/options/pgo-share.cmake)
- **Shown** for ANDROID ARM64 (ndk 29.0.14206865, 2026-12-23, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: in a sample of eight functions it found seven, and three without it
  - does not: nobody has timed a game with it
- **Not shown** for ANDROID X64: only emulators run it, and it takes no profile

### profile-quiet

**TAKEN** · code that changed since the recording is no fault

| Where | Option |
|---|---|
| WINDOWS | `-Wno-profile-instr-unprofiled` `-Wno-profile-instr-out-of-date` `-Wno-backend-plugin` |
| LINUX | `-Wno-profile-instr-unprofiled` `-Wno-profile-instr-out-of-date` `-Wno-backend-plugin` |
| MACOS | `-Wno-profile-instr-unprofiled` `-Wno-profile-instr-out-of-date` `-Wno-backend-plugin` |
| ANDROID | `-Wno-profile-instr-unprofiled` `-Wno-profile-instr-out-of-date` `-Wno-backend-plugin` |

- **For:** everything, with PROFILE
- **Why:** code changes each day, and a profile is recorded now and then. pgo-share.cmake looks how much of it still fits
- **Manual:** [wprofile-instr-unprofiled](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wprofile-instr-unprofiled), [wprofile-instr-out-of-date](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wprofile-instr-out-of-date), [wbackend-plugin](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wbackend-plugin)
- **Its effect is looked at by:** [`cmake/options/pgo-share.cmake`](../../../cmake/options/pgo-share.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the warnings without it

### cold-code

**TAKEN** · code that no recorded game ran stands apart from the hot code

| Where | Option |
|---|---|
| WINDOWS | none: the compiler does it for ELF programs only ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)) |
| LINUX | `-fsplit-machine-functions` |
| MACOS | none: the compiler does it for ELF programs only ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)) |
| ANDROID | `-fsplit-machine-functions` |

- **For:** everything, with PROFILE
- **Why:** the hot code of a function lies on fewer lines of the instruction cache when what never ran is not between it
- **Manual:** [cmdoption-clang-fsplit-machine-functions](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, ANDROID: nobody has compared a game with and without it

### record

**TAKEN** · counts what the code does, for a new profile

| Where | Option |
|---|---|
| WINDOWS | `-fprofile-generate` `-fcoverage-compilation-dir=.` |
| LINUX | `-fprofile-generate` `-fcoverage-compilation-dir=.` |
| MACOS | `-fprofile-generate` `-fcoverage-compilation-dir=.` |
| ANDROID | `-fprofile-generate` `-fcoverage-compilation-dir=.` |

- **For:** everything, with PROFILE_COUNTS
- **Why:** the second option changes no byte of an object. Without it ccache counts the build folder as a part of the object, and no other checkout finds it
- **Manual:** [cmdoption-fprofile-generate](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-fprofile-generate), [cmdoption-clang-fcoverage-compilation-dir](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fcoverage-compilation-dir)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: ccache's source shows what it takes into its digest. No page of ours compares two objects

### x87-optimize

**TAKEN** · the software x87 is optimized for speed in every build but Debug

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-O3` |
| MACOS | `-O3` |
| ANDROID | `-O3` |

- **For:** x87, not with AS_WRITTEN
- **Why:** these are the most called routines of the simulation, so they are fast also where other files are built for looking for faults
- **Manual:** [cmdoption-clang-O](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-O)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-errno

**TAKEN** · no routine of the software x87 reads errno

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-fno-math-errno` |
| MACOS | `-fno-math-errno` |
| ANDROID | `-fno-math-errno` |

- **For:** x87
- **Why:** a square root needs no call beside its instruction. Other files keep errno
- **Manual:** [cmdoption-clang-fno-math-errno](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-math-errno)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the kernels use builtins without errno, so the code is the same
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-align-functions

**TAKEN** · each routine of the software x87 starts on a fetch boundary

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-falign-functions=64` |
| MACOS | `-falign-functions=64` |
| ANDROID | `-falign-functions=64` |

- **For:** x87
- **Why:** a routine then starts on a boundary that the processor fetches whole
- **Manual:** [cmdoption-clang-falign-functions](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-falign-functions)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-align-loops

**TAKEN** · each loop of the software x87 starts on a fetch boundary

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-falign-loops=32` |
| MACOS | `-falign-loops=32` |
| ANDROID | `-falign-loops=32` |

- **For:** x87
- **Why:** a loop then starts on a boundary that the processor fetches whole
- **Manual:** [cmdoption-clang-falign-loops](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-falign-loops)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the fast paths have no loops, and the exact model took the same time
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-unroll

**TAKEN** · the loops of the exact model are unrolled

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-funroll-loops` |
| MACOS | `-funroll-loops` |
| ANDROID | `-funroll-loops` |

- **For:** x87
- **Why:** for the loops of the exact model, on compilers that unroll less by themselves
- **Manual:** [cmdoption-clang-funroll-loops](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-funroll-loops)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the fast paths have no loops, and the exact model took the same time
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-visibility

**TAKEN** · calls between the routines of the software x87 stay direct

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-fvisibility=hidden` |
| MACOS | `-fvisibility=hidden` |
| ANDROID | `-fvisibility=hidden` |

- **For:** x87
- **Why:** in a library each call between the files would go through a table
- **Manual:** [cmdoption-clang-fvisibility](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fvisibility)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: in an executable the code is the same
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-no-stack-guard

**TAKEN** · the software x87 has no check of buffers that it does not have

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-fno-stack-protector` |
| MACOS | `-fno-stack-protector` |
| ANDROID | `-fno-stack-protector` |

- **For:** x87
- **Why:** a distribution or the NDK turns it on, for a store and a compare in each call. The files handle numbers only, and have no buffer that input could overrun
- **Manual:** [cmdoption-clang-fno-stack-protector](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-stack-protector)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-no-fill

**TAKEN** · the software x87 does not fill a variable that it sets anyway

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-ftrivial-auto-var-init=uninitialized` |
| MACOS | `-ftrivial-auto-var-init=uninitialized` |
| ANDROID | `-ftrivial-auto-var-init=uninitialized` |

- **For:** x87
- **Why:** a distribution or the NDK may fill each local before its first use. The files handle numbers only
- **Manual:** [cmdoption-clang-ftrivial-auto-var-init](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ftrivial-auto-var-init)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: nothing that could be measured on an Apple M4
  - does not: the fast paths and the exact model: the time differs by less than the noise of 2 %, or the code is the same
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-inline

**TAKEN** · the exact model of the software x87 is in few functions

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-mllvm -inline-threshold=5000` |
| MACOS | `-mllvm -inline-threshold=5000` |
| ANDROID | `-mllvm -inline-threshold=5000` |

- **For:** x87
- **Why:** with the limit of the compiler the exact model is many functions that call each other
- **Manual:** [`inline-threshold`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/Analysis/InlineCost.cpp)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: the exact routines with a transcendental instruction take 4 to 11 % fewer cycles
  - does not: the fast paths: nothing. A limit of 2500 gains less, one of 10000 no more
- **Not shown** for LINUX, ANDROID: measured on an Apple M4 only

### x87-outline

**TAKEN** · no piece of a fast path becomes a call

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | none: it is for ARM64 only ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| ARM64, LINUX | `-mno-outline` |
| MACOS | `-mno-outline` |
| ANDROID | `-mno-outline` |
| ANDROID, X64 | none: it is for ARM64 only ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |

- **For:** x87
- **Why:** the compiler may move equal pieces of several routines into one function, and call it from inside the fast path
- **Manual:** [cmdoption-clang-moutline](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-moutline)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-shape.cmake`](../../../cmake/engine/gates/check-x87-shape.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: parts of five rare cases stay where they are, which Apple's clang moved into ten shared functions
  - does not: the fast paths: nothing that could be measured
- **Not shown** for LINUX ARM64, ANDROID ARM64: measured on an Apple M4 only

### x87-interposition

**TAKEN** · a routine of the software x87 may be inlined into another

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-fno-semantic-interposition` |
| MACOS | none: the compiler does it for ELF programs only ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| ANDROID | `-fno-semantic-interposition` |

- **For:** x87
- **Why:** in a library for ELF another one could replace the function, so the compiler does not inline it
- **Manual:** [cmdoption-clang-fsemantic-interposition](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsemantic-interposition)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Not shown** for LINUX, ANDROID: the page of the software x87 calls the effect none, and does not say on which system

### x87-plt

**TAKEN** · the software x87 calls the compiler runtime directly

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-fno-plt` |
| ARM64, LINUX | none: a call there would load an address first ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| MACOS | none: the compiler does it for ELF programs only ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| ANDROID | none: a call there would load an address first ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| ANDROID, X64 | `-fno-plt` |

- **For:** x87
- **Why:** a call of the compiler runtime through the table of a library costs a jump more
- **Manual:** [cmdoption-clang-fplt](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fplt)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Not shown** for LINUX X64, ANDROID X64: the page of the software x87 calls it not measured

### warnings

**TAKEN** · the compiler looks for mistakes

| Where | Option |
|---|---|
| WINDOWS | `-Wall` `-Wextra` |
| LINUX | `-Wall` `-Wextra` |
| MACOS | `-Wall` `-Wextra` |
| ANDROID | `-Wall` `-Wextra` |

- **For:** ours
- **Why:** Clang enables its standard and extra warnings on each of our target systems
- **Manual:** [wall](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wall), [wextra](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wextra)
- **Its effect is looked at by:** [`cmake/options/try-warnings.cmake`](../../../cmake/options/try-warnings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted what they found

### warnings-of-mistakes

**TAKEN** · the compiler also looks for mistakes that no usual level names: a pointer to an object that is gone, a comparison that is always false, a wrong sign in a text, the time of the build in a program

| Where | Option |
|---|---|
| WINDOWS | `-Warray-bounds-pointer-arithmetic` `-Wbitfield-enum-conversion` `-Wcast-qual` `-Wdate-time` `-Wformat-signedness` `-Wlifetime-safety-return-stack-addr` and so on, 12 in all |
| LINUX | `-Warray-bounds-pointer-arithmetic` `-Wbitfield-enum-conversion` `-Wcast-qual` `-Wdate-time` `-Wformat-signedness` `-Wlifetime-safety-return-stack-addr` and so on, 12 in all |
| MACOS | `-Warray-bounds-pointer-arithmetic` `-Wbitfield-enum-conversion` `-Wcast-qual` `-Wdate-time` `-Wformat-signedness` `-Wlifetime-safety-return-stack-addr` and so on, 12 in all |
| ANDROID | `-Warray-bounds-pointer-arithmetic` `-Wbitfield-enum-conversion` `-Wcast-qual` `-Wdate-time` `-Wformat-signedness` `-Wlifetime-safety-return-stack-addr` and so on, 12 in all |

- **For:** ours
- **Why:** none has a place in the engine, so each stops the first one. They stand by name, as -Weverything grows with each compiler and would stop who has a newer one
- **Manual:** [wlifetime-safety](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wlifetime-safety), [wcast-qual](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wcast-qual), [wformat-signedness](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wformat-signedness)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for MACOS (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#warnings-that-nobody-had-switched-on)
  - gives: eleven of the twelve name a planted mistake over which -Wall and -Wextra go on. A source with the time of the build does not compile there, so the twelfth has none
  - does not: the engine had no place, so nothing of it was cured. All 1972 sources had seven, in tests and tools
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#warnings-that-nobody-had-switched-on)
  - gives: eleven of the twelve name a planted mistake, as on macOS
  - does not: a place in the engine: it had none
- **Not shown** for WINDOWS: the Windows proof used the Microsoft ABI. Clang's GNU Windows targets give an unsigned type to an unscoped enum with only positive values
- **Not shown** for ANDROID: the engine compiles with them there, and nobody has planted a mistake

### layout-offsets

**TAKEN** · the asserts on the layout of a class may ask any type

| Where | Option |
|---|---|
| WINDOWS | `-Wno-invalid-offsetof` |
| LINUX | `-Wno-invalid-offsetof` |
| MACOS | `-Wno-invalid-offsetof` |
| ANDROID | `-Wno-invalid-offsetof` |

- **For:** ours
- **Why:** the asserts on the layout of the engine's classes use offsetof on types that are not of the standard layout
- **Manual:** [winvalid-offsetof](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#winvalid-offsetof)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the warnings without it

### friends-of-boost

**TAKEN** · boost may name a friend as Microsoft reads it

| Where | Option |
|---|---|
| WINDOWS | `-Wno-microsoft-unqualified-friend` |
| LINUX | `-Wno-microsoft-unqualified-friend` |
| MACOS | `-Wno-microsoft-unqualified-friend` |
| ANDROID | `-Wno-microsoft-unqualified-friend` |

- **For:** ours
- **Why:** boost 1.34 gives it on every include, and is taken as it was shipped
- **Manual:** [wmicrosoft-unqualified-friend](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wmicrosoft-unqualified-friend)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the warnings without it

### enums-of-the-window-library

**TAKEN** · a library may join values of two enums

| Where | Option |
|---|---|
| WINDOWS | `-Wno-deprecated-enum-enum-conversion` |
| LINUX | `-Wno-deprecated-enum-enum-conversion` |
| MACOS | `-Wno-deprecated-enum-enum-conversion` |
| ANDROID | `-Wno-deprecated-enum-enum-conversion` |

- **For:** ours
- **Why:** the headers of the window library give it on every include
- **Manual:** [wdeprecated-enum-enum-conversion](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wdeprecated-enum-enum-conversion)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the warnings without it

### order-of-members

**TAKEN** · a constructor may name the members in another order

| Where | Option |
|---|---|
| WINDOWS | `-Wno-reorder-ctor` |
| LINUX | `-Wno-reorder-ctor` |
| MACOS | `-Wno-reorder-ctor` |
| ANDROID | `-Wno-reorder-ctor` |

- **For:** ours
- **Why:** the members that every step reads are declared first, while many constructors follow the older order. They are initialized in the order of declaration either way
- **Manual:** [wreorder-ctor](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wreorder-ctor)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the constructors

### unknown-warnings

**TAKEN** · an option above that an older clang does not know is no fault

| Where | Option |
|---|---|
| WINDOWS | none: its compiler knows them all |
| LINUX | `-Wno-unknown-warning-option` |
| MACOS | `-Wno-unknown-warning-option` |
| ANDROID | `-Wno-unknown-warning-option` |

- **For:** ours
- **Why:** a compiler that is older than the pinned one stops at the first name that it does not know
- **Manual:** [wunknown-warning-option](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wunknown-warning-option)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: each build has at least the pinned release now, so it may be needed for the NDK only

### contraction-again

**TAKEN** · that -ffp-contract follows the floating-point model is meant

| Where | Option |
|---|---|
| WINDOWS | `-Wno-overriding-option` |
| LINUX | `-Wno-overriding-option` |
| MACOS | `-Wno-overriding-option` |
| ANDROID | `-Wno-overriding-option` |

- **For:** engine
- **Why:** the model sets the contraction, and the next option sets it again on purpose
- **Manual:** [woverriding-option](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#woverriding-option)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours has the text of the warning

### warnings-stop

**TAKEN** · a warning stops the build

| Where | Option |
|---|---|
| WINDOWS | `-Werror` |
| LINUX | `-Werror` |
| MACOS | `-Werror` |
| ANDROID | `-Werror` |

- **For:** ours, with WARNINGS
- **Why:** a warning that only shows is passed by
- **Manual:** [cmdoption-Werror](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-Werror), [prop_tgt:COMPILE_WARNING_AS_ERROR](https://cmake.org/cmake/help/v4.5/prop_tgt/COMPILE_WARNING_AS_ERROR.html#prop_tgt:COMPILE_WARNING_AS_ERROR)
- **Its effect is looked at by:** [`cmake/options/try-warnings.cmake`](../../../cmake/options/try-warnings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: a planted warning stops each configure. No page of ours says more

### platform-names

**TAKEN** · a name of a platform that src/platform/PlatformDefines.h does not have is an error

| Where | Option |
|---|---|
| WINDOWS | `-Wundef-prefix=SCFA_PLATFORM_` `-Werror=undef-prefix` |
| LINUX | `-Wundef-prefix=SCFA_PLATFORM_` `-Werror=undef-prefix` |
| MACOS | `-Wundef-prefix=SCFA_PLATFORM_` `-Werror=undef-prefix` |
| ANDROID | `-Wundef-prefix=SCFA_PLATFORM_` `-Werror=undef-prefix` |

- **For:** ours
- **Why:** a misspelled name is 0 for the preprocessor, and the code behind it is left out without a word
- **Manual:** [wundef-prefix](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wundef-prefix)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down what it found

### event-tables

**TAKEN** · the casts in the tables of window events are meant

| Where | Option |
|---|---|
| WINDOWS | `-Wno-cast-function-type-mismatch` |
| LINUX | `-Wno-cast-function-type-mismatch` |
| MACOS | `-Wno-cast-function-type-mismatch` |
| ANDROID | `-Wno-cast-function-type-mismatch` |

- **For:** event-tables
- **Why:** the tables hold one type of member function, as those of the window library 2.4 did. Everything else keeps the warning
- **Manual:** [wcast-function-type-mismatch](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wcast-function-type-mismatch)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the warnings without it

### ffmpeg

**TAKEN** · what FFmpeg's own sources do is not ours to change

| Where | Option |
|---|---|
| WINDOWS | `-Wno-unused-function` `-Wno-implicit-const-int-float-conversion` `-Wno-deprecated-declarations` `-Wno-declaration-after-statement` `-Wno-microsoft-enum-forward-reference` |
| LINUX | `-w` |
| MACOS | `-w` |
| ANDROID | `-w` |

- **For:** ffmpeg
- **Why:** it is compiled as released: demuxers that nobody uses, INT64_MAX as a double, its own deprecated fields, a late declaration, an enum that is named before it is declared
- **Manual:** [cmdoption-w](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-w), [wunused-function](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wunused-function), [wimplicit-const-int-float-conversion](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wimplicit-const-int-float-conversion), [wdeprecated-declarations](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wdeprecated-declarations), [wdeclaration-after-statement](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wdeclaration-after-statement), [wmicrosoft-enum-forward-reference](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wmicrosoft-enum-forward-reference)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the warnings without it

### line-tables

**TAKEN** · names files and lines, enough for a report, and no variables

| Where | Option |
|---|---|
| WINDOWS | `-gline-tables-only` `-gcodeview` |
| LINUX | `-gline-tables-only` |
| MACOS | `-gline-tables-only` |
| ANDROID | `-gline-tables-only` |

- **For:** everything, with LINE_TABLES
- **Why:** a report needs files and lines, and the variables would only make each object larger
- **Manual:** [cmdoption-clang-gline-tables-only](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-gline-tables-only)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for LINUX X64 (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test)
  - gives: a crash in a test names the function, the file and the line
  - does not: no other machine code, and the build folder grows from 1.9 to 4.7 GB
- **Shown** for MACOS (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test)
  - gives: a crash in a test names the function
  - does not: the build folder grows from 1.7 to 2.4 GB, and nobody has compared the machine code there
- **Not shown** for LINUX ARM64, ANDROID: nobody has written down the sizes there
- **Not shown** for WINDOWS: it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems

### x87-lines

**TAKEN** · a profiler tells apart the kernels that are inlined into a routine of the software x87

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit ([page](https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)) |
| LINUX | `-gline-tables-only` |
| MACOS | `-gline-tables-only` |
| ANDROID | `-gline-tables-only` |

- **For:** x87, with OPTIMIZED
- **Why:** the kernels are inlined into one routine, and a profiler shows only its name otherwise
- **Manual:** [cmdoption-clang-gline-tables-only](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-gline-tables-only)
- **Its effect is looked at by:** [`cmake/engine/gates/check-x87-commands.cmake`](../../../cmake/engine/gates/check-x87-commands.cmake)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#compiler-settings)
  - gives: a profiler tells the kernels inside a routine apart
  - does not: no other code: it is the same byte for byte, also with ThinLTO
- **Not shown** for LINUX, ANDROID: compared on macOS only

### address

**TAKEN** · stops at memory that is not the program's

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=address` `-fno-omit-frame-pointer` `-fno-optimize-sibling-calls` |
| LINUX | `-fsanitize=address` `-fno-omit-frame-pointer` `-fno-optimize-sibling-calls` |
| MACOS | `-fsanitize=address` `-fno-omit-frame-pointer` `-fno-optimize-sibling-calls` |
| ANDROID | `-fsanitize=address` `-fno-omit-frame-pointer` `-fno-optimize-sibling-calls` |

- **For:** everything, with ASAN
- **Why:** the frame pointer and the calls at the end of a function stay, so that the report names every caller
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#usage)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a read outside its memory is named with the functions that led to it
  - does not: a fault that no test reaches
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a read outside its memory is named with the functions that led to it
  - does not: a fault that no test reaches
- **Not shown** for ANDROID: no preset runs the tests under a sanitizer there (CMakePresets.json)
- **Not shown** for WINDOWS: it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems

### engine-blocks

**TAKEN** · the engine takes its blocks from malloc, which AddressSanitizer watches

| Where | Option |
|---|---|
| WINDOWS | `-DSCFA_BLOCKS_FROM_MALLOC` |
| LINUX | none: HeapAlloc is malloc there ([`src/platform/posix/Win32Shim.cpp`](../../../src/platform/posix/Win32Shim.cpp)) |
| MACOS | none: as on Linux |
| ANDROID | none: as on Linux |

- **For:** engine, with ASAN
- **Why:** on Windows AddressSanitizer leaves the heap functions of the system alone, and the engine takes its blocks there. No fault in one of them would be seen, and the tests would pass
- **Manual:** [cmdoption-clang-D-macro](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-D-macro)
- **Its effect is looked at by:** [`tests/memory`](../../../tests/memory)
- **Not shown** for WINDOWS: no page of ours shows the fault that was missed

### library-checks

**TAKEN** · the C++ library stops at a use that it forbids: an empty optional that is read, an index past the end

| Where | Option |
|---|---|
| WINDOWS | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE` |
| LINUX | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE` |
| MACOS | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** AddressSanitizer sees only memory: what is read there belongs to the program, and is no value all the same
- **Manual:** [using-hardening-modes](https://releases.llvm.org/23.1.0/projects/libcxx/docs/Hardening.html#using-hardening-modes)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined)
  - gives: 217 of 218 tests pass with it, and none stops for it. An empty optional that a test reads on purpose is named with its function
  - does not: whether it costs time, as each way ran once
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: an empty optional that a test reads on purpose is named with its function
  - does not: a run of all tests
- **Not shown** for WINDOWS, ANDROID: no test has run with it there

### no-library-checks

**TAKEN** · the C++ library checks nothing

| Where | Option |
|---|---|
| WINDOWS | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE` |
| LINUX | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE` |
| MACOS | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE` |
| ANDROID | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE` |

- **For:** everything, not with ASAN
- **Why:** Microsoft's release library checks nothing, _ITERATOR_DEBUG_LEVEL=0 also in Debug. Stated here, so no C++ library of a system can add checks of its own: a libc++ built without a word takes none, LIBCXX_HARDENING_MODE none in libcxx/CMakeLists.txt of LLVM 23.1.7
- **Manual:** [using-hardening-modes](https://releases.llvm.org/23.1.0/projects/libcxx/docs/Hardening.html#using-hardening-modes)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has timed a game with the checks on, or run all tests with none stated

### address-returned

**TAKEN** · leaves exceptions whole under AddressSanitizer

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize-address-use-after-return=never` |
| LINUX | none: exceptions work with the check, and its preset switches it on |
| MACOS | none: as on Linux |
| ANDROID | none: as on Linux, and no preset runs the tests there |

- **For:** everything, with ASAN
- **Why:** a caught exception is reported though nothing is wrong with it, and one that leaves a catch block ends the program. ASAN_OPTIONS alone do not cure it
- **Manual:** [cmdoption-clang-fsanitize-address-use-after-return](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsanitize-address-use-after-return), [stack-use-after-return-uar](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#stack-use-after-return-uar)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: the caught and rethrown exception checks need both GNU Windows architectures (https://github.com/llvm/llvm-project/issues/215376)

### address-known

**TAKEN** · passes over the known faults that memory-ignored.txt names

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt` |
| LINUX | `-fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt` |
| MACOS | `-fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** a fault that is known and not ours would hide each new one behind it
- **Manual:** [cmdoption-clang-fsanitize-ignorelist](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsanitize-ignorelist), [issue-suppression](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#issue-suppression)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: without the list 88 of 218 tests stop at the global of issue 900, with it none
  - does not: a fault that no test reaches
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a planted fault in a function that the list names is passed over, and the same one beside it is not
  - does not: a fault that no test reaches
- **Not shown** for WINDOWS: a test plants the fault there too, and no page shows its run

### address-globals

**TAKEN** · the software x87 calls nothing but the compiler's own support, here too

| Where | Option |
|---|---|
| WINDOWS | none: it computes on the x87 unit |
| LINUX | none: the linker makes a table of the data there, and nothing is registered |
| MACOS | `-fsanitize-address-destructor=none` |
| ANDROID | none: as on Linux |

- **For:** everything, with ASAN
- **Why:** the check of the software x87's calls would stop the build of the memory tests on macOS
- **Manual:** [cmdoption-clang-fsanitize-address-destructor](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsanitize-address-destructor)
- **Its effect is looked at by:** [`cmake/engine/gates/x87-calls.cmake`](../../../cmake/engine/gates/x87-calls.cmake)
- **Not shown** for MACOS: each build of the memory tests shows it: without the option the guard stops the build

### races

**TAKEN** · reports two threads that touch the same memory without order

| Where | Option |
|---|---|
| WINDOWS | none: LLVM has no ThreadSanitizer for Windows ([page](https://clang.llvm.org/docs/ThreadSanitizer.html#supported-platforms)) |
| LINUX | `-fsanitize=thread` `-fno-omit-frame-pointer` |
| MACOS | `-fsanitize=thread` `-fno-omit-frame-pointer` |
| ANDROID | `-fsanitize=thread` `-fno-omit-frame-pointer` |

- **For:** everything, with TSAN
- **Why:** the frame pointer stays, so that the report names every caller of both threads
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/ThreadSanitizer.html#usage)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: two threads that write one number are named, with the number and the function
  - does not: a race in the game: no page of ours shows one
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: two threads that write one number are named, with the number and the function
  - does not: a race in the game: no page of ours shows one
- **Not shown** for ANDROID: no preset runs the tests there

### order-check

**TAKEN** · the sim's parallel phases can run their pieces in another order

| Where | Option |
|---|---|
| WINDOWS | `-DSCFA_WORKER_ORDER_CHECK` |
| LINUX | `-DSCFA_WORKER_ORDER_CHECK` |
| MACOS | `-DSCFA_WORKER_ORDER_CHECK` |
| ANDROID | `-DSCFA_WORKER_ORDER_CHECK` |

- **For:** engine, with ORDER_CHECK
- **Why:** a phase whose result hangs on the order of its pieces gives another checksum then, on one thread and each time
- **Manual:** [cmdoption-clang-D](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-D)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it is a definition: tests/sim/WorkerOrderTests.cpp runs the code behind it

### coverage

**TAKEN** · counts which lines the tests reach

| Where | Option |
|---|---|
| WINDOWS | `-fprofile-instr-generate` `-fcoverage-mapping` `-fcoverage-compilation-dir=.` |
| LINUX | `-fprofile-instr-generate` `-fcoverage-mapping` `-fcoverage-compilation-dir=.` |
| MACOS | `-fprofile-instr-generate` `-fcoverage-mapping` `-fcoverage-compilation-dir=.` |
| ANDROID | `-fprofile-instr-generate` `-fcoverage-mapping` `-fcoverage-compilation-dir=.` |

- **For:** everything, with LINE_COUNTS
- **Why:** the report shows lines and branches of the source, not of the machine code. The last option names no folder: without it ccache counts the folder of the build into the key of a coverage object, and no other checkout finds it, as in the row record of cmake/settings/profile.cmake
- **Manual:** [compiling-with-coverage-enabled](https://releases.llvm.org/23.1.0/tools/clang/docs/SourceBasedCodeCoverage.html#compiling-with-coverage-enabled), [cmdoption-clang-fcoverage-compilation-dir](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fcoverage-compilation-dir)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: ccache's source shows what it takes into its digest for -fprofile-instr-generate. No page of ours compares two objects

### call-hash

**TAKEN** · each function has its own entry and reports its call

| Where | Option |
|---|---|
| WINDOWS | `-fno-inline` `-fpatchable-function-entry=8` `-finstrument-functions` |
| LINUX | none: compared with the shipped game, which is a Windows program |
| MACOS | none: as Linux |
| ANDROID | none: as Linux |

- **For:** everything, with CALL_HASH
- **Why:** the recorder puts its hook into the 8 bytes at the entry of a function, so each function needs an entry of its own that nothing is folded or inlined into
- **Manual:** [cmdoption-clang-fpatchable-function-entry](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fpatchable-function-entry), [cmdoption-clang-finstrument-functions](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-finstrument-functions), [`L3712-L3713`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/include/clang/Options/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: tools/retail-recorder/README.md says how it is used, not what happens without it

### optimize-looked-at

**TAKEN** · a build with a sanitizer is optimized, but keeps most calls

| Where | Option |
|---|---|
| WINDOWS | `-O2` |
| LINUX | `-O2` |
| MACOS | `-O2` |
| ANDROID | `-O2` |

- **For:** everything, not with OPTIMIZED, AS_WRITTEN
- **Why:** it is the level that CMake has for this configuration, and nobody has written down another reason
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#usage), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/ob-inline-function-expansion#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the time of the tests, or what a report names, at another level

### no-assert-looked-at

**TAKEN** · no assert of the C library is in a build with a sanitizer

| Where | Option |
|---|---|
| WINDOWS | `-DNDEBUG` |
| LINUX | `-DNDEBUG` |
| MACOS | `-DNDEBUG` |
| ANDROID | `-DNDEBUG` |

- **For:** everything, not with OPTIMIZED, AS_WRITTEN
- **Why:** the released game has none either (the row no-assert)
- **Manual:** [cmdoption-clang-D-macro](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-D-macro), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/d-preprocessor-definitions#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it is what CMake gives to RelWithDebInfo. No page of ours says more

### names-for-a-debugger

**TAKEN** · a debugger knows each variable and type

| Where | Option |
|---|---|
| WINDOWS | `-g` `-gcodeview` |
| LINUX | `-g` |
| MACOS | `-g` |
| ANDROID | `-g` `-fno-limit-debug-info` |

- **For:** everything, with AS_WRITTEN
- **Why:** that is what the build is for. The NDK asks for the types of the C++ library as well
- **Manual:** [cmdoption-g](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-g), [cmdoption-fstandalone-debug](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-fstandalone-debug)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: it is what CMake and the NDK give to Debug, and no page of ours says more
- **Not shown** for WINDOWS: the row had no option there until the systems got one compiler, and nobody has tried it alone since

### undefined-behaviour

**TAKEN** · stops where a program does what C++ leaves undefined: a number that is too large for its type, a shift past the end, a wrong enum, a call by a pointer to another kind of function

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=undefined` `-fsanitize-trap=undefined` |
| LINUX | `-fsanitize=undefined` `-fno-sanitize-recover=undefined` |
| MACOS | `-fsanitize=undefined` `-fno-sanitize-recover=undefined` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** a compiler may compute anything there, another one on each system. It is no form of its own, as the memory tests run the same code
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#usage), [available-checks](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#available-checks)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined)
  - gives: nine planted faults are named, and 50 places in 20 files were. 217 of 218 tests pass with those known
  - does not: a fault that no test reaches
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: nine planted faults are named
  - does not: a fault that no test reaches
- **Not shown** for WINDOWS: the earlier planted faults ran under the Microsoft ABI. The GNU Windows diagnostic build still needs a native run
- **Not shown** for ANDROID: no preset runs the tests under a sanitizer there (CMakePresets.json)

### object-folders

**TAKEN** · an object names its sources from the checkout on, and no folder of the computer

| Where | Option |
|---|---|
| WINDOWS | `-ffile-prefix-map=<source>/=` `-ffile-prefix-map=<checkout>/=` `-ffile-prefix-map=<build>/=` `-ffile-compilation-dir=.` |
| LINUX | `-ffile-prefix-map=<source>/=` `-ffile-prefix-map=<checkout>/=` `-ffile-prefix-map=<build>/=` `-ffile-compilation-dir=.` |
| MACOS | `-ffile-prefix-map=<source>/=` `-ffile-prefix-map=<checkout>/=` `-ffile-prefix-map=<build>/=` `-ffile-compilation-dir=.` |
| ANDROID | `-ffile-prefix-map=<source>/=` `-ffile-prefix-map=<checkout>/=` `-ffile-prefix-map=<build>/=` `-ffile-compilation-dir=.` |

- **For:** named
- **Why:** it is then the same in every checkout, and one takes it from the cache that another has compiled. The second map is of real paths: behind a link .. leads elsewhere, and the later map wins
- **Manual:** [cmdoption-clang-ffile-prefix-map](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ffile-prefix-map), [cmdoption-clang-ffile-compilation-dir](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ffile-compilation-dir)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone

### object-time

**TAKEN** · an object holds no time

| Where | Option |
|---|---|
| WINDOWS | `-U__DATE__` `-U__TIME__` `-U__TIMESTAMP__` `-Wno-builtin-macro-redefined` |
| LINUX | `-U__DATE__` `-U__TIME__` `-U__TIMESTAMP__` `-Wno-builtin-macro-redefined` |
| MACOS | `-U__DATE__` `-U__TIME__` `-U__TIMESTAMP__` `-Wno-builtin-macro-redefined` |
| ANDROID | `-U__DATE__` `-U__TIME__` `-U__TIMESTAMP__` `-Wno-builtin-macro-redefined` |

- **For:** named
- **Why:** a source that used one would be another object in each build. Without the names such a source does not compile
- **Manual:** [cmdoption-clang-U-macro](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-U-macro), [`Brepro`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/include/clang/Options/Options.td)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone

### header-time

**TAKEN** · a precompiled header holds no time of the files that it is made of

| Where | Option |
|---|---|
| WINDOWS | `-Xclang=-fno-pch-timestamp` |
| LINUX | `-Xclang=-fno-pch-timestamp` |
| MACOS | `-Xclang=-fno-pch-timestamp` |
| ANDROID | `-Xclang=-fno-pch-timestamp` |

- **For:** engine
- **Why:** with the times two builds of one source have unlike headers, and scfa benchmark could not tell that from a difference that it does not see. Ninja makes the header again when one of its files changes, so nobody needs them
- **Manual:** [`fno_pch_timestamp`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/include/clang/Options/Options.td)
- **Its effect is looked at by:** [`tools/benchmark-report/ResultClosure.cpp`](../../../tools/benchmark-report/ResultClosure.cpp)
- **Shown** for MACOS (llvm 23.1.7, 2026-12-28), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#compiler-cache)
  - gives: the joined and separate option spellings produce equal headers, a changed source timestamp changes only the control header, and the object matches a build without the header
  - does not: the macOS arm64 fixture does not establish the result on the other target systems
- **Not shown** for WINDOWS, LINUX, ANDROID: the same compiler, but the two headers were compared on macOS alone

### object-command

**TAKEN** · an object does not hold the command that made it

| Where | Option |
|---|---|
| WINDOWS | `-gno-codeview-command-line` |
| LINUX | `-gno-record-command-line` |
| MACOS | `-gno-record-command-line` |
| ANDROID | `-gno-record-command-line` |

- **For:** named
- **Why:** the command names folders of the computer
- **Manual:** [cmdoption-clang-grecord-command-line](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-grecord-command-line), [cmdoption-clang-gcodeview-command-line](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-gcodeview-command-line)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone

### cache-text

**TAKEN** · the compiler prints the text of a source as it was written, for the cache to compare

| Where | Option |
|---|---|
| WINDOWS | `-frewrite-includes` `-fpch-preprocess` |
| LINUX | `-frewrite-includes` `-fpch-preprocess` |
| MACOS | `-frewrite-includes` `-fpch-preprocess` |
| ANDROID | `-frewrite-includes` `-fpch-preprocess` |

- **For:** named
- **Why:** with the first option every space and comment counts, with the second every definition of the command. Without them a line with one more space before std::source_location::current() got the object of the older line, with its column. What #embed takes is then not in the text, so our sources have none
- **Manual:** [cmdoption-clang-frewrite-includes](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-frewrite-includes), [cmdoption-clang-fpch-preprocess](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fpch-preprocess)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache compares objects with all of these settings together, never without one

### cxx-library-objects

**TAKEN** · an object of the C++ library names no folder and no compiler of the computer, and the linker can leave out each function

| Where | Option |
|---|---|
| WINDOWS | `--no-default-config` `-D_WIN32_WINNT=0x0A00` `-ffunction-sections` `-fdata-sections` `-fno-ident` `-ffile-prefix-map=<source>=llvm` `-ffile-prefix-map=<layer>=mingw-w64` `-ffile-prefix-map=<work>=made` |
| LINUX | none: its library is LLVM's own archive ([`cmake/options/linux-libcxx.cmake`](../../../cmake/options/linux-libcxx.cmake)) |
| MACOS | none: its library is the system's ([`cmake/base/toolchains/macos-clang-arm64.cmake`](../../../cmake/base/toolchains/macos-clang-arm64.cmake)) |
| ANDROID | none: its library is the NDK's ([`cmake/base/toolchains/android-common.cmake`](../../../cmake/base/toolchains/android-common.cmake)) |

- **For:** named
- **Why:** every computer then makes the same library, and a program holds only what it calls
- **Manual:** [cmdoption-clang-ffile-prefix-map](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ffile-prefix-map), [cmdoption-clang-ffunction-sections](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ffunction-sections), [cmdoption-clang-fident](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fident)
- **Its effect is looked at by:** [`cmake/deps/cxx-library/make-once-for-windows.cmake`](../../../cmake/deps/cxx-library/make-once-for-windows.cmake)
- **Shown** for WINDOWS (llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7, 2026-12-27), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#the-c-library-in-the-link-of-the-game)
  - gives: made in two folders with other names, all 1836 files are equal, byte for byte
  - does not: whether another computer with LLVM's own archive makes them equal too

### cxx-library-bitcode

**TAKEN** · an object of libc++ and libc++abi has what the linker optimizes with the game beside its machine code

| Where | Option |
|---|---|
| WINDOWS | `-ffat-lto-objects` |
| LINUX | none: its library comes finished in LLVM's archive. Whether it still has bitcode is not known: the release script takes that out of lib/*.a ([page](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/cmake/caches/release_cpack_pre_build_strip_lto.cmake)) |
| MACOS | none: its library is the system's own dynamic one, which every program there shares ([`cmake/base/toolchains/macos-clang-arm64.cmake`](../../../cmake/base/toolchains/macos-clang-arm64.cmake)) |
| ANDROID | none: its library comes finished with the NDK ([`cmake/base/toolchains/android-common.cmake`](../../../cmake/base/toolchains/android-common.cmake)) |

- **For:** named
- **Why:** what the library has in a file of its own could not be inlined into the game, and a build without ThinLTO links the machine code of the same file
- **Manual:** [cmdoption-clang-ffat-lto-objects](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-ffat-lto-objects)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for WINDOWS (llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7, 2026-12-27), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#the-c-library-in-the-link-of-the-game)
  - gives: programs equal, byte for byte, to those with a library of bitcode alone, on x64 and x86, and one library for builds with ThinLTO and without
  - does not: nobody has timed a game with it

### decoder-warnings

**TAKEN** · the headers of FFmpeg give no warnings in the one source that takes them

| Where | Option |
|---|---|
| WINDOWS | `-Wno-everything` |
| LINUX | none: nobody has asked for it there |
| MACOS | none: nobody has asked for it there |
| ANDROID | none: nobody has asked for it there |

- **For:** named
- **Why:** they are compiled as released, and are not ours to change
- **Manual:** [wall](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wall)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: nobody has counted the warnings without it

### windows-stack-canary

**TAKEN** · checks eligible stack frames

| Where | Option |
|---|---|
| WINDOWS | `-fstack-protector` |
| LINUX | none: the ELF policy belongs to its toolchain |
| MACOS | none: the Mach-O policy belongs to its toolchain |
| ANDROID | none: the NDK owns the Android stack protector defaults |

- **For:** everything
- **Why:** a vulnerable stack frame must fail closed when its guard changes
- **Manual:** [cmdoption-clang-fstack-protector](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fstack-protector), [`OPT_fstack_protector`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/lib/Driver/ToolChains/MinGW.cpp)
- **Its effect is looked at by:** [`cmake/programs/properties/check-windows-image.cmake`](../../../cmake/programs/properties/check-windows-image.cmake)
- **Shown** for WINDOWS (llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7, 2026-12-27), [`docs/development/build/README.md`](../../../docs/development/build/README.md#finished-program-properties)
  - gives: one checked function of four in both PE probes, and the linker's map names the guard, the handler and the file that refers to them. Without the option it names none
  - does not: the PE security cookie stays zero and runtime termination requires a Windows test

## Tried and refused

### no-detours

**REFUSED** · a function of the engine is never replaced by one of another library

| Where | Option |
|---|---|
| LINUX, X64 | `-fno-semantic-interposition` |

- **For:** engine, with OPTIMIZED
- **Why:** the engine is compiled for programs, where the compiler takes that for granted
- **Manual:** [cmdoption-clang-fno-semantic-interposition](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fno-semantic-interposition)
- **Shown** for LINUX X64 (llvm 23.1.8, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#detours-of-a-library-in-a-program-for-linux)
  - gives: nothing: the machine code is the same
  - does not: the client for Android, a library, was not looked at
- **Again:** when the engine becomes a library on Linux

### x87-fused-constants

**REFUSED** · a constant is loaded, not built from up to five instructions

| Where | Option |
|---|---|
| MACOS | `-Xclang -target-feature -Xclang -fuse-literals` |

- **For:** x87
- **Why:** it is a name inside the compiler, and the aligned tables of the sources cure the same
- **Manual:** [cmdoption-clang-Xclang](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-Xclang)
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#left-out)
  - gives: nothing with the tables
  - does not: without the tables it cures the constants as well
- **Again:** when the tables go

### x87-own-processor

**REFUSED** · the files of the software x87 are compiled for a processor of their own

| Where | Option |
|---|---|
| MACOS | `-mcpu=apple-m1` |

- **For:** x87
- **Why:** ThinLTO inlines a function only into one with the same options for the processor, so the routines stay calls
- **Manual:** [cmdoption-clang-mcpu](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-mcpu)
- **Shown** for MACOS (llvm, release not written down, 2026-12-24, **an older release**), [`docs/development/X87_MATH.md`](../../../docs/development/X87_MATH.md#left-out)
  - gives: nothing that was seen
  - does not: six routines stay calls, with 13 to 18 instructions more for each call
- **Again:** when all files of the simulation have the same processor

### x87-align-jumps

**REFUSED** · the target of a jump starts on a fetch boundary

| Where | Option |
|---|---|
| MACOS | `-falign-jumps=32` |

- **For:** x87
- **Why:** clang knows the option and does nothing with it
- **Manual:** [`falign_jumps_EQ`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/include/clang/Options/Options.td)
- **Shown** for MACOS (llvm 23.1.7, 2026-12-25), [page](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/include/clang/Options/Options.td#L7493)
  - gives: nothing: it stands in the group of options of GCC that clang ignores
  - does not: clang warns of it (-Wignored-optimization-argument), which would stop the build
- **Again:** when it leaves that group

### line-columns

**REFUSED** · the lines have no columns

| Where | Option |
|---|---|
| WINDOWS | none: tried on Linux, and refused there ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| LINUX | `-gno-column-info` |
| MACOS | none: tried on Linux, and refused there ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| ANDROID | none: tried on Linux, and refused there ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |

- **For:** everything, with LINE_TABLES
- **Why:** it changes the machine code of a test, and the packing saves more
- **Manual:** [cmdoption-clang-gcolumn-info](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-gcolumn-info)
- **Shown** for LINUX X64 (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test)
  - gives: a build folder of 4.4 GB, not 4.7
  - does not: not the same machine code in a test as with columns
- **Not shown** for LINUX ARM64: measured on Linux x64 only
- **Again:** when it is known why the code changes

### undefined-float-division

**REFUSED** · stops where a number with a fraction is divided by zero

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=float-divide-by-zero` |
| LINUX | `-fsanitize=float-divide-by-zero` |
| MACOS | `-fsanitize=float-divide-by-zero` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** clang defines the result, infinity, and the arithmetic of the simulation needs it
- **Manual:** [available-checks](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#available-checks)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined)
  - gives: ten places divide so on purpose
  - does not: a place where it was a mistake
- **Not shown** for WINDOWS, MACOS, ANDROID: nobody has tried it there. The places are in sources that every system compiles
- **Again:** when no source divides by zero on purpose any more

### include-case

**REFUSED** · an include with other letters than its file passes on a disk that ignores the case

| Where | Option |
|---|---|
| WINDOWS | none: it has the real windows.h |
| LINUX | `-Wno-nonportable-include-path` |
| MACOS | `-Wno-nonportable-include-path` |
| ANDROID | `-Wno-nonportable-include-path` |

- **For:** named
- **Why:** each include has the letters of its file, so the option would only hide the next one that has not
- **Manual:** [wnonportable-include-path](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wnonportable-include-path)
- **Shown** for MACOS (llvm 23.1.7, 2026-12-27), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#an-include-with-other-letters-than-its-file)
  - gives: nothing: no source of the client needs it
  - does not: the few sources that take a header made by the build
- **Not shown** for LINUX, ANDROID: tried on a Mac alone. The sources and the stand-ins for the headers of Windows are the same there
- **Again:** when a library that we do not write needs it

### windows-strong-stack-canary

**REFUSED** · checks frames with any local array or escaping stack address

| Where | Option |
|---|---|
| WINDOWS | `-fstack-protector-strong` |
| LINUX | none: outside the Windows GNU toolchain comparison |
| MACOS | none: outside the Windows GNU toolchain comparison |
| ANDROID | none: outside the Windows GNU toolchain comparison |

- **For:** everything
- **Why:** more frames are protected and each protected entry and return does additional work
- **Manual:** [cmdoption-clang-fstack-protector-strong](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fstack-protector-strong)
- **Its effect is looked at by:** [`cmake/programs/properties/check-windows-image.cmake`](../../../cmake/programs/properties/check-windows-image.cmake)
- **Shown** for WINDOWS (llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7, 2026-12-27), [`docs/development/build/README.md`](../../../docs/development/build/README.md#finished-program-properties)
  - gives: two protected functions in each probe against one with the basic mode
  - does not: the second protected function adds ten emitted instructions in each probe
- **Again:** count the additional protected functions along the simulation and untrusted-input paths

### windows-control-flow-guard

**REFUSED** · checks indirect calls against Windows control flow metadata

| Where | Option |
|---|---|
| WINDOWS | `-mguard=cf` |
| LINUX | none: Windows CFG is a PE loader policy |
| MACOS | none: Windows CFG is a PE loader policy |
| ANDROID | none: Windows CFG is a PE loader policy |

- **For:** everything
- **Why:** both compiler instrumentation and a linker-built target table are required for indirect-call enforcement
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/guard-enable-control-flow-guard#remarks), [`OPT_mguard_EQ`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/lib/Driver/ToolChains/MinGW.cpp)
- **Its effect is looked at by:** [`cmake/programs/properties/check-windows-image.cmake`](../../../cmake/programs/properties/check-windows-image.cmake)
- **Shown** for WINDOWS (llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7, 2026-12-27), [`docs/development/build/README.md`](../../../docs/development/build/README.md#finished-program-properties)
  - gives: both probes emit fifteen targets when the same option is also given to the linker
  - does not: each instrumented indirect call enters a dispatch on x64 or executes an extra check call on x86
- **Again:** count the dispatches on the simulation path and verify Windows enforcement with the same CRT

## Undecided

### undefined-classes

**UNDECIDED** · stops where an object is used as a class that it is not

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=vptr` |
| LINUX | `-fsanitize=vptr` |
| MACOS | `-fsanitize=vptr` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** it names true faults, and 56 programs do not link with it
- **Manual:** [available-checks](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#available-checks)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined)
  - gives: it names the global of issue 900 in 19 tests
  - does not: what 70 of 218 tests do, as their programs did not link
- **Not shown** for WINDOWS, MACOS, ANDROID: nobody has tried it there
- **Again:** when issues 900 and 1016 are cured and a source makes the type information of moho::UserEntity

### undefined-local-arrays

**UNDECIDED** · stops at an index past the end of an array whose size the compiler sees only while it optimizes

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=local-bounds` |
| LINUX | `-fsanitize=local-bounds` |
| MACOS | `-fsanitize=local-bounds` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** it was tried beside undefined-classes, whose faults ended most tests first
- **Manual:** [available-checks](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#available-checks)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: on Linux no test stopped for it, and 89 of 218 did not come to their cases. No test plants one
- **Again:** when it runs without undefined-classes, with a planted fault

### undefined-null-words

**UNDECIDED** · stops where a pointer that is declared never to be null is null

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=nullability` |
| LINUX | `-fsanitize=nullability` |
| MACOS | `-fsanitize=nullability` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** it reads words as _Nonnull, and no source of ours has one
- **Manual:** [available-checks](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#available-checks)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it can find nothing without these words
- **Again:** when a header of ours declares pointers with _Nonnull

### wrong-types

**UNDECIDED** · memory that is read as another type is named where it happens

| Where | Option |
|---|---|
| WINDOWS | none: clang does not offer it for Windows ([page](https://clang.llvm.org/docs/TypeSanitizer.html)) |
| LINUX | `-fsanitize=type` |
| MACOS | `-fsanitize=type` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything
- **Why:** the engine is compiled without the rule about types, and nobody knows how many places need that
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/TypeSanitizer.html#usage)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#memory-that-is-read-as-another-type)
  - gives: nothing for the engine: the first program of the build that ran, a small one of ours, filled the log with 718 MB about an array that is set as a whole
  - does not: a test of the engine was not reached. By the manual this finder is wrong about variables that are set as a whole
- **Not shown** for MACOS: a small program ran with it, and nobody has built the engine so
- **Again:** when the manual no longer names such variables among its limits

### warn-shadow

**UNDECIDED** · a name that hides another one is a warning

| Where | Option |
|---|---|
| WINDOWS | `-Wshadow` |
| LINUX | `-Wshadow` |
| MACOS | `-Wshadow` |
| ANDROID | `-Wshadow` |

- **For:** everything
- **Why:** the reader sees the wrong one
- **Manual:** [wshadow](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wshadow)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#every-warning-of-the-compiler)
  - gives: 44 places in 30 files of the engine
  - does not: whether one of them is a mistake: nobody has read them
- **Not shown** for WINDOWS, MACOS, ANDROID: the engine was counted for Linux alone
- **Again:** when somebody has read the places

### warn-conversion

**UNDECIDED** · a conversion that loses a part of the value is a warning

| Where | Option |
|---|---|
| WINDOWS | `-Wconversion` `-Wsign-conversion` |
| LINUX | `-Wconversion` `-Wsign-conversion` |
| MACOS | `-Wconversion` `-Wsign-conversion` |
| ANDROID | `-Wconversion` `-Wsign-conversion` |

- **For:** everything
- **Why:** where systems convert otherwise, the simulation differs
- **Manual:** [wconversion](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wconversion)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#every-warning-of-the-compiler)
  - gives: 553 places in 156 files where the sign changes, and 144 where a part of a number can be lost
  - does not: whether one of them is a mistake: nobody has read them
- **Not shown** for WINDOWS, MACOS, ANDROID: the engine was counted for Linux alone
- **Again:** when somebody has read the places

### warn-double

**UNDECIDED** · a float that becomes a double is a warning, and so is a comparison with == of two of them

| Where | Option |
|---|---|
| WINDOWS | `-Wdouble-promotion` `-Wfloat-equal` |
| LINUX | `-Wdouble-promotion` `-Wfloat-equal` |
| MACOS | `-Wdouble-promotion` `-Wfloat-equal` |
| ANDROID | `-Wdouble-promotion` `-Wfloat-equal` |

- **For:** everything
- **Why:** an operation is then rounded twice, and two numbers that should be equal are often not
- **Manual:** [wdouble-promotion](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wdouble-promotion), [wfloat-equal](https://releases.llvm.org/23.1.0/tools/clang/docs/DiagnosticsReference.html#wfloat-equal)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#every-warning-of-the-compiler)
  - gives: 851 places in 132 files where a float becomes a double, and 275 in 114 with ==
  - does not: whether one of them is a mistake: nobody has read them
- **Not shown** for WINDOWS, MACOS, ANDROID: the engine was counted for Linux alone
- **Again:** when somebody has read the places

### unset-memory

**UNDECIDED** · a value that nobody has set is named where a decision hangs on it

| Where | Option |
|---|---|
| WINDOWS | none: it is for Linux and BSD alone ([page](https://clang.llvm.org/docs/MemorySanitizer.html#supported-platforms)) |
| LINUX | `-fsanitize=memory` |
| MACOS | none: it is for Linux and BSD alone ([page](https://clang.llvm.org/docs/MemorySanitizer.html#supported-platforms)) |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything
- **Why:** the program does something else each time, and on each system
- **Manual:** [handling-external-code](https://releases.llvm.org/23.1.0/tools/clang/docs/MemorySanitizer.html#handling-external-code)
- **Not shown** for LINUX: read in the manual: every library in the program has to be compiled with it, the one of C++ too, else it names what is right
- **Again:** when the memory tests have a C++ library of their own that is compiled with it

### waiting-in-a-hurry

**UNDECIDED** · a function that may not wait, and asks for memory or a lock, is named

| Where | Option |
|---|---|
| WINDOWS | none: the manual names no Windows ([page](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/docs/RealtimeSanitizer.md)) |
| LINUX | `-fsanitize=realtime` |
| MACOS | `-fsanitize=realtime` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything
- **Why:** the sound breaks off when its thread waits
- **Manual:** [`usage`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/docs/RealtimeSanitizer.md)
- **Not shown** for LINUX, MACOS: read in the manual: it looks only at functions with the attribute nonblocking, and none of ours has it
- **Again:** when the function that fills the sound has that attribute

### calls-to-the-wrong-kind

**UNDECIDED** · a call or a cast to an object of another class ends the program

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=cfi` |
| LINUX | `-fsanitize=cfi` |
| MACOS | `-fsanitize=cfi` |
| ANDROID | `-fsanitize=cfi` |

- **For:** everything
- **Why:** old casts of the engine could hide one
- **Manual:** [bad-cast-checking](https://releases.llvm.org/23.1.0/tools/clang/docs/ControlFlowIntegrity.html#bad-cast-checking)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: read in the manual: it needs a link across all files. The look at undefined behaviour (row undefined-behaviour) names a wrong class at each call and each cast down to a class with virtual functions
- **Again:** when somebody plants a wrong cast that the look at undefined behaviour does not name

### memory-by-tags

**UNDECIDED** · memory that is not the program's is found by a tag in the address

| Where | Option |
|---|---|
| WINDOWS | none: it puts tags into the addresses of ARM64, and has another way with less use on x64 ([page](https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html#supported-architectures)) |
| LINUX | none: it puts tags into the addresses of ARM64, and has another way with less use on x64 ([page](https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html#supported-architectures)) |
| MACOS | none: it puts tags into the addresses of ARM64, and has another way with less use on x64 ([page](https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html#supported-architectures)) |
| ANDROID | `-fsanitize=hwaddress` |

- **For:** everything
- **Why:** it takes less memory than AddressSanitizer, so a whole game on a phone could run with it
- **Manual:** [comparison-with-addresssanitizer](https://releases.llvm.org/23.1.0/tools/clang/docs/HardwareAssistedAddressSanitizerDesign.html#comparison-with-addresssanitizer)
- **Not shown** for ANDROID: read in the manual: it is for ARM64 with Android or Linux, and no preset runs our tests there
- **Again:** when the tests run on a phone or its emulator

### inputs-that-nobody-wrote

**UNDECIDED** · a program of its own calls a reader of files with ever new inputs, and keeps those that reach new code

| Where | Option |
|---|---|
| WINDOWS | `-fsanitize=fuzzer` |
| LINUX | `-fsanitize=fuzzer` |
| MACOS | `-fsanitize=fuzzer` |
| ANDROID | `-fsanitize=fuzzer` |

- **For:** everything
- **Why:** a replay, a map or a mod comes from a stranger, and its reader may not break
- **Manual:** [`fuzz-target`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/docs/LibFuzzer.md)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: read in the manual: each reader needs a program of its own, and no reader of ours has one
- **Again:** when the reader of recorded games has such a program

## Forbidden, or given by others (compiler and linker)

### fast-math

**FORBIDDEN** · the compiler may compute other bits

- Each argument like this, as a regular expression: `` -(ffast-math|Ofast)|/fp:(fast|strict|contract)|-ffp-model=(fast|aggressive|strict) ``
- **Manual:** [cmdoption-ffast-math](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-ffast-math), [cmdoption-ffp-model](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-ffp-model), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior#remarks)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the manual says it, and nobody has played a recorded game with it

### fused-operations

**FORBIDDEN** · a product and a sum become one operation, which rounds once

- Each argument like this, as a regular expression: `` -ffp-contract=(on|fast|fast-honor-pragmas) ``
- **Manual:** [cmdoption-ffp-contract](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-ffp-contract)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the manual says it, and nobody has played a recorded game with it

### unsafe-math

**FORBIDDEN** · the compiler may compute other bits

- Each argument like this, as a regular expression: `` -f(un|no-un)?safe-math-optimizations|-f(associative|reciprocal|finite)-math(-only)? ``
- **Manual:** [cmdoption-f-no-unsafe-math-optimizations](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-f-no-unsafe-math-optimizations), [cmdoption-f-no-associative-math](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-f-no-associative-math)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the manual says it, and nobody has played a recorded game with it

### zeros-and-nans

**FORBIDDEN** · the compiler may compute other bits

- Each argument like this, as a regular expression: `` -fno-(signed-zeros|honor-nans|honor-infinities)|-fdenormal-fp-math.*|-ffp-exception-behavior=.* ``
- **Manual:** [cmdoption-f-no-signed-zeros](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-f-no-signed-zeros), [cmdoption-f-no-honor-nans](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-f-no-honor-nans), [cmdoption-ffp-exception-behavior](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-ffp-exception-behavior), [cmdoption-fdenormal-fp-math](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-fdenormal-fp-math)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the manual says it, and nobody has played a recorded game with it

### unsigned-char

**FORBIDDEN** · a char loses its sign, and the simulation reads its data wrong

- Each argument like this, as a regular expression: `` -funsigned-char ``
- **Manual:** [cmdoption-clang-funsigned-char](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-funsigned-char)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the types of the data, and nobody has tried it

### other-processor

**FORBIDDEN** · a game for a processor that nobody chose does not start on an older one

- Each argument like this, as a regular expression: `` -m(arch|cpu|tune)=.*|-m(fma|avx.*|f16c|bmi2?)|/arch:.* ``
- **Manual:** [cmdoption-clang-march](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-march), [cmdoption-clang-mcpu](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-mcpu), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/arch-x64#remarks)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the instructions of the processors, and nobody has written down a case

### other-target

**FORBIDDEN** · the name of a target chooses a processor by the back door

- Each argument like this, as a regular expression: `` --?target[= ][^ "]+|-arch (x86_64h|arm64e) ``
- **Manual:** [target-triple](https://releases.llvm.org/23.1.0/tools/clang/docs/CrossCompilation.html#target-triple)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the names of the targets, and nobody has written down a case

### strict-vtable-pointers

**FORBIDDEN** · the compiler may go on with the class that an object's memory had before

- Each argument like this, as a regular expression: `` -fstrict-vtable-pointers ``
- **Manual:** [cmdoption-clang-fstrict-vtable-pointers](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fstrict-vtable-pointers)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the manual. Nobody has counted where the engine makes one object in the place of another

### inner-switches

**FORBIDDEN** · an inner switch of the compiler is for its authors: one that no row of cmake/settings names was never measured

- Each argument like this, as a regular expression: `` -mllvm(=[^ ";]*)? ``
- **Manual:** [cmdoption-clang-mllvm](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-mllvm)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it is about switches that nobody has looked at

### options-in-a-file

**FORBIDDEN** · the options in that file are not in the command, where the check of the commands reads them

- Each argument like this, as a regular expression: `` @[^ ";]+|--config(-[a-z]+-dir)?([ =][^ ";]+)? ``
- **Manual:** [configuration-files](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#configuration-files)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from how the check reads. No case was seen

### builtin-functions

**FORBIDDEN** · the compiler may answer a call of the C library itself, with other bits

- Each argument like this, as a regular expression: `` -fbuiltin ``
- **Manual:** [cmdoption-clang-fbuiltin](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fbuiltin)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has played a recorded game with it

### split-lto-unit

**FORBIDDEN** · files that only register something start before all others, in another order than on other systems

- Each argument like this, as a regular expression: `` -fsplit-lto-unit ``
- **Manual:** [cmdoption-clang-fsplit-lto-unit](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-lto-unit)
- **Its effect is looked at by:** [`cmake/engine/start-order.cmake`](../../../cmake/engine/start-order.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the configure for Android stopped with split objects. No page of ours has its message

### no-outline-atomics

**FORBIDDEN** · each atomic operation is slow on all newer phones

- Each argument like this, as a regular expression: `` -mno-outline-atomics ``
- **Manual:** [cmdoption-clang-mno-outline-atomics](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-mno-outline-atomics)
- **Not shown** for ANDROID, LINUX ARM64: it follows from the instructions of newer processors, and nobody has timed it

### small-pages

**FORBIDDEN** · phones with memory pages of 16 KB do not start the game

- Each argument like this, as a regular expression: `` -Wl,-z,max-page-size=(4096|0x1000) ``
- **Manual:** [`max-page-size`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Driver.cpp)
- **Not shown** for ANDROID: no phone with such pages has tried it here

### less-optimized

**FORBIDDEN** · the compiler does less than it can for the speed of the game

- Each argument like this, as a regular expression: `` -O[01sz]|-O2|/O[d1] ``
- **For:** , with OPTIMIZED
- **Manual:** [cmdoption-clang-O](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-O), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/o1-o2-minimize-size-maximize-speed#remarks)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared a game with each of these levels

### files

**GIVEN** · CMake names the files: source, object, headers and libraries of a target, and the list of headers for Ninja

- Each argument like this, as a regular expression: `` -(c|o|x|MD|MT|MF|include|isystem|iframework|framework|L.+|l.+|I.+|F.+) ``
- **Manual:** [command:target_include_directories](https://cmake.org/cmake/help/v4.5/command/target_include_directories.html#command:target_include_directories)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it chooses files, and no option of ours

### definitions

**GIVEN** · a definition belongs to the source that reads it, and stands at its target. What the libraries of the compiler read has a row

- Each argument like this, as a regular expression: `` -D.+ ``
- **Manual:** [command:target_compile_definitions](https://cmake.org/cmake/help/v4.5/command/target_compile_definitions.html#command:target_compile_definitions)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: each is a choice of the program, and no option of the compiler

### language

**GIVEN** · CMake writes the standard of C and C++ that CMakeLists.txt asks for with CMAKE_CXX_STANDARD

- Each argument like this, as a regular expression: `` -std=(c|gnu)[+0-9a-z]+ ``
- **Manual:** [variable:CMAKE_CXX_STANDARD](https://cmake.org/cmake/help/v4.5/variable/CMAKE_CXX_STANDARD.html#variable:CMAKE_CXX_STANDARD)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the sources do not compile with an older one, which no page of ours shows

### computer

**GIVEN** · the toolchain file names the computer that the game is for, the oldest system and its SDK, which CMake needs before the first row

- Each argument like this, as a regular expression: `` -arch|-isysroot|--sysroot=.+|--target=.+|-target|-mmacosx-version-min=.+ ``
- **Manual:** [cmake-toolchains-7](https://cmake.org/cmake/help/v4.5/manual/cmake-toolchains.7.html#cmake-toolchains-7)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: what it may be is held by cmake/settings/never.cmake

### link-of-cmake

**GIVEN** · CMake writes how a program or library of this system is put together, and where it finds its libraries

- Each argument like this, as a regular expression: `` -Wl,-(search_paths_first|headerpad_max_install_names|rpath,.*|rpath-link,.*|soname,.*|install_name,.*|-dependency-file=.*)|-(mwindows|mconsole|shared|dynamiclib|bundle|pie|rdynamic|install_name)|-fPI[CE] ``
- **Manual:** [prop_tgt:POSITION_INDEPENDENT_CODE](https://cmake.org/cmake/help/v4.5/prop_tgt/POSITION_INDEPENDENT_CODE.html#prop_tgt:POSITION_INDEPENDENT_CODE)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the kind of the target, and is no choice of ours

### libraries

**GIVEN** · the libraries of a target, with the words that say how one is taken

- Each argument like this, as a regular expression: `` -Wl,(-weak_framework|--start-group|--end-group|--push-state.*|--pop-state|--as-needed|--no-as-needed|--whole-archive|--no-whole-archive|-force_load|[A-Za-z0-9_/.-]+\.a|-Bstatic|-Bdynamic|[A-Za-z][A-Za-z0-9]*) ``
- **Manual:** [command:target_link_libraries](https://cmake.org/cmake/help/v4.5/command/target_link_libraries.html#command:target_link_libraries)
- **Not shown** for LINUX, MACOS, ANDROID: each stands with its reason where the target names the library

### no-compiler-configuration

**GIVEN** · the Windows and macOS toolchain files keep local compiler configuration files out of the build

- Each argument like this, as a regular expression: `` --no-default-config ``
- **Manual:** [configuration-files](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#configuration-files)
- **Not shown** for WINDOWS, MACOS: the configure control plants a local configuration file. No native comparison has been recorded

### threads-of-the-link

**GIVEN** · the toolchain file gives it to the linker, since the trial of the compiler by CMake needs it

- Each argument like this, as a regular expression: `` -pthread ``
- **Manual:** [cmdoption-clang-pthread](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-pthread)
- **Not shown** for LINUX, MACOS, ANDROID: nobody has tried whether the C libraries of today still need it

### library-of-cxx

**GIVEN** · the toolchain files take the C++ library of LLVM, into the program, so that it starts where none is installed

- Each argument like this, as a regular expression: `` -stdlib=libc\+\+|-static-libstdc\+\+|-static-libgcc|-stdlib\+\+-isystem|-(rtlib|unwindlib|resource-dir)=.+|--(start|end)-no-unused-arguments ``
- **Manual:** [cmdoption-clang-stdlib](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-stdlib)
- **Not shown** for WINDOWS, LINUX, ANDROID: no page of ours compares it with the library of GCC

### linker

**GIVEN** · the Windows, Linux and Android toolchain files select the LLVM linker that reads the compiler's bitcode

- Each argument like this, as a regular expression: `` -fuse-ld=lld ``
- **Manual:** [cmdoption-clang-fuse-ld](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fuse-ld)
- **Not shown** for WINDOWS, LINUX, ANDROID: no page of ours compares it with another linker

### linker-of-xcode

**GIVEN** · the toolchain file of macOS has the compiler look in the selected Xcode first, as it would take the first ld of PATH

- Each argument like this, as a regular expression: `` -B/.+/usr/bin ``
- **Manual:** [cmdoption-clang-B-prefix](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-B-prefix)
- **Not shown** for MACOS: issue 1256 shows the ld of PATH started without it. No page of ours compares two linkers

### precompiled-headers

**GIVEN** · CMake makes the precompiled header of a target and gives it to each of its sources

- Each argument like this, as a regular expression: `` -Xclang|-(emit|include)-pch|-fpch-instantiate-templates|-Winvalid-pch ``
- **Manual:** [command:target_precompile_headers](https://cmake.org/cmake/help/v4.5/command/target_precompile_headers.html#command:target_precompile_headers)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the words are those of CMake, and whether a target has such a header is said where it is made

### warnings-of-the-link-driver

**GIVEN** · CMake gives it to clang, which starts the linker, where a warning of the linker stops the build: the row warnings-stop-link

- Each argument like this, as a regular expression: `` -Werror ``
- **Manual:** [prop_tgt:LINK_WARNING_AS_ERROR](https://cmake.org/cmake/help/v4.5/prop_tgt/LINK_WARNING_AS_ERROR.html#prop_tgt:LINK_WARNING_AS_ERROR)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the property

### headers-behind-all

**GIVEN** · cmake/deps/directx-sdk/headers-of-xact-and-d3dx11.cmake puts the old DirectX SDK behind the system layer, whose d3d9.h and d3dx9.h have to win

- Each argument like this, as a regular expression: `` -idirafter.+ ``
- **Manual:** [cmdoption-clang-idirafter-arg](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-idirafter-arg)
- **Not shown** for WINDOWS: it chooses files, and no page of ours says what the other order gives

### android-kit

**GIVEN** · the toolchain file of the NDK gives them to the compiler: names for a debugger, and a guard of the stack in functions with a buffer

- Each argument like this, as a regular expression: `` -g|-f(data-sections|unwind-tables|stack-protector-strong)|-no-canonical-prefixes|-Wformat|-Werror=(format-security|unguarded-availability)|-Qunused-arguments ``
- **Manual:** [cmdoption-clang-fstack-protector-strong](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fstack-protector-strong), [cmdoption-clang-funwind-tables](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-funwind-tables)
- **Not shown** for ANDROID: nobody has compared Android's stack protection settings in a released game

### android-kit-link

**GIVEN** · the toolchain file of the NDK gives them to the linker: one digest for each build, and a name that nothing has is an error

- Each argument like this, as a regular expression: `` -Wl,--(build-id=sha1|fatal-warnings|no-rosegment|no-undefined|no-undefined-version|gc-sections) ``
- **Manual:** [`rosegment`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td), [`build_id`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Not shown** for ANDROID: it follows from the manual, and nobody has compared a program without them

### start-of-sdl

**GIVEN** · SDL gives it to each program with the library: the linker keeps the function that Android looks up at the start

- Each argument like this, as a regular expression: `` -Wl,-u,JNI_OnLoad ``
- **Manual:** [`undefined`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Not shown** for ANDROID: cmake/launch/check-apk.cmake looks into the finished app. No page of ours says more
