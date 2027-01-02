include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether the functions of a finished Windows program check their stack. The program itself does not say it: its names lie
# in the PDB, and the security cookie of its load configuration is Microsoft's, which a GNU canary leaves zero. The
# linker's map says it in every form of the build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

function(_scfa_no_stack_canary found needed next)
  scfa_fault(option-effect FOUND "${IMAGE}: ${found}" NEEDED "${needed}" NEXT "${next}")
endfunction()

# Stops when <lines>, the sections of a map, are not those of the image whose <headers> llvm-readobj has printed. A map that
# an earlier link has left would prove what is no longer so.
function(_scfa_look_whether_map_is_of_image lines headers)
  set(of_map "")
  foreach(line IN LISTS lines)
    if(line MATCHES "^([0-9a-f]+) ([0-9a-f]+) +[0-9]+ [^ ]")
      math(EXPR size "0x${CMAKE_MATCH_2}")
      math(EXPR place "0x${CMAKE_MATCH_1}")
      list(APPEND of_map "${place}+${size}")
    endif()
  endforeach()
  set(of_image "")
  string(REGEX MATCHALL "VirtualSize: 0x[0-9A-Fa-f]+\n +VirtualAddress: 0x[0-9A-Fa-f]+" sections "${headers}")
  foreach(section IN LISTS sections)
    string(REGEX MATCH "(0x[0-9A-Fa-f]+)\n +VirtualAddress: (0x[0-9A-Fa-f]+)" numbers "${section}")
    math(EXPR size "${CMAKE_MATCH_1}")
    math(EXPR place "${CMAKE_MATCH_2}")
    list(APPEND of_image "${place}+${size}")
  endforeach()
  if(of_image STREQUAL "" OR NOT of_map STREQUAL of_image)
    _scfa_no_stack_canary("its linker map ${MAP} is of another image" "the map that this link has written"
      "Restore the link-map setting of the shipped program declaration and relink")
  endif()
endfunction()

# Stops when no function of IMAGE's own files checks its stack. <headers> is what llvm-readobj says of the image, MAP what the
# linker says of it, and LIBRARY the folder of the pinned C++ library.
#
# GUARDED(security): the reference to the guard has to come from the program, not from the library alone.
#   Why: the library is compiled by a recipe of its own. With a canary there the runtime's guard stands in every program,
#     also in one whose own files were compiled without the option.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/FinishedWindowsImageTests.cpp
#   To change it: another linker needs its own way to be asked. lld names the first file that refers to the guard, and it
#     takes the program's files before the libraries. Without ThinLTO it names a file of a library without its folder.
function(scfa_check_windows_stack_canary headers)
  if(NOT EXISTS "${MAP}")
    _scfa_no_stack_canary("the linker wrote no map at ${MAP}" "the linker's map of each shipped program"
      "Restore the link-map setting of the shipped program declaration and relink")
  endif()
  file(STRINGS "${MAP}" lines REGEX "^[0-9a-f]+ [0-9a-f]+ +[0-9]+ [^ ]|stack_chk_(guard|fail)")
  _scfa_look_whether_map_is_of_image("${lines}" "${headers}")

  foreach(symbol IN ITEMS guard fail)
    set(places ${lines})
    list(FILTER places INCLUDE REGEX " ___?stack_chk_${symbol}$")
    if(NOT places)
      _scfa_no_stack_canary("missing linked GNU stack protector ${symbol}" "functions that check their stack, and the MinGW runtime for them"
        "Restore the windows-stack-canary setting and relink")
    endif()
  endforeach()
  set(references ${lines})
  list(FILTER references INCLUDE REGEX ":[(][.]rdata[$][.]refptr[.]___?stack_chk_guard[)]$")
  if(NOT references)
    _scfa_no_stack_canary("nothing refers to its GNU stack protector guard" "functions that check their stack"
      "Restore the windows-stack-canary setting and relink")
  endif()
  list(GET references 0 reference)
  string(REPLACE "\\" "/" reference "${reference}") # a folder as Windows writes it
  string(FIND "${reference}" " ${LIBRARY}/" in_library)
  if(NOT in_library EQUAL -1)
    _scfa_no_stack_canary("only the C++ library has a GNU stack protector" "it in the program's own files too"
      "Restore the windows-stack-canary setting for the program's files and relink")
  endif()
  # The map names the handler once where it is defined, and once for each file that calls it.
  list(LENGTH places files)
  math(EXPR files "${files} - 1")
  message(STATUS "${IMAGE}: files whose functions check their stack: ${files}")
endfunction()
