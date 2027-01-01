# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
# https://github.com/Draiget/scfa-re/blob/master/docs/development/SCRIPTED_INPUT.md#how-to-change-it
# Paths relative to src/. The client, the macOS loader probe and the scripted-input fixture
# compile the same providers. Keep their order at the original registration in src/sources.cmake.
include_guard(GLOBAL)

function(scfa_scripted_input_sources out)
  set(sources
  platform/sdl/TestInput.cpp
  platform/sdl/scripted-input/Arguments.cpp
  platform/sdl/scripted-input/Clipboard.cpp
  platform/sdl/scripted-input/Keyboard.cpp
  platform/sdl/scripted-input/NativeMouse.cpp
  platform/sdl/scripted-input/Pointer.cpp
  platform/sdl/scripted-input/Targets.cpp)
  if(ARGN STREQUAL "FROM_CHECKOUT")
    list(TRANSFORM sources PREPEND src/)
  endif()
  set(${out} "${sources}" PARENT_SCOPE)
endfunction()
