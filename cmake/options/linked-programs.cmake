include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Reads the Ninja link record for every program registered by the game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

function(scfa_recorded_program_link_commands out build program_names configuration)
  if(program_names STREQUAL "")
    scfa_fault(option-effect FOUND "no game program declared its link settings"
      NEEDED "the executable and shared-library targets" NEXT "Register each game program at its declaration")
  endif()
  # Both LINK_FLAGS and LINK_LIBRARIES can carry options. An archive ends the previous program's record too.
  set(rule "(C|CXX|ASM|OBJC|OBJCXX)_(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY|STATIC_LIBRARY)_LINKER__")
  file(STRINGS "${build}/build.ninja" lines ENCODING UTF-8 REGEX "^(build [^:]+: ${rule}|  LINK_(FLAGS|LIBRARIES) = )")
  string(REPLACE "|" ";" missing "${program_names}")
  set(links "")
  set(program "")
  set(words "")
  foreach(line IN LISTS lines ITEMS "build : ")
    if(program AND line MATCHES "^build ")
      list(APPEND links "${program}${words} ")
      set(words "")
    endif()
    if(line MATCHES "^build [^:]+: ${rule}(${program_names})_${configuration}( |$)")
      set(program "${CMAKE_MATCH_3}")
      list(REMOVE_ITEM missing "${program}")
    elseif(line MATCHES "^build ")
      set(program "")
    elseif(program)
      string(APPEND words " ${line}")
    endif()
  endforeach()
  if(missing)
    scfa_fault(option-effect FOUND "missing link commands in ${build}/build.ninja for ${missing}"
      NEEDED "one recorded link command for every declared game program" NEXT "Correct the program declaration or the link reader")
  endif()
  set(${out} "${links}" PARENT_SCOPE)
endfunction()
