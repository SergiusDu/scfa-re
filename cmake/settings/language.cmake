# Language: how the compiler reads the engine's source. The standard itself (C++23, C17) is CMAKE_CXX_STANDARD. The form
# of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(exceptions TAKEN compile "a function in C may throw" FOR own
  WHY "the Lua fork raises script errors as C++ exceptions out of functions declared in C. With /EHsc the optimizer drops the handlers around them, and the try and catch of luaB_pcall vanish"
  MANUAL "msvc/eh-exception-handling-model#remarks"
  UNPROVED WINDOWS BECAUSE "the vanished handlers were seen when the row was written, and no page says with which release"
  WINDOWS /EHs
  LINUX "-- clang's default"
  MACOS "-- clang's default"
  ANDROID "-- clang's default")

scfa_setting(standard-only TAKEN compile "Microsoft's own readings of C++ are off" FOR own
  WHY "code that only Microsoft's reading accepts does not compile on the other systems"
  MANUAL "msvc/permissive-standards-conformance#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has counted what it finds"
  WINDOWS /permissive-
  LINUX "-- it has none of them"
  MACOS "-- it has none of them"
  ANDROID "-- it has none of them")

scfa_setting(no-min-max-macros TAKEN compile "windows.h leaves the names min and max alone" FOR ours
  WHY "with the macros std::max( does not compile, and no check on another system sees that. So it holds for the tools and tests too"
  MANUAL "msvc/d-preprocessor-definitions#remarks"
  UNPROVED WINDOWS BECAUSE "it follows from windows.h. No page of ours shows the failure"
  WINDOWS /DNOMINMAX
  LINUX "-- it has no windows.h"
  MACOS "-- it has no windows.h"
  ANDROID "-- it has no windows.h")

scfa_setting(standard-c-functions TAKEN compile "standard C functions give no warning on Windows" FOR ours
  WHY "Microsoft calls getenv, sscanf and fopen deprecated for functions that only Windows has"
  MANUAL "msvc/d-preprocessor-definitions#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has counted the warnings without it"
  WINDOWS /D_CRT_SECURE_NO_WARNINGS
  LINUX "-- its headers do not warn of them"
  MACOS "-- its headers do not warn of them"
  ANDROID "-- its headers do not warn of them")

scfa_setting(platform-header TAKEN compile "SCFA_PLATFORM_LINUX and the other names, in every file" FOR own
  WHY "a file that forgets the header would take the name of a platform for one that is not there, and leave its code out without a word"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-include"
    "msvc/fi-name-forced-include-file#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has built without it since the names exist"
  WINDOWS /FIplatform/PlatformDefines.h
  LINUX "-include platform/PlatformDefines.h"
  MACOS "-include platform/PlatformDefines.h"
  ANDROID "-include platform/PlatformDefines.h")

scfa_setting(windows-names TAKEN compile "the Windows names that the shared code uses" FOR own
  WHY "the engine was written with the types of windows.h. One header gives them to every file, in place of an include in each"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-include"
  UNPROVED LINUX MACOS ANDROID BECAUSE "the engine does not compile without it, which no page of ours shows"
  WINDOWS "-- it has them"
  LINUX "-include platform/PosixCompat.h"
  MACOS "-include platform/PosixCompat.h"
  ANDROID "-include platform/PosixCompat.h")

scfa_setting(microsoft-extensions TAKEN compile "the extensions of Microsoft's compiler that the shared code uses" FOR own
  WHY "the shared code is written with them. On macOS src/platform/PlatformDefines.h defines the spellings"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fms-extensions"
  UNPROVED LINUX ANDROID BECAUSE "nobody has written down which files need it"
  WINDOWS "-- clang-cl has them on"
  LINUX -fms-extensions
  MACOS "-- src/platform/PlatformDefines.h defines the spellings instead"
  ANDROID -fms-extensions)

scfa_setting(threads TAKEN compile "the threads of the C library" FOR own
  WHY "it gives the definitions and the library that the threads of the C library need"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-pthread"
  UNPROVED LINUX MACOS ANDROID BECAUSE "nobody has tried whether the C libraries of today still need it"
  WINDOWS "-- nothing to ask for"
  LINUX -pthread
  MACOS -pthread
  ANDROID -pthread)

scfa_setting(effects11 TAKEN compile "Microsoft's Effects 11 is compiled as its own project does" FOR effects11
  WHY "the library is Microsoft's, and is compiled with the options of its own project"
  MANUAL "msvc/std-specify-language-standard-version#remarks"
    "msvc/permissive-standards-conformance#remarks"
    "msvc/zc-twophase#remarks"
    "msvc/compiler-option-warning-level#remarks"
  UNPROVED WINDOWS BECAUSE "nobody has tried its sources with our options"
  WINDOWS /std:c++17 /permissive /Zc:twoPhase- /W0
  LINUX "-- Direct3D is on Windows only"
  MACOS "-- Direct3D is on Windows only"
  ANDROID "-- Direct3D is on Windows only")
