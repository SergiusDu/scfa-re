// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/SCRIPTED_INPUT.md#decisions
#include "MouseSource.h"

extern "C" SDL_MouseID SCFA_SDL_ReserveScriptMouse();
extern "C" SDL_MouseButtonFlags SCFA_SDL_ScriptMouseButtons(SDL_MouseID id);

namespace platform::window::test::steps
{
  SDL_MouseID ScriptMouseId()
  {
    // Keep one source across gestures. SDL retains each source until the mouse subsystem shuts down.
    static SDL_MouseID script = 0;
    if (script == 0) {
      script = SCFA_SDL_ReserveScriptMouse();
    }
    return script;
  }

  SDL_MouseButtonFlags ScriptMouseButtons()
  {
    // SDL_GetMouseState merges every device. GetMouseInputSource in SDL_mouse.c will take an up
    // from any of them if the named source no longer owns this button.
    return SCFA_SDL_ScriptMouseButtons(ScriptMouseId());
  }
} // namespace platform::window::test::steps
