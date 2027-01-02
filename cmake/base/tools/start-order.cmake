include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads the order of static initializers from a linked program or a linker map.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

# Sets <out> to the files (Name.cpp) whose static initializers <program> runs, in that order. The linker's <map> names
# them. That of Apple's linker does not, so there Apple's own tool reads the program. An object that the linker made of
# several files has the name of the program instead.
function(scfa_start_order out program map)
  set(names "")
  if(CMAKE_HOST_APPLE AND NOT map AND "EARLY" IN_LIST ARGN)
    message(VERBOSE "${program}: the files of the early initializers have no names here")
  elseif(CMAKE_HOST_APPLE AND NOT map)
    # For a library dyld_info also names them. For a program it gives their places alone, and nm has the names there. The
    # places count from the start of the file, which nm puts at 0x100000000 for a program and at 0 for a library.
    scfa_ask(symbols WHY "the names of the initializers" ENDS 0 COMMAND xcrun nm "${program}" ERROR_VARIABLE _)
    string(REGEX MATCHALL "[0-9a-f]+ t __GLOBAL__sub_I_[^\n]+" symbols "${symbols}")
    foreach(symbol IN LISTS symbols)
      if(symbol MATCHES "([0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]) t __GLOBAL__sub_I_(.+)$")
        string(TOUPPER "${CMAKE_MATCH_1}" place)
        set("named_${place}" "${CMAKE_MATCH_2}")
      endif()
    endforeach()
    scfa_ask(said WHY "the places of the initializers, in their order" ENDS 0
      COMMAND xcrun dyld_info -inits "${program}")
    string(REGEX MATCHALL "0x[0-9A-F]+" places "${said}")
    set(names "")
    foreach(place IN LISTS places)
      string(REGEX REPLACE "^0x" "" place "${place}")
      if(DEFINED "named_${place}")
        list(APPEND names "${named_${place}}")
      endif()
    endforeach()
    list(TRANSFORM names REPLACE "[.]llvm[.][0-9]+$" "")
  else()
    # The map of a program for Windows says only how its list lies. That it runs in this order:
    # src/platform/windows/start/InitializersInLinkOrder.c.
    set(section "init_array|ctors")
    if("EARLY" IN_LIST ARGN)
      set(section "init_array[.]0*101|CRT[$]XCL") # Clang writes the 101 as it is, GCC with zeros before it
    endif()
    set(pattern "[.]o(bj)?:\\([.](${section})\\)")
    if(DEFINED elf_map_rows)
      set(names "${elf_map_rows}")
      list(FILTER names INCLUDE REGEX "${pattern}")
    else()
      file(STRINGS "${map}" names REGEX "${pattern}")
    endif()
    list(TRANSFORM names REPLACE "[.]o(bj)?:\\([^()]*\\)$" "")
    list(TRANSFORM names REPLACE "^.*[/\\\\ ]" "")
    list(TRANSFORM names REPLACE "^.*[.]lto[.]" "")
  endif()
  set(${out} "${names}" PARENT_SCOPE)
endfunction()

