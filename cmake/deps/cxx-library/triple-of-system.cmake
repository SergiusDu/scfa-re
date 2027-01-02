include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The one spelling of the target triple of the C++ library, for every place that names a file of the bundle by it: the
# recipe that makes the bundle (make-once-for-windows.cmake), the Linux toolchain, the test that judges a Linux link,
# and the shipped package. A change of the triple here reaches all of them; spelled in each, the next change misses one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Sets <out> to the triple of <system> (WINDOWS or LINUX) for <processor> (x86_64 or i686 on Windows, x86_64 or
# aarch64 on Linux).
function(scfa_cxx_library_triple out system processor)
  if(system STREQUAL "WINDOWS" AND (processor STREQUAL "x86_64" OR processor STREQUAL "i686"))
    set(${out} "${processor}-w64-windows-gnu" PARENT_SCOPE)
  elseif(system STREQUAL "LINUX" AND (processor STREQUAL "x86_64" OR processor STREQUAL "aarch64"))
    set(${out} "${processor}-unknown-linux-gnu" PARENT_SCOPE)
  else()
    scfa_fault(compiler-not-pinned FOUND "the C++ library has no triple for ${processor} on ${system}"
      NEEDED "a processor of WINDOWS (x86_64, i686) or of LINUX (x86_64, aarch64)"
      NEXT "Look at scfa_cxx_library_triple in cmake/deps/cxx-library/triple-of-system.cmake")
  endif()
endfunction()
