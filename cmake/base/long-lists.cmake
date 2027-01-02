# Windows starts no program whose command line has more than 32,767 characters, and execute_process then only sets its
# RESULT_VARIABLE to a text. A list that grows with the checkouts, the files or the cache goes in parts:
#
#   while(names)
#     scfa_take_part(part names)
#     execute_process(COMMAND "${CMAKE_COMMAND}" -E cat ${part} ...)
#   endwhile()
#
# https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-createprocessw
# tests/launch/ScriptRules.cpp fails when such a list goes to a program whole.

# Engine addition: https://github.com/Draiget/scfa-re/issues/610
include_guard(GLOBAL)

# Sets <out> to what a part may take. The rest of the line is for the program and its other arguments.
function(_scfa_part_length out)
  set(${out} 24000 PARENT_SCOPE)
endfunction()

# Moves the first items of the list <rest> that fit on one command line to <part>, keeping groups of <width> together.
function(scfa_take_part _part _rest) # its own names begin with _, or they would hide the caller's list
  set(_width 1)
  if(ARGC EQUAL 3)
    set(_width "${ARGV2}")
  endif()
  _scfa_part_length(_most)
  set(_length 0)
  set(_count 0)
  foreach(_item IN LISTS ${_rest})
    string(LENGTH "${_item}" _more) # in bytes, which are never fewer than Windows's characters
    math(EXPR _length "${_length} + ${_more} + 3") # a space and two quotes
    math(EXPR _count "${_count} + 1")
    math(EXPR _in_group "${_count} % ${_width}")
    if(_in_group EQUAL 0 AND _count GREATER _width AND _length GREATER _most)
      math(EXPR _count "${_count} - ${_width}")
      break()
    endif()
  endforeach()
  list(SUBLIST ${_rest} 0 ${_count} _first)
  list(LENGTH ${_rest} _all)
  set(_others "")
  if(_count LESS _all)
    list(SUBLIST ${_rest} ${_count} -1 _others)
  endif()
  set(${_part} "${_first}" PARENT_SCOPE)
  set(${_rest} "${_others}" PARENT_SCOPE)
endfunction()

# Prints <text> to standard output (message() writes to standard error, or puts "--" before it), a long one in parts that
# end with a line. Linux also takes no single argument of more than 128 KiB.
function(scfa_print text)
  _scfa_part_length(most)
  string(LENGTH "${text}" length)
  while(length GREATER most)
    string(SUBSTRING "${text}" 0 ${most} part)
    string(FIND "${part}" "\n" end REVERSE)
    if(end EQUAL -1)
      break() # one line, which has no better place to cut
    endif()
    string(SUBSTRING "${part}" 0 ${end} part)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${part}" RESULT_VARIABLE status)
    if(NOT status EQUAL 0)
      message("${part}")
    endif()
    math(EXPR end "${end} + 1")
    string(SUBSTRING "${text}" ${end} -1 text)
    string(LENGTH "${text}" length)
  endwhile()
  execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${text}" RESULT_VARIABLE status)
  if(NOT status EQUAL 0) # one line that is too long for a program
    message("${text}")
  endif()
endfunction()
