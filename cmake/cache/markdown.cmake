include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Brings the pinned GitHub Flavored Markdown parser to the host checker and its tests.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/lock.cmake")

function(scfa_markdown_source out root folder)
  if(NOT DEFINED SCFA_DEPENDENCIES_DIR)
    set(SCFA_DEPENDENCIES_DIR "${root}/dependencies")
  endif()
  scfa_library_of(gfm cmark-gfm)
  scfa_use_download(cmark-gfm "${gfm_FILE}" "${gfm_SHA256}")
  set(place "${folder}/cmark-gfm-${gfm_SHA256}")
  set(source "${place}/${gfm_FOLDER}")
  if(NOT EXISTS "${source}/CMakeLists.txt")
    file(MAKE_DIRECTORY "${folder}")
    scfa_wait_for_lock("${folder}/markdown.lock" "the pinned Markdown parser")
    if(NOT EXISTS "${source}/CMakeLists.txt")
      scfa_download(archive "${gfm_FILE}" "${gfm_SHA256}" ${gfm_URLS})
      if(NOT archive)
        scfa_fault(program-end FOUND "cmark-gfm ${gfm_RELEASE} could not be downloaded:${archive_failure}"
          NEEDED "the pinned GitHub Flavored Markdown parser"
          NEXT "Restore access to the release named in cmake/settings/tools.cmake")
      endif()
      scfa_delete("${place}.new" IN "${folder}" WHY "clears an unfinished extraction of the pinned Markdown parser")
      _scfa_unpack_tool("${archive}" "${place}.new")
      file(RENAME "${place}.new" "${place}")
    endif()
    scfa_release_locks("${folder}/markdown.lock")
  endif()
  set(${out} "${source}" PARENT_SCOPE)
  set(${out}_RELEASE "${gfm_RELEASE}" PARENT_SCOPE)
endfunction()
