include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Makes our targets wait until the commands and the rows of options agree.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/rows/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/plan/plan.cmake")

function(scfa_register_program_link_settings target)
  set_property(GLOBAL APPEND PROPERTY SCFA_PROGRAM_LINK_SETTINGS "${target}")
endfunction()

# Sets <out> to what is compiled in the source folder <dir> and those below it, without the code of other projects.
function(_scfa_own_targets out dir)
  get_property(all DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
  set(own "")
  foreach(target IN LISTS all)
    get_target_property(type ${target} TYPE)
    if(type MATCHES "^(EXECUTABLE|(STATIC|SHARED|MODULE|OBJECT)_LIBRARY)$")
      list(APPEND own ${target})
    endif()
  endforeach()
  get_property(folders DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
  foreach(folder IN LISTS folders)
    foreach(others "${PROJECT_SOURCE_DIR}/cmake/deps" "${PROJECT_SOURCE_DIR}/dependencies" "${SCFA_DEPENDENCIES_DIR}")
      cmake_path(IS_PREFIX others "${folder}" NORMALIZE is_theirs)
      if(is_theirs)
        break()
      endif()
    endforeach()
    if(NOT is_theirs)
      _scfa_own_targets(below "${folder}")
      list(APPEND own ${below})
    endif()
  endforeach()
  set(${out} "${own}" PARENT_SCOPE)
endfunction()

# Lets a warning of the compiler or the linker stop the build of each target of ours: the rows BY a property.
function(_scfa_warnings_stop)
  scfa_settings_with(rows compile "${SCFA_SWITCHES_ON}" ours)
  scfa_settings_with(link_rows link "${SCFA_SWITCHES_ON}" programs)
  foreach(row IN LISTS rows link_rows)
    get_property(by GLOBAL PROPERTY "SCFA_SETTING_${row}_BY")
    if(by)
      set_property(TARGET ${ARGN} PROPERTY ${by} ON)
    endif()
  endforeach()
endfunction()

# Every build of a program or library of ours first looks whether the commands have the options of cmake/settings, on
# whatever way they were set. For the project's last line, when all of them are there.
function(scfa_check_settings)
  list(JOIN SCFA_SETTINGS_PLACE "+" place)
  list(JOIN SCFA_SWITCHES_ON "+" on)
  get_property(programs GLOBAL PROPERTY SCFA_PROGRAM_LINK_SETTINGS)
  list(REMOVE_DUPLICATES programs)
  list(JOIN programs "|" program_names)
  scfa_command_settings(files "${PROJECT_SOURCE_DIR}")
  set(stamp "${PROJECT_BINARY_DIR}/settings-checked.stamp")
  scfa_plan_validation(engine_check DOES "Checking the settings of the engine"
    BECAUSE "a target can build with flags that differ from the rows"
    OUT "${stamp}"
    IN ${files} "${PROJECT_BINARY_DIR}/compile_commands.json" "${PROJECT_BINARY_DIR}/build.ninja"
      "${PROJECT_SOURCE_DIR}/cmake/options/check-settings.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/settings.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/linked-programs.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/prove-switch-uniqueness.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/prove-stored-profiles.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/check-interpreter-commands.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/lua-interpreter-sources.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/base/text/literal-in-pattern.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/row-fields.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/check-rows.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/expression-rows.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/unknown-arguments.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/option-override.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/needed-options.cmake"
    COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}" "-DPLACE=${place}" "-DON=${on}" "-DPROGRAM_NAMES=${program_names}"
      "-DCONFIGURATION=$<CONFIG>"
      "-DPROFILE=${SCFA_PGO_PROFILE_USED}" "-DPROFILE_NAMES=${SCFA_PGO_NAMES_USED}" "-DSOURCE=${PROJECT_SOURCE_DIR}"
      "-DOPTION_OVERRIDE=${SCFA_OPTION_OVERRIDE}" -P "${PROJECT_SOURCE_DIR}/cmake/options/check-settings.cmake")
  _scfa_own_targets(targets "${PROJECT_SOURCE_DIR}")
  _scfa_warnings_stop(${targets})
  foreach(target IN LISTS targets)
    add_dependencies(${target} engine_check)
  endforeach()
endfunction()
