# Fast: what makes a game fast without another result. What is possible is on for each system and processor. A system that
# goes without has a fact for its reason, with the place where it was seen: a page, or a file of this repository. docs/reference/SWITCHES.md, "What a released game is built with", has the
# measurements. The form of a row is explained in docs/development/BUILDING.md, "Settings".

# ---- The compiler ----

scfa_setting(optimize TAKEN compile "the compiler optimizes for speed" FOR everything WHEN OPTIMIZED
  WHY "the highest level that keeps the arithmetic of the standard"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-O"
    "clang/UsersManual.html#clang-cl"
  GUARD cmake/options/try-settings.cmake
  PROOF WINDOWS+X64 OF 16f886efb8af WITH "llvm 23.1.8" ON 2026-12-25
    GIVES "clang-cl hands -O3 to the compiler, as the other systems have it"
    NOT "nobody has compared it with the level below"
    SEEN "docs/measurements/BUILD_OPTIONS.md#the-level-behind-o2-of-clang-cl"
  UNPROVED WINDOWS+X86 WINDOWS+ARM64 LINUX MACOS ANDROID BECAUSE "nobody has compared it with the level below"
  WINDOWS /O2
  LINUX -O3
  MACOS -O3
  ANDROID -O3)

scfa_setting(inline TAKEN compile "any function may be inlined, not only those that ask for it" FOR everything WHEN OPTIMIZED
  WHY "clang-cl takes over Microsoft's switch, and /Ob1 would inline only what asks for it"
  MANUAL "msvc/ob-inline-function-expansion#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has compared it with /Ob1 or with none"
  WINDOWS /Ob2
  LINUX "-- part of -O3 (https://clang.llvm.org/docs/ClangCommandLineReference.html#optimization-level)"
  MACOS "-- part of -O3 (https://clang.llvm.org/docs/ClangCommandLineReference.html#optimization-level)"
  ANDROID "-- part of -O3 (https://clang.llvm.org/docs/ClangCommandLineReference.html#optimization-level)")

scfa_setting(no-assert TAKEN compile "no assert of the C library is in the program" FOR everything WHEN OPTIMIZED
  WHY "an assert costs a branch wherever it stands"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
    "msvc/d-preprocessor-definitions#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has timed a game with them"
  WINDOWS /DNDEBUG
  LINUX -DNDEBUG
  MACOS -DNDEBUG
  ANDROID -DNDEBUG)

scfa_setting(function-sections TAKEN compile "each function apart, so that the linker drops what nobody calls" FOR engine
  WHY "the linker drops and folds whole sections only"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-ffunction-sections"
    "msvc/gy-enable-function-level-linking#remarks"
  GUARD cmake/options/try-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the size of the programs"
  WINDOWS /Gy
  LINUX -ffunction-sections
  MACOS -ffunction-sections
  ANDROID -ffunction-sections)

scfa_setting(data-sections TAKEN compile "each variable apart, so that the linker drops what nobody reads" FOR engine
  WHY "the linker drops whole sections only"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fdata-sections"
    "msvc/gw-optimize-global-data#remarks"
  GUARD cmake/options/try-settings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the size of the programs"
  WINDOWS /Gw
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
  PROOF WINDOWS+X64 OF 944036e10dcf WITH "llvm 22.1.7" ON 2026-12-11
    GIVES "with the profile, one simulation thread, three rounds in turns: 6.2 % less time"
    NOT "nobody has measured it without the profile, or beside full LTO"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED MACOS ANDROID LINUX+ARM64 WINDOWS+X86 WINDOWS+ARM64 BECAUSE "nobody has timed a game there with and without it"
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
  WINDOWS "-- lld-link sees it in the objects (https://clang.llvm.org/docs/ThinLTO.html)"
  LINUX -flto=thin
  MACOS -flto=thin
  ANDROID -flto=thin)
