include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Separates a check recipe's commands from its function envelope.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../base/text/matched.cmake")

# Validate the envelope before either reader can execute a file-level command from an old recipe.
function(scfa_check_recipe_body body_out fault_out part text)
  string(REGEX MATCH
    "^include_guard[(][)]\n([ \t]*#[^\n]*\n|[ \t]*\n)*function[(]scfa_run_check_recipe[)]\n(.*)endfunction[(][)]\n?$"
    envelope "${text}")
  scfa_matched(body 2)
  string(TOLOWER "${body}" lower_body)
  if(envelope AND NOT lower_body MATCHES "(^|\n)[ \t]*(endfunction|function)[ \t\n]*[(]" AND body MATCHES "^$|\n$")
    set(${body_out} "${body}" PARENT_SCOPE)
    set(${fault_out} "" PARENT_SCOPE)
  else()
    set(${body_out} "" PARENT_SCOPE)
    set(${fault_out} "cmake/launch/checks/${part}.cmake must start with include_guard() and put all check commands inside function(scfa_run_check_recipe) ... endfunction()." PARENT_SCOPE)
  endif()
endfunction()

# Preserve the upstream recipe body byte for byte so Git sees only its actual changes.
function(scfa_wrap_flat_check_recipe out text)
  string(REGEX MATCH "^([ \t]*(#[^\n]*)?\n)+" header "${text}")
  string(LENGTH "${header}" start)
  string(SUBSTRING "${text}" ${start} -1 body)
  if(body MATCHES "^[ \t]*scfa_(check_[a-z_]+|change_head|changed_files|lock|unlock)[ \t]*[(]")
    if(NOT body MATCHES "\n$")
      string(APPEND body "\n")
    endif()
    set(text "include_guard()\n${header}function(scfa_run_check_recipe)\n${body}endfunction()\n")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()
