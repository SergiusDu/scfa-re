# Language: how the compiler reads the engine's source. The standard itself (C++23, C17) is CMAKE_CXX_STANDARD. The form
# of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(no-min-max-macros TAKEN compile "windows.h leaves the names min and max alone" FOR ours
  WHY "with the macros std::max( does not compile, and no check on another system sees that. So it holds for the tools and tests too"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
  UNPROVED WINDOWS BECAUSE "it follows from windows.h. No page of ours shows the failure"
  WINDOWS -DNOMINMAX
  LINUX "-- it has no windows.h"
  MACOS "-- it has no windows.h"
  ANDROID "-- it has no windows.h")

scfa_setting(platform-header TAKEN compile "SCFA_PLATFORM_LINUX and the other names, in every file" FOR own
  WHY "a file that forgets the header would take the name of a platform for one that is not there, and leave its code out without a word"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-include"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has built without it since the names exist"
  WINDOWS "-include platform/PlatformDefines.h"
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
  UNPROVED WINDOWS BECAUSE "the row had no option there until the systems got one compiler, and nobody has tried it alone since"
  WINDOWS -fms-extensions
  LINUX -fms-extensions
  MACOS "-- src/platform/PlatformDefines.h defines the spellings instead"
  ANDROID -fms-extensions)

scfa_setting(sized-delete TAKEN compile "a delete is told how large the block was" FOR everything LANGUAGES CXX
  WHY "the standard has had it since C++14, and clang leaves it out for mingw-w64 alone. An operator delete of ours with a size and an alignment is then not found"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation"
  UNPROVED WINDOWS BECAUSE "without it src/moho/unit/core/Unit.h does not compile, and no page of ours says more"
  WINDOWS -fsized-deallocation
  LINUX "-- clang's default (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)"
  MACOS "-- clang's default (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)"
  ANDROID "-- clang's default (https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-fsized-deallocation)")

scfa_setting(oldest-windows TAKEN compile "the headers of Windows show the functions of Windows 10" FOR everything
  WHY "the game calls some of them, as GetDpiForWindow. The system layer shows those of Windows 7 when nobody asks"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-D-macro"
    "msvc/modifying-winver-and-win32-winnt#remarks"
  UNPROVED WINDOWS BECAUSE "without it src/scfa/gal/backends/common/WindowsCursor.cpp does not compile, and no page of ours says more"
  WINDOWS -D_WIN32_WINNT=0x0A00
  LINUX "-- it has no windows.h"
  MACOS "-- it has no windows.h"
  ANDROID "-- it has no windows.h")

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
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-std"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fdelayed-template-parsing"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fms-compatibility-version"
    "clang/ClangCommandLineReference.html#cmdoption-clang-fgnuc-version"
  UNPROVED WINDOWS BECAUSE "without them its sources do not compile: they jump over initializations and read names of templates late. The version of GCC is said again, as the headers of the system layer ask for it. No page of ours says more"
  WINDOWS -std=c++17 -fdelayed-template-parsing -fms-compatibility -fms-compatibility-version=19.44 -fgnuc-version=4.2.1 -w --include=platform/windows/Effects11SystemNames.h
  LINUX "-- Direct3D is on Windows only"
  MACOS "-- Direct3D is on Windows only"
  ANDROID "-- Direct3D is on Windows only")