scfa_setting(optimize-link TAKEN link "the linker optimizes as much as the compiler" FOR everything WHEN OPTIMIZED
  WHY "with ThinLTO the linker makes the machine code, by a level of its own. Apple's linker does a part of its work only when it is told so, also without ThinLTO"
  MANUAL "llvm/lld/COFF/Options.td#lldlto"
    "llvm/lld/docs/ld.lld.1#lto-O"
    "ld-apple#O"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared it with the level that each linker takes by itself"
  WINDOWS /opt:lldlto=3
  LINUX -O3
  MACOS -O3
  ANDROID -O3)

# GUARDED(behaviour): a class of the engine that shares an interface with a dynamic library is seen as shared.
#   Why: else the engine's implementation is taken for the only one, and a call to the library's object runs it.
#   Evidence: tried with clang 21: without the mark the library's object got the engine's function.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/OptimizeRules.cpp
#   To change it: an interface with __declspec(uuid), so each of COM, is seen as shared on Windows, and so are the
#     classes of std. Mark another one [[clang::lto_visibility_public]].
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
scfa_setting(direct-calls-link TAKEN link "the linker makes a virtual call with one target a direct one" FOR everything WHEN THINLTO VTABLES
  WHY "the linker looks at the classes of all files, when its driver tells it"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fwhole-program-vtables"
  GUARD cmake/options/try-settings.cmake
  PROOF LINUX+X64 OF 45abc5ec41c9 WITH "llvm 18.1.8" ON 2026-12-11
    GIVES "four runs each with one simulation thread: 1.05 % and 0.9 % less time in two games"
    NOT "each object was split into two then, which the row split-units has switched off since"
    SEEN "docs/reference/SWITCHES.md#what-a-released-game-is-built-with"
  UNPROVED MACOS ANDROID LINUX+ARM64 BECAUSE "the trial of the configure sees the direct call. Nobody has timed a game"
  WINDOWS "-- lld-link sees it in the objects (https://clang.llvm.org/docs/ThinLTO.html)"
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
  WINDOWS "-- the next row, a Debug build links with /INCREMENTAL, which excludes it (https://github.com/llvm/llvm-project/blob/main/lld/COFF/Driver.cpp)"
  LINUX -Wl,--gc-sections
  MACOS -Wl,-dead_strip
  ANDROID -Wl,--gc-sections)
scfa_setting(drop-unused-release TAKEN link "code that nobody calls is dropped, on Windows" FOR everything WHEN OPTIMIZED UNLESS LINE_COUNTS
  WHY "a Debug build of Windows links with /INCREMENTAL, which excludes it, so only the optimized builds have it"
  MANUAL "msvc/opt-optimizations#remarks"
  GUARD cmake/options/try-settings.cmake
  UNPROVED WINDOWS BECAUSE "nobody has compared the size of the programs"
  WINDOWS /OPT:REF
  LINUX "-- the row before does it (cmake/settings/fast.cmake)"
  MACOS "-- the row before does it (cmake/settings/fast.cmake)"
  ANDROID "-- the row before does it (cmake/settings/fast.cmake)")

scfa_setting(fold-equal TAKEN link "functions of equal code are one" FOR everything WHEN OPTIMIZED UNLESS CALL_HASH LINE_COUNTS
  WHY "Windows folds every pair, as the shipped game did. The safe way of lld leaves out those whose address the program looks at"
  MANUAL "llvm/lld/ELF/Options.td#icf_safe"
    "msvc/opt-optimizations#remarks"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "nobody has compared size or time"
  WINDOWS /OPT:ICF
  LINUX -Wl,--icf=safe
  LINUX+RECORD "-- it warns about LLVM's library that writes the counts, stripped like the C++ one, and a warning stops the link (cmake/options/linux-libcxx.cmake)"
  MACOS "-- Apple's linker does it by itself (https://keith.github.io/xcode-man-pages/ld.1.html#no_deduplicate)"
  ANDROID -Wl,--icf=safe)
