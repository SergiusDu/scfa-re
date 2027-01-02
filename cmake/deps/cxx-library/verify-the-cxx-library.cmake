include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether a folder is the C++ library bundle that make-once-for-windows.cmake made and looked at, whole: its receipt,
# the digest in its folder name, and every archive and header folder a consumer links or includes. A folder that
# somebody names with -DSCFA_CXX_LIBRARY counts only by this, for the game and for every child configure that gets it
# through its toolchain, so a library from elsewhere cannot enter by a name alone.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Sets <out> to the processor row that the bundle in <bundle> was made for, among the rows <levels...>, or "" when its
# folder name carries none of them: the folder is cxx-library-<release>-...-<level>-<digest>.
function(scfa_cxx_library_level_of_bundle out bundle)
  cmake_path(GET bundle FILENAME base)
  string(REPEAT "[0-9a-f]" 16 digest) # the regular expressions of CMake have no count such as {16}
  set(found "")
  foreach(level IN LISTS ARGN)
    if(base MATCHES "-${level}-${digest}$")
      set(found "${level}")
    endif()
  endforeach()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()

# Stops unless <bundle> is the verified bundle of <system> for <triple>. <digest> is the digest of the entry that
# _scfa_cxx_library computed, or "" to take the digest from the folder name, as a folder that somebody names must.
function(scfa_verify_cxx_library_bundle bundle system triple digest)
  if(NOT IS_DIRECTORY "${bundle}")
    scfa_fault(compiler-not-pinned FOUND "SCFA_CXX_LIBRARY is \"${bundle}\", which is no folder"
      NEEDED "the C++ library made from the pinned LLVM source"
      NEXT "Configure from the root of the checkout, which fetches and makes it")
  endif()
  if(NOT EXISTS "${bundle}/runtime-verified")
    scfa_fault(compiler-not-pinned FOUND "the C++ library in ${bundle} has no runtime-verified receipt: what made it was not looked at by make-once-for-windows.cmake"
      NEEDED "a bundle the recipe made and judged (look-at-finished-library.cmake)"
      NEXT "Remove -DSCFA_CXX_LIBRARY, or point it at a bundle folder the recipe made")
  endif()
  set(expected "include/c++/v1" "lib/libc++.a" "lib/libc++abi.a" "lib/libunwind.a"
    "lib/${triple}/libclang_rt.builtins.a")
  if(system STREQUAL "WINDOWS")
    list(APPEND expected "lib/${triple}/libllvmlibc.a")
  endif()
  foreach(file IN LISTS expected)
    if(NOT EXISTS "${bundle}/${file}")
      scfa_fault(compiler-not-pinned FOUND "the C++ library in ${bundle} passed its look once and lacks ${file} now: a receipt alone is not the library"
        NEEDED "the whole bundle, or a new one made by the recipe"
        NEXT "Configure again without -DSCFA_CXX_LIBRARY, so the recipe makes it whole")
    endif()
  endforeach()
  if(system STREQUAL "LINUX" AND EXISTS "${bundle}/lib/libllvmlibc.a")
    scfa_fault(compiler-not-pinned FOUND "the Linux C++ library in ${bundle} holds libllvmlibc.a, the overlay over a C library of Windows"
      NEEDED "glibc itself on Linux, with no second C library under the game"
      NEXT "Look at _scfa_llvm_parts in cmake/deps/cxx-library/make-once-for-windows.cmake")
  endif()
  file(READ "${bundle}/runtime-verified" receipt)
  string(STRIP "${receipt}" receipt)
  set(wanted "${digest}")
  if(wanted STREQUAL "")
    cmake_path(GET bundle FILENAME base)
    string(REPEAT "[0-9a-f]" 16 form) # the regular expressions of CMake have no count such as {16}
    if(NOT base MATCHES "-(${form})$")
      scfa_fault(compiler-not-pinned FOUND "the folder ${base} carries no digest of _scfa_cxx_library in its name, so its receipt can be checked against nothing"
        NEEDED "a bundle folder the recipe named (cxx-library-<release>-...-<digest>)"
        NEXT "Point -DSCFA_CXX_LIBRARY at the folder the recipe made, or remove it")
    endif()
    set(wanted "${CMAKE_MATCH_1}")
  endif()
  if(NOT receipt STREQUAL wanted)
    scfa_fault(compiler-not-pinned FOUND "the C++ library in ${bundle} was verified for digest ${receipt}, and this entry is ${wanted}"
      NEEDED "the bundle of this entry: its folder name, its receipt and its archives of one digest"
      NEXT "Configure again without -DSCFA_CXX_LIBRARY, so the recipe makes the bundle of this entry")
  endif()
endfunction()
