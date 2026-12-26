# Strict: what stops a build, and which warnings do not. The form of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(warnings TAKEN compile "the compiler looks for mistakes" FOR ours
  WHY "/Wall is every warning for clang-cl, so Windows has the level that is -Wall elsewhere"
  MANUAL "clang/DiagnosticsReference.html#wall"
    "clang/DiagnosticsReference.html#wextra"
    "msvc/compiler-option-warning-level#remarks"
  GUARD cmake/options/try-warnings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted what they found"
  WINDOWS /W3 -Wextra # /Wall is every warning for clang-cl
  LINUX -Wall -Wextra
  MACOS -Wall -Wextra
  ANDROID -Wall -Wextra)

scfa_setting(warnings-of-mistakes TAKEN compile "the compiler also looks for mistakes that no usual level names: a pointer to an \
object that is gone, a comparison that is always false, a wrong sign in a text, the time of the build in a program" FOR ours
  WHY "none has a place in the engine, so each stops the first one. They stand by name, as -Weverything grows with each compiler and \
would stop who has a newer one"
  MANUAL "clang/DiagnosticsReference.html#wlifetime-safety"
    "clang/DiagnosticsReference.html#wcast-qual"
    "clang/DiagnosticsReference.html#wformat-signedness"
  PROOF MACOS OF ba4653cea136 WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "eleven of the twelve name a planted mistake over which -Wall and -Wextra go on. A source with the time of the build does not compile there, so the twelfth has none"
    NOT "the engine had no place, so nothing of it was cured. All 1972 sources had seven, in tests and tools"
    SEEN "docs/measurements/BUILD_OPTIONS.md#warnings-that-nobody-had-switched-on"
  PROOF WINDOWS+X64 OF 2f33cb030abd WITH "llvm 23.1.7" ON 2026-12-25
    GIVES "eleven of the twelve name a planted mistake. Two places were found and cured: reports with the time of the build in them"
    NOT "an enum has a sign there, so one below zero is no mistake"
    SEEN "docs/measurements/BUILD_OPTIONS.md#warnings-that-nobody-had-switched-on"
  PROOF LINUX OF dbc395a4613b WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "eleven of the twelve name a planted mistake, as on macOS"
    NOT "a place in the engine: it had none"
    SEEN "docs/measurements/BUILD_OPTIONS.md#warnings-that-nobody-had-switched-on"
  UNPROVED WINDOWS+X86 WINDOWS+ARM64 ANDROID BECAUSE "the engine compiles with them there, and nobody has planted a mistake"
  WINDOWS -Warray-bounds-pointer-arithmetic -Wbitfield-enum-conversion -Wcast-qual -Wdate-time -Wformat-signedness
    -Wlifetime-safety-return-stack-addr -Wlifetime-safety-use-after-free -Wlifetime-safety-use-after-scope
    -Wrange-loop-bind-reference -Wtautological-unsigned-enum-zero-compare -Wtautological-unsigned-zero-compare
    -Wunreachable-code-fallthrough
  LINUX -Warray-bounds-pointer-arithmetic -Wbitfield-enum-conversion -Wcast-qual -Wdate-time -Wformat-signedness
    -Wlifetime-safety-return-stack-addr -Wlifetime-safety-use-after-free -Wlifetime-safety-use-after-scope
    -Wrange-loop-bind-reference -Wtautological-unsigned-enum-zero-compare -Wtautological-unsigned-zero-compare
    -Wunreachable-code-fallthrough
  MACOS -Warray-bounds-pointer-arithmetic -Wbitfield-enum-conversion -Wcast-qual -Wdate-time -Wformat-signedness
    -Wlifetime-safety-return-stack-addr -Wlifetime-safety-use-after-free -Wlifetime-safety-use-after-scope
    -Wrange-loop-bind-reference -Wtautological-unsigned-enum-zero-compare -Wtautological-unsigned-zero-compare
    -Wunreachable-code-fallthrough
  ANDROID -Warray-bounds-pointer-arithmetic -Wbitfield-enum-conversion -Wcast-qual -Wdate-time -Wformat-signedness
    -Wlifetime-safety-return-stack-addr -Wlifetime-safety-use-after-free -Wlifetime-safety-use-after-scope
    -Wrange-loop-bind-reference -Wtautological-unsigned-enum-zero-compare -Wtautological-unsigned-zero-compare
    -Wunreachable-code-fallthrough)

