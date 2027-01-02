include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether the linker inlines the C++ library's own functions into the game, where the row cxx-library-bitcode-link asks for it.
# The code that is tried: cmake/options/try/function-in-the-cxx-library.cpp. More than that row can take the effect away without a
# word: a library without bitcode, one for a higher processor than the game, and one that was compiled with options of the
# engine that the game no longer has, as the compiler inlines nothing into a function that promises less.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# For the trial of the settings (try-settings.cmake): <with> is what the call became in the linked program, <without> the same
# without the row.
function(scfa_library_is_a_part_of_the_game with without)
  if(NOT without STREQUAL "apart")
    scfa_fault(option-effect FOUND "without the row cxx-library-bitcode-link the trial has `${without}`, not `apart`"
      NEEDED "a trial that sees whether the library is optimized with the game"
      NEXT "Look at what cmake/options/try/function-in-the-cxx-library.cpp calls: a new release may have it in a header")
  elseif(NOT with STREQUAL "joined")
    scfa_fault(option-effect FOUND "the linker does not optimize the C++ library with the game: the trial has `${with}`, not `joined`"
      NEEDED "the library's own functions inlined into the game" NEXT "Compare the rows cxx-library-bitcode of cmake/settings \
and the words of the library, _scfa_cxx_library_words in cmake/deps/cxx-library/options-of-the-cxx-library.cmake, with those of the game")
  endif()
endfunction()

# Ends the configure when the C++ library was made for another row of the processors than <processor>, that of the game.
function(scfa_library_has_the_processor_of_the_game processor)
  if(DEFINED SCFA_CXX_LIBRARY_PROCESSOR AND NOT SCFA_CXX_LIBRARY_PROCESSOR STREQUAL processor)
    scfa_fault(option-effect FOUND "the C++ library is made for ${SCFA_CXX_LIBRARY_PROCESSOR}, and the game for ${processor}"
      NEEDED "one processor for both" NEXT "Look at how CMakeLists.txt asks for the library: scfa_prepare_windows_stack_of_the_game or scfa_prepare_linux_stack_of_the_game")
  endif()
endfunction()
