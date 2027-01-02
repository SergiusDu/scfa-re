# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Verifies the properties that the final PE image and the linker's map of it prove:
#
#   cmake -DIMAGE=<program> -DMAP=<the linker's map of it> -DARCH=<x64 or x86> -DADDRESS_SPACE=<full, heap or none>
#     -DRELEASED=<ON for what people get> -DMANIFEST=<source of the manifest> -DREADER=<llvm-readobj>
#     -DPDB_READER=<llvm-pdbutil> -DLIBRARY=<folder of the pinned C++ library> -DSTACK_RESERVE=<bytes> -DHEAP_RESERVE=<bytes>
#     -P cmake/programs/properties/check-windows-image.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-resource.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-stack-canary.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-pdb-identity.cmake")

function(_scfa_require_pe_field pattern property)
  if(NOT image_headers MATCHES "${pattern}")
    scfa_fault(option-effect FOUND "${IMAGE}: missing or invalid ${property}"
      NEEDED "the ${property} in the finished PE image" NEXT "Restore the Windows image settings and relink")
  endif()
endfunction()

scfa_ask(image_headers WHY "the executable owns its PE headers, debug directory, sections and load configuration" ENDS 0
  COMMAND "${READER}" --file-headers --sections --coff-load-config --coff-debug-directory "${IMAGE}")
_scfa_require_pe_field("IMAGE_FILE_EXECUTABLE_IMAGE " "executable image flag")
_scfa_require_pe_field("IMAGE_DLL_CHARACTERISTICS_DYNAMIC_BASE " "ASLR flag")
_scfa_require_pe_field("IMAGE_DLL_CHARACTERISTICS_NX_COMPAT " "NX compatibility flag")
_scfa_require_pe_field("IMAGE_DLL_CHARACTERISTICS_TERMINAL_SERVER_AWARE " "Terminal Server awareness flag")
_scfa_require_pe_field("BaseRelocationTableSize: 0x[1-9A-Fa-f]" "base relocations")

if(ARCH STREQUAL "x64")
  _scfa_require_pe_field("Machine: IMAGE_FILE_MACHINE_AMD64 " "x64 machine type")
  _scfa_require_pe_field("IMAGE_DLL_CHARACTERISTICS_EX_CET_COMPAT " "CET shadow-stack compatibility flag")
  _scfa_require_pe_field("ExceptionTableRVA: 0x[1-9A-Fa-f][0-9A-Fa-f]*\n +ExceptionTableSize: 0x[1-9A-Fa-f]" "x64 unwind directory")
elseif(ARCH STREQUAL "x86")
  _scfa_require_pe_field("Machine: IMAGE_FILE_MACHINE_I386 " "x86 machine type")
  if(image_headers MATCHES "IMAGE_DLL_CHARACTERISTICS_NO_SEH ")
    scfa_fault(option-effect FOUND "${IMAGE}: NO_SEH prevents Windows from calling in-image x86 exception handlers"
      NEEDED "the x86 exception handlers to be callable" NEXT "Remove NO_SEH and relink")
  endif()
else()
  scfa_fault(option-effect FOUND "${IMAGE}: unknown Windows image architecture ${ARCH}"
    NEEDED "x64 or x86" NEXT "Use a Windows release preset for the intended architecture")
endif()
_scfa_require_pe_field("SizeOfStackReserve: ${STACK_RESERVE}\n" "stack reserve")
_scfa_require_pe_field("SizeOfHeapReserve: ${HEAP_RESERVE}\n" "heap reserve")
if(ADDRESS_SPACE STREQUAL "none")
  if(image_headers MATCHES "IMAGE_FILE_LARGE_ADDRESS_AWARE ")
    scfa_fault(option-effect FOUND "${IMAGE}: large-address support must be clear in none mode"
      NEEDED "the requested PE address-space flags" NEXT "Restore the address-space settings and relink")
  endif()
elseif(ADDRESS_SPACE MATCHES "^(full|heap)$")
  _scfa_require_pe_field("IMAGE_FILE_LARGE_ADDRESS_AWARE " "large-address support")
else()
  scfa_fault(option-effect FOUND "${IMAGE}: unknown address-space mode ${ADDRESS_SPACE}"
    NEEDED "none, heap or full" NEXT "Choose a supported Windows address-space mode")
