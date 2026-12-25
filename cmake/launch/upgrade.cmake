# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# What each command does before its work: a build tool that is older than its row in cmake/settings/tools.cmake is
# fetched (cmake/cache/bring-tools.cmake), with one line that says so, and the command goes on with it. When nothing is older
# that is a look at the disk, without a network.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/TOOLCHAINS.md#an-older-tool-is-replaced-by-itself
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#newer-versions

include("${CMAKE_CURRENT_LIST_DIR}/../base/run/environment.cmake")
include("${SCFA_ROOT}/cmake/cache/bring-tools.cmake")

# Sets <out> to the rows that this computer builds with, but CMake, which cmake/launch/scfa.cmake replaces before it reads
# the command. Apple's compiler comes with Xcode, and Microsoft's libraries with Visual Studio: nobody but their own
# installers brings these, so the configure stops and says how.
function(scfa_build_tools out)
  set(${out} "ALL ninja" "ALL ccache" "ALL python" ${SCFA_TOOLS_OF_SYSTEM} PARENT_SCOPE)
endfunction()

# Sets <out> to those of the other arguments, rows of tools, that the job <job> of the part <part> of `check` needs. On
# GitHub each job has a computer of its own, and most only run scripts: LLVM alone takes more than a minute there, and
# 2 GB. Android has its own compiler.
function(scfa_tools_of_job out part job)
  set(rows ${ARGN})
  file(READ "${SCFA_ROOT}/cmake/launch/checks/${part}.cmake" text)
  string(FIND "${text}" "scfa_check_job(${job})" from)
  if(from EQUAL -1) # `check` says that there is no such job
    set(${out} "" PARENT_SCOPE)
    return()
  endif()
  string(SUBSTRING "${text}" ${from} -1 text)
  string(REGEX REPLACE "^([^\n]*\n)(.*)$" "\\2" text "${text}")
  string(FIND "${text}" "scfa_check_job(" to)
  string(SUBSTRING "${text}" 0 ${to} text)
  if(NOT text MATCHES "TOOLCHAIN" AND (text MATCHES "[( ]ANDROID[ )]" OR NOT text MATCHES "scfa_check_configure"))
    list(FILTER rows EXCLUDE REGEX " (llvm|ccache)$")
    if(NOT text MATCHES "scfa_check_configure|/check-presets[.]cmake")
      list(REMOVE_ITEM rows "ALL ninja")
    endif()
    if(NOT text MATCHES "python3|scfa_check_configure|/check-presets[.]cmake|-P tests/")
      list(REMOVE_ITEM rows "ALL python")
    endif()
  endif()
  set(${out} "${rows}" PARENT_SCOPE)
endfunction()

# Brings the tools for <command>, whose other arguments follow. `health` and a dry run fetch nothing and say what the next command will.
function(scfa_upgrade_tools command)
  file(SHA256 "${SCFA_ROOT}/cmake/settings/tools.cmake" rows)
  scfa_environment(env_scfa_tools_ready SCFA_TOOLS_READY)
  if(DEFINED SCFA_HOST_ASKED OR "${env_scfa_tools_ready}" MATCHES "^(given|${rows})$") # by a test, or by the command that starts this one
    return()
  endif()
  scfa_build_tools(tools)
  if("${command};${ARGN}" MATCHES "^check;([a-z0-9-]+);--job;([A-Za-z0-9_-]+)(;|$)")
    set(part "${CMAKE_MATCH_1}")
    set(job "${CMAKE_MATCH_2}")
    if(EXISTS "${SCFA_ROOT}/cmake/launch/checks/${part}.cmake") # else `check` says that there is no such part
      scfa_tools_of_job(tools "${part}" "${job}" ${tools})
    endif()
  endif()
  set(look OFF)
  if(SCFA_DRY_RUN OR command STREQUAL "health")
    set(look ON)
  endif()
  # What a look found holds for a day while the rows, PATH and the folders are the same: starting each tool to ask for its
  # version takes longer than everything else before the work.
  set(note "${SCFA_ROOT}/build/tools/found")
  scfa_environment(env_path PATH)
  scfa_environment(env_llvm_root LLVM_ROOT)
  scfa_environment(env_scfa_cache_dir SCFA_CACHE_DIR)
  string(SHA256 asked "${rows};${tools};${env_path};${env_llvm_root};${env_scfa_cache_dir}")
  string(TIMESTAMP day "%Y%j")
  set(folders "")
  set(wrong "")
  set(before "")
  if(EXISTS "${note}")
    file(READ "${note}" before)
  endif()
  set(known OFF)
  if(before MATCHES "^${asked} ${day}\n")
    set(known ON)
    string(REGEX REPLACE "^[^\n]*\n" "" folders "${before}")
    foreach(folder IN LISTS folders)
      if(NOT IS_DIRECTORY "${folder}")
        set(known OFF)
      endif()
    endforeach()
  endif()
  if(NOT known)
    scfa_bring_tools(folders wrong ${look} ${tools})
    if(NOT wrong)
      file(WRITE "${note}" "${asked} ${day}\n${folders}")
    endif()
  endif()
  scfa_tools_first(${folders})
  foreach(folder IN LISTS folders)
    if(folder MATCHES "/tool-llvm-")
      cmake_path(GET folder PARENT_PATH root)
      set(ENV{LLVM_ROOT} "${root}")
    endif()
  endforeach()
  if(look)
    foreach(line IN LISTS wrong)
      message("${line}. `${SCFA_COMMAND_ALONE} upgrade` fetches it, and so does the next command that builds.")
    endforeach()
    return()
  endif()
  if(wrong)
    list(JOIN wrong "\n" wrong)
    message("${wrong}\nNothing was started. With a network, write once more: ${SCFA_COMMAND_LINE}")
    scfa_exit(1)
  endif()
  set(ENV{SCFA_TOOLS_READY} "${rows}")
endfunction()
