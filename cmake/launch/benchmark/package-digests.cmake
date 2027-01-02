include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Binds benchmark measurement to the admitted sheet and the executables produced by the two builds.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#benchmark-guarantees
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

function(scfa_benchmark_package_identity out sheet manifest_baseline manifest_candidate frozen baseline candidate option)
  string(SHA256 identity "${sheet}${manifest_baseline}\n${manifest_candidate}\n${frozen}\n${baseline}\n${candidate}\n${option}\n")
  set(${out} "${identity}" PARENT_SCOPE)
endfunction()

function(_scfa_benchmark_package_digest out builds side fact)
  string(REGEX MATCHALL "(^|\n)BUILD[|]${side}[|]${fact}[|][^\n]*" rows "${builds}")
  if(rows MATCHES "^\n?BUILD[|]${side}[|]${fact}[|]([0-9a-f]+)\r?$")
    set(digest "${CMAKE_MATCH_1}")
    string(LENGTH "${digest}" digits)
    if(digits EQUAL 64)
      set(${out} "${digest}" PARENT_SCOPE)
      return()
    endif()
  endif()
  scfa_fault(benchmark-builds FOUND "the package lacks a single valid ${fact} digest for ${side}"
    NEEDED "the SHA-256 digest recorded by the build step so a missing or ambiguous row cannot admit a measurement"
    NEXT "Prepare both builds again with scfa benchmark --build-only and measure the complete package")
endfunction()

function(scfa_admit_benchmark_package folder builds baseline_digest candidate_digest)
  set(sheet_file "${folder}/sheet.txt")
  if(NOT EXISTS "${sheet_file}" OR IS_DIRECTORY "${sheet_file}")
    scfa_fault(benchmark-builds FOUND "the package has no sheet at ${sheet_file}"
      NEEDED "the sheet that admitted the comparison before either executable is measured"
      NEXT "Prepare both builds again with scfa benchmark --build-only")
  endif()
  file(SHA256 "${sheet_file}" observed)
  foreach(side IN ITEMS baseline candidate)
    _scfa_benchmark_package_digest(expected "${builds}" "${side}" sheet)
    if(NOT observed STREQUAL expected)
      scfa_fault(benchmark-builds FOUND "the package sheet differs from the one recorded for ${side}: ${sheet_file}"
        NEEDED "the admitted sheet, byte for byte, so measurements answer its question"
        NEXT "Prepare both builds again with scfa benchmark --build-only")
    endif()
    _scfa_benchmark_package_digest(digest "${builds}" "${side}" program)
    set(${${side}_digest} "${digest}" PARENT_SCOPE)
  endforeach()
endfunction()

function(scfa_verify_benchmark_executable program expected)
  if(NOT EXISTS "${program}" OR IS_DIRECTORY "${program}" OR IS_SYMLINK "${program}")
    scfa_fault(benchmark-builds FOUND "the package does not contain a regular executable at ${program}"
      NEEDED "the executable recorded by the build step before dispatch"
      NEXT "Restore the original package or prepare both builds again")
  endif()
  file(SHA256 "${program}" observed)
  if(NOT observed STREQUAL expected)
    scfa_fault(benchmark-builds FOUND "the executable differs from its build digest: ${program}"
      NEEDED "the original executable so the observation belongs to the build named in the sheet"
      NEXT "Restore the original package or prepare both builds again")
  endif()
  file(CHMOD "${program}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endfunction()
