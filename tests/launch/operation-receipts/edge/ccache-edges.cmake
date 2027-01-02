include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What ccache keeps of a compiler that ends well and made no object, an empty one or a wrong one.
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md

include("${CMAKE_CURRENT_LIST_DIR}/../trial-steps.cmake")

function(_trial_ccache_counter out statistics case)
  string(JSON counters ERROR_VARIABLE no_wrapper GET "${statistics}" stats)
  if(no_wrapper)
    set(counters "${statistics}")
  endif()
  if(case STREQUAL "missing")
    string(JSON counter GET "${counters}" compiler_produced_no_output)
  elseif(case STREQUAL "empty")
    string(JSON counter GET "${counters}" compiler_produced_empty_output)
  else()
    string(JSON direct GET "${counters}" direct_cache_hit)
    string(JSON preprocessed GET "${counters}" preprocessed_cache_hit)
    math(EXPR counter "${direct} + ${preprocessed}")
  endif()
  set(${out} "${counter}" PARENT_SCOPE)
endfunction()

# No object and an empty one: ccache keeps neither, and starts the compiler a second time without itself.
function(_trial_object_not_kept case product starts)
  if(case STREQUAL "missing" AND EXISTS "${product}")
    trial_refuse("an object of a compiler that was told to make none" "none")
  elseif(case STREQUAL "empty")
    file(SIZE "${product}" bytes)
    if(NOT bytes EQUAL 0)
      trial_refuse("an object with ${bytes} bytes" "an empty one")
    endif()
  endif()
  if(NOT starts EQUAL 2)
    trial_refuse("${starts} starts of the compiler" "2: the first one, and one without ccache")
  endif()
endfunction()

# A right object and a wrong one: ccache keeps both, and gives the same bytes again without the compiler.
function(_trial_object_kept work product starts)
  file(SHA256 "${product}" before)
  scfa_delete("${product}" IN "${SCRATCH}" WHY "ccache has to bring it back")
  trial_exec("${work}" 0 ${ARGN})
  file(SHA256 "${product}" after)
  file(SIZE "${work}/compiler.starts" second)
  if(NOT starts EQUAL 1 OR NOT second EQUAL starts OR NOT before STREQUAL after)
    trial_refuse("${starts} and then ${second} starts, objects ${before} and ${after}"
      "one start in all and the same object")
  endif()
endfunction()

function(trial_ccache_edges)
  foreach(case IN ITEMS missing empty wrong good)
    set(work "${SCRATCH}/ccache-${case}")
    file(MAKE_DIRECTORY "${work}")
    file(COPY_FILE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/small-build/answer.c" "${work}/answer.c")
    scfa_write("${work}/compiler-prefix"
      CONTENT "#!/bin/sh\nexec \"${SCRATCH}/edge-command\" cache-compile \"$@\"\n"
      WHY "ccache starts the compiler through it, which counts the starts and plants the fault")
    file(CHMOD "${work}/compiler-prefix" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
    scfa_write("${work}/ccache.conf" CONTENT "max_size = 1M\n" WHY "the settings of this computer change nothing here")
    set(cache "${CMAKE_COMMAND}" -E env
      --unset=CCACHE_DISABLE --unset=CCACHE_RECACHE --unset=CCACHE_READONLY
      "CCACHE_CONFIGPATH=${work}/ccache.conf" "CCACHE_DIR=${work}/cache" "CCACHE_REMOTE_STORAGE="
      "CCACHE_TEMPDIR=${work}/cache-tmp" "CCACHE_PREFIX=${work}/compiler-prefix"
      "RECEIPT_TRIAL_OBJECT=${case}" "TMPDIR=${SCRATCH}/tmp" "${CCACHE}")
    set(compile ${cache} "${CLANG}" -c "${work}/answer.c" -o answer.o)
    trial_exec("${work}" 0 ${compile})
    file(SIZE "${work}/compiler.starts" starts)
    if(case MATCHES "^(missing|empty)$")
      _trial_object_not_kept("${case}" "${work}/answer.o" "${starts}")
    else()
      _trial_object_kept("${work}" "${work}/answer.o" "${starts}" ${compile})
    endif()
    scfa_ask(statistics WHY "what ccache has counted" ENDS 0
      COMMAND ${cache} --print-stats --format=json WORKING_DIRECTORY "${work}" INPUT_FILE /dev/null)
    _trial_ccache_counter(counter "${statistics}" "${case}")
    if(NOT counter EQUAL 1)
      trial_refuse("ccache counts ${counter} for ${case}" "1")
    endif()
    message(STATUS "ccache ${case}: compiler starts without a kept object=${starts}")
  endforeach()
endfunction()
