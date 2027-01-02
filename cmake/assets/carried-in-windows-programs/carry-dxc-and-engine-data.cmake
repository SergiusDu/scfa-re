include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Has a program for Windows carry DXC and the engine's own data, which pack-dxc-and-engine-data.cmake has packed. The engine
# unpacks them once (src/scfa/core/utils/EmbeddedFiles.h).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Gives <program> the resource script, compiled again when an archive has changed.
function(scfa_carry_dxc_and_engine_data program)
  get_target_property(script scfa_dxc_pack SCFA_CARRIED_SCRIPT)
  get_target_property(archives scfa_dxc_pack SCFA_CARRIED_ARCHIVES)
  target_sources(${program} PRIVATE "${script}")
  set_source_files_properties("${script}" TARGET_DIRECTORY ${program} PROPERTIES OBJECT_DEPENDS "${archives}")
  get_target_property(folder ${program} SOURCE_DIR)
  get_target_property(folder_of_archives scfa_dxc_pack SOURCE_DIR)
  if(NOT folder STREQUAL folder_of_archives) # there CMake does not know what makes the archives
    add_dependencies(${program} scfa_dxc_pack scfa_engine_data_pack)
  endif()
endfunction()
