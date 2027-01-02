// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/SCRIPTED_INPUT.md#decisions
// The pinned dummy driver has no CaptureMouse. Give it the same entry point as the desktop drivers. The two
// SCFA_SDL_Replace* entry points are ours in SDL (dependencies/patches/sdl3_scfa_script_mouse.patch), declared
// here as the internal entry points of Pointer.cpp are, so no header of SDL's inside is included.
#include "DummyMouseCapture.h"

#include <SDL3/SDL.h>
#include <string_view>

using MouseCapture = bool (*)(SDL_Window*);
using RelativeMode = bool (*)(bool);
extern "C" MouseCapture SCFA_SDL_ReplaceMouseCapture(MouseCapture capture);
extern "C" RelativeMode SCFA_SDL_ReplaceRelativeMouseMode(RelativeMode mode);

namespace scripted_input
{
  DummyMouseCapture::DummyMouseCapture()
  {
    const auto* const driver = SDL_GetCurrentVideoDriver();
    if (!driver || std::string_view{driver} != "dummy") {
      return;
    }
    takes = drops = 0;
    previous = SCFA_SDL_ReplaceMouseCapture([](SDL_Window* const window) {
      if (window) {
        ++takes;
      } else {
        ++drops;
      }
      return true;
    });
    installed = true;
  }

  DummyMouseCapture::~DummyMouseCapture()
  {
    if (installed) {
      SCFA_SDL_ReplaceMouseCapture(previous);
    }
  }

  DummyRelativeMouse::DummyRelativeMouse(
    const unsigned refusals
  )
  {
    const auto* const driver = SDL_GetCurrentVideoDriver();
    if (!driver || std::string_view{driver} != "dummy") {
      return;
    }
    refuses = refusals;
    releases = 0;
    on = false;
    previous = SCFA_SDL_ReplaceRelativeMouseMode([](const bool enabled) {
      if (!enabled && (++releases, refuses > 0)) {
        --refuses;
        return SDL_SetError("the test's driver refuses");
      }
      on = enabled;
      return true;
    });
    installed = true;
  }

  DummyRelativeMouse::~DummyRelativeMouse()
  {
    if (installed) {
      SCFA_SDL_ReplaceRelativeMouseMode(previous);
    }
  }
} // namespace scripted_input
