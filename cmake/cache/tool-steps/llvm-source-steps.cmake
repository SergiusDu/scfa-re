include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1090
#
# How LLVM's source becomes its folder. every-tool.cmake beside this file says what that means for its name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/every-tool.cmake")

# Fills <made> with what the C++ library for Windows is made from (cmake/deps/cxx-library/make-once-for-windows.cmake).
function(scfa_make_llvm_source_folder made release archive)
  set(parts "llvm-project-${release}.src/LICENSE.TXT")
  foreach(folder IN ITEMS cmake runtimes compiler-rt libunwind libcxxabi libcxx libc llvm/cmake llvm/utils/llvm-lit
    third-party/siphash/include)
    list(APPEND parts "llvm-project-${release}.src/${folder}")
  endforeach()
  _scfa_unpack_tool("${archive}" "${made}" ${parts})
endfunction()
