include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Deletes each entry of compiled code on this branch that has a newer one of its kind. What it cannot do it says, and the
# next run does it: a check's verdict never hangs on it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

set(caches "repos/$ENV{GITHUB_REPOSITORY}/actions/caches")
execute_process(COMMAND gh api --paginate
  "${caches}?ref=$ENV{GITHUB_REF}&key=compiled-&sort=created_at&direction=desc&per_page=100"
  --jq ".actions_caches[] | \"\\(.id) \\(.key)\"" OUTPUT_VARIABLE entries RESULT_VARIABLE failed)
if(failed)
  message(NOTICE "::warning title=Compiled code::GitHub gave no list of the entries, so nothing was deleted")
  return()
endif()
string(REGEX MATCHALL "[^\n]+" entries "${entries}")
set(seen "")
foreach(entry IN LISTS entries)
  # <kind>-<compiler>-<run>-<attempt>, as compiled.cmake names them
  if(NOT entry MATCHES "^([0-9]+) (compiled-[a-z0-9-]+)-([0-9.]+-[0-9]+-[0-9]+)$")
    message(STATUS "stays, its name is not one of ours: ${entry}")
    continue()
  endif()
  set(id "${CMAKE_MATCH_1}")
  set(kind "${CMAKE_MATCH_2}")
  if(NOT kind IN_LIST seen)
    list(APPEND seen "${kind}")
    message(STATUS "stays, the newest: ${entry}")
    continue()
  endif()
  execute_process(COMMAND gh api --method DELETE "${caches}/${id}" OUTPUT_QUIET RESULT_VARIABLE failed)
  if(failed)
    message(STATUS "could not be deleted: ${entry}")
  else()
    message(STATUS "deleted: ${entry}")
  endif()
endforeach()
