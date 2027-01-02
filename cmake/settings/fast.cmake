# Fast: what makes a game fast without another result. What is possible is on for each system and processor. A system that
# goes without has a fact for its reason, with the place where it was seen: a page, or a file of this repository. docs/reference/SWITCHES.md, "What a released game is built with", has the
# measurements. The form of a row is explained in docs/development/BUILDING.md, "Settings".

# ---- The compiler ----

scfa_setting(optimize TAKEN compile "the compiler optimizes for speed" FOR everything WHEN OPTIMIZED
  WHY "the highest level that keeps the arithmetic of the standard"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-O"
  GUARD cmake/options/try-settings.cmake
  UNPROVED LINUX MACOS ANDROID BECAUSE "nobody has compared it with the level below"
  UNPROVED WINDOWS BECAUSE "it was shown with the same option in the words of clang-cl, and not again since the compiler takes the words of the other systems"
  WINDOWS -O3
  LINUX -O3
  MACOS -O3
  ANDROID -O3)

scfa_setting(no-assert TAKEN compile "no assert of the C library is in the program" FOR everything WHEN OPTIMIZED
  WHY "an assert costs a branch wherever it stands"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
    "msvc/d-preprocessor-definitions#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has timed a game with them"
  WINDOWS -DNDEBUG
  LINUX -DNDEBUG
  MACOS -DNDEBUG
  ANDROID -DNDEBUG)

scfa_setting(function-sections TAKEN compile "each function apart, so that the linker drops what nobody calls" FOR everything
  WHY "the linker drops and folds whole sections only"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ffunction-sections"
    "msvc/gy-enable-function-level-linking#remarks"
  GUARD cmake/options/try-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the size of the programs"
  WINDOWS -ffunction-sections
  LINUX -ffunction-sections
  MACOS -ffunction-sections
  ANDROID -ffunction-sections)

scfa_setting(data-sections TAKEN compile "each variable apart, so that the linker drops what nobody reads" FOR everything
  WHY "the linker drops whole sections only"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fdata-sections"
    "msvc/gw-optimize-global-data#remarks"
  GUARD cmake/options/try-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the size of the programs"
  WINDOWS -fdata-sections
  LINUX -fdata-sections
  MACOS -fdata-sections
  ANDROID -fdata-sections)

# ---- Across files, in the linker ----

scfa_setting(thinlto TAKEN compile "optimized across files" FOR everything WHEN THINLTO
  WHY "a function can be inlined into a caller of another file. Full LTO would compile the program in one piece, for each change anew"
  MANUAL "clang/ThinLTO.html#introduction"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX+X64 OF dd33db9582af WITH "llvm 18.1.8" ON 2026-12-11
    GIVES "with the profile, one simulation thread: 5.3 % and 4.7 % less time in two games"
    NOT "nobody has measured it without the profile, or beside full LTO"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED WINDOWS BECAUSE "the comparison used the Microsoft ABI and its recorded profile. The current GNU Windows links pass without establishing the effect in a game"
  UNPROVED MACOS ANDROID LINUX+ARM64 BECAUSE "nobody has timed a game there with and without it"
  WINDOWS -flto=thin
  LINUX -flto=thin
  MACOS -flto=thin
  ANDROID -flto=thin)
scfa_setting(thinlto-link TAKEN link "the linker compiles across files" FOR everything WHEN THINLTO
  WHY "the driver has to tell the linker that the objects hold bitcode"
  MANUAL "clang/ThinLTO.html#linkers"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX+X64 OF 98dd1e39f02a WITH "llvm 18.1.8" ON 2026-12-11
    GIVES "with the profile, one simulation thread: 5.3 % and 4.7 % less time in two games"
    NOT "nobody has measured it without the profile, or beside full LTO"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED MACOS ANDROID LINUX+ARM64 BECAUSE "nobody has timed a game there with and without it"
  UNPROVED WINDOWS BECAUSE "the row had no option there until the systems got one compiler, and nobody has tried it alone since"
  WINDOWS -flto=thin
  LINUX -flto=thin
  MACOS -flto=thin
  ANDROID -flto=thin)
scfa_setting(optimize-link TAKEN link "the linker optimizes as much as the compiler" FOR everything WHEN OPTIMIZED
  WHY "with ThinLTO the linker makes the machine code, by a level of its own. Apple's linker does a part of its work only when it is told so, also without ThinLTO"
  MANUAL "llvm/lld/MinGW/Options.td#L159-L160"
    "llvm/lld/docs/ld.lld.1#lto-O"
    "ld-apple#O"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared it with the level that each linker takes by itself"
  WINDOWS -Wl,--lto-O3
  LINUX -O3
  MACOS -O3
  ANDROID -O3)

