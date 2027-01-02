include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
# The folder of a tool has another name when its archive, the name of the archive or a step that fills it is another one,
# and only then: its path is in what ccache compares, so a renamed step compiles the whole game again once. ctest runs it
# as `names_of_tool_folders`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/names-of-tool-folders.cmake
#
# It changes a copy of cmake/, some 700 kB in WORK, and fetches nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/steps-of-the-cache-cases.cmake")
set(checkout "${CMAKE_CURRENT_LIST_DIR}/../..")
set(copy "${WORK}/copy")
if(EXISTS "${WORK}")
  scfa_delete("${WORK}" WHY "a run that was ended left its copy" IN "${WORK}/..")
endif()
scfa_mark(unmarked "${WORK}") # so that this run, or the next one after an ended one, may delete it
expect("the folder of the test is marked as its own" NOT unmarked)
file(COPY "${checkout}/cmake/base" "${checkout}/cmake/cache" "${checkout}/cmake/settings" DESTINATION "${copy}/cmake")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/print-names-of-tool-folders.cmake" DESTINATION "${copy}/tests/launch") # it reads the cmake/ beside it
set(ENV{SCFA_CACHE_DIR} OFF) # only names are asked, so the folder that all checkouts share stays as it is

# Sets <out> to the lines "<system> <name> <computer>: <folder>" of the copy as it is now.
function(ask_names out)
  scfa_ask(printed WHY "the names of the folders" ENDS 0 COMMAND "${CMAKE_COMMAND}"
    -P tests/launch/print-names-of-tool-folders.cmake WORKING_DIRECTORY "${copy}" ERROR_VARIABLE said)
  string(REGEX MATCHALL "[A-Z]+ [a-z0-9-]+ [a-z0-9-]+: built/tool-[^\n]+" lines "${said}")
  list(LENGTH lines count)
  if(NOT count EQUAL 6)
    wrong("six tools have a folder, and ${count} were named:\n${said}")
  endif()
  set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# Puts <now> in the place of <old> in <file> of the copy, asks the names, and says whether those that match <renamed> are
# other ones and all others are the same. The file is as before afterwards.
function(change what file old now renamed)
  file(READ "${copy}/${file}" text)
  string(REPLACE "${old}" "${now}" changed "${text}")
  if(changed STREQUAL text)
    wrong("${what}: ${file} has no ${old}")
    return()
  endif()
  scfa_write("${copy}/${file}" CONTENT "${changed}" WHY "the case changes one thing")
  ask_names(names)
  scfa_write("${copy}/${file}" CONTENT "${text}" WHY "the next case begins with the file as it was")
  foreach(before after IN ZIP_LISTS first names)
    if(before MATCHES "${renamed}")
      expect("${what}: another folder than ${before}" NOT before STREQUAL after)
    else()
      expect("${what}: the same folder, ${before}" before STREQUAL after)
    endif()
  endforeach()
endfunction()

ask_names(first)

set(steps "cmake/cache/tool-steps")
change("a comment within the steps of LLVM" "${steps}/llvm-steps.cmake" "    if(CMAKE_HOST_APPLE)\n"
  "\t if(CMAKE_HOST_APPLE) # it is \"macOS\n\n" " llvm ")
change("another step for LLVM" "${steps}/llvm-steps.cmake" "\"*/lib/clang\"" "\"*/lib/clang\" \"*/share\"" " llvm ")
change("another step for the source of LLVM" "${steps}/llvm-source-steps.cmake" " libunwind " " " " llvm-source ")
change("another step for the layer of Windows" "${steps}/mingw-w64-steps.cmake" "\"semaphore.h\"" "\"semaphores.h\"" " mingw-w64 ")
change("another step for further archives" "${steps}/further-archives.cmake" "\"*/lib/*.dylib\"" "\"*/lib/*.so\"" "^MACOS llvm ")
change("another way to unpack" "${steps}/every-tool.cmake" "TOUCH_NOCREATE" "TOUCH" ".")
change("a # within a word is no comment" "${steps}/mingw-w64-steps.cmake" "\"c++\" EXCLUDE" "\"c++#\" EXCLUDE" " mingw-w64 ")

# Does change() for the line "<field> <kind> <value>" in the row of the tool <head>, whose value gets one more letter.
function(change_row what head field kind renamed)
  file(READ "${copy}/cmake/settings/tools.cmake" text)
  string(REGEX MATCH "scfa_tool\\(${head} RELEASE[^)]*  ${field} ${kind} [^ \n)]+" row "${text}")
  if(row STREQUAL "")
    wrong("${what}: the row ${head} has no ${field} ${kind}")
    return()
  endif()
  change("${what}" cmake/settings/tools.cmake "${row}" "${row}0" "${renamed}")
endfunction()
change_row("another archive of the compiler" "MACOS llvm" SHA256 macos-arm64 "^MACOS llvm ")
change_row("another archive of its linker" "MACOS llvm" SHA256 macos-arm64-lld "^MACOS llvm ")
change_row("another name of the archive of its linker" "MACOS llvm" URL macos-arm64-lld "^MACOS llvm ")
change_row("another small archive, which who has zstd unpacks" "LINUX llvm" SHA256 zst-linux-x64 "^LINUX llvm ")
change_row("another archive of a tool without steps of its own" "ALL ninja" SHA256 linux-x64 "^ALL ninja ")
change_row("another folder in the archive" "WINDOWS mingw-w64" FOLDER any "^WINDOWS mingw-w64 ")

scfa_delete("${WORK}" WHY "the cases are over" IN "${WORK}/..")
get_property(lines GLOBAL PROPERTY SCFA_WRONG_LINES)
list(LENGTH lines count)
if(count)
  scfa_fault(test-script FOUND "${count} of the lines above are wrong" NEEDED "every line says ok"
    NEXT "Cure the case that is wrong: a tool would be fetched again for nothing, or an old folder taken for a new one")
endif()
message("names_of_tool_folders: all cases hold")
