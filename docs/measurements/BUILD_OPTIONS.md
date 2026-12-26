# Options of the build: what was tried

What a trial of an option showed, for the rows of [`cmake/settings`](../../cmake/settings) that name this page as their proof. What
each option is for, and whether it is taken, stands in the row; the form of both:
[a row for each option](../development/build/OPTION_ROWS.md). What a whole released game gains:
[SWITCHES.md](../reference/SWITCHES.md#what-a-released-game-is-built-with).

## The name of the source for a function that ThinLTO moves

`-mllvm -use-source-filename-for-promoted-locals`, at the link. A function that only its own file sees gets another name when
ThinLTO lets a second file call it. The name ends in a number made of the file's code, so it changes with the file, and a profile
that was counted after inlining no longer finds it. This option takes the path of the file in place of the number.

| | |
|---|---|
| Built | the small programs of [`cmake/options/try`](../../cmake/options/try), as a released game for Linux x64 with a profile, by the configure |
| With | LLVM 23.1.7, lld |
| Seen | the virtual call with one target is no longer direct: "a virtual call with one target has to be `direct` across files [...] but the program has: indirect". Without the option the same configure passes |
| Cause | the two parts of LLVM name the function each in its own way: [`WholeProgramDevirt.cpp`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/Transforms/IPO/WholeProgramDevirt.cpp#L990-L1000) always by the number, [`FunctionImportUtils.cpp`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/Transforms/Utils/FunctionImportUtils.cpp#L149-L161) by the path |
| Not known | Windows, whose trial stopped at something else, and macOS, where an undefined symbol was seen once and its log is gone |

## The old name for a function that ThinLTO moves

`-mllvm -always-rename-promoted-locals=false`, at the link. The function keeps its name where no other one has it.

| | |
|---|---|
| Read in | the source of LLVM 23.1.7: [`LTO.cpp`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/LTO/LTO.cpp#L2148-L2156) collects the names to keep only when the link is told `--lto-whole-program-visibility` |
| So | without that switch, which no link of ours has, the names of virtual functions change as before |
| Not known | whether our programs may promise that visibility. A class of the C++ library whose machine code is already made could then get a direct call that is wrong |

## Detours of a library in a program for Linux

`-fno-semantic-interposition`, for the whole engine. In a library for ELF another one may replace a function, so the compiler
calls it through a table and does not inline it.

| | |
|---|---|
| Compiled | one file with a call between two of its functions and a variable of its own, for Linux x64 with `-O3` |
| With | LLVM 23.1.8, clang on macOS |
| Seen | the same machine code with and without the option, and no use of a table: clang compiles for a program (`-pic-is-pie`) |
| Could it have shown the opposite? | yes: with `-fPIC -fsemantic-interposition` the same file uses the table |
| Not known | the client for Android, which is a library |

## The level behind `/O2` of clang-cl

| | |
|---|---|
| Asked | `clang-cl /O2 -###`, which prints what the driver hands to the compiler, for Windows x64 |
| With | LLVM 23.1.8, clang on macOS |
| Seen | `-O3`, as the other systems have it |

## What CMake warns of

`cmake_diagnostic(SET CMD_AUTHOR SEND_ERROR RECURSE)`, in the first file that each script and configure of ours reads.

| | |
|---|---|
| Tried | a script that calls `message(AUTHOR_WARNING)`, `message(DEPRECATION)`, an old command and a variable that nobody has set, each by itself |
| With | CMake 4.5.2 |
| Seen | without the line the first three print a warning and the script ends with 0; with it they print an error and it ends with 1 |
| Not shown | a script goes on to its last line before it ends, so what stands behind the warning still runs |

## An option that no file reads

`"errors": { "unusedCli": true }` in the presets, instead of `-Werror=unused-cli` in our own command.

| | |
|---|---|
| Tried | a small project with a preset of version 13, configured with a misspelt `-D`, then once more with the same words |
| With | CMake 4.5.2 |
| Seen | the first configure ends with 1 and names the option. The second ends with 0, as the folder has kept its value |
| So | `scfa` lets CMake forget each option before it reads it again |

## Libraries in a circle

The global property `GLOBAL_DEPENDS_NO_CYCLES`.

| | |
|---|---|
| Tried | two static libraries that link each other; and the whole project for macOS |
| With | CMake 4.5.2 |
| Seen | without it the two pass; with it the configure ends with 1 and names both. The project has no circle: it configures as before |

## Made files that nobody names

`ninja -t missingdeps`, after a build.

| | |
|---|---|
| Tried | two programs that read a made header, one of which names it as a source; and the finished build of all tests for macOS |
| With | Ninja 1.13.2 |
| Seen | for the one without the name: "Missing dep: [...] wrong.c.o uses [...] made.h", and it ends with 3. In the project it looked at 2526 steps and found none, in 0.05 s |

## Searches that must find something

`CMAKE_FIND_REQUIRED`, for every `find_program` and `find_library` at once.

| | |
|---|---|
| Tried | the configure of the small program that judges the build's files, on macOS |
| With | CMake 4.5.2 |
| Seen | it stops in CMake's own `CMakeFindBinUtils.cmake`: "Could not find CMAKE_OBJCOPY using the following names: objcopy" |
| So | CMake's modules search for what may be missing and do not say `OPTIONAL`. Our rule `way-find` looks only at our own files, and stays |

## Libraries that are no targets

`CMAKE_LINK_LIBRARIES_ONLY_TARGETS`.

| | |
|---|---|
| Tried | the whole project for macOS |
| With | CMake 4.5.2 |
| Seen | five calls stop, each for a library of the system: `m`, `Foundation`, `CoreFoundation`, `AppKit`. No misspelt target of ours was among them |

## Properties that nobody has declared

The global property `REPORT_UNDEFINED_PROPERTIES`.

| | |
|---|---|
| Tried | the whole project for macOS, with the property set to a file |
| With | CMake 4.5.2 |
| Seen | no file is written. Only the manual still names the property: no source or module of that release has the word |

## A digest of the environment

`CMAKE_SYSTEM_ENVIRONMENT_ID` with `CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH`, which starts a new folder when the computer has changed.

| | |
|---|---|
| Tried | a small project configured with `-D` options, then with another value |
| With | CMake 4.5.2 |
| Seen | the new start loses each `-D` option, and each configure that Ninja starts by itself warns, as it does not have the variable |

## Wrappers of the compiler

The property `COMPILE_WRAPPERS` in place of `CXX_COMPILER_LAUNCHER`.

| | |
|---|---|
| Tried | a small project with one wrapper, and its `build.ninja` |
| With | CMake 4.5.2, Ninja 1.13.2 |
| Seen | the wrapper stands in the plan once for each source, as a launcher does: 2 of 2. The plan gets no smaller |

## Short names of objects

`CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT`: an object gets a digest for its name and not the path of its source.

| | |
|---|---|
| Measured | the configure of the whole project for Windows x64 with all tests, 3683 objects, on a runner of GitHub: twice in a new folder and three times each with the objects there, in turns with the long names |
| With | CMake 4.5.2, Ninja 1.13.2 |
| Seen | CMake writes the plan in 7.7 to 7.8 s, and in 9.9 to 10.0 s with the long names; the rest of the configure is the same. The plan has 18.1 MB in place of 19.2. Ninja reads both in 0.12 s |
| Longest name | 193 signs, and 69 with the short ones. Windows allows 260 |
| So | 2 s of a configure that runs only when a file of the build has changed, for faults, gates and profiles that no longer say which source they mean |

## The linker by a word of CMake

`CMAKE_LINKER_TYPE=LLD` in the toolchain file of Linux, in place of `-fuse-ld=lld` in the flags of each link.

| | |
|---|---|
| Tried | the configure for Linux x64 on a runner of GitHub |
| With | CMake 4.5.2, LLVM 23.1.7 |
| Seen | the configure stops: "/usr/bin/ld: unrecognized option '--icf=safe'". The trials of the rows ([`try-settings.cmake`](../../cmake/options/try-settings.cmake)) are links of their own, outside the targets of CMake. They read the flags, so they took the linker of the system |
| Read | CMake would write the same word ([`Linux-GNU.cmake`](https://github.com/Kitware/CMake/blob/v4.5.2/Modules/Platform/Linux-GNU.cmake#L20)), for its own targets alone. The flags reach every link |

## What C++ leaves undefined

`-fsanitize=undefined` beside AddressSanitizer, in `scfa test memory`.

| | |
|---|---|
| Tried | all tests for Linux x64, 209, on a runner of GitHub, with every place told and none a stop |
| With | LLVM 23.1.7 |
| Seen | 31 places, of the engine, its libraries and the C++ library |

| Part of the look | Places | Where |
|---|---|---|
| `alignment`: an object that does not begin where its type has to | 21 | `RbTree.h`, `PipeStream.cpp`, `ZLibOutputFilterStream.cpp`, `CNetUDPConnection.cpp`, `CMessage.cpp`, `LuaObjectVm.inl`; two in the C++ library, for a mutex of `PipeStream.cpp` |
| `null`: a member of an object that is not there | 3 | `LuaObjectLoadGc.inl` |
| `array-bounds`: past the end of an array of one | 2 | `LuaObjectApi.inl`, `targets_sim.cpp` |
| `function`: a call by a pointer of another type | 5 | libjuice, `picohash.h` |
| all others: numbers that are too large, shifts, enums, `bool`, casts to another class, functions without a result | 0 | - |

**So** the parts without a place are on, and stop. Each of the four comes when its places are cured.

## Tests that passed

`ctest --out-of-date`, with what [`passed-tests.cmake`](../../cmake/launch/passed-tests.cmake) adds.

| | |
|---|---|
| Measured | the C++ tests of `scfa test dev` for macOS on ARM64, built before, ten at a time, each once, while other work ran on the computer |
| With | CMake 4.5.2 |

| What changed since the last run | Tests that ran | Time of the tests |
|---|---|---|
| all of them run, as before | 217 of 217 | 191 s |
| nothing | 22 of 219 | 5 s |

What still runs with nothing changed: tests that skip a case on this computer, and those whose row says `EACH_RUN`.

**What the tests open** was read with `strace` on Linux, for each of the 209 tests: 45 of them open files of the checkout, which
ctest does not know. Their rows name them, by the paths that they hand over or behind `READS`.

**Not known:** a change of the engine. It links every program that has it again, so all of their tests run.
