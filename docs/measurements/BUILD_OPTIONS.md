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
| Tried too | a small project with `add_compile_options`: the configure ends with 1. The categories `strict` and `non-target-directive`, new in CMake 4.5, are below `author`, so the line switches them on |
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

## A file of faults for GitHub

`CMAKE_EXPORT_SARIF`, with which CMake writes what it finds wrong into a file that GitHub can show beside the code.

| | |
|---|---|
| Tried | a small project that ends with a fault of ours (`scfa_fault`) |
| With | CMake 4.5.2 |
| Seen | the fault is in the file with all its words. Its place is the `message` inside [`fault.cmake`](../../cmake/base/marks/fault.cmake), and who called it stands only in the list of calls. GitHub shows a fault at its place, so all of ours would stand at one line |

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
| Tried | all 209 tests for Linux x64, on a runner of GitHub, with every place told and none a stop |
| With | LLVM 23.1.7 |
| Seen | 50 places in 20 files: of the engine, its tests, libjuice and the C++ library |

| Kind | Places | Where |
|---|---|---|
| `alignment`: an object that does not begin where its type has to | 26 | `PipeStream.cpp` 11, `CNetUDPConnection.cpp` 4, `LuaObjectVm.inl` 2, `CMessage.cpp` 2, `ZLibOutputFilterStream.cpp` 2, `RbTree.h`, `LuaObjectClasses.inl`, `LuaKeyframeTests.cpp`; two in the C++ library, for a mutex |
| `enum`: a number that the enum does not have | 7 | `MemBufferStream.cpp` 3, `ZLibOutputFilterStream.cpp` 3, `Stream.cpp`; tests give it on purpose |
| `array-bounds`: past the end of an array | 5 | `MD5.cpp` 3, `LuaObjectApi.inl`, `targets_sim.cpp` |
| `function`: a call by a pointer of another type | 5 | libjuice, `picohash.h` |
| `null`: a field of an object that is not there | 2 | `LuaObjectLoadGc.inl` |
| `float-cast-overflow`: a number that an int cannot hold | 2 | `CEfxEmitter.cpp`, `ToolchainCheck.cpp` |
| `bool`: a byte that is neither 0 nor 1 | 1 | `FlowField.cpp`, by a saved game with a broken byte |
| `nonnull-attribute`: no address where one has to be | 1 | `Vector.h` |
| `shift-exponent`: a shift by the whole width | 1 | the C++ library, `__bit_reference` |
| all others: a division by zero, an index of another kind, functions without a result | 0 | - |
| not looked at: a sum that is too large, as `-fwrapv` says what it is. For what the group does not have, see below | - | - |

