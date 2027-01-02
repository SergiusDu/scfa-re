# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# A server that accepts a connection and then says nothing would hold a download for good, and with it the lock of its
# entry in the shared cache, for which other checkouts wait. So each call to a server ends after a long silence. This is
# no limit on its duration: a slow one goes on for as long as anything arrives.
#
#   scfa_silence(SCFA_SILENCE)
#   file(DOWNLOAD "${url}" ... INACTIVITY_TIMEOUT ${SCFA_SILENCE} STATUS status LOG log)
#   scfa_download_error(text "${status}" "${log}")
#   scfa_passes(passes "${status}" "${log}")
#   scfa_git_passes(passes "${error}")
#   scfa_git_silence(SCFA_GIT_SILENCE)
#   execute_process(COMMAND git ${SCFA_GIT_SILENCE} fetch ...)
#
# tests/launch/ScriptRules.cpp fails when a call goes without it, and when anything else gets a limit.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Engine addition: https://github.com/Draiget/scfa-re/issues/610
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/run/run.cmake")

# Sets <out> to that silence, in seconds. Only tests/launch/programs-test.cmake has a function of its own with less.
function(scfa_silence out)
  set(${out} 300 PARENT_SCOPE)
endfunction()

# Sets <out> to the words for git: less than a byte in a second, over that time. For these calls only; nobody's
# configuration of git changes.
function(scfa_git_silence out)
  scfa_silence(seconds)
  set(${out} -c http.lowSpeedLimit=1 -c http.lowSpeedTime=${seconds} PARENT_SCOPE)
endfunction()

# Sets <out> to the last answer in the LOG of file(DOWNLOAD), such as 404, or to "": there is one for each redirect and proxy.
function(_scfa_last_answer out log)
  string(REGEX MATCHALL "\nHTTP/[0-9.]+ [0-9]+" answers "\n${log}")
  set(last "")
  if(answers)
    list(GET answers -1 last)
    string(REGEX REPLACE "^.* " "" last "${last}")
  endif()
  set(${out} "${last}" PARENT_SCOPE)
endfunction()

# Sets <out> to what went wrong, from the STATUS and the LOG of file(DOWNLOAD). curl's text for a refusal has no number.
function(scfa_download_error out status log)
  list(GET status 0 number)
  list(GET status 1 text)
  if(number EQUAL 28) # curl's "Timeout was reached", and nothing here has another one
    scfa_silence(seconds)
    set(text "the server sent nothing for ${seconds} seconds")
  endif()
  _scfa_last_answer(answer "${log}")
  if(answer MATCHES "^[45]")
    string(APPEND text " (HTTP ${answer})")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets <out> to how long to wait before each further try of a call that a server refused for the moment, in seconds: what
# curl's `--retry 5` waits. No limit on the call itself.
function(scfa_waits out)
  set(${out} 1 2 4 8 16 PARENT_SCOPE)
endfunction()

# Sets <out> to the answers after which another try can succeed: those that curl's `--retry` repeats,
# https://curl.se/docs/manpage.html#--retry
function(_scfa_passing_answers out)
  set(${out} "408|429|500|502|503|504|522|524" PARENT_SCOPE)
endfunction()

# Sets <out> to whether another try can succeed where this one did not, from the STATUS and the LOG of file(DOWNLOAD):
# the server refused for the moment, or the connection broke. A file that is not there is not there the next time, and
# neither is a server without an address: whoever has no network is told so at once.
function(scfa_passes out status log)
  set(${out} OFF PARENT_SCOPE)
  list(GET status 0 number)
  _scfa_last_answer(last "${log}")
  if(last MATCHES "^[45][0-9][0-9]$")
    _scfa_passing_answers(answers)
    if(last MATCHES "^(${answers})$")
      set(${out} ON PARENT_SCOPE)
    endif()
  elseif(number MATCHES "^(18|28|52|55|56|92)$") # half a file, silence, no answer, not sent, not received, HTTP/2 broke
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

# The same from what git writes when a fetch fails.
function(scfa_git_passes out error)
  set(${out} OFF PARENT_SCOPE)
  if(error MATCHES "returned error: ([0-9]+)")
    set(answer "${CMAKE_MATCH_1}")
    _scfa_passing_answers(answers)
    if(answer MATCHES "^(${answers})$")
      set(${out} ON PARENT_SCOPE)
    endif()
  elseif(error MATCHES "RPC failed|early EOF|hung up unexpectedly|reset by peer|timed out")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()
