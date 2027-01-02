# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds architecture-guard on its own, without any part of the game, and starts it on this tree: on all files that git
# knows or would take in, committed or not. Facts of files that have not changed come from build/architecture-guard.
#
#   cmake -P tools/architecture-guard/check-declared-architecture.cmake            holds each module to its declaration
#   cmake -P tools/architecture-guard/check-declared-architecture.cmake page       writes the page of the rules and words anew
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
# https://github.com/Draiget/scfa-re/blob/master/docs/development/architecture-guard/README.md

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/host-check-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
set(build "${root}/build/architecture-guard")
math(EXPR last "${CMAKE_ARGC} - 1")
set(word "${CMAKE_ARGV${last}}")
if(NOT word MATCHES "^page$|[/\\]?check-declared-architecture\\.cmake$")
  scfa_fault(mark-missing FOUND "There is no '${word}' here. This file's first lines list what there is."
    NEEDED "no word, or the word page"
    NEXT "Start it with no word, or with page, as its first lines say")
endif()

scfa_small_tool(program architecture-guard tools/architecture-guard "${build}")
if(word STREQUAL "page")
  set(page "${root}/docs/development/architecture-guard/RULES.md")
  scfa_ask(rules WHY "the page of the rules and words that the checker explains" ENDS 0
    COMMAND "${program}" explain)
  file(READ "${page}" text)
  string(FIND "${text}" "\n## Words\n" head) # what stands above is written by hand
  if(head EQUAL -1)
    scfa_fault(file-stays FOUND "${page} has no heading 'Words', below which the rules go"
      NEEDED "the heading Words in the page of the rules"
      NEXT "Write the heading Words above the place where the rules are written anew")
  endif()
  string(SUBSTRING "${text}" 0 ${head} text)
  string(REGEX REPLACE "\n$" "" rules "${rules}") # scfa_write ends the last line itself
  scfa_write("${page}" CONTENT "${text}\n${rules}"
    WHY "the page of the rules and words is written anew from what the checker explains")
  return()
endif()

find_program(git git REQUIRED)
# The modules that must be there. Without their names nobody would notice when a declaration is gone.
scfa_ask(out WHY "whether each module keeps to its declaration"
  EACH_END_BECAUSE "each end is judged below: the pair says which of git and the check ended badly"
  COMMAND "${git}" ls-files -z --cached --others --exclude-standard
  COMMAND "${program}" check "--project=${root}" "--store=${build}/facts" --needs=architecture-guard
  WORKING_DIRECTORY "${root}")
if(out)
  message("${out}")
endif()
if(NOT out_ENDS STREQUAL "0;0")
  scfa_fault(program-end FOUND "A module does not keep to its declaration, or was not judged (git and the check ended with ${out_ENDS}). Why this holds: docs/rules/a-module-stays-within-its-declared-architecture.md"
    NEEDED "each module keeps to its declaration, and each module is judged"
    NEXT "Read the findings above, and docs/rules/a-module-stays-within-its-declared-architecture.md")
endif()
