include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The folder `scfa` beside the game: a copy of data/scfa, which the engine mounts at /scfa (AppendEngineHookFolder in
# src/moho/misc/StartupHelpers.cpp) in place of the scfa.nx2 that the program carries, so an edited file there is used without
# building again (docs/graphics/RENDERER_BACKENDS.md).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# Sets <out> to the files below <folder>, and before them a file of the build folder that holds their names. Ninja looks at
# the files that are there: it runs nothing for one that is gone, nor for a new one that is older than its last run.
function(scfa_files_and_their_names out folder)
  scfa_glob_pattern(pattern "${folder}")
  file(GLOB_RECURSE files CONFIGURE_DEPENDS RELATIVE "${folder}" "${pattern}/*")
  list(SORT files)
  cmake_path(GET folder FILENAME name)
  set(names "${PROJECT_BINARY_DIR}/generated/files-of-${name}.txt")
  list(JOIN files "\n" text)
  scfa_write("${names}" CONTENT "${text}\n" WHY "a step that reads the folder runs again when a file is added or gone")
  list(TRANSFORM files PREPEND "${folder}/")
  set(${out} "${names}" ${files} PARENT_SCOPE)
endfunction()

# Puts data/scfa beside <target>, in <directory>/scfa, when a file of it was changed, added or removed, or the copy is gone,
# also when the program is not linked again. The folder is replaced, not copied over: the engine takes each file in it for a
# hook of the FAF file of that path, one that data/scfa no longer has too.
# Test: tests/launch/data-folder.cmake
function(scfa_copy_engine_data_beside target directory)
  set(data "${PROJECT_SOURCE_DIR}/data/scfa")
  scfa_files_and_their_names(inputs "${data}")
  set(stamp "${PROJECT_BINARY_DIR}/generated/${target}-data.stamp")
  list(GET inputs 1 one) # its copy stands for all
  cmake_path(RELATIVE_PATH one BASE_DIRECTORY "${data}")
  set(one "${directory}/scfa/${one}")
  scfa_step(${target}_engine_data DOES "Putting data/scfa beside ${target}"
    BECAUSE "the engine reads its own Lua, effects and textures from there" IN ${inputs} OUT "${stamp}" "${one}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${directory}/scfa"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${data}" "${directory}/scfa"
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}" "${one}")
  add_dependencies(${target} ${target}_engine_data)
endfunction()
