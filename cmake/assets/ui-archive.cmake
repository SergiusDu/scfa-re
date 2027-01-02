include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# scfa-ui.nx2: what the engine's own interface takes as files and data/scfa does not have: its typeface Exo 2 with the
# licence (a pinned dependency) and the project's logo (docs/images/logo.png). Everything else of the interface the
# engine draws itself (moho/ui/UiDrawings.h, issue #960). The Windows executables carry the files inside, in scfa.nx2
# (cmake/assets/data-archive.cmake); a development build and the other systems mount the archive next to the executable at
# /scfa (moho/misc/StartupHelpers.cpp, AppendEngineHookFolder).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/lua-archive.cmake") # SCFA_PACK_ZIP_PROGRAM
include("${CMAKE_CURRENT_LIST_DIR}/ui-fonts.cmake")

# Packs the archive. Sets SCFA_UI_FILES to the folder with its files, by their names in it, and SCFA_UI_ARCHIVE to it.
function(scfa_add_ui_archive)
  set(SCFA_UI_FILES "${PROJECT_BINARY_DIR}/ui-archive/files")
  set(SCFA_UI_ARCHIVE "${PROJECT_BINARY_DIR}/ui-archive/scfa-ui.nx2")
  set(faces "")
  scfa_ui_fonts(fonts)
  foreach(font IN LISTS fonts)
    set(face "${SCFA_DEPENDENCIES_DIR}/exo2/${font}")
    # Without a face the interface would show another one and say nothing.
    if(NOT EXISTS "${face}")
      scfa_fault(file-stays FOUND "${face} is missing" NEEDED "each file of the interface's typeface"
        NEXT "Delete the folder ${SCFA_DEPENDENCIES_DIR}/exo2 and configure again: that unpacks it anew")
    endif()
    list(APPEND faces "${face}")
  endforeach()
  set(logo "${PROJECT_SOURCE_DIR}/docs/images/logo.png")
  scfa_step(scfa_ui_archive DOES "Packing scfa-ui.nx2" BECAUSE "the interface reads its typeface and the logo from it"
    IN scfa_pack_zip "${SCFA_PACK_ZIP_PROGRAM}" ${faces} "${logo}" OUT "${SCFA_UI_ARCHIVE}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${SCFA_UI_FILES}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${SCFA_UI_FILES}/fonts" "${SCFA_UI_FILES}/textures/ui/launcher"
    COMMAND "${CMAKE_COMMAND}" -E copy ${faces} "${SCFA_UI_FILES}/fonts"
    COMMAND "${CMAKE_COMMAND}" -E copy "${logo}" "${SCFA_UI_FILES}/textures/ui/launcher/logo.png"
    COMMAND "${SCFA_PACK_ZIP_PROGRAM}" "${SCFA_UI_ARCHIVE}" --tree "${SCFA_UI_FILES}")
  return(PROPAGATE SCFA_UI_FILES SCFA_UI_ARCHIVE)
endfunction()

# Puts scfa-ui.nx2 in `directory`, the folder `target`'s executable is built into.
function(scfa_stage_ui_archive target directory)
  set(staged "${directory}/scfa-ui.nx2")
  scfa_step(${target}_ui_archive DOES "Putting scfa-ui.nx2 beside ${target}"
    BECAUSE "the program reads the interface's files from its own folder" IN scfa_ui_archive "${SCFA_UI_ARCHIVE}" OUT "${staged}"
    COMMAND "${CMAKE_COMMAND}" -E copy "${SCFA_UI_ARCHIVE}" "${staged}")
  add_dependencies(${target} ${target}_ui_archive)
endfunction()