# GUARDED(behaviour): a class of the engine that shares an interface with a dynamic library is seen as shared.
#   Why: else the engine's implementation is taken for the only one, and a call to the library's object runs it.
#   Evidence: without the mark the library's object got the engine's function.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/OptimizeRules.cpp
#   To change it: an interface with __declspec(uuid), so each of COM, is seen as shared on Windows, and so are the
#     classes of std, by the row library-classes-stay-open. Mark another one [[clang::lto_visibility_public]].
scfa_setting(direct-calls TAKEN compile "a virtual call with one target in the program is a direct one, and can be inlined"
  FOR everything WHEN THINLTO VTABLES
  WHY "a call through the table of a class cannot be inlined"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fwhole-program-vtables"
    "clang/LTOVisibility.html#lto-visibility"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX+X64 OF 9e02fcb8f6fe WITH "llvm 18.1.8" ON 2026-12-11
    GIVES "four runs each with one simulation thread: 1.05 % and 0.9 % less time in two games"
    NOT "each object was split into two then, which the row split-units has switched off since"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED WINDOWS MACOS ANDROID LINUX+ARM64 BECAUSE "the trial of the configure sees the direct call. Nobody has timed a game"
  WINDOWS -fwhole-program-vtables
  LINUX -fwhole-program-vtables
  MACOS -fwhole-program-vtables
  ANDROID -fwhole-program-vtables)
scfa_setting(library-classes-stay-open TAKEN compile "no virtual call into the C++ library is made a direct one" FOR everything
  WHEN THINLTO VTABLES
  WHY "a link that takes the library's machine code sees its classes in our objects alone: std::cout wrote through the code of std::ofstream and ended the program. With its bitcode each direct call was right, and nothing would tell when that is missing"
  MANUAL "clang/LTOVisibility.html#lto-visibility"
  GUARD cmake/options/try-settings.cmake
  PROOF WINDOWS OF 6cca1a982263 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "a program that opens a file and prints: 16 direct calls into std::ofstream become 1, on x64 and x86 alike"
    NOT "how much slower a stream is. The game prints with others"
    SEEN "docs/measurements/BUILD_OPTIONS.md#classes-of-the-library-and-direct-calls"
  WINDOWS -Xclang=-flto-visibility-public-std
  LINUX "-- the library marks its classes as seen from outside, and ELF keeps that; the library is now the bundle's own, with bitcode beside its machine code (cxx-library-bitcode), so the trial of try-function-in-the-cxx-library.cmake has to show `joined` on Linux at its first link or this row takes the Windows word (https://clang.llvm.org/docs/LTOVisibility.html)"
  MACOS "-- the library marks its classes as seen from outside, and Mach-O keeps that. The library joins the game there with https://github.com/Draiget/scfa-re/issues/1076 (https://clang.llvm.org/docs/LTOVisibility.html)"
  ANDROID "-- the library marks its classes as seen from outside, and ELF keeps that. The library joins the game there with https://github.com/Draiget/scfa-re/issues/1076 (https://clang.llvm.org/docs/LTOVisibility.html)")
