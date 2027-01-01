include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1256
#
# What of SDL3 is built, said once for every system. An option that nobody says stays on, and SDL's configure then takes what
# this computer happens to have: libusb of Homebrew came into the macOS game that way.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Switches off what the game does not start (it asks SDL_Init for the window, the events and the sound), and the sound too for
# <sound> OFF. The power subsystem stays on: a computer with a battery starts on the Balanced preset (src/platform/Power.h).
function(scfa_sdl_parts sound)
  foreach(part IN ITEMS SHARED TEST_LIBRARY TESTS EXAMPLES INSTALL CAMERA JOYSTICK HAPTIC SENSOR HIDAPI)
    set(SDL_${part} OFF CACHE BOOL "" FORCE)
  endforeach()
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_AUDIO ${sound} CACHE BOOL "" FORCE)
endfunction()
