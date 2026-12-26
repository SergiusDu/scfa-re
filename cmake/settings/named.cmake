# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Named: options that one target or one part of the build takes by the name of the row, with scfa_named_options
# (cmake/options/named-options.cmake). The form of a row:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row

# ---- How an object names what it was made of ----
# Which build takes them: cmake/options/compile/compiler-cache.cmake

scfa_setting(object-folders TAKEN compile "an object names its sources from the checkout on, and no folder of the computer" FOR named
  WHY "it is then the same in every checkout, and one takes it from the cache that another has compiled. The second map is of real paths: behind a link .. leads elsewhere, and the later map wins"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ffile-prefix-map"
    "clang/ClangCommandLineReference.html#cmdoption-clang-ffile-compilation-dir"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS /clang:-ffile-prefix-map=<checkout>= -ffile-compilation-dir=.
  LINUX -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.
  MACOS -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.
  ANDROID -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.)

scfa_setting(object-toolchain TAKEN compile "an object names the headers of LLVM and of the SDK by words that are the same on each computer" FOR named
  WHY "these folders lie somewhere else on each computer, so no object of one would be found by another"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ffile-prefix-map"
  GUARD tests/launch/CompilerCacheRules.cpp
  PROOF WINDOWS OF 1e2ee4def08d WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "223 of 228 objects are the same with the tools in another folder, and 164 without it"
    NOT "the folder of the SDK lay in one place, so it is not shown for that one"
    SEEN "docs/measurements/BUILD_OPTIONS.md#headers-of-the-tools-by-the-same-words-on-each-computer"
  WINDOWS "/clang:-ffile-prefix-map=<folder>=toolchain\\<name>"
  LINUX "-- the launcher gives it to the compiler, behind ccache (cmake/options/compile/toolchain-names.sh)"
  MACOS "-- the launcher gives it to the compiler, behind ccache (cmake/options/compile/toolchain-names.sh)"
  ANDROID "-- the launcher gives it to the compiler, behind ccache (cmake/options/compile/toolchain-names.sh)")

scfa_setting(object-time TAKEN compile "an object holds no time" FOR named
  WHY "a source that used one would be another object in each build. Without the names such a source does not compile"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-U-macro"
    "llvm/clang/include/clang/Options/Options.td#Brepro"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS /Brepro
  LINUX -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined
  MACOS -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined
  ANDROID -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined)

scfa_setting(object-command TAKEN compile "an object does not hold the command that made it" FOR named
  WHY "the command names folders of the computer"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-grecord-command-line"
    "clang/ClangCommandLineReference.html#cmdoption-clang-gcodeview-command-line"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS -gno-codeview-command-line
  LINUX -gno-record-command-line
  MACOS -gno-record-command-line
  ANDROID -gno-record-command-line)

scfa_setting(cache-text TAKEN compile "the compiler prints the text of a source as it was written, for the cache to compare" FOR named
  WHY "with the first option every space and comment counts, with the second every definition of the command"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-frewrite-includes"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fpch-preprocess"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS "-- cmake/options/compile/compile.h gives it to the call that prints the text (cmake/options/compile/compile.h)"
  LINUX -frewrite-includes -fpch-preprocess
  MACOS -frewrite-includes -fpch-preprocess
  ANDROID -frewrite-includes -fpch-preprocess)

