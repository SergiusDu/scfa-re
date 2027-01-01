include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
# Prints a line "<system> <name> <computer>: <folder>" for tools of each kind. names-of-tool-folders.cmake starts it in a copy
# of the checkout, so that it reads what the case has changed there.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/bring-tools.cmake")
foreach(row IN ITEMS "MACOS llvm macos-arm64" "LINUX llvm linux-x64" "WINDOWS llvm windows-x64" "ALL llvm-source any"
    "WINDOWS mingw-w64 any" "ALL ninja linux-x64")
  separate_arguments(row UNIX_COMMAND "${row}")
  _scfa_tool_place(place entry inside ${row})
  list(JOIN row " " row)
  message(NOTICE "${row}: ${entry}")
endforeach()
