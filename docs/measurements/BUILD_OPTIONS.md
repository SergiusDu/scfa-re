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
