include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The folder `scfa` beside the game: a copy of data/scfa, which the engine mounts at /scfa (AppendEngineHookFolder in
# src/moho/misc/StartupHelpers.cpp) in place of the scfa.nx2 that the program carries, so an edited file there is used without
# building again (docs/graphics/RENDERER_BACKENDS.md).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# Puts data/scfa beside <target>, in <directory>/scfa, behind each link. The folder is replaced, not copied over: the engine
# takes each file in it for a hook of the FAF file of that path, one that data/scfa no longer has too.
function(scfa_copy_engine_data_beside target directory)
  scfa_step(${target}_engine_data DOES "Putting data/scfa beside ${target}"
    BECAUSE "the engine reads its own Lua, effects and textures from there" AFTER ${target}
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${directory}/scfa"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/scfa" "${directory}/scfa")
endfunction()
