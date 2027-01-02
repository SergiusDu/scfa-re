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
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.
  LINUX -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.
  MACOS -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.
  ANDROID -ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/= -ffile-compilation-dir=.)

scfa_setting(object-time TAKEN compile "an object holds no time" FOR named
  WHY "a source that used one would be another object in each build. Without the names such a source does not compile"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-U-macro"
    "llvm/clang/include/clang/Options/Options.td#Brepro"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined
  LINUX -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined
  MACOS -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined
  ANDROID -U__DATE__ -U__TIME__ -U__TIMESTAMP__ -Wno-builtin-macro-redefined)

scfa_setting(header-time TAKEN compile "a precompiled header holds no time of the files that it is made of" FOR engine
  WHY "with the times two builds of one source have unlike headers, and scfa benchmark could not tell that from a difference that it does not see. Ninja makes the header again when one of its files changes, so nobody needs them"
  MANUAL "llvm/clang/include/clang/Options/Options.td#fno_pch_timestamp"
  GUARD tools/benchmark-report/ResultClosure.cpp
  PROOF MACOS OF fc2bdff8ba6f WITH "llvm 23.1.7" ON 2026-12-28
    GIVES "the joined and separate option spellings produce equal headers, a changed source timestamp changes only the control header, and the object matches a build without the header"
    NOT "the macOS arm64 fixture does not establish the result on the other target systems"
    SEEN "docs/reference/SWITCHES.md#compiler-cache"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "the same compiler, but the two headers were compared on macOS alone"
  WINDOWS -Xclang=-fno-pch-timestamp
  LINUX -Xclang=-fno-pch-timestamp
  MACOS -Xclang=-fno-pch-timestamp
  ANDROID -Xclang=-fno-pch-timestamp)

scfa_setting(object-command TAKEN compile "an object does not hold the command that made it" FOR named
  WHY "the command names folders of the computer"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-grecord-command-line"
    "clang/ClangCommandLineReference.html#cmdoption-clang-gcodeview-command-line"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares the objects of two checkouts. No page of ours shows this one option alone"
  WINDOWS -gno-codeview-command-line
  LINUX -gno-record-command-line
  MACOS -gno-record-command-line
  ANDROID -gno-record-command-line)

scfa_setting(cache-text TAKEN compile "the compiler prints the text of a source as it was written, for the cache to compare" FOR named
  WHY "with the first option every space and comment counts, with the second every definition of the command. Without them a line with one more space before std::source_location::current() got the object of the older line, with its column. What #embed takes is then not in the text, so our sources have none"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-frewrite-includes"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fpch-preprocess"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache compares objects with all of these settings together, never without one"
  WINDOWS -frewrite-includes -fpch-preprocess
  LINUX -frewrite-includes -fpch-preprocess
  MACOS -frewrite-includes -fpch-preprocess
  ANDROID -frewrite-includes -fpch-preprocess)

scfa_setting(pdb-folder TAKEN link "the .pdb names the sources from the checkout on" FOR named
  WHY "the linker writes whole paths for the debugger, and would put the build folder before the names of the objects"
  MANUAL "llvm/lld/COFF/Options.td#pdb_source_path"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS BECAUSE "no page of ours shows a debugger that finds the sources by it"
  WINDOWS -Wl,-Xlink=/pdbsourcepath:<source>
  LINUX "-- it has no .pdb"
  MACOS "-- it has no .pdb"
  ANDROID "-- it has no .pdb")

# ---- The C++ library of the programs for Windows and for Linux ----
# Made by cmake/deps/cxx-library/make-once-for-windows.cmake from LLVM's source, once for each system and processor row. Beside the rows here
# it gets those of the engine and those of ThinLTO:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game

