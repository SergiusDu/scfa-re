<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of the linker

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### no-configuration-file-at-link

**TAKEN** · the compiler reads no such file when it starts the linker

| Where | Option |
|---|---|
| WINDOWS | none: the linker is started by its own name, and reads no such file ([`cmake/base/toolchains/clang-cl-common.cmake`](../../../cmake/base/toolchains/clang-cl-common.cmake)) |
| LINUX | `--no-default-config` |
| MACOS | none: the toolchain file gives it with the name of the compiler ([`cmake/base/toolchains/macos-clang-arm64.cmake`](../../../cmake/base/toolchains/macos-clang-arm64.cmake)) |
| ANDROID | `--no-default-config` |

- **For:** everything
- **Why:** -ffast-math in one makes clang link crtfastmath.o, which sets the processor to compute without the smallest numbers
- **Manual:** [configuration-files](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#configuration-files)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX, ANDROID (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#a-configuration-file-of-the-compiler)
  - gives: the options of such a file are gone from the command of the link
  - does not: nobody has linked a game with such a file and compared

### x87-digest

**TAKEN** · equal code gives an equal program that compares the software x87

| Where | Option |
|---|---|
| WINDOWS | none: the workflow compares the build for Android |
| LINUX | none: the workflow compares the build for Android |
| MACOS | none: the workflow compares the build for Android |
| ANDROID | `-Wl,--strip-all` `-Wl,--build-id=none` |

- **For:** x87-digest
- **Why:** symbols, debug lines and a build id change with a comment or a rename. The workflow would play the full check for it
- **Manual:** [`strip_all`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td), [`build_id`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for ANDROID: the workflow compares the programs each time. No page of ours shows two that are equal

### thinlto-link

**TAKEN** · the linker compiles across files

| Where | Option |
|---|---|
| WINDOWS | none: lld-link sees it in the objects ([page](https://clang.llvm.org/docs/ThinLTO.html)) |
| LINUX | `-flto=thin` |
| MACOS | `-flto=thin` |
| ANDROID | `-flto=thin` |

- **For:** everything, with THINLTO
- **Why:** the driver has to tell the linker that the objects hold bitcode
- **Manual:** [linkers](https://releases.llvm.org/23.1.0/tools/clang/docs/ThinLTO.html#linkers)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-12-11, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: with the profile, one simulation thread: 5.3 % and 4.7 % less time in two games
  - does not: nobody has measured it without the profile, or beside full LTO
- **Not shown** for MACOS, ANDROID, LINUX ARM64: nobody has timed a game there with and without it

### optimize-link

**TAKEN** · the linker optimizes as much as the compiler

| Where | Option |
|---|---|
| WINDOWS | `/opt:lldlto=3` |
| LINUX | `-O3` |
| MACOS | `-O3` |
| ANDROID | `-O3` |

- **For:** everything, with OPTIMIZED
- **Why:** with ThinLTO the linker makes the machine code, by a level of its own. Apple's linker does a part of its work only when it is told so, also without ThinLTO
- **Manual:** [`lldlto`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/COFF/Options.td), [`lto-O`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/docs/ld.lld.1), [O](https://keith.github.io/xcode-man-pages/ld.1.html#O)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared it with the level that each linker takes by itself

### direct-calls-link

**TAKEN** · the linker makes a virtual call with one target a direct one

| Where | Option |
|---|---|
| WINDOWS | none: lld-link sees it in the objects ([page](https://clang.llvm.org/docs/ThinLTO.html)) |
| LINUX | `-fwhole-program-vtables` |
| MACOS | `-fwhole-program-vtables` |
| ANDROID | `-fwhole-program-vtables` |

- **For:** everything, with THINLTO, VTABLES
- **Why:** the linker looks at the classes of all files, when its driver tells it
- **Manual:** [cmdoption-clang-fwhole-program-vtables](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fwhole-program-vtables)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-12-11, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: four runs each with one simulation thread: 1.05 % and 0.9 % less time in two games
  - does not: each object was split into two then, which the row split-units has switched off since
- **Not shown** for MACOS, ANDROID, LINUX ARM64: the trial of the configure sees the direct call. Nobody has timed a game

### static-libc-together

**TAKEN** · the static C library reaches its own functions

| Where | Option |
|---|---|
| WINDOWS | none: only Android's programs for the checks have a static C library ([`cmake/options/posix.cmake`](../../../cmake/options/posix.cmake)) |
| LINUX | none: only Android's programs for the checks have a static C library ([`cmake/options/posix.cmake`](../../../cmake/options/posix.cmake)) |
| MACOS | none: only Android's programs for the checks have a static C library ([`cmake/options/posix.cmake`](../../../cmake/options/posix.cmake)) |
| ANDROID | `-Wl,--call-graph-profile-sort=none` |

- **For:** everything, with STATIC_LIBC, PROFILE
- **Why:** a system call of the static bionic for ARM64 branches to __set_errno_internal, which has to lie within 1 MB. By the order of the profile the calls lay 2.8 MB away from it
- **Manual:** [`call_graph_profile_sort`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for ANDROID: the distance was read when the row was written, and no page of ours has the message of the linker

### drop-unused

**TAKEN** · code that nobody calls is dropped

| Where | Option |
|---|---|
| WINDOWS | none: the next row, a Debug build links with /INCREMENTAL, which excludes it ([page](https://github.com/llvm/llvm-project/blob/main/lld/COFF/Driver.cpp)) |
| LINUX | `-Wl,--gc-sections` |
| MACOS | `-Wl,-dead_strip` |
| ANDROID | `-Wl,--gc-sections` |

- **For:** everything
- **Why:** some code names a function that no program has, and links only because nobody calls that code either
- **Manual:** [`gc_sections`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td), [dead_strip](https://keith.github.io/xcode-man-pages/ld.1.html#dead_strip)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Not shown** for LINUX, MACOS, ANDROID: nobody has compared the size of the programs

### drop-unused-release

**TAKEN** · code that nobody calls is dropped, on Windows

| Where | Option |
|---|---|
| WINDOWS | `/OPT:REF` |
| LINUX | none: the row before does it ([`cmake/settings/fast.cmake`](../../../cmake/settings/fast.cmake)) |
| MACOS | none: the row before does it ([`cmake/settings/fast.cmake`](../../../cmake/settings/fast.cmake)) |
| ANDROID | none: the row before does it ([`cmake/settings/fast.cmake`](../../../cmake/settings/fast.cmake)) |

- **For:** everything, with OPTIMIZED, not with LINE_COUNTS
- **Why:** a Debug build of Windows links with /INCREMENTAL, which excludes it, so only the optimized builds have it
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/opt-optimizations#remarks)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Not shown** for WINDOWS: nobody has compared the size of the programs

### fold-equal

**TAKEN** · functions of equal code are one

| Where | Option |
|---|---|
| WINDOWS | `/OPT:ICF` |
| LINUX | `-Wl,--icf=safe` |
| LINUX, RECORD | none: it warns about LLVM's library that writes the counts, stripped like the C++ one, and a warning stops the link ([`cmake/options/linux-libcxx.cmake`](../../../cmake/options/linux-libcxx.cmake)) |
| MACOS | none: Apple's linker does it by itself ([page](https://keith.github.io/xcode-man-pages/ld.1.html#no_deduplicate)) |
| ANDROID | `-Wl,--icf=safe` |

- **For:** everything, with OPTIMIZED, not with CALL_HASH, LINE_COUNTS
- **Why:** Windows folds every pair, as the shipped game did. The safe way of lld leaves out those whose address the program looks at
- **Manual:** [`icf_safe`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/opt-optimizations#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, ANDROID: nobody has compared size or time

### cold-code-link

**TAKEN** · the same split, for what is compiled in the linker

| Where | Option |
|---|---|
| WINDOWS | none: the compiler does it for ELF programs only ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)) |
| LINUX | `-fsplit-machine-functions` |
| MACOS | none: the compiler does it for ELF programs only ([page](https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)) |
| ANDROID | `-fsplit-machine-functions` |

- **For:** everything, with PROFILE, THINLTO
- **Why:** with ThinLTO the linker makes the machine code, and reads its own options
- **Manual:** [cmdoption-clang-fsplit-machine-functions](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-fsplit-machine-functions)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, ANDROID: nobody has compared a game with and without it

### record-link

**TAKEN** · the linker adds the runtime that writes the counts

| Where | Option |
|---|---|
| WINDOWS | `/INCLUDE:__llvm_profile_runtime` |
| LINUX | `-fprofile-generate` |
| MACOS | `-fprofile-generate` |
| ANDROID | `-fprofile-generate` |

- **For:** everything, with PROFILE_COUNTS
- **Why:** the runtime that writes the counts has to be in the program
- **Manual:** [cmdoption-fprofile-generate](https://releases.llvm.org/23.1.0/tools/clang/docs/UsersManual.html#cmdoption-fprofile-generate), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/include-force-symbol-references#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: a program without the runtime writes no counts. No page of ours says more

### page-size

**TAKEN** · starts on phones with memory pages of 16 KB, which Google Play demands

| Where | Option |
|---|---|
| WINDOWS | none: its pages have 4 KB |
| LINUX | none: the pages of x64 have 4 KB |
| MACOS | none: Apple's linker knows the 16 KB of its processors |
| ANDROID | `-Wl,-z,max-page-size=16384` |

- **For:** everything
- **Why:** a library whose parts are not aligned to 16 KB is not loaded by a phone with such pages
- **Manual:** [`max-page-size`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Driver.cpp)
- **Its effect is looked at by:** [`cmake/launch/check-apk.cmake`](../../../cmake/launch/check-apk.cmake)
- **Not shown** for ANDROID: the look at the finished app shows the alignment. No page of ours shows a phone that starts it

### warnings-stop-link

**TAKEN** · a warning of the linker stops the build

| Where | Option |
|---|---|
| WINDOWS | `-WX` |
| LINUX | `-Wl,--fatal-warnings` |
| MACOS | `-Wl,-fatal_warnings` |
| ANDROID | `-Wl,--fatal-warnings` |

- **For:** programs, with WARNINGS
- **Why:** a warning that only shows is passed by
- **Manual:** [prop_tgt:LINK_WARNING_AS_ERROR](https://cmake.org/cmake/help/v4.5/prop_tgt/LINK_WARNING_AS_ERROR.html#prop_tgt:LINK_WARNING_AS_ERROR)
- **Its effect is looked at by:** [`cmake/options/try-warnings.cmake`](../../../cmake/options/try-warnings.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: a planted warning stops each configure. No page of ours says more

### same-library-twice

**TAKEN** · a library that is named twice is one

| Where | Option |
|---|---|
| WINDOWS | none: lld-link does not mind |
| LINUX | none: lld does not mind |
| MACOS | `-Wl,-no_warn_duplicate_libraries` |
| ANDROID | none: lld does not mind |

- **For:** programs
- **Why:** CMake names a library once for each target that needs it, and Apple's linker warns of the second
- **Manual:** [no_warn_duplicate_libraries](https://keith.github.io/xcode-man-pages/ld.1.html#no_warn_duplicate_libraries)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for MACOS: nobody has linked without it since the warnings stop

### all-errors

**TAKEN** · the linker names every missing symbol, not the first twenty

| Where | Option |
|---|---|
| WINDOWS | `/errorlimit:0` |
| LINUX | `-Wl,--error-limit=0` |
| MACOS | none: Apple's linker names them all |
| ANDROID | `-Wl,--error-limit=0` |

- **For:** everything
- **Why:** one build then shows everything that is missing
- **Manual:** [`error_limit`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td), [`errorlimit`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/COFF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, ANDROID: it follows from the manual, and nobody has written down a case

### crash-names

**TAKEN** · a crash report can name functions

| Where | Option |
|---|---|
| WINDOWS | `/DEBUG` |
| LINUX | none: the names are in the program |
| MACOS | none: the names are in the program |
| ANDROID | none: the names are in the library, until the app's build takes them out |

- **For:** everything, with OPTIMIZED
- **Why:** without it a report of a crash has numbers in place of names
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/debug-generate-debug-info#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: nobody has compared the programs with and without it

### line-tables-packed

**TAKEN** · the files and lines are packed in the program

| Where | Option |
|---|---|
| WINDOWS | none: they are in the .pdb, and no program holds them ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| LINUX | `-Wl,--compress-debug-sections=zlib` |
| MACOS | none: they stay in the objects, and no program holds them ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| ANDROID | none: its builds link a few programs, not each test ([`cmake/launch/checks/android-sim.cmake`](../../../cmake/launch/checks/android-sim.cmake)) |

- **For:** programs, with LINE_TABLES
- **Why:** each test has the lines of the whole engine in it, more than half of a build folder
- **Manual:** [`compress_debug_sections`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for LINUX X64 (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test)
  - gives: a build folder of 3.1 GB, not 4.7
  - does not: no quicker build: it lasted 0.1 to 2.4 % longer
- **Not shown** for LINUX ARM64: measured on Linux x64 only

### address-link

**TAKEN** · the linker adds the runtime of AddressSanitizer

| Where | Option |
|---|---|
| WINDOWS | `/DEBUG` `/INCREMENTAL:NO` |
| LINUX | `-fsanitize=address` |
| MACOS | `-fsanitize=address` |
| ANDROID | `-fsanitize=address` |

- **For:** everything, with ASAN
- **Why:** the runtime has to be in the program, and the linker of Windows may not patch the last one
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#usage), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/debug-generate-debug-info#remarks), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/incremental-link-incrementally#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: a program without the runtime does not link. No page of ours says more

### undefined-behaviour-link

**TAKEN** · the linker adds the runtime of the look at undefined behaviour

| Where | Option |
|---|---|
| WINDOWS | none: nobody has linked its runtime beside that of AddressSanitizer there. The program stops by an instruction and says no reason ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| LINUX | `-fsanitize=undefined` |
| MACOS | `-fsanitize=undefined` |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** everything, with ASAN
- **Why:** the runtime has to be in the program, and says what was undefined and where
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/UndefinedBehaviorSanitizer.html#usage)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: the report says what was undefined, with its function and line
  - does not: what it costs
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: the report says what was undefined, with its function and line
  - does not: what it costs

### races-link

**TAKEN** · the linker adds the runtime of ThreadSanitizer

| Where | Option |
|---|---|
| WINDOWS | none: as above |
| LINUX | `-fsanitize=thread` |
| MACOS | `-fsanitize=thread` |
| ANDROID | `-fsanitize=thread` |

- **For:** everything, with TSAN
- **Why:** the runtime has to be in the program
- **Manual:** [usage](https://releases.llvm.org/23.1.0/tools/clang/docs/ThreadSanitizer.html#usage)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, MACOS, ANDROID: a program without the runtime does not link. No page of ours says more

### coverage-link

**TAKEN** · the linker adds the runtime that writes the counts of lines

| Where | Option |
|---|---|
| WINDOWS | `/INCLUDE:__llvm_profile_runtime` `/OPT:NOREF` `/OPT:NOICF` |
| LINUX | `-fprofile-instr-generate` |
| MACOS | `-fprofile-instr-generate` |
| ANDROID | `-fprofile-instr-generate` |

- **For:** everything, with LINE_COUNTS
- **Why:** the runtime writes the counts. On Windows a record of counts without its function makes llvm-cov refuse the program, so the linker keeps all functions there
- **Manual:** [compiling-with-coverage-enabled](https://releases.llvm.org/23.1.0/tools/clang/docs/SourceBasedCodeCoverage.html#compiling-with-coverage-enabled), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/include-force-symbol-references#remarks), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/opt-optimizations#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the program that llvm-cov refused

### call-hash-link

**TAKEN** · the linker folds no function

| Where | Option |
|---|---|
| WINDOWS | `/OPT:NOICF` |
| LINUX | none: as above |
| MACOS | none: as above |
| ANDROID | none: as above |

- **For:** everything, with CALL_HASH
- **Why:** two folded functions have one entry, and the recorder could not tell their calls apart
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/opt-optimizations#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: nobody has recorded with folded functions

### relocations

**TAKEN** · keeps what llvm-bolt needs, for a trial

| Where | Option |
|---|---|
| WINDOWS | none: llvm-bolt takes ELF programs only |
| LINUX | `-Wl,--emit-relocs` |
| MACOS | none: llvm-bolt takes ELF programs only |
| ANDROID | none: nobody tried it |

- **For:** everything, with BOLT
- **Why:** llvm-bolt moves code, and has to know every place that names an address
- **Manual:** [`emit_relocs`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for LINUX X64 (llvm 18.1.8, 2026-12-11, **an older release**), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#what-a-released-game-is-built-with)
  - gives: with a profile of another game llvm-bolt cuts the misses of the instruction cache by 18 %
  - does not: the game plays no faster
- **Not shown** for LINUX ARM64: tried on x64 only

### pdb-folder

**TAKEN** · the .pdb names the sources from the checkout on

| Where | Option |
|---|---|
| WINDOWS | `/PDBSOURCEPATH:<source>` |
| LINUX | none: it has no .pdb |
| MACOS | none: it has no .pdb |
| ANDROID | none: it has no .pdb |

- **For:** named
- **Why:** the linker writes whole paths for the debugger, and would put the build folder before the names of the objects
- **Manual:** [`pdb_source_path`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/COFF/Options.td)
- **Its effect is looked at by:** [`tests/launch/CompilerCacheRules.cpp`](../../../tests/launch/CompilerCacheRules.cpp)
- **Not shown** for WINDOWS: no page of ours shows a debugger that finds the sources by it

### one-c-runtime

**TAKEN** · nothing brings the C library as a .dll beside the one in the program

| Where | Option |
|---|---|
| WINDOWS | `/NODEFAULTLIB:msvcrt.lib` `/NODEFAULTLIB:msvcprt.lib` `/NODEFAULTLIB:msvcrtd.lib` `/NODEFAULTLIB:msvcprtd.lib` `/NODEFAULTLIB:ucrt.lib` `/NODEFAULTLIB:vcruntime.lib` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** two C libraries have two heaps, and a block of one cannot be freed by the other
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/nodefaultlib-ignore-libraries#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: nobody has linked without it since

### chosen-c-runtime

**TAKEN** · the C library comes from the SDK that src/CMakeLists.txt names, not from the newest

| Where | Option |
|---|---|
| WINDOWS | `/NODEFAULTLIB:libucrt<d>.lib` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** its math is the one that the equal results of the simulation were shown with
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/nodefaultlib-ignore-libraries#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: recorded games come out equal with it. The library of a newer SDK was not played

### own-manifest

**TAKEN** · the linker makes no manifest

| Where | Option |
|---|---|
| WINDOWS | `/MANIFEST:NO` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** it comes from MohoManifest.rc, and a program has one
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/manifest-create-side-by-side-assembly-manifest#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: it follows from the manual

### d3dx-late

**TAKEN** · d3dx9_43.dll is loaded when it is first called, not at the start

| Where | Option |
|---|---|
| WINDOWS | `/DELAYLOAD:d3dx9_43.dll` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** only the Direct3D 9 renderer calls it, and a computer without the DirectX runtime of June 2010 could not start the game: https://github.com/Draiget/scfa-re/issues/317
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/delayload-delay-load-import#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: the issue names the program that did not start. No page of ours has the comparison

### address-space

**TAKEN** · the game may use memory above 2 GB

| Where | Option |
|---|---|
| WINDOWS | `/LARGEADDRESSAWARE` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** without it a program gets 2 GB only, also one of 64 bits
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/largeaddressaware-handle-large-addresses#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: nobody has written down how much a battle takes

### address-space-heap

**TAKEN** · only the heap lies above 2 GB, for looking for pointers that are cut to 32 bits

| Where | Option |
|---|---|
| WINDOWS | `/LARGEADDRESSAWARE` `/HIGHENTROPYVA:NO` `/BASE:0x10000000` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** a pointer to the heap that was cut to 32 bits then stops the game at once. SCFA_X64_LARGE_ADDRESS is heap for it
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/largeaddressaware-handle-large-addresses#remarks), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/highentropyva-support-64-bit-aslr#remarks), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/base-base-address#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: a way to look for faults, which no page of ours describes

### address-space-none

**TAKEN** · all memory lies below 2 GB, for looking for pointers that are cut to 32 bits

| Where | Option |
|---|---|
| WINDOWS | `/LARGEADDRESSAWARE:NO` `/HIGHENTROPYVA:NO` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** a fault that goes away with it comes from a pointer that was cut. SCFA_X64_LARGE_ADDRESS is none for it
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/largeaddressaware-handle-large-addresses#remarks), [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/highentropyva-support-64-bit-aslr#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: a way to look for faults, which no page of ours describes

### stack-size

**TAKEN** · the first thread has a stack of a chosen size

| Where | Option |
|---|---|
| WINDOWS | `/STACK:4000000` |
| WINDOWS, X86 | `/STACK:2000000` |
| LINUX | none: it is about programs of Windows |
| MACOS | none: it is about programs of Windows |
| ANDROID | none: it is about programs of Windows |

- **For:** named
- **Why:** a pointer takes twice the room in 64 bits, and the 64-bit game has twice the stack of the 32-bit one
- **Manual:** [remarks](https://learn.microsoft.com/en-us/cpp/build/reference/stack-stack-allocations#remarks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS: nobody has written down how deep the game calls

### thread-start

**TAKEN** · each new thread starts in a function of ours

| Where | Option |
|---|---|
| WINDOWS | none: the linker of Windows cannot wrap a function ([`cmake/tests/render.cmake`](../../../cmake/tests/render.cmake)) |
| LINUX | `-Wl,--wrap=pthread_create` |
| MACOS | none: a new thread computes as the simulation asks there ([`cmake/engine/objects/simulation.cmake`](../../../cmake/engine/objects/simulation.cmake)) |
| ANDROID | `-Wl,--wrap=pthread_create` |

- **For:** named
- **Why:** it sets how the processor computes, and lets the thread run on every processor of the program: https://github.com/Draiget/scfa-re/issues/633
- **Manual:** [`wrap`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX, ANDROID: the issue names what was seen. No page of ours compares the two

### import-names

**TAKEN** · the library that imports the game's files shows only its Java entry

| Where | Option |
|---|---|
| WINDOWS | none: only Android's app has that library |
| LINUX | none: only Android's app has that library |
| MACOS | none: only Android's app has that library |
| ANDROID | `-Wl,--exclude-libs,ALL` |

- **For:** named
- **Why:** its own copies of libc++, libarchive and liblzma would be taken by the library of the game, in the same process
- **Manual:** [`exclude_libs`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for ANDROID: no page of ours shows a name that was taken wrongly

### static-program

**TAKEN** · a program for Android runs on a Linux computer without Android's loader

| Where | Option |
|---|---|
| WINDOWS | none: only Android's programs for the checks need it |
| LINUX | none: only Android's programs for the checks need it |
| MACOS | none: only Android's programs for the checks need it |
| ANDROID | `-static` |

- **For:** named
- **Why:** the checks run the tests there
- **Manual:** [cmdoption-clang-static](https://releases.llvm.org/23.1.0/tools/clang/docs/ClangCommandLineReference.html#cmdoption-clang-static)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for ANDROID: the workflow of Android runs them. No page of ours says more

### link-cache

**TAKEN** · the linker takes a part that it has compiled before from a cache

| Where | Option |
|---|---|
| WINDOWS | `/lldltocache:<cache>` `/lldltocachepolicy:cache_size_bytes=4g:prune_after=720h` |
| LINUX | `-Xlinker --thinlto-cache-dir=<cache>` `-Xlinker --thinlto-cache-policy=cache_size_bytes=4g:prune_after=720h` |
| MACOS | `-Xlinker -cache_path_lto` `-Xlinker <cache>` `-Xlinker -prune_after_lto` `-Xlinker 2592000` `-Xlinker -max_relative_cache_size_lto` `-Xlinker 5` |
| ANDROID | `-Xlinker --thinlto-cache-dir=<cache>` `-Xlinker --thinlto-cache-policy=cache_size_bytes=4g:prune_after=720h` |

- **For:** named
- **Why:** after a change of one file ThinLTO would compile all parts of the engine again. The cache keeps 4 GB and a month: one link of the game leaves some hundred MB. Apple's linker takes a share of the free space and no size
- **Manual:** [incremental](https://releases.llvm.org/23.1.0/tools/clang/docs/ThinLTO.html#incremental), [cache-pruning](https://releases.llvm.org/23.1.0/tools/clang/docs/ThinLTO.html#cache-pruning)
- **Its effect is looked at by:** [`tests/launch/LinkerCacheRules.cpp`](../../../tests/launch/LinkerCacheRules.cpp)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: tests/launch/on-windows.cmake compares a small program with and without it. No page of ours shows the time that it saves

### link-map

**TAKEN** · the linker writes which function lies where

| Where | Option |
|---|---|
| WINDOWS | `/lldmap:<map>` |
| LINUX | `-Wl,-Map=<map>` |
| MACOS | none: the program itself shows it there ([`cmake/engine/start-order.cmake`](../../../cmake/engine/start-order.cmake)) |
| ANDROID | `-Wl,-Map=<map>` |

- **For:** named
- **Why:** the step after the link looks whether the functions of the start stand together: cmake/engine/start-order.cmake
- **Manual:** [`lldmap_file`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/COFF/Options.td), [`Print a link map to the specified file`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Its effect is looked at by:** [`cmake/engine/start-order.cmake`](../../../cmake/engine/start-order.cmake)
- **Not shown** for WINDOWS, LINUX, ANDROID: it writes a file beside the program and changes no byte of it, by the manual

## Tried and refused

### names-by-source

**REFUSED** · a function that ThinLTO moves is named by its source, not by a number that changes

| Where | Option |
|---|---|
| WINDOWS | `/mllvm:-use-source-filename-for-promoted-locals` |
| LINUX | `-Wl,-mllvm,-use-source-filename-for-promoted-locals` |
| MACOS | `-Wl,-mllvm,-use-source-filename-for-promoted-locals` |

- **For:** everything, with PROFILE_NAMES, THINLTO
- **Why:** a virtual call with one target is no longer direct: two parts of LLVM name the function each in its own way
- **Manual:** [`use-source-filename-for-promoted-locals`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/Transforms/Utils/FunctionImportUtils.cpp)
- **Its effect is looked at by:** [`cmake/options/try-settings.cmake`](../../../cmake/options/try-settings.cmake)
- **Shown** for LINUX X64 (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#the-name-of-the-source-for-a-function-that-thinlto-moves)
  - gives: a name that stays when the file changes, so that a profile counted after inlining still finds the function
  - does not: the configure stops: a call that has to be direct is not
- **Not shown** for LINUX ARM64, WINDOWS, MACOS: no trial there came as far as this option, or its log is gone
- **Again:** when WholeProgramDevirt.cpp of LLVM takes the name that the promotion gives

### names-kept

**REFUSED** · a function that ThinLTO moves keeps its name where no other one has it

| Where | Option |
|---|---|
| WINDOWS | `/mllvm:-always-rename-promoted-locals=false` |
| LINUX | `-Wl,-mllvm,-always-rename-promoted-locals=false` |
| MACOS | `-Wl,-mllvm,-always-rename-promoted-locals=false` |

- **For:** everything, with PROFILE_NAMES, THINLTO
- **Why:** LLVM reads it only in a link with --lto-whole-program-visibility, a promise that nobody has shown our programs to keep
- **Manual:** [`AlwaysRenamePromotedLocals`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/LTO/LTO.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#the-old-name-for-a-function-that-thinlto-moves)
  - gives: nothing in a link of ours, by the source of LLVM
  - does not: the names of virtual functions change as before
- **Not shown** for WINDOWS, MACOS: the names were not looked at there
- **Again:** when it is shown that a direct call to a class of the C++ library stays right with that promise

### line-tables-zstd

**REFUSED** · the files and lines are packed smaller and quicker

| Where | Option |
|---|---|
| WINDOWS | none: they are in the .pdb, and no program holds them ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| LINUX | `-Wl,--compress-debug-sections=zstd` |
| MACOS | none: they stay in the objects, and no program holds them ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| ANDROID | none: its builds link a few programs, not each test ([`cmake/launch/checks/android-sim.cmake`](../../../cmake/launch/checks/android-sim.cmake)) |

- **For:** programs, with LINE_TABLES
- **Why:** the debugger of the oldest Linux that we build on (tools.cmake, LINUX image) does not read it
- **Manual:** [`compress_debug_sections`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/ELF/Options.td)
- **Shown** for LINUX X64 (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test)
  - gives: a build folder of 3.0 GB, where zlib gives 3.1, and links that take a quarter less time
  - does not: gdb 12 has no zstd in its source
- **Not shown** for LINUX ARM64: measured on Linux x64 only
- **Again:** when that image has gdb 13 or later
