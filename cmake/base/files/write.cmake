include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Writes and deletes files while a configure or a script runs, and says why.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
#
#   scfa_write(<file> CONTENT "<text>" WHY "<why>")
#   scfa_delete(<file or folder> WHY "<why>" [IN <folder>])
include("${CMAKE_CURRENT_LIST_DIR}/../marks/given.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../ScfaDelete.cmake")

# Gives <file> this text. A file that has it already stays as it is, so that nothing behind it runs again.
function(scfa_write file)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "CONTENT;WHY" "")
  cmake_path(GET file FILENAME name)
  if(DEFINED it_CONTENT AND it_CONTENT STREQUAL "")
    set(it_CONTENT "\n") # an empty file cannot be told from one that a full disk left
  endif()
  scfa_look_at_marks(scfa_write "${name}" it)
  # Lines, the last one too, end as on Linux on every system, so that a file is the same everywhere.
  string(REPLACE "\r\n" "\n" it_CONTENT "${it_CONTENT}")
  if(NOT it_CONTENT MATCHES "\n$")
    string(APPEND it_CONTENT "\n")
  endif()
  string(SHA256 wanted "${it_CONTENT}")
  if(EXISTS "${file}")
    file(SHA256 "${file}" there)
    if(there STREQUAL wanted)
      return()
    endif()
  endif()
  string(RANDOM LENGTH 8 random)
  # file(WRITE) ends each line in another way on Windows, and then the bytes are others than the text. file(CONFIGURE) ends
  # them as told, and puts the value of a variable where the text has its name between two `@`: so each `@` is one itself.
  set(_scfa_at "@")
  string(REPLACE "@" "@_scfa_at@" text "${it_CONTENT}")
  file(CONFIGURE OUTPUT "${file}.${random}" CONTENT "${text}" @ONLY NEWLINE_STYLE LF)
  file(SHA256 "${file}.${random}" there)
  if(there STREQUAL wanted)
    file(RENAME "${file}.${random}" "${file}" RESULT failed)
  else()
    set(failed "the disk took only a part of it")
  endif()
  if(failed)
    file(REMOVE "${file}.${random}")
    scfa_fault(file-stays FOUND "${name} was not written: ${failed}" NEEDED "a file with the new text"
      NEXT "Look for room on the disk and for a program that has the file open")
  endif()
  scfa_keep_note(file "${name}" "written with the SHA-256 ${wanted}\nwhy: ${it_WHY}")
endfunction()

# Deletes <file> below <folder>, the build folder when none is named. Only what is provably of these commands may go
# (cmake/ScfaDelete.cmake); what has to stay is a fault. One that is not there is right.
function(scfa_delete file)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "WHY;IN" "")
  cmake_path(GET file FILENAME name)
  scfa_look_at_marks(scfa_delete "${name}" it)
  if(NOT DEFINED it_IN)
    set(it_IN "${PROJECT_BINARY_DIR}")
  endif()
  scfa_delete_made(kept "${it_IN}" "${file}")
  if(kept)
    scfa_fault(file-stays FOUND "${kept}" NEEDED "that ${name} is gone" NEXT "Look whose file it is, and move it away")
  endif()
  scfa_keep_note(file "${name}" "deleted\nwhy: ${it_WHY}")
endfunction()
