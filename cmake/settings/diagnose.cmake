# Diagnose: builds that look for faults, and what a report needs. None of it is in a released game but the first row. The
# form of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(crash-names TAKEN link "a crash report can name functions" FOR everything WHEN OPTIMIZED
  WHY "a crash report needs the PDB to recover function names from the addresses in a released Windows program"
  MANUAL "llvm/lld/MinGW/Options.td#L209"
  GUARD cmake/programs/properties/check-windows-image.cmake
  UNPROVED WINDOWS BECAUSE "crash symbolization still needs a Windows run beyond checking the PDB record"
  WINDOWS -Wl,--pdb=
  LINUX "-- the names are in the program"
  MACOS "-- the names are in the program"
  ANDROID "-- the names are in the library, until the app's build takes them out")

scfa_setting(line-tables TAKEN compile "names files and lines, enough for a report, and no variables" FOR everything
  WHEN LINE_TABLES
  WHY "a report needs files and lines, and the variables would only make each object larger"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-gline-tables-only"
  PROOF LINUX+X64 OF 0efa997eb23e WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a crash in a test names the function, the file and the line"
    NOT "no other machine code, and the build folder grows from 1.9 to 4.7 GB"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  PROOF MACOS OF 0683e119a696 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a crash in a test names the function"
    NOT "the build folder grows from 1.7 to 2.4 GB, and nobody has compared the machine code there"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  UNPROVED LINUX+ARM64 ANDROID BECAUSE "nobody has written down the sizes there"
  UNPROVED WINDOWS BECAUSE "it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems"
  WINDOWS -gline-tables-only -gcodeview # in the object, from which the linker makes the .pdb (crash-names)
  LINUX -gline-tables-only
  MACOS -gline-tables-only
  ANDROID -gline-tables-only)

scfa_setting(line-tables-packed TAKEN link "the files and lines are packed in the program" FOR programs WHEN LINE_TABLES
  WHY "each test has the lines of the whole engine in it, more than half of a build folder"
  MANUAL "llvm/lld/ELF/Options.td#compress_debug_sections"
  PROOF LINUX+X64 OF 9f88aa575d20 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a build folder of 3.1 GB, not 4.7"
    NOT "no quicker build: it lasted 0.1 to 2.4 % longer"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  UNPROVED LINUX+ARM64 BECAUSE "measured on Linux x64 only"
  WINDOWS "-- they are in the .pdb, and no program holds them (docs/measurements/BUILD_OPTIONS.md)"
  LINUX -Wl,--compress-debug-sections=zlib
  MACOS "-- they stay in the objects, and no program holds them (docs/measurements/BUILD_OPTIONS.md)"
  ANDROID "-- its builds link a few programs, not each test (cmake/launch/checks/android-sim.cmake)")

scfa_setting(line-tables-zstd REFUSED link "the files and lines are packed smaller and quicker" FOR programs WHEN LINE_TABLES
  WHY "the debugger of the oldest Linux that we build on (tools.cmake, LINUX image) does not read it"
  MANUAL "llvm/lld/ELF/Options.td#compress_debug_sections"
  PROOF LINUX+X64 OF bb9a4c9e145e WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a build folder of 3.0 GB, where zlib gives 3.1, and links that take a quarter less time"
    NOT "gdb 12 has no zstd in its source"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  UNPROVED LINUX+ARM64 BECAUSE "measured on Linux x64 only"
  AGAIN "when that image has gdb 13 or later"
  WINDOWS "-- they are in the .pdb, and no program holds them (docs/measurements/BUILD_OPTIONS.md)"
  LINUX -Wl,--compress-debug-sections=zstd
  MACOS "-- they stay in the objects, and no program holds them (docs/measurements/BUILD_OPTIONS.md)"
  ANDROID "-- its builds link a few programs, not each test (cmake/launch/checks/android-sim.cmake)")

