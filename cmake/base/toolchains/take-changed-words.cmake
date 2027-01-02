include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A build folder keeps the words of its toolchain file from the first configure on: CMAKE_<LANG>_FLAGS_INIT and
# CMAKE_<KIND>_LINKER_FLAGS_INIT count only while there is no CMAKE_<LANG>_FLAGS yet. After an edit there, or with another C++
# library, the folder would go on with the old ones without a word. So a change of them has the folder forget what it kept.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
include("${CMAKE_CURRENT_LIST_DIR}/../files/glob.cmake")

# Before the first project(), and after all that a toolchain file reads is known.
function(scfa_take_changed_toolchain_words)
  scfa_glob_pattern(folder "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  file(GLOB files LIST_DIRECTORIES OFF "${folder}/*.cmake")
  set(words "${CMAKE_TOOLCHAIN_FILE}")
  foreach(place IN ITEMS SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY)
    if(DEFINED ${place})
      string(APPEND words "\n${place} ${${place}}")
    endif()
  endforeach()
  foreach(file IN LISTS files)
    file(SHA256 "${file}" digest)
    string(APPEND words "\n${digest}")
  endforeach()
  string(SHA256 now "${words}")
  set(before "")
  if(DEFINED CACHE{SCFA_TOOLCHAIN_WORDS})
    set(before "$CACHE{SCFA_TOOLCHAIN_WORDS}")
  endif()
  if(DEFINED CACHE{scfa_engine_BINARY_DIR} AND NOT before STREQUAL now) # project() has run here before
    message(STATUS "The toolchain file or the C++ library has changed: its words are taken again")
    foreach(language IN ITEMS C CXX ASM RC)
      unset(CMAKE_${language}_FLAGS CACHE)
    endforeach()
    # The archive list is kept the same way, from CMAKE_<LANG>_STANDARD_LIBRARIES_INIT at the first configure
    # (cmake/base/toolchains/linux-clang-common.cmake names the bundle's archives there): without this a folder
    # whose C++ library row changed would compile against the new bundle's headers and link the old bundle's archives.
    foreach(language IN ITEMS C CXX)
      unset(CMAKE_${language}_STANDARD_LIBRARIES CACHE)
    endforeach()
    foreach(kind IN ITEMS EXE SHARED MODULE)
      unset(CMAKE_${kind}_LINKER_FLAGS CACHE)
    endforeach()
  endif()
  set(SCFA_TOOLCHAIN_WORDS "${now}" CACHE INTERNAL "What the words of the toolchain file were made from")
endfunction()
