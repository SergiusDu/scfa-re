include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Carries a game benchmark's target and processor cohorts in its fork branch.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
include("${CMAKE_CURRENT_LIST_DIR}/form-target.cmake")

function(scfa_benchmark_fork_prefix out fault subject form)
  set(prefix "try/benchmark-")
  set(refusal "")
  if(subject STREQUAL "build")
    string(APPEND prefix "build-")
    scfa_benchmark_form_parts(mode system processor "${form}")
    if(system STREQUAL "macos")
      set(refusal "The fork workflow has Linux and Windows build runners. Use --runner local for ${form}.")
      set(prefix "")
    elseif(system STREQUAL "windows")
      string(APPEND prefix "windows-${processor}-")
    elseif(system STREQUAL "" AND CMAKE_HOST_WIN32)
      string(APPEND prefix "windows-")
    endif()
  endif()
  set(${out} "${prefix}" PARENT_SCOPE)
  set(${fault} "${refusal}" PARENT_SCOPE)
endfunction()

function(scfa_benchmark_fork_artifacts cohorts branch)
  set(processors "")
  if(branch MATCHES "^try/benchmark-build-windows-(x64|x86)-")
    set(processors "${CMAKE_MATCH_1}")
  elseif(branch MATCHES "^try/benchmark-build-windows-")
    set(processors x64 x86)
  endif()
  set(${cohorts} "${processors}" PARENT_SCOPE)
endfunction()
