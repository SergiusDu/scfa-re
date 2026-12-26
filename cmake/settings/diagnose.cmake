# Diagnose: builds that look for faults, and what a report needs. None of it is in a released game but the first row. The
# form of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(crash-names TAKEN link "a crash report can name functions" FOR everything WHEN OPTIMIZED
  WHY "without it a report of a crash has numbers in place of names"
  MANUAL "msvc/debug-generate-debug-info#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has compared the programs with and without it"
  WINDOWS /DEBUG # writes the .pdb beside the program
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
  PROOF WINDOWS+X64 OF efe84d73f3dc WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a build folder of 10.9 GB, where whole debug information takes 18.5"
    NOT "nobody has compared the machine code there"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  PROOF MACOS OF 0683e119a696 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "a crash in a test names the function"
    NOT "the build folder grows from 1.7 to 2.4 GB, and nobody has compared the machine code there"
    SEEN "docs/measurements/BUILD_OPTIONS.md#files-and-lines-in-each-test"
  UNPROVED LINUX+ARM64 WINDOWS+X86 WINDOWS+ARM64 ANDROID BECAUSE "nobody has written down the sizes there"
  WINDOWS -gline-tables-only # in the .obj, from which the linker makes the .pdb (crash-names)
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
  UNPROVED WINDOWS ANDROID BECAUSE "a test plants the fault there too, and no page shows its run"
  WINDOWS -fsanitize=address /clang:-fno-omit-frame-pointer /clang:-fno-optimize-sibling-calls
  LINUX -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls
  MACOS -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls
  ANDROID -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls)
# lld-link gets the runtime by name (cmake/options/address-sanitizer.cmake), and names lines from the .pdb.
scfa_setting(address-link TAKEN link "the linker adds the runtime of AddressSanitizer" FOR everything WHEN ASAN
  WHY "the runtime has to be in the program, and the linker of Windows may not patch the last one"
  MANUAL "clang/AddressSanitizer.html#usage"
    "msvc/debug-generate-debug-info#remarks"
    "msvc/incremental-link-incrementally#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "a program without the runtime does not link. No page of ours says more"
  WINDOWS /DEBUG /INCREMENTAL:NO
  LINUX -fsanitize=address
  MACOS -fsanitize=address
  ANDROID -fsanitize=address)

scfa_setting(engine-blocks TAKEN compile "the engine takes its blocks from malloc, which AddressSanitizer watches" FOR engine
  WHEN ASAN
  WHY "on Windows AddressSanitizer leaves the heap functions of the system alone, and the engine takes its blocks there. No fault in one of them would be seen, and the tests would pass"
  MANUAL "msvc/d-preprocessor-definitions#remarks"
  GUARD tests/memory
  UNPROVED WINDOWS BECAUSE "no page of ours shows the fault that was missed"
  WINDOWS /DSCFA_BLOCKS_FROM_MALLOC
  LINUX "-- HeapAlloc is malloc there (src/platform/posix/Win32Shim.cpp)"
  MACOS "-- as on Linux"
  ANDROID "-- as on Linux")

