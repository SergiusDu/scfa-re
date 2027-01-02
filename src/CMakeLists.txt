# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The folder in which Windows makes the engine's objects and the programs that link them: the names of the objects, the
# settings of single files and the made files of the programs hold in one folder. The layers do the work, each once.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# ---- Engine objects ----
if(SCFA_CALL_HASH_BUILD)
  include("${PROJECT_SOURCE_DIR}/cmake/engine/call-hash-hooks.cmake")
  scfa_add_call_hash_hooks()
endif()
include("${PROJECT_SOURCE_DIR}/cmake/engine/objects/whole-engine-on-windows.cmake")
scfa_add_whole_engine()
include("${PROJECT_SOURCE_DIR}/cmake/engine/objects/whole-engine-cut-to-simulation.cmake")
scfa_add_simulation_from_whole_engine()

# ---- Files that the programs carry ----
include("${PROJECT_SOURCE_DIR}/cmake/assets/carried-in-windows-programs/pack-dxc-and-engine-data.cmake")
scfa_pack_dxc_and_engine_data()

# ---- Programs ----
include("${PROJECT_SOURCE_DIR}/cmake/programs/windows-client.cmake")
scfa_add_windows_client()
include("${PROJECT_SOURCE_DIR}/cmake/programs/headless.cmake")
scfa_add_headless()
if(SCFA_SERVER_MODE)
  include("${PROJECT_SOURCE_DIR}/cmake/programs/server.cmake")
  scfa_add_server()
  include("${PROJECT_SOURCE_DIR}/cmake/programs/live-headless.cmake")
  scfa_add_headless_live()
endif()
include("${PROJECT_SOURCE_DIR}/cmake/programs/tools.cmake")
scfa_add_registration_dump_of_simulation(scfa_sim)
scfa_links_commit(scfa_registration_dump_sim BECAUSE "the simulation alone has no archive on Windows. Only a check of ours builds it")
add_subdirectory(editor)
