# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/989
#
# By how much the client grows, for .github/actions/client-size:
#
#   cmake -DFILES=<file>[,<file>...] -DKEPT=<file> [-DSUMMARY=<file>] -P cmake/launch/github/client-size-change.cmake
#
# KEPT has the sizes of the last build of master, a line for each file: `<name> <bytes>`, and the first line names the
# commit. It writes a table of both behind SUMMARY and prints it, then puts the new sizes into KEPT. It judges nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/append-to-step-summary.cmake")

# Sets <out> to <bytes> in megabytes with two digits behind the point, and with a sign when <sign> is ON.
function(scfa_megabytes out bytes sign)
  set(before "")
  if(bytes LESS 0)
    set(before "-")
    math(EXPR bytes "0 - (${bytes})")
  elseif(sign AND bytes GREATER 0)
    set(before "+")
  endif()
  math(EXPR hundredths "(${bytes} + 5000) / 10000")
  math(EXPR whole "${hundredths} / 100")
  math(EXPR rest "${hundredths} % 100")
  if(rest LESS 10)
    set(rest "0${rest}")
  endif()
  set(${out} "${before}${whole}.${rest} MB" PARENT_SCOPE)
endfunction()

string(REPLACE "," ";" FILES "${FILES}")
set(commit "")
if(EXISTS "${KEPT}")
  file(STRINGS "${KEPT}" lines)
  list(POP_FRONT lines commit)
  foreach(line IN LISTS lines)
    if(line MATCHES "^(.+) ([0-9]+)$")
      string(MAKE_C_IDENTIFIER "${CMAKE_MATCH_1}" key)
      set(size_${key} "${CMAKE_MATCH_2}")
    endif()
  endforeach()
endif()

if(commit)
  string(SUBSTRING "${commit}" 0 9 short)
  set(table "| File | Size | Against master (${short}) |\n|---|---|---|\n")
else()
  set(table "| File | Size | Against master |\n|---|---|---|\n")
endif()
set(kept "$ENV{GITHUB_SHA}\n")
foreach(file IN LISTS FILES)
  file(SIZE "${file}" bytes) # stops here when the build has not made it
  cmake_path(GET file FILENAME name)
  scfa_megabytes(now "${bytes}" OFF)
  set(change "not known")
  string(MAKE_C_IDENTIFIER "${name}" key)
  if(DEFINED size_${key})
    math(EXPR difference "${bytes} - ${size_${key}}")
    scfa_megabytes(change "${difference}" ON)
    string(APPEND change ", ${difference} bytes")
  endif()
  string(APPEND table "| `${name}` | ${now} | ${change} |\n")
  string(APPEND kept "${name} ${bytes}\n")
endforeach()
message(NOTICE "${table}")
if(SUMMARY)
  scfa_append_to_step_summary("${SUMMARY}" "${table}")
endif()
scfa_write("${KEPT}" CONTENT "${kept}" WHY "the next build compares its sizes with those of master")
