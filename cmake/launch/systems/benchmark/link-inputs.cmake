include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Selects the linker report options used to prove the game benchmark's build inputs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#machine-read-evidence
include("${CMAKE_CURRENT_LIST_DIR}/../../../base/run/environment.cmake")

function(scfa_benchmark_link_stdin out)
  if(CMAKE_HOST_WIN32)
    set(${out} NUL PARENT_SCOPE)
  else()
    set(${out} /dev/null PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to the program that seals the linker's list for <target_format>, "" where the linker writes a sealed one itself.
function(scfa_benchmark_link_record_writer out target_format)
  set(writer "")
  if(target_format STREQUAL "windows")
    scfa_environment(writer SCFA_LINK_READ_RECORD_WRITER)
    if(writer STREQUAL "")
      scfa_fault(benchmark-builds FOUND "no host link record writer"
        NEEDED "the benchmark reporter that seals Windows linker inputs" NEXT "Start the link through the build study")
    endif()
  endif()
  set(${out} "${writer}" PARENT_SCOPE)
endfunction()

function(scfa_benchmark_link_inventory out_file out_format out_options target_format native_coff product)
  set(format "")
  string(REPLACE ";" "\\;" product_argument "${product}")
  if(target_format STREQUAL "macho")
    set(report "${product}.scfa-macho-inputs")
    set(options "-Xlinker" "-dependency_info" "-Xlinker" "${product_argument}.scfa-macho-inputs")
  elseif(target_format STREQUAL "windows" AND native_coff)
    set(format coff)
    set(report "${product}.scfa-coff-inputs")
    set(options "/linkreprofullpathrsp:${product_argument}.scfa-coff-inputs")
  elseif(target_format STREQUAL "windows")
    set(format mingw)
    set(report "${product}.scfa-mingw-inputs")
    set(options "-Xlinker" "--verbose")
  else()
    scfa_fault(benchmark-builds FOUND "no linker input-list adapter for ${target_format}"
      NEEDED "a tool-written input list" NEXT "Use a supported linker mode")
  endif()
  set(${out_file} "${report}" PARENT_SCOPE)
  set(${out_format} "${format}" PARENT_SCOPE)
  set(${out_options} "${options}" PARENT_SCOPE)
endfunction()
