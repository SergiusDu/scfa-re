# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# A program with a sanitizer starts with the build's own compiler and names a planted fault: the libraries of the sanitizers
# are fetched with LLVM (cmake/cache/bring-tools.cmake, https://github.com/Draiget/scfa-re/issues/1220). ctest runs it as
# `sanitizers_start` on macOS:
#
#   cmake -DCOMPILER=<clang> -DSDK=<the macOS SDK> -DWORK=<a folder of its own> -P tests/launch/sanitizers-start.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

# Builds and starts it. <out> gets "the exit code;what it said", or nothing when it is not built.
function(run out name option)
  set(${out} "" PARENT_SCOPE)
  scfa_write("${WORK}/${name}.c" CONTENT "${ARGN}" WHY "the small program that the sanitizer has to name")
  set(program "${WORK}/${name}")
  set(objects "")
  if(option STREQUAL "-fsanitize=address") # with what the test programs pass over
    set(objects "${WORK}/known.o")
    scfa_run(WHY "compile the known-faults object with the sanitizer that passes over it"
      COMMAND "${COMPILER}" --no-default-config -isysroot "${SDK}" -std=c++23 ${option} -c
      "${CMAKE_CURRENT_LIST_DIR}/../memory/KnownFaultsOfMacOs.cpp" -o "${objects}")
  endif()
  scfa_ask(said WHY "whether the small program compiles with the sanitizer"
    EACH_END_BECAUSE "a program that does not compile is told below with what the compiler said"
    COMMAND "${COMPILER}" --no-default-config -isysroot "${SDK}" -g -O0 -pthread ${option} "${program}.c"
    ${objects} -o "${program}" ERROR_VARIABLE compile_error)
  set(status "${said_END}")
  set(said "${said}${compile_error}")
  if(NOT status EQUAL 0)
    scfa_fault(test-inputs FOUND "${name} is not built with ${option}:\n${said}"
      NEEDED "the small program built with the sanitizer"
      NEXT "Cure what the compiler says, in the program of this case")
  endif()
  scfa_ask(said WHY "whether the sanitizer names the planted fault of the small program"
    EACH_END_BECAUSE "expect and expect_silence look at the status and at what was said"
    COMMAND "${program}" ERROR_VARIABLE run_error TIMEOUT 60)
  set(status "${said_END}")
  set(said "${said}${run_error}")
  string(REPLACE ";" "," said "${said}")
  set(${out} "${status};${said}" PARENT_SCOPE)
endfunction()

function(expect name option says)
  run(result "${name}" "${option}" "${ARGN}")
  if(NOT result)
    return()
  endif()
  list(POP_FRONT result status)
  set(said "${result}")
  if(status EQUAL 0 OR NOT said MATCHES "${says}")
    scfa_fault(test-inputs FOUND "${name} does not name the planted fault (${says}). It ended with ${status} and said:\n${said}"
      NEEDED "the sanitizer naming the planted fault"
      NEXT "Look at what the sanitizer said, and at the program of this case")
  endif()
endfunction()

function(expect_silence name option)
  run(result "${name}" "${option}" "${ARGN}")
  if(NOT result)
    return()
  endif()
  list(POP_FRONT result status)
  if(NOT status EQUAL 0)
    scfa_fault(test-inputs FOUND "${name} is not passed over. It ended with ${status} and said:\n${result}"
      NEEDED "the program ending well under the sanitizer"
      NEXT "Look at what the sanitizer said, and at the one function that is known for it")
  endif()
endfunction()

expect(memory -fsanitize=address "AddressSanitizer: heap-use-after-free" [[
#include <stdlib.h>
int main(void) {
  volatile int* place = malloc(sizeof(int));
  free((void*)place);
  return *place;
}
]])
expect(races -fsanitize=thread "ThreadSanitizer: data race" [[
#include <pthread.h>
int shared;
void* add(void* none) {
  for (int i = 0; i < 100000; ++i) ++shared;
  return none;
}
int main(void) {
  pthread_t one;
  pthread_t two;
  pthread_create(&one, 0, add, 0);
  pthread_create(&two, 0, add, 0);
  pthread_join(one, 0);
  pthread_join(two, 0);
  return 0;
}
]])

# A copy that reads past the end of its block is a fault, but in the one function of the system that is known for it
# (tests/memory/KnownFaultsOfMacOs.cpp).
set(copies_too_much [[
#include <stdlib.h>
#include <string.h>
__attribute__((noinline)) char* READER(const char* block) {
  char* copy = strndup(block, 1000);
  copy[0] = 'b';
  return copy;
}
int main(void) {
  char* block = malloc(128);
  memset(block, 'a', 128);
  return READER(block)[0] != 'b';
}
]])
string(REPLACE READER our_reader ours "${copies_too_much}")
expect(copy -fsanitize=address "AddressSanitizer: heap-buffer-overflow" "${ours}")
string(REPLACE READER pdf_lexer_scan known "${copies_too_much}")
expect_silence(known_copy -fsanitize=address "${known}")
