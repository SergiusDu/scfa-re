include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The options of the software x87 in the commands of a build. They stand last, and cmake/engine/gates/check-x87-commands.cmake
# judges them: that each is there, in its order, and no other.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Takes that whole list out of the commands in the list <name>, in those of the files alone that cmake/engine/x87-codegen.cmake
# gives it to; what stands before it is judged as everybody's. <end> is the pattern of the end of a command. EACH says that
# these files are the engine's own, where each of them has the list.
function(scfa_x87_commands name build end)
  if(NOT EXISTS "${build}/codegen-x87.txt")
    return()
  endif()
  cmake_parse_arguments(PARSE_ARGV 3 it "EACH" "" "")
  file(STRINGS "${build}/codegen-x87.txt" options REGEX ".")
  list(JOIN options " " options)
  set(files "[/\\](math[/\\]+x87[/\\]+X87Soft[A-Za-z]*|x87_soft[/\\]+X87SoftTesting)\\.cpp${end}")
  set(its "${${name}}")
  set(rest "${${name}}")
  list(FILTER its INCLUDE REGEX "${files}")
  list(FILTER rest EXCLUDE REGEX "${files}")
  if(it_EACH)
    foreach(command IN LISTS its)
      string(FIND "${command}" " ${options} " at)
      if(at EQUAL -1)
        scfa_fault(option-row FOUND "the software x87 is compiled without its own options:\n  ${command}"
          NEEDED "the options of ${build}/codegen-x87.txt in one piece" NEXT "Look at cmake/engine/x87-codegen.cmake")
      endif()
    endforeach()
  endif()
  string(REPLACE " ${options} -o " " -o " its "${its}")
  set(${name} ${rest} ${its} PARENT_SCOPE)
endfunction()