scfa_setting(layout-offsets TAKEN compile "the asserts on the layout of a class may ask any type" FOR ours
  WHY "the asserts on the layout of the engine's classes use offsetof on types that are not of the standard layout"
  MANUAL "clang/DiagnosticsReference.html#winvalid-offsetof"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-invalid-offsetof
  LINUX -Wno-invalid-offsetof
  MACOS -Wno-invalid-offsetof
  ANDROID -Wno-invalid-offsetof)

scfa_setting(friends-of-boost TAKEN compile "boost may name a friend as Microsoft reads it" FOR ours
  WHY "boost 1.34 gives it on every include, and is taken as it was shipped"
  MANUAL "clang/DiagnosticsReference.html#wmicrosoft-unqualified-friend"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-microsoft-unqualified-friend
  LINUX -Wno-microsoft-unqualified-friend
  MACOS -Wno-microsoft-unqualified-friend
  ANDROID -Wno-microsoft-unqualified-friend)

scfa_setting(enums-of-the-window-library TAKEN compile "a library may join values of two enums" FOR ours
  WHY "the headers of the window library give it on every include"
  MANUAL "clang/DiagnosticsReference.html#wdeprecated-enum-enum-conversion"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-deprecated-enum-enum-conversion
  LINUX -Wno-deprecated-enum-enum-conversion
  MACOS -Wno-deprecated-enum-enum-conversion
  ANDROID -Wno-deprecated-enum-enum-conversion)

scfa_setting(order-of-members TAKEN compile "a constructor may name the members in another order" FOR ours
  WHY "the members that every step reads are declared first, while many constructors follow the older order. They are initialized in the order of declaration either way"
  MANUAL "clang/DiagnosticsReference.html#wreorder-ctor"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the constructors"
  WINDOWS -Wno-reorder-ctor
  LINUX -Wno-reorder-ctor
  MACOS -Wno-reorder-ctor
  ANDROID -Wno-reorder-ctor)

scfa_setting(unknown-warnings TAKEN compile "an option above that an older clang does not know is no fault" FOR ours
  WHY "a compiler that is older than the pinned one stops at the first name that it does not know"
  MANUAL "clang/DiagnosticsReference.html#wunknown-warning-option"
  UNPROVED LINUX MACOS ANDROID BECAUSE "each build has at least the pinned release now, so it may be needed for the NDK only"
  WINDOWS "-- its compiler knows them all"
  LINUX -Wno-unknown-warning-option
  MACOS -Wno-unknown-warning-option
  ANDROID -Wno-unknown-warning-option)

scfa_setting(contraction-again TAKEN compile "that -ffp-contract follows the floating-point model is meant" FOR engine
  WHY "the model sets the contraction, and the next option sets it again on purpose"
  MANUAL "clang/DiagnosticsReference.html#woverriding-option"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours has the text of the warning"
  WINDOWS -Wno-overriding-option
  LINUX -Wno-overriding-option
  MACOS -Wno-overriding-option
  ANDROID -Wno-overriding-option)

# CMake writes these two at each target of ours (scfa_warnings_stop), in the words of the compiler and linker at hand.
scfa_setting(warnings-stop TAKEN compile "a warning stops the build" FOR ours WHEN WARNINGS BY COMPILE_WARNING_AS_ERROR
  WHY "a warning that only shows is passed by"
  MANUAL "clang/UsersManual.html#cmdoption-Werror"
    "cmake/prop_tgt/COMPILE_WARNING_AS_ERROR.html#prop_tgt:COMPILE_WARNING_AS_ERROR"
  GUARD cmake/options/try-warnings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "a planted warning stops each configure. No page of ours says more"
  WINDOWS -WX
  LINUX -Werror
  MACOS -Werror
  ANDROID -Werror)
scfa_setting(warnings-stop-link TAKEN link "a warning of the linker stops the build" FOR programs WHEN WARNINGS
  BY LINK_WARNING_AS_ERROR
  WHY "a warning that only shows is passed by"
  MANUAL "cmake/prop_tgt/LINK_WARNING_AS_ERROR.html#prop_tgt:LINK_WARNING_AS_ERROR"
  GUARD cmake/options/try-warnings.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "a planted warning stops each configure. No page of ours says more"
  WINDOWS -WX
  LINUX -Wl,--fatal-warnings
  MACOS -Wl,-fatal_warnings
  ANDROID -Wl,--fatal-warnings)

