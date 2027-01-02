include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/978
#
# Looks for the joined product and minus of ARM64 in a program of Windows, for cmake/engine/gates/check-nan-sign.cmake.
# Such a program has the names of its functions in the .pdb beside it. They are not those that llvm-nm reads from the
# objects (a lambda has another one), so here the source file of a function says whether the simulation has it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

# Sets <out> to the functions of <places>, "<address>\n<function>\n<file>:<line>:<column>\n" for each, that <allowed>, a
# pattern, does not name and whose source is one of <objects>. An inline function of a header belongs to nobody: it counts.
function(_scfa_wrong_places out places objects allowed)
  string(REGEX MATCHALL "0x[0-9a-f]+\n[^\n]*\n[^\n]*\n" places "${places}")
  set(wrong "")
  foreach(place IN LISTS places)
    string(REGEX MATCH "^0x[0-9a-f]+\n([^\n]*)\n([^\n]*):[0-9]+:[0-9]+" place "${place}")
    set(function "${CMAKE_MATCH_1}")
    string(REPLACE "\\" "/" file "${CMAKE_MATCH_2}")
    if(function MATCHES "${allowed}" OR NOT file MATCHES "^.*/src/(.*)$") # a library has no place of ours
      continue()
    endif()
    set(file "${CMAKE_MATCH_1}")
    if(file MATCHES "[.]c(pp)?$") # log2.c of the C library has such a place too
      string(FIND "${objects}" "/${file}.obj\"" at)
      if(at EQUAL -1)
        continue()
      endif()
    endif()
    string(APPEND wrong "${function} (src/${file})\n")
  endforeach()
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()

# Planted: what has to be found, and what has to be let through.
function(_scfa_plant_wrong_places allowed)
  set(objects "\"a/scfa_engine.dir/moho/sim/A.cpp.obj\"\n\"a/scfa_engine.dir/./moho/sim/B.cpp.obj\"\n")
  foreach(row IN ITEMS "f|moho/sim/A.cpp|ON" "f|moho/sim/B.cpp|ON" "f::<lambda_1>::operator()|moho/math/V.h|ON"
      "Box|moho/ui/A.cpp|OFF" "log2|math/log2.c|OFF" "`anonymous namespace'::BoxSphereSweep::Hit|moho/sim/A.cpp|OFF")
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 name)
    list(GET row 1 file)
    list(GET row 2 expected)
    string(REPLACE "/" "\\" file "${file}")
    _scfa_wrong_places(wrong "0x14\n${name}\nG:\\x\\src\\${file}:2:0\n" "${objects}" "${allowed}")
    if((wrong AND NOT expected) OR (expected AND NOT wrong))
      scfa_fault(made-files FOUND "the search by source file is wrong about an fnmul of '${name}' in ${file}"
        NEEDED "found: ${expected}"
        NEXT "Correct _scfa_wrong_places, in cmake/engine/gates/look-at-nan-sign-by-source.cmake")
    endif()
  endforeach()
endfunction()

# Stops when <program> has the instruction in a function of the simulation:
#
#   scfa_look_for_nan_sign_by_source_file(<program> OBJDUMP <llvm-objdump> GREP <grep> SYMBOLIZER <llvm-symbolizer>
#     SIMULATION <file that names the simulation's objects> ALLOWED <pattern of functions> ADVICE "<the cure>")
function(scfa_look_for_nan_sign_by_source_file program)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "OBJDUMP;GREP;SYMBOLIZER;SIMULATION;ALLOWED;ADVICE" "")
  _scfa_plant_wrong_places("${it_ALLOWED}")
  scfa_run(WHY "the products in the machine code of ${program}"
    COMMAND "${it_OBJDUMP}" -d --no-show-raw-insn "${program}"
    COMMAND "${it_GREP}" -E "[[:space:]]fn?mul[[:space:]]"
    OUTPUT_VARIABLE found)
  # Beside the instruction itself a few plain products: their files show that the names and lines are there at all.
  string(REGEX MATCHALL "[0-9a-f]+:[ \t]+fnmul" joined "${found}")
  string(SUBSTRING "${found}" 0 20000 plain)
  string(REGEX MATCHALL "[0-9a-f]+:[ \t]+fmul" plain "${plain}")
  set(asked ${joined} ${plain})
  list(TRANSFORM asked REPLACE "^([0-9a-f]+):.*$" "0x\\1")
  list(JOIN asked "\n" asked)
  set(addresses "${program}.products.txt")
  scfa_write("${addresses}" CONTENT "${asked}" WHY "llvm-symbolizer reads the places of the products from a file")
  scfa_run(WHY "the source files of these products"
    COMMAND "${it_SYMBOLIZER}" "--obj=${program}" --functions=short --no-inlines --addresses
    INPUT_FILE "${addresses}" OUTPUT_VARIABLE places)
  scfa_made("${addresses}")
  cmake_path(GET addresses PARENT_PATH folder)
  scfa_delete("${addresses}" WHY "only the question above reads it" IN "${folder}")
  if(NOT places MATCHES "[/\\]src[/\\]moho[/\\]")
    scfa_fault(program-unjudged FOUND "${it_SYMBOLIZER} names no source of ${program}, so nothing was checked"
      NEEDED "the .pdb of this link beside the program" NEXT "Link the program again with its .pdb")
  endif()
  # Only the places with the instruction, which were asked for first.
  list(LENGTH joined count)
  string(REGEX MATCHALL "0x[0-9a-f]+\n[^\n]*\n[^\n]*\n" places "${places}")
  list(SUBLIST places 0 ${count} places)
  list(JOIN places "" places)
  file(READ "${it_SIMULATION}" objects)
  string(REPLACE "\\" "/" objects "${objects}")
  _scfa_wrong_places(wrong "${places}" "${objects}" "${it_ALLOWED}")
  string(REGEX REPLACE "([^\n]+)\n" "\n  \\1" wrong "${wrong}")
  if(wrong)
    scfa_fault(option-effect FOUND "A product and a minus are one instruction (fnmul) in:${wrong}"
      NEEDED "no fnmul in the simulation: the sign of a NaN would differ from a PC's" NEXT "${it_ADVICE}")
  endif()
endfunction()