scfa_setting(line-columns REFUSED compile "the lines have no columns" FOR everything WHEN LINE_TABLES
  WHY "it changes the machine code of a test, and the packing saves more"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-gcolumn-info"
  PROOF LINUX+X64 OF 38bdd7d25837 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a build folder of 4.4 GB, not 4.7"
    NOT "not the same machine code in a test as with columns"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  UNPROVED LINUX+ARM64 BECAUSE "measured on Linux x64 only"
  AGAIN "when it is known why the code changes"
  WINDOWS "-- tried on Linux, and refused there (docs/measurements/BUILD_OPTIONS.md)"
  LINUX -gno-column-info
  MACOS "-- tried on Linux, and refused there (docs/measurements/BUILD_OPTIONS.md)"
  ANDROID "-- tried on Linux, and refused there (docs/measurements/BUILD_OPTIONS.md)")

scfa_setting(x87-lines TAKEN compile "a profiler tells apart the kernels that are inlined into a routine of the software x87" FOR x87 WHEN OPTIMIZED
  WHY "the kernels are inlined into one routine, and a profiler shows only its name otherwise"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-gline-tables-only"
  GUARD cmake/engine/gates/check-x87-commands.cmake
  PROOF MACOS OF 3af2371e175e WITH "apple-clang unknown" ON 2026-12-24
    GIVES "a profiler tells the kernels inside a routine apart"
    NOT "no other code: it is the same byte for byte, also with ThinLTO"
    SEEN "docs/development/X87_MATH.md#compiler-settings"
  UNPROVED LINUX ANDROID BECAUSE "compared on macOS only"
  WINDOWS "-- it computes on the x87 unit (https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings)"
  WINDOWS+ARM64 -gline-tables-only
  LINUX -gline-tables-only
  MACOS -gline-tables-only
  ANDROID -gline-tables-only)

scfa_setting(address TAKEN compile "stops at memory that is not the program's" FOR everything WHEN ASAN
  WHY "the frame pointer and the calls at the end of a function stay, so that the report names every caller"
  MANUAL "clang/AddressSanitizer.html#usage"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF c0bb537a66bf WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a read outside its memory is named with the functions that led to it"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF 647fde72ab4a WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a read outside its memory is named with the functions that led to it"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED ANDROID BECAUSE "no preset runs the tests under a sanitizer there (CMakePresets.json)"
  UNPROVED WINDOWS BECAUSE "it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems"
  WINDOWS -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls
  LINUX -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls
  MACOS -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls
  ANDROID -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls)
scfa_setting(address-link TAKEN link "the linker adds the runtime of AddressSanitizer" FOR everything WHEN ASAN
  WHY "the runtime reports instrumented memory accesses. On Windows Clang orders its import and thunk libraries and the build stages the DLL beside each program"
  MANUAL "clang/AddressSanitizer.html#usage"
    "llvm/clang/lib/Driver/ToolChains/MinGW.cpp#L208-L216"
    "llvm/clang/lib/Driver/ToolChains/MinGW.cpp#L305-L321"
  GUARD cmake/options/address-sanitizer.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the link checks do not run an instrumented program"
  WINDOWS -fsanitize=address
  LINUX -fsanitize=address
  MACOS -fsanitize=address
  ANDROID -fsanitize=address)

scfa_setting(engine-blocks TAKEN compile "the engine takes its blocks from malloc, which AddressSanitizer watches" FOR engine
  WHEN ASAN
  WHY "on Windows AddressSanitizer leaves the heap functions of the system alone, and the engine takes its blocks there. No fault in one of them would be seen, and the tests would pass"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
  GUARD tests/memory
  UNPROVED WINDOWS BECAUSE "no page of ours shows the fault that was missed"
  WINDOWS -DSCFA_BLOCKS_FROM_MALLOC
  LINUX "-- HeapAlloc is malloc there (src/platform/posix/Win32Shim.cpp)"
  MACOS "-- as on Linux"
  ANDROID "-- as on Linux")

