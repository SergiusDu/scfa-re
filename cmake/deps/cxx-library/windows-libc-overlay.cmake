include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Generates LLVM's overlay entrypoints from the Windows CRT ownership rows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
include("${CMAKE_CURRENT_LIST_DIR}/windows-crt-inventory.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

function(scfa_windows_libc_entrypoints out staged)
  scfa_windows_crt_inventory(inventory)
  set(entrypoints "set(TARGET_LLVMLIBC_ENTRYPOINTS\n")
  foreach(name IN LISTS inventory_LLVM_LIBC)
    string(APPEND entrypoints "  libc.src.string.${name}\n")
  endforeach()
  string(APPEND entrypoints ")\n")
  set(config "${staged}/libc/config/scfa-windows-overlay")
  scfa_write("${config}/entrypoints.txt" CONTENT "${entrypoints}"
    WHY "the pinned overlay may export only the byte operations selected by the Windows CRT inventory")
  set(${out} "${config}" PARENT_SCOPE)
endfunction()

function(scfa_check_windows_libc_overlay archive llvm processor)
  set(ending "")
  if(CMAKE_HOST_WIN32)
    set(ending .exe)
  endif()
  set(prefix "")
  set(coff_format "COFF-x86-64")
  if(processor STREQUAL "i686")
    set(prefix "_")
    set(coff_format "COFF-i386")
  endif()

  scfa_windows_crt_inventory(inventory)
  scfa_ask(symbols WHY "the overlay archive must define exactly the selected public C names" ENDS 0
    COMMAND "${llvm}/bin/llvm-nm${ending}" --format=posix --defined-only --extern-only "${archive}")
  string(REGEX MATCHALL "\n${prefix}[A-Za-z_][A-Za-z_0-9]* T " text_symbols "\n${symbols}")
  set(actual "")
  foreach(symbol IN LISTS text_symbols)
    string(REGEX REPLACE "^\n${prefix}(.+) T $" "\\1" name "${symbol}")
    if(NOT name MATCHES "^_ZN[0-9]+__llvm_libc_")
      list(APPEND actual "${name}")
    endif()
  endforeach()
  list(SORT actual)
  list(SORT inventory_LLVM_LIBC)
  if(NOT actual STREQUAL inventory_LLVM_LIBC)
    scfa_fault(option-effect FOUND "${archive}: C definitions ${actual}" NEEDED "${inventory_LLVM_LIBC}"
      NEXT "Inspect the selected entrypoints and the Windows C symbol spelling")
  endif()

  scfa_ask(sections WHY "both ordinary linking and ThinLTO must use every overlay member" ENDS 0
    COMMAND "${llvm}/bin/llvm-readobj${ending}" --sections "${archive}")
  string(REPLACE "\nFile: " ";" members "${sections}")
  foreach(member IN LISTS members)
    if(member STREQUAL "")
      continue()
    endif()
    if(NOT member MATCHES "\nFormat: ${coff_format}\n"
        OR NOT member MATCHES "\n    Name: [.]text[$]"
        OR NOT member MATCHES "\n    Name: [.]llvm[.]lto ")
      scfa_fault(option-effect FOUND "${archive}: an overlay member lacks the machine or ThinLTO section for ${processor}"
        NEEDED "both code forms in each entrypoint object" NEXT "Inspect the cxx-library-bitcode option and target triple")
    endif()
  endforeach()
endfunction()