endif()
if(ARCH STREQUAL "x64")
  if(ADDRESS_SPACE STREQUAL "full")
    _scfa_require_pe_field("IMAGE_DLL_CHARACTERISTICS_HIGH_ENTROPY_VA " "high-entropy ASLR flag")
  elseif(image_headers MATCHES "IMAGE_DLL_CHARACTERISTICS_HIGH_ENTROPY_VA ")
    scfa_fault(option-effect FOUND "${IMAGE}: high-entropy ASLR flag must be clear in ${ADDRESS_SPACE} mode"
      NEEDED "the requested PE address-space flags" NEXT "Restore the address-space settings and relink")
  endif()
endif()
if(ADDRESS_SPACE STREQUAL "heap")
  _scfa_require_pe_field("ImageBase: 0x10000000\n" "low image base in heap mode")
endif()

if(RELEASED)
  if(image_headers MATCHES "\n    Name: [.]debug[_.$]")
    scfa_fault(option-effect FOUND "${IMAGE}: release contains embedded DWARF" NEEDED "external debug information"
      NEXT "Restore the windows-external-debug setting and relink")
  endif()
  if(NOT image_headers MATCHES "\n  SymbolCount: 0\n")
    scfa_fault(option-effect FOUND "${IMAGE}: release contains a table of names" NEEDED "the names in the PDB alone"
      NEXT "Restore the windows-external-debug setting and relink")
  endif()
  _scfa_require_pe_field("PDBSignature: 0x53445352" "CodeView PDB record")
  _scfa_require_pe_field("PDBFileName: [^\r\n]+[.]pdb" "PDB file name")
  scfa_check_windows_pdb_identity("${IMAGE}" "${image_headers}" "${PDB_READER}")
endif()

_scfa_require_pe_field("ResourceTableRVA: (0x[1-9A-Fa-f][0-9A-Fa-f]*)\n +ResourceTableSize: (0x[1-9A-Fa-f][0-9A-Fa-f]*)"
  "process manifest resource directory")
string(REGEX MATCH "ResourceTableRVA: (0x[0-9A-Fa-f]+)\n +ResourceTableSize: (0x[0-9A-Fa-f]+)"
  resource "${image_headers}")
set(resource_rva "${CMAKE_MATCH_1}")
set(resource_size "${CMAKE_MATCH_2}")
string(REGEX MATCH "Name: [.]rsrc [^\n]*\n +VirtualSize: 0x[0-9A-Fa-f]+\n +VirtualAddress: (0x[0-9A-Fa-f]+)\n +RawDataSize: ([0-9]+)\n +PointerToRawData: (0x[0-9A-Fa-f]+)"
  resource_section "${image_headers}")
if(NOT resource_section)
  scfa_fault(option-effect FOUND "${IMAGE}: missing PE resource section" NEEDED "a process manifest in the PE resources"
    NEXT "Restore the resource source in the shipped program declaration and relink")
endif()
math(EXPR directory_in_section "${resource_rva} - ${CMAKE_MATCH_1}")
math(EXPR directory_end "${directory_in_section} + ${resource_size}")
if(directory_in_section LESS 0 OR directory_end GREATER CMAKE_MATCH_2)
  scfa_fault(option-effect FOUND "${IMAGE}: PE resource directory falls outside its section" NEEDED "a valid PE resource section"
    NEXT "Correct the link and relink")
endif()
math(EXPR resource_offset "${CMAKE_MATCH_3} + ${directory_in_section}")
file(READ "${MANIFEST}" manifest_xml)
if(NOT manifest_xml MATCHES "<requestedExecutionLevel[ \t\r\n]+level=\"asInvoker\"[ \t\r\n]+uiAccess=\"false\"")
  scfa_fault(option-effect FOUND "${MANIFEST}: the manifest execution level changed" NEEDED "asInvoker and uiAccess=false"
    NEXT "Restore the manifest execution level")
endif()
scfa_check_pe_manifest("${MANIFEST}" "${resource_rva}" "${resource_size}" "${resource_offset}")

scfa_check_windows_stack_canary("${image_headers}")