scfa_setting(library-checks TAKEN compile "the C++ library stops at a use that it forbids: an empty optional that is read, an index past the end" FOR everything
  WHEN ASAN
  WHY "AddressSanitizer sees only memory: what is read there belongs to the program, and is no value all the same"
  MANUAL "libcxx/Hardening.html#using-hardening-modes"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF b869e099095f WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "217 of 218 tests pass with it, and none stops for it. An empty optional that a test reads on purpose is named with its function"
    NOT "whether it costs time, as each way ran once"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  PROOF MACOS OF 2a3b6013170e WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "an empty optional that a test reads on purpose is named with its function"
    NOT "a run of all tests"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED WINDOWS ANDROID BECAUSE "no test has run with it there"
  WINDOWS -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
  LINUX -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
  MACOS -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(no-library-checks TAKEN compile "the C++ library checks nothing" FOR everything
  UNLESS ASAN
  WHY "Microsoft's release library checks nothing, _ITERATOR_DEBUG_LEVEL=0 also in Debug. Stated here, so no C++ library of a system can add checks of its own: a libc++ built without a word takes none, LIBCXX_HARDENING_MODE none in libcxx/CMakeLists.txt of LLVM 23.1.7"
  MANUAL "libcxx/Hardening.html#using-hardening-modes"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has timed a game with the checks on, or run all tests with none stated"
  WINDOWS -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE
  LINUX -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE
  MACOS -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE
  ANDROID -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE)

# This row goes when the release of LLVM in tools.cmake has https://github.com/llvm/llvm-project/issues/215376 solved.
scfa_setting(address-returned TAKEN compile "leaves exceptions whole under AddressSanitizer" FOR everything WHEN ASAN
  WHY "a caught exception is reported though nothing is wrong with it, and one that leaves a catch block ends the program. ASAN_OPTIONS alone do not cure it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsanitize-address-use-after-return"
    "clang/AddressSanitizer.html#stack-use-after-return-uar"
  UNPROVED WINDOWS BECAUSE "the caught and rethrown exception checks need both GNU Windows architectures (https://github.com/llvm/llvm-project/issues/215376)"
  WINDOWS -fsanitize-address-use-after-return=never
  LINUX "-- exceptions work with the check, and its preset switches it on"
  MACOS "-- as on Linux"
  ANDROID "-- as on Linux, and no preset runs the tests there")

scfa_setting(address-known TAKEN compile "passes over the known faults that memory-ignored.txt names" FOR everything WHEN ASAN
  WHY "a fault that is known and not ours would hide each new one behind it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsanitize-ignorelist"
    "clang/AddressSanitizer.html#issue-suppression"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 8d6122950fff WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "without the list 88 of 218 tests stop at the global of issue 900, with it none"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF 4f4e8286ae1e WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a planted fault in a function that the list names is passed over, and the same one beside it is not"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED WINDOWS BECAUSE "a test plants the fault there too, and no page shows its run"
  WINDOWS -fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt
  LINUX -fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt
  MACOS -fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

# For each file with global data AddressSanitizer writes a function that takes the data back at the end of the program. On
# macOS that one is registered with a function of the C++ runtime, which the software x87 must not call
# (cmake/engine/gates/x87-calls.cmake). Without it a library's global data stays known after the library was unloaded, and
# the tests unload none that is compiled here: https://github.com/Draiget/scfa-re/issues/1455
scfa_setting(address-globals TAKEN compile "the software x87 calls nothing but the compiler's own support, here too" FOR everything WHEN ASAN
  WHY "the check of the software x87's calls would stop the build of the memory tests on macOS"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsanitize-address-destructor"
  GUARD cmake/engine/gates/x87-calls.cmake
  UNPROVED MACOS BECAUSE "each build of the memory tests shows it: without the option the guard stops the build"
  WINDOWS "-- nothing counts there what the software x87 calls"
  LINUX "-- the linker makes a table of the data there, and nothing is registered"
  MACOS -fsanitize-address-destructor=none
  ANDROID "-- as on Linux")

scfa_setting(races TAKEN compile "reports two threads that touch the same memory without order" FOR everything WHEN TSAN
  WHY "the frame pointer stays, so that the report names every caller of both threads"
  MANUAL "clang/ThreadSanitizer.html#usage"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 4ab4646424a0 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "two threads that write one number are named, with the number and the function"
    NOT "a race in the game: no page of ours shows one"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF c25ddc4c39e9 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "two threads that write one number are named, with the number and the function"
    NOT "a race in the game: no page of ours shows one"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED ANDROID BECAUSE "no preset runs the tests there"
  WINDOWS "-- LLVM has no ThreadSanitizer for Windows (https://clang.llvm.org/docs/ThreadSanitizer.html#supported-platforms)"
  LINUX -fsanitize=thread -fno-omit-frame-pointer
  MACOS -fsanitize=thread -fno-omit-frame-pointer
  ANDROID -fsanitize=thread -fno-omit-frame-pointer)
scfa_setting(races-link TAKEN link "the linker adds the runtime of ThreadSanitizer" FOR everything WHEN TSAN
  WHY "the runtime has to be in the program"
  MANUAL "clang/ThreadSanitizer.html#usage"
  UNPROVED LINUX MACOS ANDROID BECAUSE "a program without the runtime does not link. No page of ours says more"
  WINDOWS "-- as above"
  LINUX -fsanitize=thread
  MACOS -fsanitize=thread
  ANDROID -fsanitize=thread)

# A definition and no option, so that a game for people has none of it: src/moho/sim/SimWorkerOrder.h.
scfa_setting(order-check TAKEN compile "the sim's parallel phases can run their pieces in another order" FOR engine
  WHEN ORDER_CHECK
  WHY "a phase whose result hangs on the order of its pieces gives another checksum then, on one thread and each time"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it is a definition: tests/sim/WorkerOrderTests.cpp runs the code behind it"
  WINDOWS -DSCFA_WORKER_ORDER_CHECK
  LINUX -DSCFA_WORKER_ORDER_CHECK
  MACOS -DSCFA_WORKER_ORDER_CHECK
  ANDROID -DSCFA_WORKER_ORDER_CHECK)

scfa_setting(coverage TAKEN compile "counts which lines the tests reach" FOR everything WHEN LINE_COUNTS
  WHY "the report shows lines and branches of the source, not of the machine code. The last option names no folder: without it ccache counts the folder of the build into the key of a coverage object, and no other checkout finds it, as in the row record of cmake/settings/profile.cmake"
  MANUAL "clang/SourceBasedCodeCoverage.html#compiling-with-coverage-enabled"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fcoverage-compilation-dir"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "ccache's source shows what it takes into its digest for -fprofile-instr-generate. No page of ours compares two objects"
  WINDOWS -fprofile-instr-generate -fcoverage-mapping -fcoverage-compilation-dir=.
  LINUX -fprofile-instr-generate -fcoverage-mapping -fcoverage-compilation-dir=.
  MACOS -fprofile-instr-generate -fcoverage-mapping -fcoverage-compilation-dir=.
  ANDROID -fprofile-instr-generate -fcoverage-mapping -fcoverage-compilation-dir=.)
scfa_setting(coverage-link TAKEN link "the linker adds the runtime that writes the counts of lines" FOR everything WHEN LINE_COUNTS
  WHY "the runtime writes the counts. On Windows section collection can remove an uncalled function while leaving its counters, so LLD keeps the function and its coverage map"
  MANUAL "clang/SourceBasedCodeCoverage.html#compiling-with-coverage-enabled"
    "llvm/lld/MinGW/Options.td#L86-L93"
  GUARD cmake/options/try-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows a native coverage report for the control"
  WINDOWS -fprofile-instr-generate -Wl,--no-gc-sections,--icf=none
  LINUX -fprofile-instr-generate
  MACOS -fprofile-instr-generate
  ANDROID -fprofile-instr-generate)

# For tests/replay_sets (tools/retail-recorder/README.md). -finstrument-functions (src/headless/CallHashHooks.cpp) keeps each
# internal function's calling convention and parameters as its PDB signature says.
scfa_setting(call-hash TAKEN compile "each function has its own entry and reports its call" FOR everything
  LANGUAGES CXX WHEN CALL_HASH
  WHY "the recorder puts its hook into the 8 bytes at the entry of a function, so each function needs an entry of its own that nothing is folded or inlined into"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fpatchable-function-entry"
    "clang/ClangCommandLineReference.html#cmdoption-clang-finstrument-functions"
    "llvm/clang/include/clang/Options/Options.td#L3712-L3713"
  UNPROVED WINDOWS BECAUSE "tools/retail-recorder/README.md says how it is used, not what happens without it"
  WINDOWS -fno-inline -fpatchable-function-entry=8 -finstrument-functions
  LINUX "-- compared with the shipped game, which is a Windows program"
  MACOS "-- as Linux"
  ANDROID "-- as Linux")
scfa_setting(call-hash-link TAKEN link "the linker folds no function" FOR everything WHEN CALL_HASH
  WHY "two folded functions have one entry, and the recorder could not tell their calls apart"
  MANUAL "llvm/lld/MinGW/Options.td#L94"
  UNPROVED WINDOWS BECAUSE "nobody has recorded with folded functions"
  WINDOWS -Wl,--icf=none
  LINUX "-- as above"
  MACOS "-- as above"
  ANDROID "-- as above")

scfa_setting(relocations TAKEN link "keeps what llvm-bolt needs, for a trial" FOR everything WHEN BOLT
  WHY "llvm-bolt moves code, and has to know every place that names an address"
  MANUAL "llvm/lld/ELF/Options.td#emit_relocs"
  PROOF LINUX+X64 OF a4bfe034673e WITH "llvm 18.1.8" ON 2026-12-11
    GIVES "with a profile of another game llvm-bolt cuts the misses of the instruction cache by 18 %"
    NOT "the game plays no faster"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED LINUX+ARM64 BECAUSE "tried on x64 only"
  WINDOWS "-- llvm-bolt takes ELF programs only"
  LINUX -Wl,--emit-relocs
  MACOS "-- llvm-bolt takes ELF programs only"
  ANDROID "-- nobody tried it")

# ---- The builds that look for mistakes, and Debug ----
# Neither OPTIMIZED nor AS_WRITTEN: CMAKE_BUILD_TYPE is RelWithDebInfo.
scfa_setting(optimize-looked-at TAKEN compile "a build with a sanitizer is optimized, but keeps most calls" FOR everything
  UNLESS OPTIMIZED AS_WRITTEN
  WHY "it is the level that CMake has for this configuration, and nobody has written down another reason"
  MANUAL "clang/AddressSanitizer.html#usage"
    "msvc/ob-inline-function-expansion#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the time of the tests, or what a report names, at another level"
  WINDOWS -O2
  LINUX -O2
  MACOS -O2
  ANDROID -O2)
scfa_setting(no-assert-looked-at TAKEN compile "no assert of the C library is in a build with a sanitizer" FOR everything
  UNLESS OPTIMIZED AS_WRITTEN
  WHY "the released game has none either (the row no-assert)"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
    "msvc/d-preprocessor-definitions#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it is what CMake gives to RelWithDebInfo. No page of ours says more"
  WINDOWS -DNDEBUG
  LINUX -DNDEBUG
  MACOS -DNDEBUG
  ANDROID -DNDEBUG)
scfa_setting(names-for-a-debugger TAKEN compile "a debugger knows each variable and type" FOR everything WHEN AS_WRITTEN
  WHY "that is what the build is for. The NDK asks for the types of the C++ library as well"
  MANUAL "clang/UsersManual.html#cmdoption-g"
    "clang/UsersManual.html#cmdoption-fstandalone-debug"
  UNPROVED LINUX MACOS ANDROID BECAUSE "it is what CMake and the NDK give to Debug, and no page of ours says more"
  UNPROVED WINDOWS BECAUSE "the row had no option there until the systems got one compiler, and nobody has tried it alone since"
  WINDOWS -g -gcodeview
  LINUX -g
  MACOS -g
  ANDROID -g -fno-limit-debug-info)