On Windows x64 the checks run without their runtime, which nobody has linked beside that of AddressSanitizer: the program stops by an
instruction and says no reason. All 220 tests on a runner of GitHub: three stop, `core`, `containers` and `remote_wire`, at the kinds `enum`,
`bool` and `float-cast-overflow` of the table, and at a shift by the whole width in Microsoft's `vector`, by its
[source](https://github.com/microsoft/STL/blob/main/stl/inc/vector).

That each kind is found is asked by [`PlantedFaultTests.cpp`](../../tests/platform/PlantedFaultTests.cpp), which makes each fault on purpose.
It found at once that no test with a sanitizer started on macOS: the runtime in Homebrew's archive names itself by a path that only
Homebrew fills in. [`bring-tools.cmake`](../../cmake/cache/bring-tools.cmake) writes the right one now.

| Time of the 211 tests of a later run | |
|---|---|
| with it, beside AddressSanitizer | 433 s |
| AddressSanitizer alone | 420 s |
| Not shown | which one is faster: one run each, on two machines |

**With the checks of LLVM's C++ library** (`_LIBCPP_HARDENING_MODE_EXTENSIVE`) beside both, 217 of 218 tests pass on Linux. The last one
failed by a fault of its own that is cured, not by the library. The mode `DEBUG` does not come to an end: it compares each element with itself, and `PATH_ReverseComponentLess` never ends for two
equal paths that begin with `\` or `:`.

**What the group `undefined` does not have** was tried on Linux too, for 218 tests:

| Kind | Seen | So |
|---|---|---|
| `float-divide-by-zero` | ten places divide by zero to get infinity: the exact arithmetic, `STIMap.cpp`, `Scalar.h` and a test. Clang [defines that result](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#available-checks) | refused |
| `vptr`: an object of another class | 56 programs do not link, as no source makes the type information of `moho::UserEntity`, so 70 tests had none. 19 of the others stop where a global gets a number before its constructor has run ([#900](https://github.com/Draiget/scfa-re/issues/900)). 12 places of `SteamLink.cpp` call an interface of Steam, which a test stands in for | not known; wrong classes are [#1016](https://github.com/Draiget/scfa-re/issues/1016) |
| `local-bounds`: past the end of a local array | in the same run, no test stopped for it | not known: no test plants one, and 89 tests did not come to their cases |
| `nullability` | nothing: no source of ours has its words, as `_Nonnull` | not known |

**A file cannot be passed over.** The cache once handed the compiler the preprocessed text,
and clang holds a line `src:` against the file that it reads, which is then none. In a run on
Linux with 20 such lines 51 of 211 tests failed, each at a place that a line named, and the job was green all the same, as it showed the
result and did not ask for it. A line `fun:` works for both ways of compiling.

**So** every kind is on, and stops. What is known is passed over by its kind and its function alone, in
[`memory-ignored.txt`](../../cmake/settings/memory-ignored.txt), and goes from there with its cure.

## Planted faults

[`PlantedFaultTests.cpp`](../../tests/platform/PlantedFaultTests.cpp) and [`LockOrderTests.cpp`](../../tests/platform/LockOrderTests.cpp) make each
fault on purpose, and ask the report for its kind and for the functions in it. With LLVM 23.1.7, by `scfa test memory` and `scfa test races`.

| Planted | Linux x64 | macOS ARM64 | Windows x64 |
|---|---|---|---|
| a read outside its memory | named, with its callers | named, with its callers | named, with its callers |
| a text without an end | named | named | named, but not in `strtol` and `strtoll` |
| a pointer to a local of a function that has ended | named | named | - |
| a global that is read before it is made | named | - | - |
| nine faults of what C++ leaves undefined | named | named | the program stops, without the name of the kind |
| one of them in a function that [`memory-ignored.txt`](../../cmake/settings/memory-ignored.txt) names | passed over | passed over | passed over |
| an empty optional that is read | named | named | - |
| two threads that write one number | named | named | - |
| two locks in both orders | named | named | - |

`-`: the runtime cannot do it there, and its row says why. Without the list, 88 of 218 tests stop on Linux at the one global of
[#900](https://github.com/Draiget/scfa-re/issues/900), so the look at the order of globals finds true faults too.

**On Windows nothing watches `strtol` and `strtoll`** when the C library is inside the program (`/MT`), as in ours. Shown with a program that hands
nine functions four bytes without an end, with LLVM 23.1.7 on windows-2022:

| | `strict_string_checks=0` | `=1` |
|---|---|---|
| `strlen`, `strnlen`, `strcpy` | named | named |
| `atoi`, `atol`, `strcmp`, `strchr` | not named | named |
| `strtol`, `strtoll` with `/MD` | not named | named |
| `strtol`, `strtoll` with `/MT` | not named | **not named** |

**A correct program can be called faulty** by `strict_string_checks`: `strndup(text, 4)` on four bytes without an end is right, as the bound
says how much is read, and the runtime reads on. On macOS the PDF reader of the system does so when SDL loads a cursor, so there
`intercept_strndup=0` stands beside it. Shown with a program of five lines and with the test `shell_tool_window_owner`.

## Tests that passed

[`passed-tests.cmake`](../../cmake/launch/passed-tests.cmake) keeps a record of what each test had read when it passed, by content
([how](../development/build/MARKS_AND_RECORD.md#only-what-changed)).

| | |
|---|---|
| Measured | the C++ tests of `scfa test dev` for macOS on ARM64, built before, ten at a time, each once, while other work ran on the computer |
| With | CMake 4.5.2 |

| What changed since the last run | Tests that ran | Time of the tests | Time of the whole command |
|---|---|---|---|
| nobody had run them | 225 of 225 | 256 s | 407 s, with 469 steps of the build |
| nothing | 31 of 225 | 6 s | 15 s |

What still runs with nothing changed: tests that skip a case on this computer, and those whose row says `EACH_RUN`.

**`ctest --out-of-date` was tried first** and refused: after a run with one failed test the next one said that no tests were found.
It compares [times](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-out-of-date), so other bytes with an old time are not seen.

**What the tests open** was read with `strace` on Linux, for each of the 209 tests: 45 of them open files of the checkout, which
ctest does not know. Their rows name them, by the paths that they hand over or behind `READS`.

**Not known:** a change of the engine. It links every program that has it again, so all of their tests run.

## What a commit costs

The programs that people get name their commit. The tests had it in them too, and now have not
([how](../development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine), [#1225](https://github.com/Draiget/scfa-re/issues/1225)).

| | |
|---|---|
| Measured | `scfa test dev` for macOS on ARM64, right after a run of it, with one empty commit between them. Once each, while other work ran on the computer: more of it in the first run |
| With | CMake 4.5.2, LLVM 23.1.7 |

| | Programs linked again | Tests that ran | Time of the whole command |
|---|---|---|---|
| the commit in every program with the engine | 79 | 119 of 225 | 90 s |
| the commit only in what people get | 2: the client and headless | 33 of 227 | 22 s |

The counts are exact. The times show the size and no more, as the load was not equal.

## Names in a report

What the runtime of a sanitizer writes for each address of a report.

| | |
|---|---|
| Tried | `scfa test memory` on Linux x64, in the container of our workflows, with the look for memory that is not given back switched on |
| With | LLVM 23.1.7 |
| Seen | 22 of 211 tests fail, and each line of their reports is as `#1 0x5631ae1e07f7  (.../scfa_core_tests+0x85b7f7)`: no function, no file |
| Cause | the runtime looks for `llvm-symbolizer` in the `PATH`. Ours stands beside the compiler, which no `PATH` names. On macOS it asks `atos`, on Windows the system |

## Tests in another order

`ctest --schedule-random` with `GTEST_SHUFFLE=1`, so that the tests and the cases in each program run in an order by a number.

| | |
|---|---|
| Tried | on Linux x64 all 209 tests with the numbers 11, 222 and 3333; on macOS 198, without those of the launcher, with 7, 77, 777 and 7777 |
| With | CMake 4.5.2 and the GoogleTest of [`tools.cmake`](../../cmake/settings/tools.cmake) |

| Fails | With | Cause |
|---|---|---|
| `render_math`, `TesselatorFixture.IndexAtSamplesClampsAndCaches` | Linux: 11, 222 | [`CTesselator::GetData`](../../src/moho/render/tess/CTesselator.cpp) reads a table that nobody has set, and looks at a rectangle behind those that are there. When the object gets the memory of an earlier one, it finds that one's rectangle |
| `netlink`, `NetlinkThreadPlacer.TheJuiceThreadAndTheDelayedSenderArePlaced` | Linux: 222, 3333. macOS: 777, 7777 | the thread that it looks at is placed once in a process, and an earlier case has done so. Two cases beside it have a process of their own for that |

**So** another order finds faults. It is switched on when both are cured, else a pull request fails by the number that it gets.

## A program that ends before its cases do

A test that calls `exit(0)` ends its program with "right", and nobody misses the other cases. GoogleTest leaves a file behind then, when
`TEST_PREMATURE_EXIT_FILE` names one.

| | |
|---|---|
| Tried | the 183 test programs with GoogleTest, on Linux x64 |
| Seen | none leaves the file. ctest does not look for it, so a program of ours would have to |

## Every warning of the compiler

`-Weverything` over each source of the engine, to know what each group of warnings would name.

| | |
|---|---|
| Tried | the 1448 sources below `src` that the build for Linux x64 compiles, on a runner of GitHub |
| With | LLVM 23.1.7 |
| Seen | 148184 places in 91 groups. All other groups name nothing |
| Checked | by a search for casts in the old form: it finds 62, the compiler 39. The rest is text for shaders, and code for Windows |

| Group | Places | Files |
|---|---|---|
| `-Wshadow` | 44 | 30 |
| `-Wsign-conversion` | 553 | 156 |
| `-Wimplicit-int-float-conversion`, `-Wimplicit-float-conversion`, `-Wimplicit-int-conversion`, `-Wshorten-64-to-32` | 48, 45, 6, 45 | 13, 11, 3, 16 |
| `-Wdouble-promotion` | 851 | 132 |
| `-Wfloat-equal` | 275 | 114 |
| `-Wunreachable-code` | 57 | 26 |
| `-Wcomma` | 42 | 21 |
| `-Wsuggest-override` | 37 | 6 |
| `-Wcast-function-type-strict` | 142 | 8 |
| `-Wconditional-uninitialized`, on macOS | 3 | 2: `LogExpAttempt.h`, `TrigAttempt.h` |

`-Weverything` itself is no choice: it grows with each release of the compiler, and a warning stops the build, so whoever has a newer
compiler could not build.

## Warnings that nobody had switched on

Of the groups that name nothing in the engine, 112 are off by themselves and are about C++. These were tried for the row
`warnings-of-mistakes`.

| | |
|---|---|
| Planted | one small mistake for each of 24 groups, compiled for macOS with `-Wall -Wextra`, and with the group too |
| With | LLVM 23.1.7 |
| Seen | 12 groups name their mistake, over which the usual level goes on. For the other 12 the usual level had named it, or the mistake was not one for that group: they are not taken |
| Places | all 1972 sources of ours for macOS, tests and tools too: seven, which are cured. On Windows two more: a report of a crash and one of the editor had the time of the build in them, which an object from the compiler's cache has from another build. They name the commit now |
| Planted on Windows x64 | eleven of the twelve name their mistake there, in the options of our build. The twelfth, an enum that is compared to be below zero, is none there: an enum has a sign on Windows |
| Time | 33 sources, three times each way in turns: 28.9, 26.1 and 24.2 s of the processor without, 28.1, 25.0 and 24.4 s with. No difference to be seen |

## The static analyzer

`clang-analyzer-*` of clang-tidy, over five of six parts of the same sources; the machine of the sixth part failed before it began.

| Seen | Places |
|---|---|
| all | 324 places in 139 files, by 21 checks |
| `core.NullDereference` | 44, of them 18 in `src/moho/net` |
| `cplusplus.NewDelete` | 31 |
| `core.CallAndMessage` | 27 |
| `security.ArrayBound` | 24, of them 7 in `src/moho/math` |
| `optin.core.EnumCastOutOfRange` | 109 |

Nobody has read them yet, so nobody knows how many are mistakes.

## Memory that is read as another type

`-fsanitize=type` in place of AddressSanitizer, in `scfa test memory`.

| | |
|---|---|
| Tried | the build for Linux x64 on a runner of GitHub, stopped after 83 minutes |
| With | LLVM 23.1.7 |
| Seen | the program of the gates ran, a small one that each build starts, and wrote 718 MB of reports: "READ of size 4 [...] with type int accesses part of an existing object of type std::__1::array<unsigned int, 64ul>". A gate then failed, and no test ran |
| Read | the [manual](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/docs/TypeSanitizer.md#limitations) names variables that are set as a whole among what it gets wrong |
| Not known | whether these reports are of that kind: a small program with such an array gave none on macOS |

## Files and lines in each test

`-gline-tables-only` at the compile, `-Wl,--compress-debug-sections=` at the link. All tests and the client, without the compiler
cache; each number of a row comes from the same machine.

| Linux x64 | Build folder | Build, seconds on three machines |
|---|---|---|
| without lines | 1.9 GB | 897, 1213, 800 |
| lines | 4.7 GB | 985, 1260, 831 |
| lines without columns, `-gno-column-info` | 4.4 GB | - |

| Linux x64, another day's three machines | Build folder | Build, seconds |
|---|---|---|
| lines | 4.7 GB | 746, 999, 1336 |
| packed with zlib | 3.1 GB | 755, 1023, 1338 |
| packed with zstd | 3.0 GB | 780, 981, 1352 |

| Windows x64, one machine | Build folder | Build, seconds |
|---|---|---|
| whole debug information | 18.5 GB | 2045 |
| lines | 10.9 GB | 1868 |

| Size of all programs, objects | Linux x64 | Windows x64 | macOS arm64 |
|---|---|---|---|
| without lines; on Windows whole debug information | - | 1886, 1758 MB | 1191, 255 MB |
| lines | 3867, 533 MB | 1886, 926 MB | 1340, 675 MB |

| Linux x64, compile and link apart | Time more than without | 95 % interval |
|---|---|---|
| compile of three sources (6.5, 1.1 and 0.36 s without) | 9.6, 7.3 and 5.3 % | 9.0 to 10.2, 5.9 to 8.7, 2.7 to 7.9 % |
| link of `scfa_lua_tests` (0.14 s without) with lines | 0.05 s | 33 to 37 % |
| the same, packed with zlib | 0.49 s | 280 to 373 % |

Six machines, each one sample: seven pairs in turns on one processor, form `dev`, no compiler cache. A link packs on all
processors in a build, so there it takes less time than here. What the lines bring into that program is 34.8 MB as they are and
12.7 MB packed. So a build takes longer by its compiles, and the folder is larger by its programs.

The files and lines lie in each program on Linux, in the `.pdb` beside it on Windows and in the objects on macOS, whose folder
grew from 1.7 to 2.4 GB.

| | |
|---|---|
| With | LLVM 23.1.7, GitHub's machines with 4 processors |
| Seen | the machine code of a test is the same with and without lines, and another one without columns; packing leaves the code of a small program as it was |
| Could it have shown the opposite? | yes: the digest of the code told the build without columns from the others |
| Not known | whether packing makes a whole build slower: three machines are too few for a difference that small |

## Headers of the tools by the same words on each computer

`/clang:-ffile-prefix-map=<folder>=toolchain\<name>`, for LLVM, Microsoft's library and the SDK. The same sources were compiled
twice on one machine without the compiler cache, the second time with LLVM and Microsoft's library in another folder.

| Windows | Objects | That differ with the option | Without it |
|---|---|---|---|
| x64 | 228 | 5 | 64 |
| x86 | 228 | 5 | 64 |

| | |
|---|---|
| Built | four test programs with GoogleTest, the setup and their libraries, form `dev` |
| With | LLVM 23.1.7, Microsoft's library 14.44 |
| Those that differ all the same | four that CMake compiles to look at the compiler, and one test that is told its build folder |
| Could it have shown the opposite? | yes: the build without the option did |
| Not known | whether the folder of the SDK changes an object, as it lay in one place |

## A configuration file of the compiler

`--no-default-config`. Without it clang reads `clang.cfg`, and clang-cl `clang-cl.cfg`, from the folder of the user, of the system and
of the compiler itself, and adds the options in it to each command.

| | |
|---|---|
| Compiled | `a * 0.5f`, with a file that has `-fdenormal-fp-math=positive-zero`, for Linux, Android (each x64 and ARM64) and Windows (x64 and x86) |
| With | LLVM 23.1.7 on macOS |
| Seen | without the option the function is compiled to turn the smallest numbers into zero, on all six; with it on none |
| Seen at the link, for Linux x64 | `-ffast-math` of the file stands in the command. By the [source of clang](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/lib/Driver/ToolChain.cpp) it then links `crtfastmath.o` |
| Could it have shown the opposite? | yes: the same command without the option did |
| Held by | each configure: its trial has such a file, which names one that is not there and so would stop the compiler |

## An include with other letters than its file

`-Wno-nonportable-include-path`, for the client on a disk that ignores the case of letters. While `<windows.h>` found the
stand-in `Windows.h` there, clang warned of it. Now each include has the letters of its file.

| | |
|---|---|
| Preprocessed | the 1352 sources of the engine and the client for macOS, by the arguments of their targets, with this warning as an error |
| With | LLVM 23.1.7 on macOS; the engine on a disk that tells the letters apart, its libraries on one that does not |
| Seen | no source needs the option, and none misses a header. The text of 1349 is the same as with the old names, but for one blank line where a made header had stood |
| Could it have shown the opposite? | yes: a planted declaration in the stand-in changed the text of each, and `<Windows.h>` in a source stops with the warning |
| Not known | three sources that include a header made by the build, which was not there |
| Held by | the rule [`include-capitals`](../development/build/CHECKS.md#letters-of-an-include), and the warning itself |

## Classes of the library and direct calls

`-Xclang=-flto-visibility-public-std`, for Windows with mingw-w64. `-fwhole-program-vtables` lets the linker call the one class it
sees. On Windows clang takes each class as seen by our files alone, also those of the C++ library, whose code lies in a
finished file. The driver clang-cl [adds the option by itself](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/lib/Driver/ToolChains/Clang.cpp), the one for mingw-w64 does not.

| | |
|---|---|
| Built | a program that opens a `std::ofstream` and prints with `std::cout`, `-O3 -flto=thin -fwhole-program-vtables`, x64 and x86 |
| With | LLVM 23.1.7 with its own library, mingw-w64 of 2026-12-15 |
| Direct calls into `std::basic_filebuf` | 16 without the option, 1 with it, on both processors |
| What it did | the check of the simulation's math, built as the game is, ended at its first `std::cout` with an access violation on Windows, three times of three. Without optimization across files it said what was wrong |
| Could it have shown the opposite? | yes: the same program with the option did |
| Not known | how often the game would have met it, and whether another finished library has classes that are taken so |
| Held by | each configure: its trial has such a class |

## The C++ library in the link of the game

libc++ and libc++abi for Windows are objects with machine code and bitcode (`-ffat-lto-objects`), and the linker of a game with
ThinLTO takes the bitcode (`-Wl,--fat-lto-objects`). Why, and what else was tried:
[the library is a part of the game](../development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game).

**Real programs**, linked twice from the same objects, first with the library as finished machine code without a processor, then as it
is now. LLVM 23.1.7, mingw-w64 of 2026-12-15, options of a released game without a profile. A call counts when it leads from code
that is not the library's to a function that the library exports.

| Program | Calls into the library | Its functions that are called | Its functions that stand apart | Bytes |
|---|---|---|---|---|
| `scfa_server_probe`, x64 | 54675 → 51499 | 247 → 173 | 939 → 714 | 9381376 → 9484800 |
| `scfa_netchannel_tests`, x64 | 7217 → 7145 | 114 → 105 | 727 → 608 | 2494464 → 2493952 |
| `scfa_netchannel_tests`, x86 | 7488 → 7321 | 115 → 104 | 728 → 631 | 2551296 → 2677248 |
| `scfa_netchannel_tests`, x86-64-v3 | 7218 → 7149 | 114 → 105 | 727 → 608 | 2524672 → 2520064 |

| | |
|---|---|
| Biggest single change | the engine's own `operator new` asked `std::get_new_handler` in a loop, inlined 1918 times into the server's probe. The linker now sees that nobody sets a handler: the loop is gone, and no such call is left |
| Processor | for x86-64-v3 the program has 17872 instructions with a VEX prefix, before 15508, and no fused one |
| Tracing in libunwind | 22 calls of its log and 9 of `getenv` on x64, 33 and 42 on x86, now none |
| Same library everywhere | made in two folders with other names: 1836 files, byte for byte equal. With whole names of the sources the bitcode had the folder in it |
| Order of static initializers | two files and `std::cout`: the same list, with the library's own one, `.ctors.65435`, at the same place |
| Could it have shown the opposite? | yes: a library with other options of the engine, or for a higher processor, is imported and not inlined. The trial of the configure said `apart` for both |
| Android | NDK 29.0.14206865 on macOS, a library of one file with `-static-libstdc++ -Wl,--fat-lto-objects`: `joined` for x86-64, `apart` for ARM64. The NDK's functions carry `branch-target-enforcement` and `sign-return-address`; with `-mbranch-protection=standard` in the program too it is `joined` |
| Not known | time: nothing was timed. What `-mbranch-protection=standard` would cost a game on Android. Whether LLVM's archive for Linux still has the bitcode of its `libc++.a` |
| Held by | each configure ([`try-function-in-the-cxx-library.cmake`](../../cmake/options/try-function-in-the-cxx-library.cmake)), and a look at the library when it is made ([`look-at-finished-library.cmake`](../../cmake/deps/cxx-library/look-at-finished-library.cmake)) |