# This row goes when the release of LLVM in tools.cmake has https://github.com/llvm/llvm-project/issues/215376 solved.
# The four parts that are left out name 31 places that the tests reach. Each part comes when its places are cured:
# https://github.com/Draiget/scfa-re/blob/master/docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined
scfa_setting(undefined-behaviour TAKEN compile "stops where a program does what C++ leaves undefined: a number that is too large for \
its type, a shift past the end, a wrong enum, a call by a pointer to another kind of function" FOR everything WHEN ASAN
  WHY "a compiler may compute anything there, another one on each system. It is no form of its own, as the memory tests run the same code"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#usage"
    "clang/UndefinedBehaviorSanitizer.html#available-checks"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF c7518e70f9ee WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "nine planted faults are named, and 50 places in 20 files were. 217 of 218 tests pass with those known"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  PROOF MACOS OF 613a0b941c91 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "nine planted faults are named"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED WINDOWS ANDROID BECAUSE "a test plants the fault there too, and no page shows its run"
  WINDOWS -fsanitize=undefined -fsanitize-trap=undefined
  LINUX -fsanitize=undefined -fno-sanitize-recover=undefined
  MACOS -fsanitize=undefined -fno-sanitize-recover=undefined
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")
scfa_setting(undefined-behaviour-link TAKEN link "the linker adds the runtime of the look at undefined behaviour" FOR everything WHEN ASAN
  WHY "the runtime has to be in the program, and says what was undefined and where"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#usage"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 962b74133152 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "the report says what was undefined, with its function and line"
    NOT "what it costs"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF e497c4b7b809 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "the report says what was undefined, with its function and line"
    NOT "what it costs"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  WINDOWS "-- nobody has linked its runtime beside that of AddressSanitizer there. The program stops by an instruction and says no reason (docs/measurements/BUILD_OPTIONS.md)"
  LINUX -fsanitize=undefined
  MACOS -fsanitize=undefined
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-float-division REFUSED compile "stops where a number with a fraction is divided by zero" FOR everything WHEN ASAN
  WHY "clang defines the result, infinity, and the arithmetic of the simulation needs it"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  PROOF LINUX OF 90dbf7d9a98d WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "ten places divide so on purpose"
    NOT "a place where it was a mistake"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "nobody has tried it there. The places are in sources that every system compiles"
  AGAIN "when no source divides by zero on purpose any more"
  WINDOWS -fsanitize=float-divide-by-zero
  LINUX -fsanitize=float-divide-by-zero
  MACOS -fsanitize=float-divide-by-zero
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-classes UNDECIDED compile "stops where an object is used as a class that it is not" FOR everything WHEN ASAN
  WHY "it names true faults, and 56 programs do not link with it"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  PROOF LINUX OF 4f073f1d3b93 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "it names the global of issue 900 in 19 tests"
    NOT "what 70 of 218 tests do, as their programs did not link"
    SEEN "docs/measurements/BUILD_OPTIONS.md#what-c-leaves-undefined"
  UNPROVED WINDOWS MACOS ANDROID BECAUSE "nobody has tried it there"
  AGAIN "when issues 900 and 1016 are cured and a source makes the type information of moho::UserEntity"
  WINDOWS -fsanitize=vptr
  LINUX -fsanitize=vptr
  MACOS -fsanitize=vptr
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-local-arrays UNDECIDED compile "stops at an index past the end of an array whose size the compiler sees only while it optimizes" FOR everything WHEN ASAN
  WHY "it was tried beside undefined-classes, whose faults ended most tests first"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "on Linux no test stopped for it, and 89 of 218 did not come to their cases. No test plants one"
  AGAIN "when it runs without undefined-classes, with a planted fault"
  WINDOWS -fsanitize=local-bounds
  LINUX -fsanitize=local-bounds
  MACOS -fsanitize=local-bounds
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(undefined-null-words UNDECIDED compile "stops where a pointer that is declared never to be null is null" FOR everything WHEN ASAN
  WHY "it reads words as _Nonnull, and no source of ours has one"
  MANUAL "clang/UndefinedBehaviorSanitizer.html#available-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it can find nothing without these words"
  AGAIN "when a header of ours declares pointers with _Nonnull"
  WINDOWS -fsanitize=nullability
  LINUX -fsanitize=nullability
  MACOS -fsanitize=nullability
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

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
  UNPROVED WINDOWS ANDROID BECAUSE "the library is another one there, or no test runs"
  WINDOWS "-- the library is Microsoft's, whose own checks nobody has tried (docs/measurements/BUILD_OPTIONS.md)"
  LINUX -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
  MACOS -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE
  ANDROID "-- no preset runs the tests there (CMakePresets.json)")

scfa_setting(address-returned TAKEN compile "leaves exceptions whole under AddressSanitizer" FOR everything WHEN ASAN
  WHY "a caught exception is reported though nothing is wrong with it, and one that leaves a catch block ends the program. ASAN_OPTIONS alone do not cure it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsanitize-address-use-after-return"
    "clang/AddressSanitizer.html#stack-use-after-return-uar"
  PROOF WINDOWS+X64 OF ae0477462734 WITH "llvm 22.1.8" ON 2026-08-10
    GIVES "an exception that leaves a catch block no longer ends the program"
    NOT "a local that is used after its function has returned is not found, which Linux and macOS see"
    SEEN "https://github.com/llvm/llvm-project/issues/215376"
  UNPROVED WINDOWS+X86 WINDOWS+ARM64 BECAUSE "the report is about x64 only"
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
  WINDOWS "-- clang-cl has no ThreadSanitizer"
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
  WINDOWS /DSCFA_WORKER_ORDER_CHECK
  LINUX -DSCFA_WORKER_ORDER_CHECK
  MACOS -DSCFA_WORKER_ORDER_CHECK
  ANDROID -DSCFA_WORKER_ORDER_CHECK)

scfa_setting(coverage TAKEN compile "counts which lines the tests reach" FOR everything WHEN LINE_COUNTS
  WHY "the report shows lines and branches of the source, not of the machine code"
  MANUAL "clang/SourceBasedCodeCoverage.html#compiling-with-coverage-enabled"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared it with another way to count"
  WINDOWS -fprofile-instr-generate -fcoverage-mapping
  LINUX -fprofile-instr-generate -fcoverage-mapping
  MACOS -fprofile-instr-generate -fcoverage-mapping
  ANDROID -fprofile-instr-generate -fcoverage-mapping)
scfa_setting(coverage-link TAKEN link "the linker adds the runtime that writes the counts of lines" FOR everything WHEN LINE_COUNTS
  WHY "the runtime writes the counts. On Windows a record of counts without its function makes llvm-cov refuse the program, so the linker keeps all functions there"
  MANUAL "clang/SourceBasedCodeCoverage.html#compiling-with-coverage-enabled"
    "msvc/include-force-symbol-references#remarks"
    "msvc/opt-optimizations#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the program that llvm-cov refused"
  WINDOWS /INCLUDE:__llvm_profile_runtime /OPT:NOREF /OPT:NOICF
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
    "msvc/ob-inline-function-expansion#remarks"
  UNPROVED WINDOWS BECAUSE "tools/retail-recorder/README.md says how it is used, not what happens without it"
  WINDOWS /Ob0 /clang:-fpatchable-function-entry=8 /clang:-finstrument-functions
  LINUX "-- compared with the shipped game, which is a Windows program"
  MACOS "-- as Linux"
  ANDROID "-- as Linux")
scfa_setting(call-hash-link TAKEN link "the linker folds no function" FOR everything WHEN CALL_HASH
  WHY "two folded functions have one entry, and the recorder could not tell their calls apart"
  MANUAL "msvc/opt-optimizations#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has recorded with folded functions"
  WINDOWS /OPT:NOICF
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
  WINDOWS /O2 /Ob1
  LINUX -O2
  MACOS -O2
  ANDROID -O2)
scfa_setting(no-assert-looked-at TAKEN compile "no assert of the C library is in a build with a sanitizer" FOR everything
  UNLESS OPTIMIZED AS_WRITTEN
  WHY "the released game has none either (the row no-assert)"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
    "msvc/d-preprocessor-definitions#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it is what CMake gives to RelWithDebInfo. No page of ours says more"
  WINDOWS /DNDEBUG
  LINUX -DNDEBUG
  MACOS -DNDEBUG
  ANDROID -DNDEBUG)
scfa_setting(as-written TAKEN compile "nothing is optimized or inlined" FOR everything WHEN AS_WRITTEN
  WHY "a debugger then follows the source line by line"
  MANUAL "msvc/od-disable-debug#remarks"
    "msvc/ob-inline-function-expansion#remarks"
  UNPROVED WINDOWS BECAUSE "it is what CMake gives to Debug, and no page of ours says more"
  WINDOWS /Od /Ob0
  LINUX "-- clang optimizes nothing by itself (https://clang.llvm.org/docs/CommandGuide/clang.html#cmdoption-O0)"
  MACOS "-- clang optimizes nothing by itself (https://clang.llvm.org/docs/CommandGuide/clang.html#cmdoption-O0)"
  ANDROID "-- clang optimizes nothing by itself (https://clang.llvm.org/docs/CommandGuide/clang.html#cmdoption-O0)")
scfa_setting(names-for-a-debugger TAKEN compile "a debugger knows each variable and type" FOR everything WHEN AS_WRITTEN
  WHY "that is what the build is for. The NDK asks for the types of the C++ library as well"
  MANUAL "clang/UsersManual.html#cmdoption-g"
    "clang/UsersManual.html#cmdoption-fstandalone-debug"
  UNPROVED LINUX MACOS ANDROID BECAUSE "it is what CMake and the NDK give to Debug, and no page of ours says more"
  WINDOWS "-- CMakeLists.txt asks CMake for it, in every configuration (CMakeLists.txt)"
  LINUX -g
  MACOS -g
  ANDROID -g -fno-limit-debug-info)
