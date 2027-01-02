include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1256
#
# What of SDL3 is built, said once for every system. An option that nobody says stays on, and SDL's configure then takes what
# this computer happens to have: libusb of Homebrew came into the macOS game that way.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Switches off what the game does not start (it asks SDL_Init for the window, the events and the sound), and the sound too for
# <sound> OFF. The power subsystem stays on: a computer with a battery starts on the Balanced preset (src/platform/Power.h).
function(scfa_sdl_parts sound)
  foreach(part IN ITEMS SHARED TEST_LIBRARY TESTS EXAMPLES INSTALL CAMERA JOYSTICK HAPTIC SENSOR HIDAPI
      JACK SNDIO FRIBIDI LIBTHAI IBUS LIBURING) # the last line: of Linux, what tools/linux/toolchain.sh does not install
    set(SDL_${part} OFF CACHE BOOL "" FORCE)
  endforeach()
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_AUDIO ${sound} CACHE BOOL "" FORCE)
endfunction()

# Stops the configure when a part that is on found no headers: SDL leaves it out in silence, and the same commit gave another
# program on another computer. <folder> is the one that SDL was added from.
function(scfa_check_sdl_parts folder)
  # Elsewhere, and on Android, all of them are in the system's SDK, without which nothing builds.
  if(NOT SCFA_PLATFORM_LINUX OR SCFA_PLATFORM_ANDROID)
    return()
  endif()
  set(missing "")
  foreach(part IN ITEMS ALSA PULSEAUDIO PIPEWIRE DBUS LIBUDEV KMSDRM WAYLAND WAYLAND_LIBDECOR X11 X11_XCURSOR X11_XDBE
                        X11_XFIXES X11_XINPUT X11_XRANDR X11_XSCRNSAVER X11_XSHAPE X11_XSYNC X11_XTEST)
    get_directory_property(found DIRECTORY "${folder}" DEFINITION HAVE_${part})
    if(NOT found)
      list(APPEND missing ${part})
    endif()
  endforeach()
  if(missing)
    list(JOIN missing ", " missing)
    scfa_fault(option-effect FOUND "SDL3 found no headers for ${missing} on this computer, and the game would do without"
      NEEDED "the packages that tools/linux/toolchain.sh --client installs where there is apt"
      NEXT "Run that script, or install the packages of your system for its list. Then configure with --fresh")
  endif()
endfunction()
