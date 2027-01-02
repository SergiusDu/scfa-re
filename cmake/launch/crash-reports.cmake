include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reports of crashes and freezes that lie in a folder which is about to be deleted.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Moves the crash and freeze reports in the listed folders to the checkout's folder: nobody can make one again, and an
# issue needs it. scfa_crash_latest.txt is a second copy of one.
function(scfa_keep_crash_reports)
  scfa_with_folder(SCFA_WITH_FOLDER)
  scfa_lock("the checkout") # another `clean` may be giving out the same names
  get_property(folders GLOBAL PROPERTY SCFA_LISTED_FILES)
  scfa_glob_pattern(pattern "${SCFA_ROOT}")
  get_property(with GLOBAL PROPERTY SCFA_LISTED_WITH)
  if(with)
    scfa_glob_pattern(there "${SCFA_WITH_FOLDER}")
    file(GLOB builds RELATIVE "${SCFA_ROOT}" "${there}/build/*")
    list(APPEND folders ${builds})
    file(RELATIVE_PATH with "${SCFA_ROOT}" "${SCFA_WITH_FOLDER}") # `play` puts them there, as here
  endif()
  set(taken "")
  foreach(folder IN LISTS folders with)
    set(report "")
    # The game writes them beside itself, which is not the top of the build folder on every system.
    set(place "${folder}/${SCFA_GAME}")
    cmake_path(GET place PARENT_PATH place)
    if(folder STREQUAL "${with}")
      set(place "${with}")
    endif()
    cmake_path(ABSOLUTE_PATH place BASE_DIRECTORY "${SCFA_ROOT}" NORMALIZE OUTPUT_VARIABLE in_place)
    scfa_glob_pattern(in_place "${in_place}") # a pattern does not go up with ..
    file(GLOB files RELATIVE "${SCFA_ROOT}/${place}" "${in_place}/scfa_crash_[0-9]*.*"
      "${in_place}/scfa_freeze_[0-9]*.*")
    foreach(file IN LISTS files)
      string(REGEX MATCH "^(.*)(\\.[^.]*)$" file "${file}")
      set(type "${CMAKE_MATCH_2}")
      # A report and its dump differ in the type only, so they come one after the other, and stay a pair.
      scfa_matched(matched_1 1)
      if(NOT "${report}" STREQUAL "${matched_1}")
        scfa_matched(report 1)
        # The name has the second of the crash, which a report from another folder may share.
        set(name "${report}")
        set(number 1)
        while(TRUE)
          file(GLOB there "${pattern}/${name}.*")
          if(NOT there AND NOT name IN_LIST taken)
            break()
          endif()
          math(EXPR number "${number} + 1")
          set(name "${report}-${number}")
        endwhile()
        list(APPEND taken "${name}")
      endif()
      scfa_rename("${place}/${file}" "${name}${type}")
    endforeach()
  endforeach()
  scfa_unlock("the checkout")
endfunction()
