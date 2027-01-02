# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/885
#
# What a configure does with the folder of a downloaded library that has to be made again: one that is as the script made
# it goes, and one that somebody edited is kept under another name. ctest runs it as `kept_edits`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/kept-edits.cmake
#
# A small checkout in WORK, with the layers of cmake/ up to the libraries, gets a libplum of two small files in place of the
# real one, so nothing is downloaded.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

cmake_path(SET SOURCE NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "a folder that an earlier run kept would count for this one")
scfa_mark(not_marked "${WORK}")
if(not_marked)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${not_marked}" NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the tests can be written to")
endif()
# Below the mark, not beside it: with it in its root the small checkout would take all of its files for its own work.
set(CHECKOUT "${WORK}/checkout")
foreach(layer IN ITEMS base cache deps settings)
  file(COPY "${SOURCE}/cmake/${layer}" DESTINATION "${CHECKOUT}/cmake")
endforeach()
set(DEPS "${CHECKOUT}/dependencies")
set(LIB "${DEPS}/libplum")
set(PATCH "${DEPS}/patches/libplum_scfa_permanent_lease.patch")
file(READ "${SOURCE}/cmake/settings/tools.cmake" SETTINGS)
if(NOT SETTINGS MATCHES "scfa_library\\(libplum RELEASE ([0-9.]+)")
  scfa_fault(test-inputs FOUND "cmake/settings/tools.cmake has no row for libplum" NEEDED "a library with a patch"
    NEXT "Name another library with a patch in tests/launch/kept-edits.cmake")
endif()
set(RELEASE "${CMAKE_MATCH_1}")

# Packs the library with <text> in its second file and pins that archive.
function(pin text)
  set(folder "${WORK}/pack/libplum-${RELEASE}")
  scfa_write("${folder}/src/plum.c" CONTENT "one\ntwo\nthree\n" WHY "the patch changes its second line")
  scfa_write("${folder}/src/other.c" CONTENT "${text}\n" WHY "each archive has another text in it")
  file(MAKE_DIRECTORY "${DEPS}/.downloads")
  scfa_run(WHY "the archive that the small checkout takes for the library"
    COMMAND "${CMAKE_COMMAND}" -E tar czf "${WORK}/libplum.tar.gz" "libplum-${RELEASE}" WORKING_DIRECTORY "${WORK}/pack")
  file(SHA256 "${WORK}/libplum.tar.gz" digest)
  string(REGEX MATCH "scfa_library\\(libplum RELEASE.*" rest "${SETTINGS}")
  string(REGEX MATCH "SHA256 any ([0-9a-f]+)" old "${rest}")
  string(REPLACE "${CMAKE_MATCH_1}" "${digest}" settings "${SETTINGS}")
  string(REPLACE "https://github.com/paullouisageneau/libplum/archive/refs/tags/v<release>.tar.gz"
    "file://${WORK}/libplum.tar.gz" settings "${settings}")
  scfa_write("${CHECKOUT}/cmake/settings/tools.cmake" CONTENT "${settings}" WHY "its row for libplum names that archive")
endfunction()

# Writes the patch, which makes <line> of the second line.
function(patch line)
  scfa_write("${PATCH}" CONTENT "--- a/src/plum.c\n+++ b/src/plum.c\n@@ -1,3 +1,3 @@\n one\n-two\n+${line}\n three\n"
    WHY "another patch makes the library's folder again")
endfunction()

# Runs the script. <line> is what the patch must have made of the second line, and <kept> how many folders are kept then.
function(update what line kept)
  scfa_run(WHY "what a configure makes of the library: ${what}"
    COMMAND "${CMAKE_COMMAND}" -DSCFA_DEPENDENCIES_ONLY=libplum -DSCFA_CACHE_DIR=OFF -P cmake/deps/dependencies.cmake
    WORKING_DIRECTORY "${CHECKOUT}" OUTPUT_VARIABLE text ERROR_VARIABLE text)
  file(READ "${LIB}/src/plum.c" made)
  if(NOT made STREQUAL "one\n${line}\nthree\n")
    scfa_fault(file-stays FOUND "${what}: plum.c is\n${made}" NEEDED "that its second line is ${line}"
      NEXT "Look at cmake/deps/dependencies.cmake")
  endif()
  file(GLOB folders "${DEPS}/.downloads/libplum.kept-????????")
  list(LENGTH folders count)
  if(NOT count EQUAL kept)
    scfa_fault(file-stays FOUND "${what}: ${count} folders are kept\n${text}" NEEDED "${kept} kept folders"
      NEXT "Look at cmake/deps/edits-in-downloads.cmake")
  endif()
  if(text MATCHES "is kept as" AND kept EQUAL before)
    scfa_fault(file-stays FOUND "${what}: it tells of a kept folder, and there is no new one:\n${text}"
      NEEDED "that it tells of what it did" NEXT "Look at cmake/deps/edits-in-downloads.cmake")
  endif()
  set(before ${kept} PARENT_SCOPE)
  set(KEPT "${folders}" PARENT_SCOPE)
endfunction()

# Puts <line> behind the second file of the library, as somebody who tries something does.
function(edit line)
  file(READ "${LIB}/src/other.c" text)
  scfa_write("${LIB}/src/other.c" CONTENT "${text}${line}\n" WHY "somebody edits the library")
endfunction()

set(before 0)
pin(first)
patch(TWO)
update("a new folder" TWO 0)
update("nothing changed" TWO 0)
patch(ZWEI)
update("a new patch, no edit" ZWEI 0)
pin(second)
update("a new archive, no edit" ZWEI 0)

edit("mine")
scfa_write("${LIB}/src/new.c" CONTENT "mine\n" WHY "somebody adds a file to the library")
update("an edit alone" ZWEI 0)
patch(DEUX)
update("a new patch after an edit" DEUX 1)
file(READ "${KEPT}/src/other.c" edited)
if(NOT edited STREQUAL "second\nmine\n" OR NOT EXISTS "${KEPT}/src/new.c")
  scfa_fault(file-stays FOUND "the kept folder has not the edits: ${edited}" NEEDED "the edited file and the new one"
    NEXT "Look at cmake/deps/edits-in-downloads.cmake")
endif()
if(EXISTS "${LIB}/src/new.c")
  scfa_fault(file-stays FOUND "the new folder has a file of the old one" NEEDED "what the archive and the patch have, no more"
    NEXT "Look at cmake/deps/dependencies.cmake")
endif()

edit("mine again")
pin(third)
update("a new archive after an edit" DEUX 2)

scfa_delete("${LIB}/.scfa-tree" IN "${WORK}" WHY "a folder from before the record has none")
patch(DOS)
update("a folder from before the record" DOS 3)
scfa_delete("${WORK}" IN "${around}" WHY "nobody reads the small checkout any more")
