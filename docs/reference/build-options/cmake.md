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
