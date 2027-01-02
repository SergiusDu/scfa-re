# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Given: arguments in the commands of our targets that no row gives, since CMake writes them by itself or a toolchain file
# has to name them before the first row is read. Every other argument is a row, or the build stops.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
#
# A row counts for the systems that its PROOF and UNPROVED name, and for no other.
# scfa_written_by_others(<name> <regular expression for one whole argument> "<who writes it, and what for>" <fields> LIKE <arguments>)

# ---- CMake ----

scfa_written_by_others(files "-(c|o|x|MD|MT|MF|include|isystem|iframework|framework|L.+|l.+|I.+|F.+)"
  "CMake names the files: source, object, headers and libraries of a target, and the list of headers for Ninja"
  MANUAL "cmake/command/target_include_directories.html#command:target_include_directories"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it chooses files, and no option of ours"
  LIKE -c -o -I/a/src -lpthread)
scfa_written_by_others(definitions "-D.+"
  "a definition belongs to the source that reads it, and stands at its target. What the libraries of the compiler read has a row"
  MANUAL "cmake/command/target_compile_definitions.html#command:target_compile_definitions"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "each is a choice of the program, and no option of the compiler"
  LIKE -DSCFA_SOFT_X87=1)
scfa_written_by_others(language "-std=(c|gnu)[+0-9a-z]+"
  "CMake writes the standard of C and C++ that CMakeLists.txt asks for with CMAKE_CXX_STANDARD"
  MANUAL "cmake/variable/CMAKE_CXX_STANDARD.html#variable:CMAKE_CXX_STANDARD"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the sources do not compile with an older one, which no page of ours shows"
  LIKE -std=c++23)

# ---- The toolchain files (cmake/base/toolchains) ----

scfa_written_by_others(computer "-arch|-isysroot|--sysroot=.+|--target=.+|-target|-mmacosx-version-min=.+"
  "the toolchain file names the computer that the game is for, the oldest system and its SDK, which CMake needs before the first row"
  MANUAL "cmake/manual/cmake-toolchains.7.html#cmake-toolchains-7"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "what it may be is held by cmake/settings/never.cmake"
  LIKE -arch --target=x86_64-w64-windows-gnu -mmacosx-version-min=14.0)
scfa_written_by_others(link-of-cmake "-Wl,-(search_paths_first|headerpad_max_install_names|rpath,.*|rpath-link,.*|soname,.*|install_name,.*|-dependency-file=.*)|-(mwindows|mconsole|shared|dynamiclib|bundle|pie|rdynamic|install_name)|-fPI[CE]"
  "CMake writes how a program or library of this system is put together, and where it finds its libraries"
  MANUAL "cmake/prop_tgt/POSITION_INDEPENDENT_CODE.html#prop_tgt:POSITION_INDEPENDENT_CODE"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the kind of the target, and is no choice of ours"
  LIKE -Wl,-search_paths_first -shared -fPIE)
scfa_written_by_others(libraries "-Wl,(-weak_framework|--start-group|--end-group|--push-state.*|--pop-state|--as-needed|--no-as-needed|--whole-archive|--no-whole-archive|-force_load|[A-Za-z0-9_/.-]+\\.a|-Bstatic|-Bdynamic|[A-Za-z][A-Za-z0-9]*)"
  "the libraries of a target, with the words that say how one is taken"
  MANUAL "cmake/command/target_link_libraries.html#command:target_link_libraries"
  UNPROVED LINUX MACOS ANDROID BECAUSE "each stands with its reason where the target names the library"
  LIKE -Wl,-weak_framework -Wl,CoreHaptics -Wl,--start-group -Wl,-force_load -Wl,lib/libengine.a)
scfa_written_by_others(no-compiler-configuration "--no-default-config"
  "the Windows and macOS toolchain files keep local compiler configuration files out of the build"
  MANUAL "clang/UsersManual.html#configuration-files"
  UNPROVED WINDOWS MACOS BECAUSE "the configure control plants a local configuration file. No native comparison has been recorded"
  LIKE --no-default-config)
scfa_written_by_others(threads-of-the-link "-pthread"
  "the toolchain file gives it to the linker, since the trial of the compiler by CMake needs it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-pthread"
  UNPROVED LINUX MACOS ANDROID BECAUSE "nobody has tried whether the C libraries of today still need it"
  LIKE -pthread)
