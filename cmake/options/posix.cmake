include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the build for Linux, macOS and Android can be asked for, and that its compiler is the one it was made for.
#
#   cmake --preset linux-clang-x64-release       cmake --preset macos-clang-arm64-release
#   cmake --preset android-arm64-release         (against bionic, with the NDK: arm64-v8a and x86_64)
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# The dialect, whose options stand in cmake/settings:
#
# clang-cl compiles the Windows build with -fms-extensions -fms-compatibility
# -fms-compatibility-version=19.33 -fms-volatile, also under /permissive-
# (`clang-cl -### /permissive-`). Linux takes the Microsoft keywords and
# intrinsics (-fms-extensions) and volatile semantics (-fms-volatile), not
# -fms-compatibility: without a Windows target it stops defining __GNUC__,
# __STDC__, __EXCEPTIONS and __GXX_RTTI, which glibc, libc++ and boost read.
# Code that relies on Microsoft lookup rules (unqualified names from dependent
# bases) is fixed in the source instead. clang defines no _MSC_VER or _WIN32
# here, so platform code takes its POSIX branches.
#
# macOS builds as plain native C++ without the Microsoft keywords: the shared code's
# Microsoft spellings are defined in platform/PlatformDefines.h and PosixCompat.h instead.
# -fms-volatile stays on both: a volatile access is acquire/release, as MSVC makes it, which
# matters on ARM64's weaker memory ordering for code that publishes through volatile fields.
function(scfa_options_of_posix)
  if(NOT SCFA_PLATFORM_POSIX)
    message(FATAL_ERROR "This build needs a Linux, macOS or Android toolchain (cmake/base/toolchains/linux-clang-x64.cmake, macos-clang-arm64.cmake, android-*.cmake).")
  endif()
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(Apple)?Clang$" OR NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    message(FATAL_ERROR "The POSIX build expects clang with the GNU driver: use a linux-clang-*, macos-clang-* or android-* preset.")
  endif()
  if(SCFA_PLATFORM_MACOS AND NOT CMAKE_CXX_COMPILER STREQUAL SCFA_MACOS_CLANGXX)
    message(FATAL_ERROR "${PROJECT_BINARY_DIR} was configured for another compiler, ${CMAKE_CXX_COMPILER}, and the build now "
      "takes ${SCFA_MACOS_CLANGXX}. Configure it with --fresh; a command of scfa does that by itself.")
  endif()
  if(SCFA_PLATFORM_ANDROID)
    # Android's executables link bionic dynamically, as every program on a device does (the
    # emulator's ARM translation runs no other kind). SCFA_ANDROID_STATIC_EXECUTABLES links it
    # statically, so the same file also runs on a Linux host of its architecture, which has
    # no Android dynamic linker: CI runs the tests there.
    option(SCFA_ANDROID_STATIC_EXECUTABLES "Link bionic statically, to run the executables on a Linux host" OFF)
    if(SCFA_ANDROID_STATIC_EXECUTABLES)
      scfa_named_options(_scfa_options link static-program)
      scfa_every_target(LINK_OPTIONS "$<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,EXECUTABLE>:${_scfa_options}>")
    endif()
  endif()
  option(SCFA_POSIX_CLIENT "Build the Linux / macOS / Android game client" OFF)
  # Its name from before macOS and Android had one. Only ON counts: the build folders of then hold the default.
  if(DEFINED CACHE{SCFA_LINUX_CLIENT})
    if("$CACHE{SCFA_LINUX_CLIENT}")
      set_property(CACHE SCFA_POSIX_CLIENT PROPERTY VALUE ON)
      message(STATUS "SCFA_LINUX_CLIENT is SCFA_POSIX_CLIENT now")
    endif()
    unset(SCFA_LINUX_CLIENT CACHE)
  endif()
  # Issue #529: headless as one player of a live lockstep game (`--live-match`, src/headless/LiveLockstep.cpp) links
  # the other players over the game's native links (src/netlink on libjuice and libdatachannel), as the client does.
  # Off by default: it needs those downloads, and only the network comparison (tools/netcompare) uses it.
  option(SCFA_HEADLESS_LIVE "headless: the live lockstep player (--live-match), on the native links" OFF)
endfunction()
