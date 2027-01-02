include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# What a job of `check` needs: the tools of each job, and the part and job that its words name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

function(scfa_test_tools_of_a_job)
  # ---- What a job of `check` needs ----
  # On GitHub each job has a computer of its own, where LLVM alone takes more than a minute.

  cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
  set(SCFA_TOOLS_OF_SYSTEM "LINUX llvm")
  include("${SCFA_ROOT}/cmake/launch/fetch.cmake")
  function(expect_tools job wanted)
    string(REPLACE " " ";" words "${job}")
    scfa_build_tools(tools) # the names of the command itself
    scfa_tools_of_job(tools ${words} ${tools})
    list(TRANSFORM tools REPLACE "^.* " "")
    if(NOT tools STREQUAL "${wanted}")
      scfa_fault(test-inputs FOUND "check ${job}: it brings \"${tools}\" and needs \"${wanted}\""
        NEEDED "the tools that the job needs"
        NEXT "Look at the tools that the job was given")
    endif()
  endfunction()
  expect_tools("linux-client build-and-test" "ninja;ccache;python;llvm") # TOOLCHAIN
  expect_tools("net-compat links" "ninja;ccache;python;llvm") # a configure, and no word about the compiler
  expect_tools("android-client build" "ninja;python") # the NDK compiles
  expect_tools("build-settings android" "ninja;python")
  expect_tools("release-checks test" "python")
  expect_tools("command typed" "python") # a script of the tests, which asks for Python
  expect_tools("check-files files" "python") # the job runs python3 tools/docs/platforms.py
  expect_tools("check-files no-such-job" "")
  function(expect_job words wanted)
    string(REPLACE " " ";" line "${words}")
    scfa_job_asked(part job ${line})
    if(NOT "${part} ${job}" STREQUAL "${wanted}")
      scfa_fault(test-inputs FOUND "check ${words}: it takes the tools of \"${part} ${job}\" and not of \"${wanted}\""
        NEEDED "the part and job that the words name"
        NEXT "Look at which part and job the words were taken for")
    endif()
  endfunction()
  expect_job("check-files --job files" "check-files files")
  expect_job("--job files check-files" "check-files files")
  expect_job("--body a.md --job files check-files" "check-files files")
  expect_job("check-files" " ")
  expect_job("check-files --job" " ")
  expect_job("check-files docs --job files" " ") # `check` refuses two parts
endfunction()
