# scfa.nx2: the engine's own data in one archive, carried inside the Windows executable (issue #700). FAF Develop
# delivers one file, so the data comes with the exe: the engine's Lua hooks and modules and its effect files
# (data/scfa), and the interface's typeface and logo that scfa-ui.nx2 holds (cmake/assets/ui-archive.cmake).
# Exe and data then come from the same commit. The engine unpacks it once and mounts it at /scfa when no `scfa`
# folder is next to the exe (moho/misc/StartupHelpers.cpp, AppendEngineHookFolder; scfa/core/utils/EmbeddedFiles.h).
#
# The archive is written by scfa_pack_zip (stored entries, sorted names, one fixed time) and wrapped in a
# zstd-compressed tar, as the DXC DLLs are (issue #315), so the same files give the same bytes and players keep the
# copy they unpacked until the data changes.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/lua-archive.cmake") # scfa_pack_zip
include("${CMAKE_CURRENT_LIST_DIR}/ui-archive.cmake") # SCFA_UI_ARCHIVE, SCFA_UI_FILES

# Packs scfa.nx2 into `directory` and sets `out_var` to the zstd-compressed tar that holds it, for the resource.
function(scfa_pack_data_archive directory out_var)
  set(_data "${PROJECT_SOURCE_DIR}/data/scfa")
  scfa_glob_pattern(pattern "${_data}")
  file(GLOB_RECURSE _inputs CONFIGURE_DEPENDS "${pattern}/*")
  list(APPEND _inputs "${SCFA_UI_ARCHIVE}") # made in the same step as SCFA_UI_FILES
  # The tar holds only scfa.nx2, so it is packed in a folder of its own.
  set(_stage "${directory}/scfa-data")
  file(MAKE_DIRECTORY "${_stage}")
  set(_tar "${directory}/scfa.tar.zst")
  scfa_step(scfa_engine_data_pack DOES "Packing the engine's data (scfa.nx2) for the exe"
    BECAUSE "the programs carry it, so that exe and data come from one commit" IN scfa_pack_zip ${_inputs} OUT "${_tar}"
    COMMAND "${SCFA_PACK_ZIP_PROGRAM}" "${_stage}/scfa.nx2" --tree "${_data}" "${SCFA_UI_FILES}"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${_stage}"
      "${CMAKE_COMMAND}" -E tar cf "${_tar}" --zstd --format=gnutar --mtime=2000-01-01 scfa.nx2)
  set(${out_var} "${_tar}" PARENT_SCOPE)
endfunction()
