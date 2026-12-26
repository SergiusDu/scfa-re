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
