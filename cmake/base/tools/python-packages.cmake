include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/905
#
# Writes what pip installs: each of <packages> in its version of cmake/settings/tools.cmake, with the digest of its file
# for this system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#one-source
#
#   scfa_tools_for_pip(<file> "<package> <package>...")
include("${CMAKE_CURRENT_LIST_DIR}/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../files/write.cmake")

function(scfa_tools_for_pip file packages)
  string(TOLOWER "${CMAKE_HOST_SYSTEM_NAME}" system)
  string(REPLACE "darwin" "macos" system "${system}")
  set(arch x64)
  if(system STREQUAL "macos")
    set(arch arm64)
  endif()
  set(lines "")
  string(REGEX MATCHALL "[^ ]+" packages "${packages}")
  foreach(name IN LISTS packages)
    scfa_tool_of(release ALL "${name}" RELEASE)
    scfa_tool_of(digest ALL "${name}" SHA256 "pypi-${system}-${arch}")
    string(APPEND lines "${name}==${release} --hash=sha256:${digest}\n")
  endforeach()
  scfa_write("${file}" CONTENT "${lines}" WHY "pip installs these files and no others")
endfunction()
