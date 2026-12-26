<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Settings of CMake

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### standard-is-kept

**TAKEN** · a compiler that does not know the standard of C++ stops the configure

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_CXX_STANDARD_REQUIRED=ON` |
| LINUX | `CMAKE_CXX_STANDARD_REQUIRED=ON` |
| MACOS | `CMAKE_CXX_STANDARD_REQUIRED=ON` |
| ANDROID | `CMAKE_CXX_STANDARD_REQUIRED=ON` |

- **Why:** CMake would take an older one without a word
- **Manual:** [variable:CMAKE_CXX_STANDARD_REQUIRED](https://cmake.org/cmake/help/v4.5/variable/CMAKE_CXX_STANDARD_REQUIRED.html#variable:CMAKE_CXX_STANDARD_REQUIRED)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the manual

### no-extensions-of-gnu

**TAKEN** · no extension of GNU in the standard

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_CXX_EXTENSIONS=OFF` |
| LINUX | `CMAKE_CXX_EXTENSIONS=OFF` |
| MACOS | `CMAKE_CXX_EXTENSIONS=OFF` |
| ANDROID | `CMAKE_CXX_EXTENSIONS=OFF` |

- **Why:** each compiler then reads the sources alike
- **Manual:** [variable:CMAKE_CXX_EXTENSIONS](https://cmake.org/cmake/help/v4.5/variable/CMAKE_CXX_EXTENSIONS.html#variable:CMAKE_CXX_EXTENSIONS)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the manual

### commands-are-written

**TAKEN** · every command that compiles is written into compile_commands.json

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_EXPORT_COMPILE_COMMANDS=ON` |
| LINUX | `CMAKE_EXPORT_COMPILE_COMMANDS=ON` |
| MACOS | `CMAKE_EXPORT_COMPILE_COMMANDS=ON` |
| ANDROID | `CMAKE_EXPORT_COMPILE_COMMANDS=ON` |

- **Why:** the gate judges them (cmake/options/check-settings.cmake), and editors read them
- **Manual:** [variable:CMAKE_EXPORT_COMPILE_COMMANDS](https://cmake.org/cmake/help/v4.5/variable/CMAKE_EXPORT_COMPILE_COMMANDS.html#variable:CMAKE_EXPORT_COMPILE_COMMANDS)
- **Its effect is looked at by:** [`cmake/options/check-settings.cmake`](../../../cmake/options/check-settings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the gate stops without the file

### no-modules

**TAKEN** · no source is looked through for modules of C++

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_CXX_SCAN_FOR_MODULES=OFF` |
| LINUX | `CMAKE_CXX_SCAN_FOR_MODULES=OFF` |
| MACOS | `CMAKE_CXX_SCAN_FOR_MODULES=OFF` |
| ANDROID | `CMAKE_CXX_SCAN_FOR_MODULES=OFF` |

- **Why:** the engine has none, and the look is one more program for each source
- **Manual:** [variable:CMAKE_CXX_SCAN_FOR_MODULES](https://cmake.org/cmake/help/v4.5/variable/CMAKE_CXX_SCAN_FOR_MODULES.html#variable:CMAKE_CXX_SCAN_FOR_MODULES)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has timed the look

### no-precompiled-headers

**TAKEN** · no precompiled header in a build with the compiler cache

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_DISABLE_PRECOMPILE_HEADERS=ON` |
| LINUX | `CMAKE_DISABLE_PRECOMPILE_HEADERS=ON` |
| MACOS | `CMAKE_DISABLE_PRECOMPILE_HEADERS=ON` |
| ANDROID | `CMAKE_DISABLE_PRECOMPILE_HEADERS=ON` |

- **Why:** the cache compares the whole text of a source, and with such a header the compiler would read that in the place of the headers
- **Manual:** [variable:CMAKE_DISABLE_PRECOMPILE_HEADERS](https://cmake.org/cmake/help/v4.5/variable/CMAKE_DISABLE_PRECOMPILE_HEADERS.html#variable:CMAKE_DISABLE_PRECOMPILE_HEADERS)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for MACOS (apple-clang, release not written down, 2026-12-23, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#compiler-cache)
  - gives: the same bytes: 41 of 41 sources of the simulation
  - does not: a source that is not in the cache takes 0.4 s more of processor time
- **Not shown** for WINDOWS, LINUX, ANDROID: the page does not say on which system the bytes were compared

### links-one-by-one

**TAKEN** · a release links one program at a time

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_JOB_POOLS=link=1` `CMAKE_JOB_POOL_LINK=link` |
| LINUX | `CMAKE_JOB_POOLS=link=1` `CMAKE_JOB_POOL_LINK=link` |
| MACOS | `CMAKE_JOB_POOLS=link=1` `CMAKE_JOB_POOL_LINK=link` |
| ANDROID | `CMAKE_JOB_POOLS=link=1` `CMAKE_JOB_POOL_LINK=link` |

- **Why:** that of ThinLTO uses every processor, and two may not fit the memory of GitHub's Mac
- **Manual:** [variable:CMAKE_JOB_POOLS](https://cmake.org/cmake/help/v4.5/variable/CMAKE_JOB_POOLS.html#variable:CMAKE_JOB_POOLS), [variable:CMAKE_JOB_POOL_LINK](https://cmake.org/cmake/help/v4.5/variable/CMAKE_JOB_POOL_LINK.html#variable:CMAKE_JOB_POOL_LINK)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared memory and time of two links at once

### warnings-of-cmake-stop

**TAKEN** · what CMake warns of ends the run: an old way, a warning for the author, an option for a whole folder, a variable that nobody has set

| Where | Option |
|---|---|
| WINDOWS | `CMD_AUTHOR=SEND_ERROR` `CMD_UNINITIALIZED=SEND_ERROR` |
| LINUX | `CMD_AUTHOR=SEND_ERROR` `CMD_UNINITIALIZED=SEND_ERROR` |
| MACOS | `CMD_AUTHOR=SEND_ERROR` `CMD_UNINITIALIZED=SEND_ERROR` |
| ANDROID | `CMD_AUTHOR=SEND_ERROR` `CMD_UNINITIALIZED=SEND_ERROR` |

- **Why:** in a script such a warning went by, and the script ended well. A CMake that is newer than ours only warns, as it calls more things old
- **Manual:** [command:cmake_diagnostic](https://cmake.org/cmake/help/v4.5/command/cmake_diagnostic.html#command:cmake_diagnostic), [diagnostic:CMD_AUTHOR](https://cmake.org/cmake/help/v4.5/manual/cmake-diagnostics.7.html#diagnostic:CMD_AUTHOR)
- **Its effect is looked at by:** [`tests/launch/BuildRules.cpp`](../../../tests/launch/BuildRules.cpp)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#what-cmake-warns-of)
  - gives: a script that warns ends with 1, and ended with 0
  - does not: a script still goes on to its last line before it ends
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it

### unread-options-stop

**TAKEN** · an option -D that no file reads stops the configure

| Where | Option |
|---|---|
| WINDOWS | `unusedCli=true` |
| LINUX | `unusedCli=true` |
| MACOS | `unusedCli=true` |
| ANDROID | `unusedCli=true` |

- **Why:** a misspelt one would change nothing, and give another build than somebody asked for
- **Manual:** [cmakepresets-configurepresets-errors-unusedcli](https://cmake.org/cmake/help/v4.5/manual/cmake-presets.7.html#cmakepresets-configurepresets-errors-unusedcli)
- **Its effect is looked at by:** [`tests/launch/OptimizeRules.cpp`](../../../tests/launch/OptimizeRules.cpp)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#an-option-that-no-file-reads)
  - gives: the configure ends with 1 and names the option
  - does not: the same words a second time pass, as the folder has kept the value: `scfa` lets CMake forget it first
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it

### no-circles

**TAKEN** · static libraries that need each other in a circle stop the configure

| Where | Option |
|---|---|
| WINDOWS | `GLOBAL_DEPENDS_NO_CYCLES=ON` |
| LINUX | `GLOBAL_DEPENDS_NO_CYCLES=ON` |
| MACOS | `GLOBAL_DEPENDS_NO_CYCLES=ON` |
| ANDROID | `GLOBAL_DEPENDS_NO_CYCLES=ON` |

- **Why:** CMake lets them pass. A layer of the engine could then use one above it, and nobody would see it
- **Manual:** [prop_gbl:GLOBAL_DEPENDS_NO_CYCLES](https://cmake.org/cmake/help/v4.5/prop_gbl/GLOBAL_DEPENDS_NO_CYCLES.html#prop_gbl:GLOBAL_DEPENDS_NO_CYCLES)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#libraries-in-a-circle)
  - gives: two planted libraries in a circle end the configure, which names both
  - does not: the project has none, so nothing had to be cured
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it

## Tried and refused

### searches-must-find

**REFUSED** · each find_program and find_library stops when it finds nothing

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_FIND_REQUIRED=ON` |
| LINUX | `CMAKE_FIND_REQUIRED=ON` |
| MACOS | `CMAKE_FIND_REQUIRED=ON` |
| ANDROID | `CMAKE_FIND_REQUIRED=ON` |

- **Why:** our rule way-find says it for our own files
- **Manual:** [variable:CMAKE_FIND_REQUIRED](https://cmake.org/cmake/help/v4.5/variable/CMAKE_FIND_REQUIRED.html#variable:CMAKE_FIND_REQUIRED)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#searches-that-must-find-something)
  - gives: a configure stops in a file of CMake, which looks for a program that macOS does not have
  - does not: whether other modules stop too was not looked at
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it
- **Again:** when the modules of CMake say OPTIONAL where they may find nothing

### libraries-are-targets

**REFUSED** · a library that is no target stops the configure

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON` |
| LINUX | `CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON` |
| MACOS | `CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON` |
| ANDROID | `CMAKE_LINK_LIBRARIES_ONLY_TARGETS=ON` |

- **Why:** a misspelt target is found by CMake and not by the linker
- **Manual:** [variable:CMAKE_LINK_LIBRARIES_ONLY_TARGETS](https://cmake.org/cmake/help/v4.5/variable/CMAKE_LINK_LIBRARIES_ONLY_TARGETS.html#variable:CMAKE_LINK_LIBRARIES_ONLY_TARGETS)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#libraries-that-are-no-targets)
  - gives: five calls stop, all of them for libraries of macOS that are there
  - does not: no fault of ours was among them, and the linker names a misspelt one too
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it
- **Again:** when each library of the systems has a target of ours

### environment-by-digest

**REFUSED** · a folder that was configured with another compiler, SDK or variable is started anew by CMake

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_SYSTEM_ENVIRONMENT_ID=<digest>` `CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON` |
| LINUX | `CMAKE_SYSTEM_ENVIRONMENT_ID=<digest>` `CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON` |
| MACOS | `CMAKE_SYSTEM_ENVIRONMENT_ID=<digest>` `CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON` |
| ANDROID | `CMAKE_SYSTEM_ENVIRONMENT_ID=<digest>` `CMAKE_SYSTEM_ENVIRONMENT_ID_REFRESH=ON` |

- **Why:** our own look at the compiler (scfa_other_compiler) could go
- **Manual:** [variable:CMAKE_SYSTEM_ENVIRONMENT_ID](https://cmake.org/cmake/help/v4.5/variable/CMAKE_SYSTEM_ENVIRONMENT_ID.html#variable:CMAKE_SYSTEM_ENVIRONMENT_ID)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#a-digest-of-the-environment)
  - gives: the new start loses each option -D, and a configure that Ninja starts warns
  - does not: what it gives a folder without options was not looked at
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it
- **Again:** when a new start keeps the options -D of the folder

### wrappers-of-the-compiler

**REFUSED** · the program before the compiler or the linker is a wrapper and no launcher

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_COMPILE_WRAPPER_<NAME>=<program>` `CMAKE_LINK_WRAPPER_<NAME>=<program>` `COMPILE_WRAPPERS=<name>` `LINK_WRAPPERS=<name>` `INTERFACE_COMPILE_WRAPPERS=<name>` `INTERFACE_LINK_WRAPPERS=<name>` |
| LINUX | `CMAKE_COMPILE_WRAPPER_<NAME>=<program>` `CMAKE_LINK_WRAPPER_<NAME>=<program>` `COMPILE_WRAPPERS=<name>` `LINK_WRAPPERS=<name>` `INTERFACE_COMPILE_WRAPPERS=<name>` `INTERFACE_LINK_WRAPPERS=<name>` |
| MACOS | `CMAKE_COMPILE_WRAPPER_<NAME>=<program>` `CMAKE_LINK_WRAPPER_<NAME>=<program>` `COMPILE_WRAPPERS=<name>` `LINK_WRAPPERS=<name>` `INTERFACE_COMPILE_WRAPPERS=<name>` `INTERFACE_LINK_WRAPPERS=<name>` |
| ANDROID | `CMAKE_COMPILE_WRAPPER_<NAME>=<program>` `CMAKE_LINK_WRAPPER_<NAME>=<program>` `COMPILE_WRAPPERS=<name>` `LINK_WRAPPERS=<name>` `INTERFACE_COMPILE_WRAPPERS=<name>` `INTERFACE_LINK_WRAPPERS=<name>` |

- **Why:** the plan of Ninja could become smaller
- **Manual:** [prop_tgt:COMPILE_WRAPPERS](https://cmake.org/cmake/help/v4.5/prop_tgt/COMPILE_WRAPPERS.html#prop_tgt:COMPILE_WRAPPERS), [prop_tgt:INTERFACE_COMPILE_WRAPPERS](https://cmake.org/cmake/help/v4.5/prop_tgt/INTERFACE_COMPILE_WRAPPERS.html#prop_tgt:INTERFACE_COMPILE_WRAPPERS)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#wrappers-of-the-compiler)
  - gives: it stands in the plan once for each source, as a launcher does
  - does not: the time of a build was not measured, as the plan is the same
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it
- **Again:** when two programs have to stand before one compiler

### short-names-of-objects

**REFUSED** · an object is called by a digest and not by the path of its source

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT` |
| LINUX | `CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT` |
| MACOS | `CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT` |
| ANDROID | `CMAKE_INTERMEDIATE_DIR_STRATEGY=SHORT` |

- **Why:** the plan is smaller, and no name reaches the longest that Windows allows
- **Manual:** [variable:CMAKE_INTERMEDIATE_DIR_STRATEGY](https://cmake.org/cmake/help/v4.5/variable/CMAKE_INTERMEDIATE_DIR_STRATEGY.html#variable:CMAKE_INTERMEDIATE_DIR_STRATEGY)
- **Shown** for WINDOWS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#short-names-of-objects)
  - gives: a configure writes the plan in 7.8 s, and in 9.9 s with the long names. Ninja reads both in 0.12 s
  - does not: a fault of the compiler, the gates of the arithmetic and the profile would name a digest, and nobody could tell the source
- **Not shown** for LINUX, MACOS, ANDROID: only the system with the longest names and the slowest plan was measured
- **Again:** when a name comes near 250 signs: today the longest has 193

### linker-by-a-word-of-cmake

**REFUSED** · CMake chooses the linker of LLVM by its own word, and not by an option in the flags

| Where | Option |
|---|---|
| WINDOWS | none: its toolchain file names lld-link as CMAKE_LINKER ([`cmake/base/toolchains/clang-cl-common.cmake`](../../../cmake/base/toolchains/clang-cl-common.cmake)) |
| LINUX | `CMAKE_LINKER_TYPE=LLD` |
| MACOS | none: Xcode gives the linker ([`cmake/settings/tools.cmake`](../../../cmake/settings/tools.cmake)) |
| ANDROID | none: the NDK asks for it by itself ([`cmake/base/toolchains/ndk.cmake`](../../../cmake/base/toolchains/ndk.cmake)) |

- **Why:** the flags would name one thing less
- **Manual:** [variable:CMAKE_LINKER_TYPE](https://cmake.org/cmake/help/v4.5/variable/CMAKE_LINKER_TYPE.html#variable:CMAKE_LINKER_TYPE)
- **Shown** for LINUX (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#the-linker-by-a-word-of-cmake)
  - gives: nothing that was seen. By its source CMake writes the word that the flags have, -fuse-ld=lld
  - does not: the trials of the rows read only the flags, take the linker of the system, and the configure stops
- **Again:** when no link of ours is put together outside the targets of CMake

### faults-as-sarif

**REFUSED** · what CMake finds wrong is also written in a form that GitHub reads

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_EXPORT_SARIF=ON` `--sarif-output=<file>` |
| LINUX | `CMAKE_EXPORT_SARIF=ON` `--sarif-output=<file>` |
| MACOS | `CMAKE_EXPORT_SARIF=ON` `--sarif-output=<file>` |
| ANDROID | `CMAKE_EXPORT_SARIF=ON` `--sarif-output=<file>` |

- **Why:** a fault of a configure would stand beside its line in a pull request
- **Manual:** [variable:CMAKE_EXPORT_SARIF](https://cmake.org/cmake/help/v4.5/variable/CMAKE_EXPORT_SARIF.html#variable:CMAKE_EXPORT_SARIF)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#a-file-of-faults-for-github)
  - gives: the file has each fault with all its words
  - does not: each of ours has the same place in it, the line of cmake/base/marks/fault.cmake that ends the run
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has tried it there, and it is CMake itself that does it
- **Again:** when a message of CMake can name the place that it is about

## Undecided

### sources-together

**UNDECIDED** · several sources are compiled as one

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_UNITY_BUILD=ON` |
| LINUX | `CMAKE_UNITY_BUILD=ON` |
| MACOS | `CMAKE_UNITY_BUILD=ON` |
| ANDROID | `CMAKE_UNITY_BUILD=ON` |

- **Why:** each header is read once for all of them
- **Manual:** [variable:CMAKE_UNITY_BUILD](https://cmake.org/cmake/help/v4.5/variable/CMAKE_UNITY_BUILD.html#variable:CMAKE_UNITY_BUILD)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has tried it in this project
- **Again:** never for the simulation without recorded games: the order of the initializers changes

### linter-beside-each-compile

**UNDECIDED** · clang-tidy, cppcheck, cpplint or include-what-you-use looks at each source while it is compiled, and ldd at each program

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_<LANG>_CLANG_TIDY=<program>` `CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>` `CMAKE_<LANG>_CPPCHECK=<program>` `CMAKE_<LANG>_CPPLINT=<program>` `CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>` `CMAKE_LINK_WHAT_YOU_USE=ON` `CMAKE_SKIP_LINTING=ON` |
| LINUX | `CMAKE_<LANG>_CLANG_TIDY=<program>` `CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>` `CMAKE_<LANG>_CPPCHECK=<program>` `CMAKE_<LANG>_CPPLINT=<program>` `CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>` `CMAKE_LINK_WHAT_YOU_USE=ON` `CMAKE_SKIP_LINTING=ON` |
| MACOS | `CMAKE_<LANG>_CLANG_TIDY=<program>` `CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>` `CMAKE_<LANG>_CPPCHECK=<program>` `CMAKE_<LANG>_CPPLINT=<program>` `CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>` `CMAKE_LINK_WHAT_YOU_USE=ON` `CMAKE_SKIP_LINTING=ON` |
| ANDROID | `CMAKE_<LANG>_CLANG_TIDY=<program>` `CMAKE_<LANG>_CLANG_TIDY_EXPORT_FIXES_DIR=<program>` `CMAKE_<LANG>_CPPCHECK=<program>` `CMAKE_<LANG>_CPPLINT=<program>` `CMAKE_<LANG>_INCLUDE_WHAT_YOU_USE=<program>` `CMAKE_LINK_WHAT_YOU_USE=ON` `CMAKE_SKIP_LINTING=ON` |

- **Why:** what they name would stop at the source and not later
- **Manual:** [prop_tgt:<LANG>_CLANG_TIDY](https://cmake.org/cmake/help/v4.5/prop_tgt/LANG_CLANG_TIDY.html#prop_tgt:<LANG>_CLANG_TIDY)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: read in the manual: CMake starts the linter beside the compiler, so a source that the cache has is looked at again each time. Ours look only at changed files (cmake/launch/linters)
- **Again:** when a check of clang-tidy is to stop a build, and its verdict is kept beside the object

### steps-by-their-inputs-alone

**UNDECIDED** · a made file waits for its named inputs alone, and not for what the target needs

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON` `CMAKE_OPTIMIZE_DEPENDENCIES=ON` `DEPENDS_EXPLICIT_ONLY=ON` |
| LINUX | `CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON` `CMAKE_OPTIMIZE_DEPENDENCIES=ON` `DEPENDS_EXPLICIT_ONLY=ON` |
| MACOS | `CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON` `CMAKE_OPTIMIZE_DEPENDENCIES=ON` `DEPENDS_EXPLICIT_ONLY=ON` |
| ANDROID | `CMAKE_ADD_CUSTOM_COMMAND_DEPENDS_EXPLICIT_ONLY=ON` `CMAKE_OPTIMIZE_DEPENDENCIES=ON` `DEPENDS_EXPLICIT_ONLY=ON` |

- **Why:** more steps could run at once at the start of a build
- **Manual:** [command:add_custom_command](https://cmake.org/cmake/help/v4.5/command/add_custom_command.html#command:add_custom_command), [prop_tgt:OPTIMIZE_DEPENDENCIES](https://cmake.org/cmake/help/v4.5/prop_tgt/OPTIMIZE_DEPENDENCIES.html#prop_tgt:OPTIMIZE_DEPENDENCIES)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: read in the manual: the order that it drops is the one by which each step of ours waits for the gate
- **Again:** when the gate is an input of each step by its name, and somebody has timed the start of a build

### headers-alone

**UNDECIDED** · each header is compiled by itself

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON` `CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON` `PRIVATE_HEADER_SETS_TO_VERIFY=<sets>` |
| LINUX | `CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON` `CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON` `PRIVATE_HEADER_SETS_TO_VERIFY=<sets>` |
| MACOS | `CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON` `CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON` `PRIVATE_HEADER_SETS_TO_VERIFY=<sets>` |
| ANDROID | `CMAKE_VERIFY_INTERFACE_HEADER_SETS=ON` `CMAKE_VERIFY_PRIVATE_HEADER_SETS=ON` `PRIVATE_HEADER_SETS_TO_VERIFY=<sets>` |

- **Why:** a header that needs another one before it breaks the next source that takes it first
- **Manual:** [prop_tgt:VERIFY_INTERFACE_HEADER_SETS](https://cmake.org/cmake/help/v4.5/prop_tgt/VERIFY_INTERFACE_HEADER_SETS.html#prop_tgt:VERIFY_INTERFACE_HEADER_SETS), [prop_tgt:VERIFY_PRIVATE_HEADER_SETS](https://cmake.org/cmake/help/v4.5/prop_tgt/VERIFY_PRIVATE_HEADER_SETS.html#prop_tgt:VERIFY_PRIVATE_HEADER_SETS)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it reads sets of headers, and no target of ours names one. Each source gets platform/PlatformDefines.h by an option, so a header alone needs that too
- **Again:** when the headers of a part are a set of its target

### colours

**UNDECIDED** · a warning has colours also when Ninja collects what a compiler says

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_COLOR_DIAGNOSTICS=ON` |
| LINUX | `CMAKE_COLOR_DIAGNOSTICS=ON` |
| MACOS | `CMAKE_COLOR_DIAGNOSTICS=ON` |
| ANDROID | `CMAKE_COLOR_DIAGNOSTICS=ON` |

- **Why:** the line that matters is found sooner
- **Manual:** [variable:CMAKE_COLOR_DIAGNOSTICS](https://cmake.org/cmake/help/v4.5/variable/CMAKE_COLOR_DIAGNOSTICS.html#variable:CMAKE_COLOR_DIAGNOSTICS)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the record and the failure that scfa shows read the text of the compiler, and nobody has tried them with the marks of colours in it
- **Again:** when cmake/launch/failures.cmake reads a coloured text

### fewer-compiles-at-once

**UNDECIDED** · some kinds of compiles run only a few at a time

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_JOB_POOL_COMPILE=<pool>` `CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool>` `JOB_SERVER_AWARE=ON` |
| LINUX | `CMAKE_JOB_POOL_COMPILE=<pool>` `CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool>` `JOB_SERVER_AWARE=ON` |
| MACOS | `CMAKE_JOB_POOL_COMPILE=<pool>` `CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool>` `JOB_SERVER_AWARE=ON` |
| ANDROID | `CMAKE_JOB_POOL_COMPILE=<pool>` `CMAKE_JOB_POOL_PRECOMPILE_HEADER=<pool>` `JOB_SERVER_AWARE=ON` |

- **Why:** a compile that needs much memory beside many others can take more than there is
- **Manual:** [variable:CMAKE_JOB_POOL_COMPILE](https://cmake.org/cmake/help/v4.5/variable/CMAKE_JOB_POOL_COMPILE.html#variable:CMAKE_JOB_POOL_COMPILE), [variable:CMAKE_JOB_POOL_PRECOMPILE_HEADER](https://cmake.org/cmake/help/v4.5/variable/CMAKE_JOB_POOL_PRECOMPILE_HEADER.html#variable:CMAKE_JOB_POOL_PRECOMPILE_HEADER), [command:add_custom_command](https://cmake.org/cmake/help/v4.5/command/add_custom_command.html#command:add_custom_command)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the number of jobs follows the memory of the computer (cmake/launch/steps.cmake), and nobody has seen a build that ran short by one kind of compile
- **Again:** when the record shows a compile that ran short of memory

### link-lines-in-another-order

**UNDECIDED** · CMake may put the libraries of a program in another order, and name each once

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY` |
| LINUX | `CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY` |
| MACOS | `CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY` |
| ANDROID | `CMAKE_LINK_LIBRARIES_STRATEGY=REORDER_FREELY` |

- **Why:** a shorter command, and fewer archives that the linker reads twice
- **Manual:** [variable:CMAKE_LINK_LIBRARIES_STRATEGY](https://cmake.org/cmake/help/v4.5/variable/CMAKE_LINK_LIBRARIES_STRATEGY.html#variable:CMAKE_LINK_LIBRARIES_STRATEGY)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the order of the archives is that of the initializers, and with it that of the registrations of the engine (cmake/engine/start-order.cmake)
- **Again:** when a link is slow by what it reads twice, and the check of the order of initializers passes

### modules-of-the-standard-library

**UNDECIDED** · the C++ library is compiled once as a module, and each source takes it by import std

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_CXX_STDLIB_MODULES_JSON=<file>` `CMAKE_EXPORT_BUILD_DATABASE=ON` |
| LINUX | `CMAKE_CXX_STDLIB_MODULES_JSON=<file>` `CMAKE_EXPORT_BUILD_DATABASE=ON` |
| MACOS | `CMAKE_CXX_STDLIB_MODULES_JSON=<file>` `CMAKE_EXPORT_BUILD_DATABASE=ON` |
| ANDROID | `CMAKE_CXX_STDLIB_MODULES_JSON=<file>` `CMAKE_EXPORT_BUILD_DATABASE=ON` |

- **Why:** each source reads thousands of lines of its headers again
- **Manual:** [import-std-support](https://cmake.org/cmake/help/v4.5/manual/cmake-cxxmodules.7.html#import-std-support), [variable:CMAKE_CXX_STDLIB_MODULES_JSON](https://cmake.org/cmake/help/v4.5/variable/CMAKE_CXX_STDLIB_MODULES_JSON.html#variable:CMAKE_CXX_STDLIB_MODULES_JSON), [variable:CMAKE_EXPORT_BUILD_DATABASE](https://cmake.org/cmake/help/v4.5/variable/CMAKE_EXPORT_BUILD_DATABASE.html#variable:CMAKE_EXPORT_BUILD_DATABASE)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: each source would have to say import std in the place of its includes, and CMake then looks through each source for modules (row no-modules)
- **Again:** when ccache keeps a source that takes a module

### programs-that-fail-stop

**UNDECIDED** · a program that a configure starts and that fails ends the configure, unless the call takes its end

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY` |
| LINUX | `CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY` |
| MACOS | `CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY` |
| ANDROID | `CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL=ANY` |

- **Why:** a call that says nothing about it goes on with what the program did not do
- **Manual:** [variable:CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL](https://cmake.org/cmake/help/v4.5/variable/CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL.html#variable:CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the rule program-unjudged finds such a call in the text, for all systems and before anything runs, so it would find nothing more in files of ours
- **Again:** when that rule goes
