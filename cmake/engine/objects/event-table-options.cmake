include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The files with the tables of window events, whose macros cast each handler to the one type that the tables hold: they are
# compiled without the warning about it, on every system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")

# Gives the row event-tables of cmake/settings/strict.cmake to those files, SCFA_EVENT_TABLE_SOURCES, in <target>.
function(scfa_set_event_table_options target)
  scfa_options_for(options compile event-tables)
  foreach(source IN LISTS SCFA_EVENT_TABLE_SOURCES)
    set_property(SOURCE "${PROJECT_SOURCE_DIR}/src/${source}" TARGET_DIRECTORY ${target}
      APPEND PROPERTY COMPILE_OPTIONS ${options})
  endforeach()
endfunction()