scfa_written_by_others(library-of-cxx "-stdlib=libc\\+\\+|-static-libstdc\\+\\+|-static-libgcc|-stdlib\\+\\+-isystem|-(rtlib|unwindlib|resource-dir)=.+|--(start|end)-no-unused-arguments"
  "the toolchain files take the C++ library of LLVM, into the program, so that it starts where none is installed"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-stdlib"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "no page of ours compares it with the library of GCC"
  LIKE -stdlib=libc++ -static-libstdc++)
scfa_written_by_others(linker "-fuse-ld=lld"
  "the Windows, Linux and Android toolchain files select the LLVM linker that reads the compiler's bitcode"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fuse-ld"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "no page of ours compares it with another linker"
  LIKE -fuse-ld=lld)
scfa_written_by_others(linker-of-xcode "-B/.+/usr/bin"
  "the toolchain file of macOS has the compiler look in the selected Xcode first, as it would take the first ld of PATH"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-B-prefix"
  UNPROVED MACOS BECAUSE "issue 1256 shows the ld of PATH started without it. No page of ours compares two linkers"
  LIKE -B/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin)
scfa_written_by_others(precompiled-headers "-Xclang|-(emit|include)-pch|-fpch-instantiate-templates|-Winvalid-pch"
  "CMake makes the precompiled header of a target and gives it to each of its sources"
  MANUAL "cmake/command/target_precompile_headers.html#command:target_precompile_headers"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the words are those of CMake, and whether a target has such a header is said where it is made"
  LIKE -Xclang -emit-pch -include-pch)

scfa_written_by_others(warnings-of-the-link-driver "-Werror"
  "CMake gives it to clang, which starts the linker, where a warning of the linker stops the build: the row warnings-stop-link"
  MANUAL "cmake/prop_tgt/LINK_WARNING_AS_ERROR.html#prop_tgt:LINK_WARNING_AS_ERROR"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the property"
  LIKE -Werror)

# ---- Windows ----
scfa_written_by_others(headers-behind-all "-idirafter.+"
  "cmake/deps/directx-sdk/headers-of-xact-and-d3dx11.cmake puts the old DirectX SDK behind the system layer, whose d3d9.h and d3dx9.h have to win"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-idirafter-arg"
  UNPROVED WINDOWS BECAUSE "it chooses files, and no page of ours says what the other order gives"
  LIKE -idirafterC:/dx/Include)
# ---- The NDK ----
# Its toolchain file gives these to every program for Android: build/cmake/flags.cmake of the NDK.
scfa_written_by_others(android-kit "-g|-f(data-sections|unwind-tables|stack-protector-strong)|-no-canonical-prefixes|-Wformat|-Werror=(format-security|unguarded-availability)|-Qunused-arguments"
  "the toolchain file of the NDK gives them to the compiler: names for a debugger, and a guard of the stack in functions with a buffer"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fstack-protector-strong"
    "clang/ClangCommandLineReference.html#cmdoption-clang-funwind-tables"
  UNPROVED ANDROID BECAUSE "nobody has compared Android's stack protection settings in a released game"
  LIKE -g -fdata-sections -no-canonical-prefixes -Werror=format-security)
scfa_written_by_others(android-kit-link "-Wl,--(build-id=sha1|fatal-warnings|no-rosegment|no-undefined|no-undefined-version|gc-sections)"
  "the toolchain file of the NDK gives them to the linker: one digest for each build, and a name that nothing has is an error"
  MANUAL "llvm/lld/ELF/Options.td#rosegment"
    "llvm/lld/ELF/Options.td#build_id"
  UNPROVED ANDROID BECAUSE "it follows from the manual, and nobody has compared a program without them"
  LIKE -Wl,--build-id=sha1 -Wl,--no-rosegment)

# ---- Libraries ----
scfa_written_by_others(start-of-sdl "-Wl,-u,JNI_OnLoad"
  "SDL gives it to each program with the library: the linker keeps the function that Android looks up at the start"
  MANUAL "llvm/lld/ELF/Options.td#undefined"
  UNPROVED ANDROID BECAUSE "cmake/launch/check-apk.cmake looks into the finished app. No page of ours says more"
  LIKE -Wl,-u,JNI_OnLoad)