scfa_setting(cxx-library-objects TAKEN compile "an object of the C++ library names no folder and no compiler of the computer, and the linker can leave out each function" FOR named
  WHY "every computer then makes the same library, and a program holds only what it calls"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ffile-prefix-map"
    "clang/ClangCommandLineReference.html#cmdoption-clang-ffunction-sections"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fident"
  GUARD cmake/deps/cxx-library/make-once-for-windows.cmake
  PROOF WINDOWS OF 2a07af3bbae2 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "made in two folders with other names, all 1836 files are equal, byte for byte"
    NOT "whether another computer with LLVM's own archive makes them equal too"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-c-library-in-the-link-of-the-game"
  UNPROVED LINUX BECAUSE "the two-folder equality is shown for the Windows bundle. The Linux bundle is made by the same recipe, judged by look-at-finished-library.cmake, and its recorded games are not yet played"
  WINDOWS --no-default-config -D_WIN32_WINNT=0x0A00 -ffunction-sections -fdata-sections -fno-ident -ffile-prefix-map=<source>=llvm
    -ffile-prefix-map=<layer>=mingw-w64 -ffile-prefix-map=<work>=made
  LINUX --no-default-config -ffunction-sections -fdata-sections -fno-ident -ffile-prefix-map=<source>=llvm
    -ffile-prefix-map=<work>=made
  MACOS "-- its library is the system's (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID "-- its library is the NDK's (cmake/base/toolchains/android-common.cmake)")

scfa_setting(cxx-library-bitcode TAKEN compile "an object of libc++ and libc++abi has what the linker optimizes with the game beside its machine code" FOR named
  WHY "what the library has in a file of its own could not be inlined into the game, and a build without ThinLTO links the machine code of the same file"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ffat-lto-objects"
  GUARD cmake/options/try-settings.cmake
  PROOF WINDOWS OF 28930b086714 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "programs equal, byte for byte, to those with a library of bitcode alone, on x64 and x86, and one library for builds with ThinLTO and without"
    NOT "nobody has timed a game with it"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-c-library-in-the-link-of-the-game"
  UNPROVED LINUX BECAUSE "fat objects enter libc++ and libc++abi on Linux here for the first time, and recorded games with the own library are not yet played. Until they give the checksums of before, the machine code of Linux as it was is the fallback: take the LINUX word away here and let look-at-finished-library.cmake want machine code for libc++ on Linux"
  WINDOWS -ffat-lto-objects
  LINUX -ffat-lto-objects
  MACOS "-- its library is the system's own dynamic one, which every program there shares (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID "-- its library comes finished with the NDK (cmake/base/toolchains/android-common.cmake)")

scfa_setting(cxx-library-checks TAKEN link "LLVM's build links its small tests with the builtins that were made just before, and no unwinder" FOR named
  WHY "the compiler has no builtins for Windows of its own, and the unwinder is what this build makes"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-resource-dir"
    "clang/ClangCommandLineReference.html#cmdoption-clang-rtlib"
  UNPROVED WINDOWS BECAUSE "without it no test of that build links, as there is no library to link"
  UNPROVED LINUX BECAUSE "the test links of the Linux bundle are not yet run. The compiler of the row has builtins for this triple in its own resource folder, which is why no resource folder is named here, and the unwinder under test is the one being made"
  WINDOWS --no-default-config -fuse-ld=lld -resource-dir=<library> -rtlib=compiler-rt -unwindlib=none
  LINUX --no-default-config -fuse-ld=lld -unwindlib=none
  MACOS "-- its library is the system's (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID "-- its library is the NDK's (cmake/base/toolchains/android-common.cmake)")

scfa_setting(compiler-rt-instrumentation-link TAKEN link "the Windows diagnostic runtime links with the pinned C++ library" FOR named
  WHY "compiler-rt uses the game's static C++ library and unwinder, and a timestamp would change the DLL whenever the bundle is made"
  MANUAL "llvm/compiler-rt/lib/asan/CMakeLists.txt#L205-L216"
    "llvm/lld/MinGW/Options.td#L95-L97"
  GUARD cmake/deps/cxx-library/make-once-for-windows.cmake
  UNPROVED WINDOWS BECAUSE "the runtime link is checked on both processors, and its reports need real Windows"
  WINDOWS --no-default-config -fuse-ld=lld -resource-dir=<library> -L<library>/lib -rtlib=compiler-rt
    -unwindlib=libunwind -static-libstdc++ -Wl,--no-insert-timestamp
  LINUX "-- LLVM supplies the diagnostic runtime with its toolchain (cmake/settings/tools.cmake): the bundle replaces no resource folder, so the MEMORY, RACES and COVERAGE presets keep linking the profile and sanitizer archives of the pinned row's folder -- the one scfa_prepare_linux_stack fetched and linux-clang-common.cmake refuses any other release of -- against the bundle's static C++ library named in full"
  MACOS "-- LLVM supplies the diagnostic runtime with its toolchain (cmake/settings/tools.cmake)"
  ANDROID "-- the NDK supplies the diagnostic runtime with its toolchain (cmake/settings/tools.cmake)")

# ---- The game on Windows ----

scfa_setting(d3dx-late TAKEN link "d3dx9_43.dll is loaded when it is first called, not at the start" FOR named
  WHY "only the Direct3D 9 renderer calls it, and a computer without the DirectX runtime of June 2010 could not start the game: https://github.com/Draiget/scfa-re/issues/317"
  MANUAL "llvm/lld/MinGW/Options.td#L206"
  UNPROVED WINDOWS BECAUSE "the issue names the program that did not start. No page of ours has the comparison"
  WINDOWS -Wl,--delayload=d3dx9_43.dll
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(old-renderers-late TAKEN link "the editor loads the libraries of the older renderers when one is first called" FOR named
  WHY "the editor draws with Direct3D 12 or Vulkan, and starts on a computer without the DirectX runtime of June 2010. Direct3D 11 is there for decoding textures"
  MANUAL "llvm/lld/MinGW/Options.td#L206"
  UNPROVED WINDOWS BECAUSE "nobody has started the editor without them on a computer that lacks the runtime"
  WINDOWS -Wl,--delayload=d3d9.dll -Wl,--delayload=d3dx9_43.dll -Wl,--delayload=d3d10.dll -Wl,--delayload=d3d11.dll
  LINUX "-- the editor is a program for Windows"
  MACOS "-- the editor is a program for Windows"
  ANDROID "-- the editor is a program for Windows")

scfa_setting(address-space TAKEN link "the game may use memory above 2 GB" FOR named
  WHY "without it a program gets 2 GB only, also one of 64 bits"
  MANUAL "llvm/lld/MinGW/Options.td#L116-L117"
  UNPROVED WINDOWS BECAUSE "nobody has written down how much a battle takes"
  WINDOWS -Wl,--large-address-aware
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(address-space-heap TAKEN link "only the heap lies above 2 GB, for looking for pointers that are cut to 32 bits" FOR named
  WHY "a pointer to the heap that was cut to 32 bits then stops the game at once. SCFA_X64_LARGE_ADDRESS is heap for it"
  MANUAL "llvm/lld/MinGW/Options.td#L92-L95"
    "llvm/lld/MinGW/Options.td#L116-L117"
  UNPROVED WINDOWS BECAUSE "a way to look for faults, which no page of ours describes"
  WINDOWS -Wl,--large-address-aware -Wl,--disable-high-entropy-va -Wl,--image-base=0x10000000
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(address-space-none TAKEN link "all memory lies below 2 GB, for looking for pointers that are cut to 32 bits" FOR named
  WHY "a fault that goes away with it comes from a pointer that was cut. SCFA_X64_LARGE_ADDRESS is none for it"
  MANUAL "msvc/largeaddressaware-handle-large-addresses#remarks"
    "llvm/lld/MinGW/Options.td#L92-L93"
  UNPROVED WINDOWS BECAUSE "a way to look for faults, which no page of ours describes"
  WINDOWS -Wl,/largeaddressaware:no -Wl,--disable-high-entropy-va
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(stack-size TAKEN link "the first thread has a stack of a chosen size" FOR named
  WHY "a pointer takes twice the room in 64 bits, and the 64-bit game has twice the stack of the 32-bit one"
  MANUAL "llvm/lld/MinGW/Options.td#L131"
  GUARD cmake/programs/properties/check-windows-image.cmake
  UNPROVED WINDOWS BECAUSE "nobody has written down how deep the game calls"
  WINDOWS -Wl,--stack=4000000
  WINDOWS+X86 -Wl,--stack=2000000
  LINUX "-- it is about programs of Windows"
  MACOS "-- it is about programs of Windows"
  ANDROID "-- it is about programs of Windows")

scfa_setting(heap-size TAKEN link "reserves the initial Windows process heap" FOR named
  WHY "the Windows loader consumes a PE reserve chosen by the executable"
  MANUAL "msvc/heap-set-heap-size#remarks"
  GUARD cmake/programs/properties/check-windows-image.cmake
  UNPROVED WINDOWS BECAUSE "the loader's heap reservation still needs a native Windows test"
  WINDOWS -Wl,--heap=1048576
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

# ---- Linux, macOS and Android ----

scfa_setting(thread-start TAKEN link "each new thread starts in a function of ours" FOR named
  WHY "it sets how the processor computes, and lets the thread run on every processor of the program: https://github.com/Draiget/scfa-re/issues/633"
  MANUAL "llvm/lld/ELF/Options.td#wrap"
  UNPROVED LINUX ANDROID BECAUSE "the issue names what was seen. No page of ours compares the two"
  WINDOWS "-- the Windows simulation sets its floating-point control at startup without pthread_create (src/moho/sim/SimDriver.cpp)"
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

scfa_setting(include-case REFUSED compile "an include with other letters than its file passes on a disk that ignores the case" FOR named
  WHY "each include has the letters of its file, so the option would only hide the next one that has not"
  MANUAL "clang/DiagnosticsReference.html#wnonportable-include-path"
  PROOF MACOS OF a80d7401afda WITH "llvm 23.1.7" ON 2026-12-27
    GIVES "nothing: no source of the client needs it"
    NOT "the few sources that take a header made by the build"
    SEEN "docs/measurements/BUILD_OPTIONS.md#an-include-with-other-letters-than-its-file"
  UNPROVED LINUX ANDROID BECAUSE "tried on a Mac alone. The sources and the stand-ins for the headers of Windows are the same there"
  AGAIN "when a library that we do not write needs it"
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
  WINDOWS "-Xlinker --thinlto-cache-dir=<cache>" "-Xlinker -Xlink=/lldltocachepolicy:cache_size_bytes=4g:prune_after=720h"
  LINUX "-Xlinker --thinlto-cache-dir=<cache>" "-Xlinker --thinlto-cache-policy=cache_size_bytes=4g:prune_after=720h"
  MACOS "-Xlinker -cache_path_lto" "-Xlinker <cache>" "-Xlinker -prune_after_lto" "-Xlinker 2592000" "-Xlinker -max_relative_cache_size_lto" "-Xlinker 5"
  ANDROID "-Xlinker --thinlto-cache-dir=<cache>" "-Xlinker --thinlto-cache-policy=cache_size_bytes=4g:prune_after=720h")

scfa_setting(thin-archive TAKEN archive "the archive of the engine for the tests names the objects and holds no copy of them" FOR named
  WHY "a full one is a file of 426 MB that each link of a test reads again"
  MANUAL "llvm/llvm/docs/CommandGuide/llvm-ar.rst#L261-L265"
  GUARD cmake/engine/archive-order.cmake
  UNPROVED WINDOWS BECAUSE "it was measured with the tests for x64 alone"
  WINDOWS --thin
  LINUX "-- nobody has measured one there (docs/development/build/SIMULATION_AND_RELEASE.md)"
  MACOS "-- Apple's linker takes no thin archive (docs/development/build/SIMULATION_AND_RELEASE.md)"
  ANDROID "-- nobody has measured one there (docs/development/build/SIMULATION_AND_RELEASE.md)")

scfa_setting(link-map TAKEN link "the linker writes which function lies where" FOR named
  WHY "post-link checks read it for startup order, native ThinLTO inputs, Windows stack canaries and refused Windows CRT import callers"
  MANUAL "llvm/lld/MinGW/Options.td#L107"
    "llvm/lld/ELF/Options.td#Print a link map to the specified file"
    "ld-apple#map"
  GUARD cmake/engine/start-order.cmake
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "it writes a file beside the program and changes no byte of it, by the manual"
  UNPROVED MACOS BECAUSE "the headless and fixture links verify the object table. The cost of map generation has not been measured"
  WINDOWS -Wl,-Map=<map>
  LINUX -Wl,-Map=<map>
  MACOS -Wl,-map,<map>
  ANDROID -Wl,-Map=<map>)

scfa_setting(wide-start TAKEN link "a program of Windows starts at its wmain or wWinMain, which get the command line in UTF-16" FOR named
  WHY "mingw-w64 has two start files, and without the option it links the one that calls main or WinMain: 'undefined symbol: WinMain'"
  MANUAL "llvm/clang/include/clang/Options/Options.td#municode"
  UNPROVED WINDOWS BECAUSE "nothing has to look for it: a program that needs it does not link without it"
  WINDOWS -municode
  LINUX "-- there a program starts at main, and its words are UTF-8"
  MACOS "-- there a program starts at main, and its words are UTF-8"
  ANDROID "-- there a program starts at main, and its words are UTF-8")