scfa_setting(cache-debug-format TAKEN compile "the debug information has the fourth version of its format" FOR named
  WHY "the fifth has a digest of each header, which the text of a source cannot give"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fdebug-default-version"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS "-- its debug information has the format of Microsoft (https://clang.llvm.org/docs/UsersManual.html#clang-cl)"
  LINUX -fdebug-default-version=4
  MACOS -fdebug-default-version=4
  ANDROID -fdebug-default-version=4)

scfa_setting(pdb-folder TAKEN link "the .pdb names the sources from the checkout on" FOR named
  WHY "the linker writes whole paths for the debugger, and would put the build folder before the names of the objects"
  MANUAL "llvm/lld/COFF/Options.td#pdb_source_path"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS BECAUSE "no page of ours shows a debugger that finds the sources by it"
  WINDOWS /PDBSOURCEPATH:<source>
  LINUX "-- it has no .pdb"
  MACOS "-- it has no .pdb"
  ANDROID "-- it has no .pdb")

# ---- The game on Windows ----

scfa_setting(one-c-runtime TAKEN link "nothing brings the C library as a .dll beside the one in the program" FOR named
  WHY "two C libraries have two heaps, and a block of one cannot be freed by the other"
  MANUAL "msvc/nodefaultlib-ignore-libraries#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has linked without it since"
  WINDOWS /NODEFAULTLIB:msvcrt.lib /NODEFAULTLIB:msvcprt.lib /NODEFAULTLIB:msvcrtd.lib
    /NODEFAULTLIB:msvcprtd.lib /NODEFAULTLIB:ucrt.lib /NODEFAULTLIB:vcruntime.lib
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(chosen-c-runtime TAKEN link "the C library comes from the SDK that src/CMakeLists.txt names, not from the newest" FOR named
  WHY "its math is the one that the equal results of the simulation were shown with"
  MANUAL "msvc/nodefaultlib-ignore-libraries#remarks"
  UNPROVED WINDOWS BECAUSE "recorded games come out equal with it. The library of a newer SDK was not played"
  WINDOWS /NODEFAULTLIB:libucrt<d>.lib
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(own-manifest TAKEN link "the linker makes no manifest" FOR named
  WHY "it comes from MohoManifest.rc, and a program has one"
  MANUAL "msvc/manifest-create-side-by-side-assembly-manifest#remarks"
  UNPROVED WINDOWS BECAUSE "it follows from the manual"
  WINDOWS /MANIFEST:NO
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(d3dx-late TAKEN link "d3dx9_43.dll is loaded when it is first called, not at the start" FOR named
  WHY "only the Direct3D 9 renderer calls it, and a computer without the DirectX runtime of June 2010 could not start the game: https://github.com/Draiget/scfa-re/issues/317"
  MANUAL "msvc/delayload-delay-load-import#remarks"
  UNPROVED WINDOWS BECAUSE "the issue names the program that did not start. No page of ours has the comparison"
  WINDOWS /DELAYLOAD:d3dx9_43.dll
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(address-space TAKEN link "the game may use memory above 2 GB" FOR named
  WHY "without it a program gets 2 GB only, also one of 64 bits"
  MANUAL "msvc/largeaddressaware-handle-large-addresses#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has written down how much a battle takes"
  WINDOWS /LARGEADDRESSAWARE
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(address-space-heap TAKEN link "only the heap lies above 2 GB, for looking for pointers that are cut to 32 bits" FOR named
  WHY "a pointer to the heap that was cut to 32 bits then stops the game at once. SCFA_X64_LARGE_ADDRESS is heap for it"
  MANUAL "msvc/largeaddressaware-handle-large-addresses#remarks"
    "msvc/highentropyva-support-64-bit-aslr#remarks"
    "msvc/base-base-address#remarks"
  UNPROVED WINDOWS BECAUSE "a way to look for faults, which no page of ours describes"
  WINDOWS /LARGEADDRESSAWARE /HIGHENTROPYVA:NO /BASE:0x10000000
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(address-space-none TAKEN link "all memory lies below 2 GB, for looking for pointers that are cut to 32 bits" FOR named
  WHY "a fault that goes away with it comes from a pointer that was cut. SCFA_X64_LARGE_ADDRESS is none for it"
  MANUAL "msvc/largeaddressaware-handle-large-addresses#remarks"
    "msvc/highentropyva-support-64-bit-aslr#remarks"
  UNPROVED WINDOWS BECAUSE "a way to look for faults, which no page of ours describes"
  WINDOWS /LARGEADDRESSAWARE:NO /HIGHENTROPYVA:NO
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(stack-size TAKEN link "the first thread has a stack of a chosen size" FOR named
  WHY "a pointer takes twice the room in 64 bits, and the 64-bit game has twice the stack of the 32-bit one"
  MANUAL "msvc/stack-stack-allocations#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has written down how deep the game calls"
  WINDOWS /STACK:4000000
  WINDOWS+X86 /STACK:2000000
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(decoder-warnings TAKEN compile "the headers of FFmpeg give no warnings in the one source that takes them" FOR named
  WHY "they are compiled as released, and are not ours to change"
  MANUAL "clang/DiagnosticsReference.html#wall"
  UNPROVED WINDOWS BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-everything
  LINUX "-- nobody has asked for it there"
  MACOS "-- nobody has asked for it there"
  ANDROID "-- nobody has asked for it there")

scfa_setting(throws TAKEN compile "C++ exceptions, for a program without the engine" FOR named
  WHY "clang-cl has them off, and the library or the tests throw"
  MANUAL "msvc/eh-exception-handling-model#remarks"
  UNPROVED WINDOWS BECAUSE "it follows from the manual"
  WINDOWS /EHsc
  LINUX "-- it is on there"
  MACOS "-- it is on there"
  ANDROID "-- it is on there")

# ---- Linux, macOS and Android ----

scfa_setting(thread-start TAKEN link "each new thread starts in a function of ours" FOR named
  WHY "it sets how the processor computes, and lets the thread run on every processor of the program: https://github.com/Draiget/scfa-re/issues/633"
  MANUAL "llvm/lld/ELF/Options.td#wrap"
  UNPROVED LINUX ANDROID BECAUSE "the issue names what was seen. No page of ours compares the two"
  WINDOWS "-- the linker of Windows cannot wrap a function (cmake/tests/render.cmake)"
  LINUX -Wl,--wrap=pthread_create
  MACOS "-- a new thread computes as the simulation asks there (cmake/engine/objects/simulation.cmake)"
  ANDROID -Wl,--wrap=pthread_create)

scfa_setting(import-names TAKEN link "the library that imports the game's files shows only its Java entry" FOR named
  WHY "its own copies of libc++, libarchive and liblzma would be taken by the library of the game, in the same process"
  MANUAL "llvm/lld/ELF/Options.td#exclude_libs"
  UNPROVED ANDROID BECAUSE "no page of ours shows a name that was taken wrongly"
  WINDOWS "-- only Android's app has that library"
  LINUX "-- only Android's app has that library"
  MACOS "-- only Android's app has that library"
  ANDROID -Wl,--exclude-libs,ALL)

scfa_setting(static-program TAKEN link "a program for Android runs on a Linux computer without Android's loader" FOR named
  WHY "the checks run the tests there"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-static"
  UNPROVED ANDROID BECAUSE "the workflow of Android runs them. No page of ours says more"
  WINDOWS "-- only Android's programs for the checks need it"
  LINUX "-- only Android's programs for the checks need it"
  MACOS "-- only Android's programs for the checks need it"
  ANDROID -static)

scfa_setting(include-case TAKEN compile "windows.h may be spelled as DirectX-Headers does, on a disk that ignores the case" FOR named
  WHY "a build on another disk still stops at a wrong spelling, as each one of Linux on GitHub"
  MANUAL "clang/DiagnosticsReference.html#wnonportable-include-path"
  UNPROVED LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS "-- it has the real windows.h"
  LINUX -Wno-nonportable-include-path
  MACOS -Wno-nonportable-include-path
  ANDROID -Wno-nonportable-include-path)

# Each link runs through cmake/cache/link-cached.cmake, which writes these itself, as reading all rows at each link would take
# longer than some links. cmake/launch/tool-files.cmake compares the two.
scfa_setting(link-cache TAKEN link "the linker takes a part that it has compiled before from a cache" FOR named
  WHY "after a change of one file ThinLTO would compile all parts of the engine again. The cache keeps 4 GB and a month: one link of the game leaves some hundred MB. Apple's linker takes a share of the free space and no size"
  MANUAL "clang/ThinLTO.html#incremental"
    "clang/ThinLTO.html#cache-pruning"
  GUARD tests/launch/LinkerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "tests/launch/on-windows.cmake compares a small program with and without it. No page of ours shows the time that it saves"
  WINDOWS /lldltocache:<cache> /lldltocachepolicy:cache_size_bytes=4g:prune_after=720h
  LINUX "-Xlinker --thinlto-cache-dir=<cache>" "-Xlinker --thinlto-cache-policy=cache_size_bytes=4g:prune_after=720h"
  MACOS "-Xlinker -cache_path_lto" "-Xlinker <cache>" "-Xlinker -prune_after_lto" "-Xlinker 2592000" "-Xlinker -max_relative_cache_size_lto" "-Xlinker 5"
  ANDROID "-Xlinker --thinlto-cache-dir=<cache>" "-Xlinker --thinlto-cache-policy=cache_size_bytes=4g:prune_after=720h")

scfa_setting(thin-archive TAKEN archive "the archive of the engine for the tests names the objects and holds no copy of them" FOR named
  WHY "a full one is a file of 426 MB that each link of a test reads again"
  MANUAL "llvm/llvm/lib/ToolDrivers/llvm-lib/Options.td#llvmlibthin"
  GUARD cmake/engine/archive-order.cmake
  PROOF WINDOWS+X64 OF 50915e4a718e WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "all links of the tests take 5 % less time [4 %, 6 %], on 16 of GitHub's machines"
    NOT "a build from nothing takes as long as before"
    SEEN "docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine"
  UNPROVED WINDOWS+X86 BECAUSE "it was measured with the tests for x64 alone"
  WINDOWS /llvmlibthin
  LINUX "-- nobody has measured one there (docs/development/build/SIMULATION_AND_RELEASE.md)"
  MACOS "-- Apple's linker takes no thin archive (docs/development/build/SIMULATION_AND_RELEASE.md)"
  ANDROID "-- nobody has measured one there (docs/development/build/SIMULATION_AND_RELEASE.md)")

scfa_setting(link-map TAKEN link "the linker writes which function lies where" FOR named
  WHY "the step after the link looks whether the functions of the start stand together: cmake/engine/start-order.cmake"
  MANUAL "llvm/lld/COFF/Options.td#lldmap_file"
    "llvm/lld/ELF/Options.td#Print a link map to the specified file"
  GUARD cmake/engine/start-order.cmake
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "it writes a file beside the program and changes no byte of it, by the manual"
  WINDOWS /lldmap:<map>
  LINUX -Wl,-Map=<map>
  MACOS "-- the program itself shows it there (cmake/engine/start-order.cmake)"
  ANDROID -Wl,-Map=<map>)
