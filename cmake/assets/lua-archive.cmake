# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# scfa-lua.nx2: FAF UI Lua that scfa-re ships until FAF releases it (data/fa-lua, written by
# tools/fa-lua/refresh.cmake; the engine side is src/moho/misc/ScfaLuaOverrides.h). The archive is a
# zip of manifest.txt and files/, packed again whenever one of them changes, and copied next to
# the executable of every target passed to scfa_stage_fa_lua_archive.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/made-for-this-computer.cmake")
function(scfa_add_fa_lua_archive)
  # The release workflow packs files it refreshed that night, kept outside data/fa-lua: replacing the
  # tracked files would make the build "-dirty" (cmake/engine/build-info.cmake, issue #525).
  set(SCFA_FA_LUA_DIR "${PROJECT_SOURCE_DIR}/data/fa-lua" CACHE PATH "The manifest.txt and files/ that scfa-lua.nx2 is packed from")
  file(TO_CMAKE_PATH "${SCFA_FA_LUA_DIR}" _scfa_fa_lua_dir) # backslashes: PowerShell's $PWD, in the Windows release job
  set_property(CACHE SCFA_FA_LUA_DIR PROPERTY VALUE "${_scfa_fa_lua_dir}")
  if(NOT EXISTS "${_scfa_fa_lua_dir}/manifest.txt")
    scfa_fault(file-stays FOUND "SCFA_FA_LUA_DIR has no ${_scfa_fa_lua_dir}/manifest.txt"
      NEEDED "the manifest of the Lua archive" NEXT "Set SCFA_FA_LUA_DIR to a folder with its manifest and files")
  endif()
  set(SCFA_FA_LUA_ARCHIVE "${PROJECT_BINARY_DIR}/fa-lua/scfa-lua.nx2")
  scfa_glob_pattern(_scfa_pattern "${_scfa_fa_lua_dir}")
  file(GLOB_RECURSE _scfa_fa_lua_files CONFIGURE_DEPENDS "${_scfa_pattern}/files/*")

  # Sorted names and a fixed time stamp (scfa_pack_zip), so the same files give the same archive.
  list(SORT _scfa_fa_lua_files)
  set(_scfa_fa_lua_entries "manifest.txt")
  foreach(_file IN LISTS _scfa_fa_lua_files)
    file(RELATIVE_PATH _entry "${_scfa_fa_lua_dir}" "${_file}")
    list(APPEND _scfa_fa_lua_entries "${_entry}")
  endforeach()

  # Not `cmake -E tar --format=zip`: its entries leave their sizes to a data descriptor, which the
  # engine's zip reader skips, as the shipped game's does (tools/fa-lua/pack_zip.cpp).
  scfa_builds_for_another_system(build_for_host)
  if(build_for_host)
    scfa_program_for_this_computer(scfa_pack_zip SCFA_PACK_ZIP_PROGRAM FOR "packs the archives that the game reads"
      SOURCES "${PROJECT_SOURCE_DIR}/tools/fa-lua/pack_zip.cpp")
  else()
    scfa_target(scfa_pack_zip KIND EXECUTABLE FOR "packs the archives that the game reads"
      SOURCES "${PROJECT_SOURCE_DIR}/tools/fa-lua/pack_zip.cpp")
    scfa_ours(scfa_pack_zip)
    set_target_properties(scfa_pack_zip PROPERTIES FOLDER "Tools")
    set(SCFA_PACK_ZIP_PROGRAM "$<TARGET_FILE:scfa_pack_zip>")
  endif()
  scfa_step(scfa_fa_lua_archive DOES "Packing scfa-lua.nx2" BECAUSE "the game reads the fixed Lua from this archive"
    IN scfa_pack_zip "${SCFA_PACK_ZIP_PROGRAM}" "${_scfa_fa_lua_dir}/manifest.txt" ${_scfa_fa_lua_files}
    OUT "${SCFA_FA_LUA_ARCHIVE}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${PROJECT_BINARY_DIR}/fa-lua"
    COMMAND "${SCFA_PACK_ZIP_PROGRAM}" "${SCFA_FA_LUA_ARCHIVE}" "${_scfa_fa_lua_dir}" ${_scfa_fa_lua_entries})
  return(PROPAGATE SCFA_FA_LUA_ARCHIVE SCFA_PACK_ZIP_PROGRAM)
endfunction()

# Puts the archive in `directory` (the folder `target`'s executable is built into) on every build,
# also when only the Lua changed and the executable isn't linked again.
function(scfa_stage_fa_lua_archive target directory)
  set(_staged "${directory}/scfa-lua.nx2")
  scfa_step(${target}_fa_lua DOES "Putting scfa-lua.nx2 beside ${target}"
    BECAUSE "the program reads the fixed Lua from its own folder" IN scfa_fa_lua_archive "${SCFA_FA_LUA_ARCHIVE}" OUT "${_staged}"
    COMMAND "${CMAKE_COMMAND}" -E copy "${SCFA_FA_LUA_ARCHIVE}" "${_staged}")
  add_dependencies(${target} ${target}_fa_lua)
endfunction()