scfa_setting(cxx-library-bitcode-link TAKEN link "the linker optimizes the C++ library with the game" FOR everything WHEN THINLTO
  WHY "it takes the machine code of an object that has both, unless it is told to look for the bitcode"
  MANUAL "llvm/lld/MinGW/Options.td#L171-L173" "llvm/lld/ELF/Options.td#L737"
  GUARD cmake/options/try-settings.cmake
  PROOF WINDOWS OF 688ee0dcb7b2 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "in the program that probes a server, on x64: 54675 calls into the library become 51499, 247 of its functions that are called become 173, and none asks for the handler of a failed `new` any more, before 1918"
    NOT "nobody has timed a game with it. The program is 1.1 % larger"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-c-library-in-the-link-of-the-game"
  UNPROVED LINUX BECAUSE "ELF lld ignores the bitcode beside machine code by default, so the fat objects of the bundle joined the game only when this word is told; the trial of try-settings.cmake links the bundle itself in both controls and has to show `joined` on Linux at its first link"
  WINDOWS -Wl,--fat-lto-objects
  LINUX -Wl,--fat-lto-objects
  MACOS "-- its library is the system's own dynamic one, which every program there shares. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID "-- the NDK's library has bitcode, made with -mbranch-protection=standard, and the compiler inlines nothing of it into code without that option: on ARM64 the trial stays `apart`. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (docs/measurements/BUILD_OPTIONS.md)")
scfa_setting(windows-crt-whole-archive REFUSED link "admit all Windows CRT overlay members before ThinLTO" FOR everything
  WHY "the members can require the stack protector runtime even when a freestanding settings probe calls none of them"
  MANUAL "llvm/lld/MinGW/Driver.cpp#L544-L565"
  GUARD cmake/options/try-settings.cmake
  AGAIN "when targeted roots cannot supply a newly emitted backend libcall"
  PROOF WINDOWS+X64 OF e36e60520017 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "with the expanded overlay the freestanding link reports two unresolved stack canary symbols"
    NOT "no workload execution"
    SEEN "docs/development/build/README.md#windows-crt-link-controls"
  PROOF WINDOWS+X86+CLANG OF 26666a932fd8 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "the freestanding probe links with the whole archive and also with the three targeted roots alone"
    NOT "no need to admit the other 13 members in the freestanding link"
    SEEN "docs/development/build/README.md#windows-crt-link-controls"
  WINDOWS -Wl,--whole-archive -Wl,--no-whole-archive
  LINUX "-- its C functions still come from the system's library, not from LLVM's libc in the game. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/linux-clang-x64.cmake)"
  MACOS "-- its C functions still come from the system's library, not from LLVM's libc in the game. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID "-- its C functions still come from the system's library, not from LLVM's libc in the game. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/android-common.cmake)")
scfa_setting(windows-crt-late-libcalls TAKEN link "keep the Windows memory libcalls available after ThinLTO" FOR everything WHEN THINLTO
  WHY "the backend can introduce references to these three functions after the linker has compiled bitcode"
  MANUAL "llvm/lld/MinGW/Options.td#L137-L138"
  GUARD cmake/options/try-settings.cmake
  PROOF WINDOWS+X64+CLANG OF 24d948d22443 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "the freestanding control and both positive executables link with three targeted roots and no whole-archive pair"
    NOT "no Windows differential execution"
    SEEN "docs/development/build/README.md#windows-crt-link-controls"
  PROOF WINDOWS+X86+CLANG OF 103179b23a5b WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "the freestanding control and both positive executables link with three decorated i386 roots"
    NOT "no Windows differential execution"
    SEEN "docs/development/build/README.md#windows-crt-link-controls"
  WINDOWS -Wl,--require-defined=memcpy -Wl,--require-defined=memmove -Wl,--require-defined=memset
  WINDOWS+X86 -Wl,--require-defined=_memcpy -Wl,--require-defined=_memmove -Wl,--require-defined=_memset
  LINUX "-- its C functions still come from the system's library, not from LLVM's libc in the game. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/linux-clang-x64.cmake)"
  MACOS "-- its C functions still come from the system's library, not from LLVM's libc in the game. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/macos-clang-arm64.cmake)"
  ANDROID "-- its C functions still come from the system's library, not from LLVM's libc in the game. To be cured in https://github.com/Draiget/scfa-re/issues/1076 (cmake/base/toolchains/android-common.cmake)")
scfa_setting(direct-calls-link TAKEN link "the linker makes a virtual call with one target a direct one" FOR everything WHEN THINLTO VTABLES
  WHY "the linker looks at the classes of all files. In the MinGW driver the COFF linker reads the virtual call information already in the ThinLTO objects"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fwhole-program-vtables"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX+X64 OF 45abc5ec41c9 WITH "llvm 18.1.8" ON 2026-12-11
    GIVES "four runs each with one simulation thread: 1.05 % and 0.9 % less time in two games"
    NOT "each object was split into two then, which the row split-units has switched off since"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED WINDOWS MACOS ANDROID LINUX+ARM64 BECAUSE "the configure control checks the direct call"
  WINDOWS "-- lld-link sees it in the objects (https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/MinGW/Driver.cpp)"
  LINUX -fwhole-program-vtables
  MACOS -fwhole-program-vtables
  ANDROID -fwhole-program-vtables)
# GUARDED(sim-parity): no object is split into two parts for the linker.
#   Why: a file with a class table and no name that other files see can't be split. The linker makes one object of all such
#     files and puts it before the others, so their static initializers run first, those of the client before those of the
#     simulation. The registrations then have another order than on a system without the split, and the client can ask for
#     a type that is not there yet: https://github.com/Draiget/scfa-re/blob/master/cmake/engine/objects/client.cmake
#   Evidence: with split objects each configure for Android stops at the look named here. A virtual call becomes a direct one
#     without the split as well.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/options/try-settings.cmake looks at both in each configure,
#     and https://github.com/Draiget/scfa-re/blob/master/cmake/engine/start-order.cmake at the order of each program.
#   To change it: every object needs the same form, or the linker refuses to mix them.
scfa_setting(split-units TAKEN compile "static initializers run in the order of the link" FOR everything
  WHEN THINLTO VTABLES
  WHY "the linker puts the halves of all split files in front, so their registrations run before the others. The client can then ask for a type that is not there yet"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsplit-lto-unit"
  GUARD cmake/engine/start-order.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the configure stops without it when it looks at the order. No page of ours says what was measured"
  WINDOWS -fno-split-lto-unit
  LINUX -fno-split-lto-unit
  MACOS -fno-split-lto-unit
  ANDROID -fno-split-lto-unit)
# The programs link everything statically, and what a library exports, as Android's client does, says so itself.
scfa_setting(hidden TAKEN compile "no library adds a class to the program, unless it is exported" FOR everything
  WHEN THINLTO VTABLES
  WHY "a class that another library could extend has no last implementation, so its calls stay virtual"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fvisibility"
    "clang/LTOVisibility.html#lto-visibility"
  GUARD cmake/options/try-settings.cmake
  UNPROVED LINUX MACOS ANDROID BECAUSE "the trial of the configure sees the direct call. Nobody has timed a game with and without it"
  WINDOWS "-- a class is hidden there unless it is exported (https://clang.llvm.org/docs/LTOVisibility.html)"
  LINUX -fvisibility=hidden
  MACOS -fvisibility=hidden
  ANDROID -fvisibility=hidden)

# ---- The linker ----

scfa_setting(static-libc-together TAKEN link "the static C library reaches its own functions" FOR everything WHEN STATIC_LIBC PROFILE
  WHY "a system call of the static bionic for ARM64 branches to __set_errno_internal, which has to lie within 1 MB. By the order of the profile the calls lay 2.8 MB away from it"
  MANUAL "llvm/lld/ELF/Options.td#call_graph_profile_sort"
  UNPROVED ANDROID BECAUSE "the distance was read when the row was written, and no page of ours has the message of the linker"
  WINDOWS "-- only Android's programs for the checks have a static C library (cmake/options/posix.cmake)"
  LINUX "-- only Android's programs for the checks have a static C library (cmake/options/posix.cmake)"
  MACOS "-- only Android's programs for the checks have a static C library (cmake/options/posix.cmake)"
  ANDROID -Wl,--call-graph-profile-sort=none)

scfa_setting(drop-unused TAKEN link "code that nobody calls is dropped" FOR everything
  WHY "some code names a function that no program has, and links only because nobody calls that code either"
  MANUAL "llvm/lld/ELF/Options.td#gc_sections"
    "ld-apple#dead_strip"
  GUARD cmake/options/try-settings.cmake
  UNPROVED LINUX MACOS ANDROID BECAUSE "nobody has compared the size of the programs"
  UNPROVED WINDOWS BECAUSE "the row had no option there until the systems got one compiler, and nobody has tried it alone since"
  WINDOWS -Wl,--gc-sections
  LINUX -Wl,--gc-sections
  MACOS -Wl,-dead_strip
  ANDROID -Wl,--gc-sections)
scfa_setting(fold-equal TAKEN link "functions of equal code are one" FOR everything WHEN OPTIMIZED UNLESS CALL_HASH LINE_COUNTS
  WHY "LLD uses safe identical code folding, which preserves observable function addresses"
  MANUAL "llvm/lld/ELF/Options.td#icf_safe"
    "llvm/lld/MinGW/Options.td#L94"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has compared size or time"
  WINDOWS -Wl,--icf=safe
  LINUX -Wl,--icf=safe
  LINUX+RECORD "-- it warns about LLVM's profile library that writes the counts, which still comes from the resource folder of the pinned LLVM (compiler-rt-instrumentation-link), and a warning stops the link; the bundle's own C++ library keeps its lists and needs no copy stripped for it"
  MACOS "-- Apple's linker does it by itself (https://keith.github.io/xcode-man-pages/ld.1.html#no_deduplicate)"
  ANDROID -Wl,--icf=safe)
