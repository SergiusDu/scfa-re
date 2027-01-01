include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Fetches the pinned workflow parser and gives its header a stable include name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/downloads.cmake")

function(scfa_workflow_yaml root folder)
  if(NOT DEFINED SCFA_DEPENDENCIES_DIR)
    set(SCFA_DEPENDENCIES_DIR "${root}/dependencies")
  endif()
  scfa_library_of(ryml rapidyaml)
  scfa_use_download(rapidyaml "${ryml_FILE}" "${ryml_SHA256}")
  scfa_download(header "${ryml_FILE}" "${ryml_SHA256}" ${ryml_URLS})
  if(NOT header)
    scfa_fault(program-end FOUND "rapidyaml ${ryml_RELEASE} could not be downloaded:${header_failure}"
      NEEDED "the pinned YAML header" NEXT "Restore access to the release named in cmake/settings/tools.cmake")
  endif()
  scfa_write("${folder}/rapidyaml.hpp" CONTENT "#include \"${header}\""
    WHY "lets the architecture reader include the pinned release with one stable name")
endfunction()
