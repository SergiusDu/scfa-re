# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Builds the input source which keeps scripted mouse buttons separate from hardware buttons.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_add_scripted_mouse_source)
  scfa_target(scfa_scripted_mouse_source KIND STATIC EXCLUDE_FROM_ALL
    FOR "receives the game's scripted mouse input" SOURCES MouseSource.cpp)
  target_link_libraries(scfa_scripted_mouse_source PRIVATE scfa_codegen SDL3::SDL3-static)
  scfa_ours(scfa_scripted_mouse_source)
  set_target_properties(scfa_scripted_mouse_source PROPERTIES FOLDER "Platform/SDL")
endfunction()

scfa_add_scripted_mouse_source()