scfa_setting(platform-names TAKEN compile "a name of a platform that src/platform/PlatformDefines.h does not have is an error"
  FOR ours
  WHY "a misspelled name is 0 for the preprocessor, and the code behind it is left out without a word"
  MANUAL "clang/DiagnosticsReference.html#wundef-prefix"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down what it found"
  WINDOWS /clang:-Wundef-prefix=SCFA_PLATFORM_ /clang:-Werror=undef-prefix
  LINUX -Wundef-prefix=SCFA_PLATFORM_ -Werror=undef-prefix
  MACOS -Wundef-prefix=SCFA_PLATFORM_ -Werror=undef-prefix
  ANDROID -Wundef-prefix=SCFA_PLATFORM_ -Werror=undef-prefix)

scfa_setting(same-library-twice TAKEN link "a library that is named twice is one" FOR programs
  WHY "CMake names a library once for each target that needs it, and Apple's linker warns of the second"
  MANUAL "ld-apple#no_warn_duplicate_libraries"
  UNPROVED MACOS BECAUSE "nobody has linked without it since the warnings stop"
  WINDOWS "-- lld-link does not mind"
  LINUX "-- lld does not mind"
  MACOS -Wl,-no_warn_duplicate_libraries
  ANDROID "-- lld does not mind")

scfa_setting(all-errors TAKEN link "the linker names every missing symbol, not the first twenty" FOR everything
  WHY "one build then shows everything that is missing"
  MANUAL "llvm/lld/ELF/Options.td#error_limit"
    "llvm/lld/COFF/Options.td#errorlimit"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "it follows from the manual, and nobody has written down a case"
  WINDOWS /errorlimit:0
  LINUX -Wl,--error-limit=0
  MACOS "-- Apple's linker names them all"
  ANDROID -Wl,--error-limit=0)

# The table macros cast each handler to the one type of member function that the tables hold, as those of the window
# library 2.4 did. Everything else keeps the warning.
set(SCFA_EVENT_TABLE_SOURCES # below src
  moho/app/WD3DViewport.cpp
  moho/app/WRenViewport.cpp
  moho/app/WSupComFrame.cpp
  moho/ui/CMauiLuaDragger.cpp
  moho/ui/UiMisc.cpp)
scfa_setting(event-tables TAKEN compile "the casts in the tables of window events are meant" FOR event-tables
  WHY "the tables hold one type of member function, as those of the window library 2.4 did. Everything else keeps the warning"
  MANUAL "clang/DiagnosticsReference.html#wcast-function-type-mismatch"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-cast-function-type-mismatch
  LINUX -Wno-cast-function-type-mismatch
  MACOS -Wno-cast-function-type-mismatch
  ANDROID -Wno-cast-function-type-mismatch)

scfa_setting(ffmpeg TAKEN compile "what FFmpeg's own sources do is not ours to change" FOR ffmpeg
  WHY "it is compiled as released: demuxers that nobody uses, INT64_MAX as a double, its own deprecated fields, a late declaration, an enum that is named before it is declared"
  MANUAL "clang/UsersManual.html#cmdoption-w"
    "clang/DiagnosticsReference.html#wunused-function"
    "clang/DiagnosticsReference.html#wimplicit-const-int-float-conversion"
    "clang/DiagnosticsReference.html#wdeprecated-declarations"
    "clang/DiagnosticsReference.html#wdeclaration-after-statement"
    "clang/DiagnosticsReference.html#wmicrosoft-enum-forward-reference"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted the warnings without it"
  WINDOWS -Wno-unused-function -Wno-implicit-const-int-float-conversion -Wno-deprecated-declarations
    -Wno-declaration-after-statement -Wno-microsoft-enum-forward-reference
  LINUX -w
  MACOS -w
  ANDROID -w)

# On Linux, macOS and Android FFmpeg's own configure builds it (cmake/deps/ffmpeg/configured.cmake). It takes -O3 by itself, and
# FFmpeg picks its code for newer processors as the game runs. So the rows FOR everything are not for it, and only the
# system and its SDK are named there.
