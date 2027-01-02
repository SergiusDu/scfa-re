include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/885
#
# Keeps what somebody changed in the tree of a downloaded library, when that tree has to make room for a new one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <out> to one SHA-256 for the names and the contents of all files in <folder>, without this script's own records.
function(scfa_folder_sha256 out folder)
  scfa_glob_pattern(_pattern "${folder}")
  file(GLOB_RECURSE _files LIST_DIRECTORIES FALSE RELATIVE "${folder}" "${_pattern}/*")
  list(FILTER _files EXCLUDE REGEX "^[.](scfa|faf)-(download|patches|tree)$")
  list(SORT _files)
  set(_all "")
  foreach(_file IN LISTS _files)
    if(IS_SYMLINK "${folder}/${_file}") # it can name a folder, or nothing
      file(READ_SYMLINK "${folder}/${_file}" _sha256)
    else()
      file(SHA256 "${folder}/${_file}" _sha256)
    endif()
    string(APPEND _all "${_sha256}  ${_file}\n")
  endforeach()
  string(SHA256 _all "${_all}")
  set(${out} "${_all}" PARENT_SCOPE)
endfunction()

# Records what the tree of a download is now, so that scfa_keep_edited_download tells an edit from what we made.
function(scfa_record_download dir)
  scfa_folder_sha256(sha256 "${dir}")
  scfa_write("${dir}/.scfa-tree" CONTENT "${sha256}\n" WHY "the next change of the library tells an edit by it")
endfunction()

# Moves the tree <dir> of the library <name> into <downloads> when somebody changed it since it was recorded, or when it
# has no record of how it was (from before 2026-12-29). `scfa disk` lists what is kept there. An unchanged tree stays.
function(scfa_keep_edited_download dir name downloads)
  if(NOT EXISTS "${dir}")
    return()
  endif()
  set(was "")
  if(EXISTS "${dir}/.scfa-tree")
    file(STRINGS "${dir}/.scfa-tree" was LIMIT_COUNT 1)
  endif()
  scfa_folder_sha256(is "${dir}")
  if(is STREQUAL was)
    return()
  endif()
  string(REPLACE "/" "-" kept "${name}")
  string(RANDOM LENGTH 8 ALPHABET "abcdefghijklmnopqrstuvwxyz0123456789" random)
  set(kept "${downloads}/${kept}.kept-${random}")
  file(MAKE_DIRECTORY "${downloads}")
  file(RENAME "${dir}" "${kept}" RESULT failed)
  if(failed)
    scfa_fault(file-stays FOUND "${dir} has to be replaced, and another program uses it: ${failed}"
      NEEDED "that it can be moved to ${downloads}" NEXT "End that program and configure again")
  endif()
  set(why "it held changes")
  if(was STREQUAL "")
    set(why "nothing says whether it held changes")
  endif()
  message(NOTICE "NOTE: dependencies/${name} is replaced, and ${why}; it is kept as ${kept}")
endfunction()
