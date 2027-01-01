include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The file with the Lua interpreter, whose instructions jump to each other through a table: it alone goes without the part
# of the profile that would guess the next one, on every system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../options/lua-interpreter-sources.cmake")

# Gives the row interpreter-jumps of cmake/settings/fast.cmake to the interpreter's files in <target>.
function(scfa_set_lua_interpreter_options target)
  scfa_options_for(options compile interpreter)
  scfa_lua_interpreter_sources(sources)
  foreach(source IN LISTS sources)
    set_property(SOURCE "${PROJECT_SOURCE_DIR}/src/${source}" TARGET_DIRECTORY ${target}
      APPEND PROPERTY COMPILE_OPTIONS ${options})
  endforeach()
endfunction()
