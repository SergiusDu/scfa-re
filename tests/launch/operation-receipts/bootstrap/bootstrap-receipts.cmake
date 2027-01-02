include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The steps of a first checkout, before any program of the project is there: a small program of its own starts each step
# and writes down how far it came. The receipt of a step that failed or was ended passes for no other than what it is.
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md

include("${CMAKE_CURRENT_LIST_DIR}/../trial-steps.cmake")

function(_trial_archive_text description program)
  set(${description} "cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(ArchiveProgram C)\nadd_executable(archive-program start.c)\n" PARENT_SCOPE)
  set(${program} "int main(void) { return 0; }\n" PARENT_SCOPE)
endfunction()

# Makes the program of the receipts and the archive that the first step fetches.
function(_trial_make_bootstrap seed archive)
  trial_exec("${SCRATCH}" 0 "${FLATC}" --cpp --scoped-enums -o "${SCRATCH}"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/receipt-format.fbs")
  trial_exec("${SCRATCH}" 0 "${CMAKE_COMMAND}" -E env "TMPDIR=${SCRATCH}/tmp"
    "${CLANG}" --driver-mode=g++ -std=c++17 -Wall -Wextra -Werror
    -I "${FLATBUFFERS_INCLUDE}" -I "${SCRATCH}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/bootstrap-seed.cpp" -o "${seed}")
  set(source "${SCRATCH}/archive-source")
  file(MAKE_DIRECTORY "${source}")
  _trial_archive_text(description program)
  scfa_write("${source}/CMakeLists.txt" CONTENT "${description}" WHY "the archive holds a project that can be built")
  scfa_write("${source}/start.c" CONTENT "${program}" WHY "the archive holds a project that can be built")
  trial_exec("${source}" 0 "${CMAKE_COMMAND}" -E tar cf "${archive}" --format=gnutar CMakeLists.txt start.c)
endfunction()

function(_trial_unpacked_is_whole work)
  _trial_archive_text(description program)
  file(READ "${work}/source/CMakeLists.txt" unpacked_description LIMIT 256)
  file(READ "${work}/source/start.c" unpacked_program LIMIT 64)
  if(NOT unpacked_description STREQUAL description OR NOT unpacked_program STREQUAL program)
    trial_refuse("another project in ${work}/source" "the one of the archive")
  endif()
endfunction()

# Does the steps of <case> and sets <confirmed> to how many ended well, <end> to the end of the last one.
function(_trial_do_steps confirmed end case work seed attempt archive)
  cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../..") # a script starts in the checkout
  set(receipt "${work}/receipt.scbr")
  file(SHA256 "${archive}" digest)
  set(step "${CMAKE_COMMAND}" "-DARCHIVE=${archive}" "-DWORK=${work}" "-DEDGE_COMMAND=${SCRATCH}/edge-command"
    "-DCLANG=${CLANG}" "-DNINJA=${NINJA}")
  set(script -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/bootstrap-step.cmake")
  set(stage "${seed}" stage "${receipt}" "${attempt}")

  if(case STREQUAL "fetch-failed")
    string(REPEAT 0 64 wrong_digest)
    trial_exec("${root}" 1 ${stage} 0 ${step} -DSTEP=fetch "-DDIGEST=${wrong_digest}" ${script})
    set(${confirmed} 0 PARENT_SCOPE)
    set(${end} 1 PARENT_SCOPE)
    return()
  endif()
  trial_exec("${root}" 0 ${stage} 0 ${step} -DSTEP=fetch "-DDIGEST=${digest}" ${script})
  file(SHA256 "${work}/source.tar" fetched)
  if(NOT fetched STREQUAL digest)
    trial_refuse("another archive in ${work}" "the one that was fetched")
  endif()

  if(case STREQUAL "interrupted")
    trial_exec("${root}" 1 ${stage} 1 ${step} -DSTEP=unpack -DINTERRUPT=ON ${script})
    if(NOT EXISTS "${work}/source/start.c" OR EXISTS "${work}/build")
      trial_refuse("no half-done work in ${work}" "the unpacked project without a build")
    endif()
    set(${confirmed} 1 PARENT_SCOPE)
    set(${end} -15 PARENT_SCOPE)
    return()
  endif()
  trial_exec("${root}" 0 ${stage} 1 ${step} -DSTEP=unpack ${script})
  _trial_unpacked_is_whole("${work}")

  if(case STREQUAL "compile-failed")
    scfa_write("${work}/source/start.c" CONTENT "#error The trial wants a source that does not compile\n"
      WHY "the build step has to fail")
    trial_exec("${root}" 1 ${stage} 2 ${step} -DSTEP=build ${script})
    set(${confirmed} 2 PARENT_SCOPE)
    set(${end} 1 PARENT_SCOPE)
    return()
  endif()
  trial_exec("${root}" 0 ${stage} 2 ${step} -DSTEP=build ${script})
  trial_exec("${work}" 0 "${work}/build/archive-program")
  trial_exec("${work}" 0 "${seed}" finish "${receipt}" "${attempt}" 3 0)
  set(${confirmed} 3 PARENT_SCOPE)
  set(${end} 0 PARENT_SCOPE)
endfunction()

# The receipt says what was done, and is refused for another attempt, another count, when cut, and when it is not there.
function(_trial_judge_receipt work seed attempt confirmed end)
  set(receipt "${work}/receipt.scbr")
  trial_exec("${work}" 0 "${seed}" verify "${receipt}" "${attempt}" "${confirmed}" "${end}")
  trial_exec("${work}" 1 "${seed}" verify "${receipt}" different-attempt "${confirmed}" "${end}")
  math(EXPR another "(${confirmed} + 1) % 4")
  trial_exec("${work}" 1 "${seed}" verify "${receipt}" "${attempt}" "${another}" "${end}")
  trial_exec("${work}" 1 "${seed}" finish "${receipt}" "${attempt}" "${confirmed}" "${end}")
  file(COPY_FILE "${receipt}" "${work}/truncated.scbr")
  trial_exec("${work}" 0 "${SCRATCH}/edge-command" truncate "${work}/truncated.scbr")
  trial_exec("${work}" 1 "${seed}" verify "${work}/truncated.scbr" "${attempt}" "${confirmed}" "${end}")
  trial_exec("${work}" 1 "${seed}" verify "${work}/absent.scbr" "${attempt}" "${confirmed}" "${end}")
endfunction()

function(trial_bootstrap_receipts)
  set(seed "${SCRATCH}/bootstrap-seed")
  set(archive "${SCRATCH}/bootstrap-source.tar")
  _trial_make_bootstrap("${seed}" "${archive}")
  foreach(case IN ITEMS fetch-failed compile-failed interrupted good)
    set(work "${SCRATCH}/bootstrap-${case}")
    file(MAKE_DIRECTORY "${work}")
    string(RANDOM LENGTH 32 ALPHABET 0123456789abcdef attempt)
    trial_exec("${work}" 0 "${seed}" begin "${work}/receipt.scbr" "${attempt}")
    trial_exec("${work}" 1 "${seed}" verify "${work}/receipt.scbr" "${attempt}" 0 0)
    _trial_do_steps(confirmed end "${case}" "${work}" "${seed}" "${attempt}" "${archive}")
    _trial_judge_receipt("${work}" "${seed}" "${attempt}" "${confirmed}" "${end}")
    message(STATUS "Bootstrap ${case}: confirmed=${confirmed}/3, child-exit=${end}")
  endforeach()
endfunction()
