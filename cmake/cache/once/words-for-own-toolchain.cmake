include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# With which words a program of ours is configured, so that the pinned compiler makes it on this computer: the program that
# judges the rules of the build, and the one that compares two builds.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
include("${CMAKE_CURRENT_LIST_DIR}/../bring-tools.cmake")

# Sets <out> to the words for the toolchain file <toolchain>, that of this computer. What Windows' file stands on is brought
# by scfa_prepare_own_cxx_library, which the caller asks before: BuildRules.NoOtherCompilerMakesTheChecker.
function(scfa_words_for_own_toolchain out toolchain)
  if(toolchain MATCHES "(^|[/\\\\])macos-clang-arm64[.]cmake$")
    scfa_prepare_macos_llvm(SCFA_MACOS_LLVM_ROOT)
  elseif(toolchain MATCHES "(^|[/\\\\])linux-clang-x64[.]cmake$" AND NOT SCFA_LINUX_LLVM_ROOT)
    scfa_bring_tools(folders wrong OFF "LINUX llvm")
    if(wrong)
      scfa_fault(compiler-not-pinned FOUND "${wrong}"
        NEEDED "the LLVM of cmake/settings/tools.cmake for this computer" NEXT "Run `scfa fetch`")
    endif()
    scfa_fetched_llvm(SCFA_LINUX_LLVM_ROOT LINUX)
  elseif(toolchain MATCHES "(^|[/\\\\])windows-clang-x64[.]cmake$" AND NOT DEFINED SCFA_LLVM_ROOT)
    scfa_fault(compiler-not-pinned FOUND "a program for Windows is configured before its compiler is there"
      NEEDED "LLVM, its C++ library and mingw-w64" NEXT "Call scfa_prepare_own_cxx_library before scfa_words_for_own_toolchain")
  endif()
  set(words "-DCMAKE_TOOLCHAIN_FILE=${toolchain}")
  # Where this configure was told that its tools lie: the file above would look for them in their usual place.
  foreach(place_of SCFA_LINUX_LLVM_ROOT SCFA_MACOS_LLVM_ROOT SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY)
    if(DEFINED ${place_of})
      list(APPEND words "-D${place_of}=${${place_of}}")
    endif()
  endforeach()
  set(${out} "${words}" PARENT_SCOPE)
endfunction()
