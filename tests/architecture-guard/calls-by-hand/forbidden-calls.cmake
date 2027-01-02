# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Links each library of forbidden calls and expects the linker to miss each of their functions, by its name. BUILD is
# the build of the tests, EXPECTED a row for each library: its target, and the parts whose functions it calls.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/fault.cmake")

# Sets <out> to whether the linker says in <step> that it misses the function of <part>.
function(_scfa_is_missed out step part)
  set(${out} OFF PARENT_SCOPE)
  if(step MATCHES "[^A-Za-z0-9_]${part}_is_here[^A-Za-z0-9_]")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

# As LLVM and GNU, Apple and Microsoft write it. The name of one part can be the end or the beginning of another one.
foreach(said IN ITEMS "undefined symbol: a_b_is_here()" "undefined reference to `a_b_is_here()'"
    "  \"a_b_is_here()\", referenced from:" "symbol \"void __cdecl a_b_is_here(void)\" (?a_b_is_here@@YAXXZ)")
  _scfa_is_missed(whole "${said}" a_b)
  _scfa_is_missed(ending "${said}" b)
  string(REPLACE a_b_is_here a_b_is_here_not said "${said}")
  _scfa_is_missed(beginning "${said}" a_b)
  if(NOT whole OR ending OR beginning)
    scfa_fault(test-inputs FOUND "A part is taken for another one: ${whole} ${ending} ${beginning} in ${said}"
      NEEDED "each part taken for its own name alone"
      NEXT "Match the function name with a sign that is none of a name before it and after it")
  endif()
endforeach()

file(STRINGS "${EXPECTED}" rows)
set(said "")
set(built 0)
set(linked_anyway 0)
foreach(row IN LISTS rows)
  separate_arguments(row_words UNIX_COMMAND "${row}")
  list(POP_FRONT row_words target)
  math(EXPR built "${built} + 1")
  scfa_ask(outcome WHY "whether the linker misses the functions that ${target} calls by hand"
    EACH_END_BECAUSE "an end of 0 is judged below: then this forbidden library linked all the same"
    COMMAND "${CMAKE_COMMAND}" --build "${BUILD}" --target "${target}" -- -k 0
    ERROR_VARIABLE build_error)
  string(APPEND said "\n${outcome}\n${build_error}")
  if(outcome_END EQUAL 0)
    math(EXPR linked_anyway "${linked_anyway} + 1")
  endif()
endforeach()
if(linked_anyway EQUAL built)
  scfa_fault(program-end FOUND "Every forbidden call was linked."
    NEEDED "the linker misses the function of each part that may not be called"
    NEXT "Link each forbidden library with only the parts that it may use")
endif()

# Ninja tells each step that failed as a block that begins with its file.
string(REPLACE ";" "," said "${said}")
string(REGEX REPLACE "\nFAILED: " ";" steps "\n${said}")
set(linked "")
set(missed 0)
foreach(row IN LISTS rows)
  separate_arguments(row UNIX_COMMAND "${row}")
  list(POP_FRONT row target)
  set(step "")
  foreach(each IN LISTS steps)
    if(each MATCHES "^[^\n]*[/ ](lib)?${target}\\.") # libforbidden_x.so, forbidden_x.dll
      set(step "${each}")
    endif()
  endforeach()
  foreach(part IN LISTS row)
    _scfa_is_missed(is_there "${step}" "${part}")
    if(is_there)
      math(EXPR missed "${missed} + 1")
    else()
      string(APPEND linked "\n  ${target}: ${part}")
    endif()
  endforeach()
endforeach()
if(linked)
  message("${said}")
  scfa_fault(program-end FOUND "The linker did not miss the functions of these parts:${linked}"
    NEEDED "the linker misses the function of each part that may not be called"
    NEXT "Read what the linker said above, and link each forbidden library with only the parts that it may use")
endif()
if(missed EQUAL 0)
  scfa_fault(test-inputs FOUND "No call was tried."
    NEEDED "a forbidden call of each part, tried by the linker"
    NEXT "Call a function of each other part from each part, declared by hand")
endif()
message(STATUS "The linker missed the function of each of ${missed} forbidden calls.")
