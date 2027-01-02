include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Reads the CodeView and PDB identities used by Windows crash reports.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

function(_scfa_pdb_identity_fault file problem)
  scfa_fault(option-effect FOUND "${file}: ${problem}" NEEDED "the PDB GUID and age of the linked image"
    NEXT "Relink the program and keep the executable and its PDB together")
endfunction()

# The pinned LLVM's COFF reader and PDB summary supply exactly one value for each identity field.
function(_scfa_pdb_identity_field out file report field pattern)
  string(REGEX MATCHALL "\n +${field}:[ \t]+[^\r\n]+" matches "${report}")
  list(LENGTH matches count)
  if(NOT count EQUAL 1 OR NOT matches MATCHES ":[ \t]+(${pattern})$")
    _scfa_pdb_identity_fault("${file}" "missing, repeated or unrecognized ${field}")
  endif()
  string(TOUPPER "${CMAKE_MATCH_1}" value)
  set(${out} "${value}" PARENT_SCOPE)
endfunction()

function(scfa_check_windows_pdb_identity image image_headers pdb_reader)
  cmake_path(REMOVE_EXTENSION image LAST_ONLY OUTPUT_VARIABLE pdb)
  string(APPEND pdb ".pdb")
  if(NOT EXISTS "${pdb}")
    _scfa_pdb_identity_fault("${image}" "missing ${pdb}")
  endif()

  scfa_ask(pdb_summary WHY "Read the GUID and age from the program's crash symbols" ENDS 0
    COMMAND "${pdb_reader}" dump --summary "${pdb}")

  string(REPEAT "[0-9A-Fa-f]" 4 group)
  set(guid "{${group}${group}-${group}-${group}-${group}-${group}${group}${group}}")
  _scfa_pdb_identity_field(signature "${image}" "${image_headers}" PDBSignature "0x53445352")
  _scfa_pdb_identity_field(image_guid "${image}" "${image_headers}" PDBGUID "${guid}")
  _scfa_pdb_identity_field(image_age "${image}" "${image_headers}" PDBAge "[0-9]+")
  _scfa_pdb_identity_field(pdb_guid "${pdb}" "${pdb_summary}" GUID "${guid}")
  _scfa_pdb_identity_field(pdb_age "${pdb}" "${pdb_summary}" Age "[0-9]+")
  if(NOT image_guid STREQUAL pdb_guid OR NOT image_age STREQUAL pdb_age)
    _scfa_pdb_identity_fault("${image}" "PDB GUID or age differs from ${pdb}")
  endif()
endfunction()
