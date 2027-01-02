include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which toolchain file makes programs that run on the computer that builds.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <out> to the toolchain file whose programs run on this computer, or to "". That of the build can be a phone's.
function(scfa_own_toolchain out root)
  cmake_host_system_information(RESULT processor QUERY OS_PLATFORM) # CMAKE_HOST_SYSTEM_PROCESSOR is there from project() on
  set(name "")
  if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(name windows-clang-x64)
  elseif("${CMAKE_HOST_SYSTEM_NAME} ${processor}" STREQUAL "Darwin arm64")
    set(name macos-clang-arm64)
  elseif("${CMAKE_HOST_SYSTEM_NAME} ${processor}" STREQUAL "Linux x86_64")
    set(name linux-clang-x64)
  elseif("${CMAKE_HOST_SYSTEM_NAME} ${processor}" STREQUAL "Linux aarch64")
    set(name linux-clang-arm64)
  endif()
  if(name)
    string(CONCAT name "${root}/cmake/base/toolchains/" "${name}.cmake")
  endif()
  set(${out} "${name}" PARENT_SCOPE)
endfunction()
