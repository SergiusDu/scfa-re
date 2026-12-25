# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# In a file of its own: cmake/deps asks it too where SCFA_FETCH_DEPENDENCIES=OFF leaves cmake/deps/dependencies.cmake out.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers


# Sets <folder> to where the library <name> is: a folder of somebody's own, which <variable> or the environment names and
# nothing here changes, or dependencies/<name>. Sets <ours> to ON for the second. The usual folder is never kept in the
# cache: it would look like somebody's own at the next configure, and the library would stay at its old release. A build
# folder that has it there from before loses it. https://github.com/Draiget/scfa-re/issues/884
function(scfa_library_folder folder ours name variable)
  set(own "")
  if(DEFINED ENV{${variable}})
    file(TO_CMAKE_PATH "$ENV{${variable}}" own)
  elseif(DEFINED ${variable})
    set(own "${${variable}}")
  endif()
  set(usual "${SCFA_DEPENDENCIES_DIR}/${name}")
  set(build "${CMAKE_CURRENT_BINARY_DIR}") # of a script: where it was started
  if(NOT CMAKE_SCRIPT_MODE_FILE)
    set(build "${PROJECT_BINARY_DIR}")
  endif()
  # One folder has many spellings: with a slash at its end, from the build folder, or with other capitals on Windows.
  foreach(one IN ITEMS "${own}" "${usual}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../dependencies/${name}")
    if(NOT one STREQUAL "")
      cmake_path(ABSOLUTE_PATH one BASE_DIRECTORY "${build}" NORMALIZE) # it need not be there yet
      string(REGEX REPLACE "(.)/$" "\\1" one "${one}")
      if(CMAKE_HOST_WIN32)
        string(TOLOWER "${one}" one)
      endif()
    endif()
    list(APPEND spelled "x${one}")
  endforeach()
  list(POP_FRONT spelled mine)
  if(mine STREQUAL "x" OR mine IN_LIST spelled)
    unset(${variable} CACHE)
    set(${folder} "${usual}" PARENT_SCOPE)
    set(${ours} ON PARENT_SCOPE)
  else()
    set(${variable} "${own}" CACHE PATH "Somebody's own folder of ${name}" FORCE) # Ninja configures without the environment
    set(${folder} "${own}" PARENT_SCOPE)
    set(${ours} OFF PARENT_SCOPE)
  endif()
endfunction()
