# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Checks that the game benchmark sends an explicit build form to its requested fork runner.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/github-runner.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/systems/benchmark/link-inputs.cmake")

scfa_benchmark_fork_prefix(prefix refusal build macos-arm64-dev)
if(NOT prefix STREQUAL "" OR NOT refusal MATCHES "Use --runner local")
  scfa_fault(benchmark-builds FOUND "the fork routing supplied '${prefix}' for a macOS form"
    NEEDED "a local-run diagnostic and no fork branch" NEXT "Check the fork's supported build hosts")
endif()

function(scfa_ask out)
  set(${out} fixture PARENT_SCOPE)
endfunction()

function(scfa_try out program action option lease remote ref)
  if(NOT program STREQUAL "git" OR NOT action STREQUAL "push")
    scfa_fault(benchmark-builds FOUND "the routing fixture received ${program} ${action}"
      NEEDED "only a simulated branch publication" NEXT "Check the fork runner fixture")
  endif()
  if(NOT ref MATCHES "^fixture:refs/heads/${expected_branch}[0-9]")
    scfa_fault(benchmark-builds FOUND "form ${benchmark_form} selected ${ref}"
      NEEDED "a branch with prefix ${expected_branch}" NEXT "Route the explicit target before using the host default")
  endif()
  set(${out} 0 PARENT_SCOPE)
endfunction()

function(scfa_benchmark_fork_api out endpoint projection)
  set(${out} 1 PARENT_SCOPE)
  set(${out}_END 0 PARENT_SCOPE)
endfunction()

function(scfa_benchmark_finish_github_run fork run)
  set_property(GLOBAL PROPERTY fixture_completed ON)
endfunction()

function(check_route form host_windows branch required_host)
  set_property(GLOBAL PROPERTY fixture_completed OFF)
  set(benchmark_subject build)
  set(benchmark_form "${form}")
  set(CMAKE_HOST_WIN32 "${host_windows}")
  if(host_windows)
    set(CMAKE_HOST_SYSTEM_NAME Windows)
  else()
    set(CMAKE_HOST_SYSTEM_NAME Linux)
  endif()
  set(expected_branch "${branch}")
  scfa_benchmark_preset_host_requirement(preset_host "${form}")
  if(NOT preset_host STREQUAL required_host)
    scfa_fault(benchmark-builds FOUND "form ${form} on ${CMAKE_HOST_SYSTEM_NAME} requires ${preset_host}"
      NEEDED "the preset host requirement '${required_host}'" NEXT "Check platform form selection")
  endif()
  scfa_benchmark_fork_prefix(prefix refusal "${benchmark_subject}" "${benchmark_form}")
  if(NOT refusal STREQUAL "")
    scfa_fault(benchmark-builds FOUND "${refusal}" NEEDED "a fork route for ${form}"
      NEXT "Check the fixture's form and the fork's available build hosts")
  endif()
  scfa_benchmark_on_github(fixture/engine "${prefix}" 4 "" OFF aaaa aaaa bbbb compiler)
  get_property(completed GLOBAL PROPERTY fixture_completed)
  if(NOT completed)
    scfa_fault(benchmark-builds FOUND "the routing fixture never reached the simulated run"
      NEEDED "the expected branch and its run" NEXT "Check the fork runner fixture")
  endif()
endfunction()

check_route(linux-x64-dev ON try/benchmark-build- Linux)
check_route(windows-x86-dev OFF try/benchmark-build-windows-x86- Windows)
check_route(release-windows-x64 ON try/benchmark-build-windows-x64- "")
check_route(dev ON try/benchmark-build-windows- "")
check_route(dev OFF try/benchmark-build- "")

set(product "C:/two builds/with;separator/product.exe")
scfa_benchmark_link_inventory(report format options windows ON "${product}")
list(LENGTH options count)
list(GET options 0 flag)
if(NOT format STREQUAL "coff" OR NOT report STREQUAL "${product}.scfa-coff-inputs"
    OR NOT count EQUAL 1 OR NOT flag STREQUAL "/linkreprofullpathrsp:${report}")
  scfa_fault(benchmark-builds FOUND "the COFF report option did not retain its product path"
    NEEDED "one linker option containing the exact report path" NEXT "Check the platform linker adapter")
endif()
scfa_benchmark_link_inventory(report format options windows OFF "${product}")
if(NOT format STREQUAL "mingw" OR NOT report STREQUAL "${product}.scfa-mingw-inputs"
    OR NOT options STREQUAL "-Xlinker;--verbose")
  scfa_fault(benchmark-builds FOUND "the MinGW driver did not get its input diagnostics option"
    NEEDED "the driver's input diagnostics and its report path" NEXT "Check the platform linker adapter")
endif()
