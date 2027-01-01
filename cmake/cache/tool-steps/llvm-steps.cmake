include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1090
#
# How LLVM's archives become the folder of the compiler. every-tool.cmake beside this file says what that means for its name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/every-tool.cmake")

# Sets <out> to what of LLVM's archive a build uses, as patterns, "" for all of it: the whole one is six times as large.
function(_scfa_parts_of_llvm out release)
  set(parts "")
  if(CMAKE_HOST_UNIX)
    string(REGEX MATCH "^[0-9]+" major "${release}")
    # The last line is for programs of Windows: resources and import libraries.
    set(programs clang clang++ clang-${major} llvm-ar llvm-ranlib llvm-nm llvm-objcopy llvm-strip llvm-objdump llvm-readobj
      llvm-profdata llvm-cov llvm-symbolizer
      llvm-rc llvm-windres llvm-dlltool llvm-pdbutil)
    if(CMAKE_HOST_APPLE)
      list(APPEND programs dsymutil)
      list(APPEND parts "*/lib/libLLVM.*dylib" "*/lib/libLTO.dylib" "*/lib/libclang-cpp.*dylib")
    else()
      list(APPEND programs lld ld.lld wasm-ld llvm-readelf llvm-addr2line llvm-cxxfilt llvm-dis llvm-bcanalyzer clang-format)
      list(APPEND parts "*/lib/x86_64-unknown-linux-gnu" "*/include/x86_64-unknown-linux-gnu")
    endif()
    list(TRANSFORM programs PREPEND "*/bin/")
    list(APPEND parts ${programs} "*/lib/clang" "*/include/c++")
  endif()
  set(${out} "${parts}" PARENT_SCOPE)
endfunction()

# Fills <made> with LLVM <release> from <archive>.
function(scfa_make_llvm_folder made release archive)
  _scfa_parts_of_llvm(parts ${release})
  _scfa_unpack_tool("${archive}" "${made}" ${parts})
endfunction()
