include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Judges that no command of a build lets clang read a file of options on this computer: its options would be in no command.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/toolchains/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <out> to a command of the list <name> that goes without the option, "" when none does.
function(_scfa_reads_a_file_of_options out name)
  set(reads "${${name}}")
  list(FILTER reads EXCLUDE REGEX "[ \"']${SCFA_COMPILER_OPTION} ")
  set(first "")
  if(reads)
    list(GET reads 0 first)
  endif()
  set(${out} "${first}" PARENT_SCOPE)
endfunction()

# Ends the build at the first such command of <build>/compile_commands.json, and first when it does not see a planted one.
# <end> is the pattern of the end of a command.
function(scfa_look_for_a_file_of_options build end)
  foreach(plant IN ITEMS "clang -c a.c" "clang ${SCFA_COMPILER_OPTION}s -c a.c" "clang -DA=x${SCFA_COMPILER_OPTION} -c a.c")
    set(lines "clang ${SCFA_COMPILER_OPTION} -c b.c" "${plant}")
    _scfa_reads_a_file_of_options(first lines)
    if(NOT first STREQUAL plant)
      scfa_fault(options-of-this-computer FOUND "the check does not see that \"${plant}\" may read a file of options"
        NEEDED "every command without ${SCFA_COMPILER_OPTION} to be seen" NEXT "Look at _scfa_reads_a_file_of_options")
    endif()
  endforeach()
  file(STRINGS "${build}/compile_commands.json" every ENCODING UTF-8 REGEX "\"command\": .*\\.(c|cc|cpp|cxx|m|mm)${end}")
  _scfa_reads_a_file_of_options(first every)
  if(first)
    string(REGEX REPLACE "^ *\"command\": " "" first "${first}")
    string(SUBSTRING "${first}" 0 2000 first)
    scfa_fault(options-of-this-computer FOUND "this build lets clang read a file of options on this computer:\n  ${first}"
      NEEDED "${SCFA_COMPILER_OPTION} in every command of the compiler"
      NEXT "Name \${SCFA_COMPILER_OPTION} behind the compiler, as the toolchain files do")
  endif()
endfunction()
