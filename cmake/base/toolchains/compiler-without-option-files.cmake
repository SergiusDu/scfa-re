include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What every start of the compiler gets, in CMake's own checks too. Each toolchain file names it behind the program.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
#   scfa_take_compiler_option()                  sets SCFA_COMPILER_OPTION in the caller
#   scfa_add_compiler_option(<language>...)      puts it behind the compilers that somebody else's file has named
#   scfa_compiler_option_in_older_folders()      the same for a build folder that was made before; behind project()

# GUARDED(sim-parity): clang reads no file of options of one computer.
#   Why: it looks for one beside itself and in the user's folder, such as ~/.config/clang/x86_64-unknown-linux-gnu.cfg. Its
#     options would go into each command, no command would show them, and the simulation of that computer could round otherwise.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/compiler-option.cmake tries it, and
#     https://github.com/Draiget/scfa-re/blob/master/cmake/options/compiler-option-in-commands.cmake reads every command.
#   To change it: https://clang.llvm.org/docs/UsersManual.html#configuration-files
function(scfa_take_compiler_option)
  set(SCFA_COMPILER_OPTION --no-default-config PARENT_SCOPE)
endfunction()

function(scfa_add_compiler_option)
  scfa_take_compiler_option()
  foreach(language IN LISTS ARGN)
    set(start ${CMAKE_${language}_COMPILER})
    list(REMOVE_ITEM start ${SCFA_COMPILER_OPTION})
    set(CMAKE_${language}_COMPILER ${start} ${SCFA_COMPILER_OPTION} PARENT_SCOPE)
  endforeach()
endfunction()

# CMake keeps what stood behind the compiler when a folder was made, so an older folder would go on without it.
function(scfa_compiler_option_in_older_folders)
  scfa_take_compiler_option()
  foreach(language IN ITEMS C CXX OBJC OBJCXX ASM)
    if(CMAKE_${language}_COMPILER AND NOT "${CMAKE_${language}_COMPILER_ARG1}" MATCHES "${SCFA_COMPILER_OPTION}")
      set(CMAKE_${language}_COMPILER_ARG1 "${CMAKE_${language}_COMPILER_ARG1} ${SCFA_COMPILER_OPTION}" PARENT_SCOPE)
    endif()
  endforeach()
endfunction()
