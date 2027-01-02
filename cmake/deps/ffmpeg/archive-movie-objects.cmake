include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Keeps the source directory and assembly origin in the names the game linker reports for FFmpeg archive members.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto
# https://github.com/Draiget/scfa-re/blob/master/docs/graphics/SCFA_SFD_COMPATIBILITY.md#ffmpeg-dependency-and-build
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")

function(scfa_archive_movie_objects)
  set(words "")
  set(after_separator OFF)
  math(EXPR last "${CMAKE_ARGC} - 1")
  foreach(index RANGE 0 ${last})
    if(after_separator)
      list(APPEND words "${CMAKE_ARGV${index}}")
    elseif(CMAKE_ARGV${index} STREQUAL "--")
      set(after_separator ON)
    endif()
  endforeach()
  list(POP_FRONT words archiver flags archive)
  if(NOT flags MATCHES "^[rcD]+$" OR NOT archive MATCHES "^lib[a-z]+/lib[a-z]+[.]a$")
    scfa_fault(option-effect FOUND "FFmpeg's makefiles passed archive arguments ${flags} ${archive}"
      NEEDED "one FFmpeg static library with its object paths" NEXT "Inspect FFmpeg's archive recipe")
  endif()
  if(words MATCHES "^@[^;]+$")
    string(SUBSTRING "${words}" 1 -1 response)
    file(READ "${response}" contents)
    separate_arguments(words UNIX_COMMAND "${contents}")
  endif()
  set(member_folder "${archive}.members")
  file(MAKE_DIRECTORY "${member_folder}")
  set(members "")
  foreach(object IN LISTS words)
    if(NOT object MATCHES "^lib[a-z]+/[a-zA-Z0-9_./-]+[.]o$" OR NOT EXISTS "${object}")
      scfa_fault(option-effect FOUND "FFmpeg's archive ${archive} names invalid object ${object}"
        NEEDED "an existing object in the FFmpeg build" NEXT "Inspect FFmpeg's archive recipe")
    endif()
    cmake_path(REMOVE_EXTENSION object LAST_ONLY OUTPUT_VARIABLE stem)
    string(REPLACE "/" "+" member "${object}")
    if(EXISTS "${stem}.S" OR EXISTS "src/${stem}.S" OR EXISTS "src/${stem}.asm")
      string(PREPEND member "assembly+")
    endif()
    set(link "${member_folder}/${member}")
    file(CREATE_LINK "${CMAKE_CURRENT_BINARY_DIR}/${object}" "${link}" SYMBOLIC)
    list(APPEND members "${link}")
  endforeach()
  list(JOIN members "\n" arguments)
  set(response "${member_folder}/objects.rsp")
  scfa_write("${response}" CONTENT "${arguments}" WHY "archive every FFmpeg object even when its list is long")
  scfa_run(WHY "archive uniquely named C and assembly objects for the game's link"
    COMMAND "${archiver}" "${flags}" "${archive}" "@${response}" INPUT_FILE /dev/null)
endfunction()

scfa_archive_movie_objects()
