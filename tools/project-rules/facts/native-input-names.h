// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The calls that read or send mouse, keyboard and touch input, and those that hand a platform event on.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include <algorithm>
#include <array>
#include <string_view>

namespace architecture_check
{
  /** Sorted, so that a reader finds a word by halves. */
  inline constexpr auto kNativeInputNames = std::to_array<std::string_view>({
    "CGEventPost",
    "CGEventPostToPid",
    "CGEventSourceButtonState",
    "CGEventSourceKeyState",
    "CGEventTapPostEvent",
    "GetAsyncKeyState",
    "GetCursorPos",
    "GetKeyState",
    "GetKeyboardState",
    "GetRawInputBuffer",
    "GetRawInputData",
    "PollEventWithAcquisition",
    "PollNextShellEvent",
    "PollObservedWindowEvent",
    "PollTranslatedForTest",
    "PostMessage",
    "PostMessageA",
    "PostMessageW",
    "PostThreadMessage",
    "PostThreadMessageA",
    "PostThreadMessageW",
    "QueueEvent",
    "RegisterRawInputDevices",
    "SDL_AddEventWatch",
    "SDL_FilterEvents",
    "SDL_FlushEvent",
    "SDL_FlushEvents",
    "SDL_GetEventFilter",
    "SDL_GetGamepadAxis",
    "SDL_GetGamepadButton",
    "SDL_GetGlobalMouseState",
    "SDL_GetJoystickAxis",
    "SDL_GetJoystickButton",
    "SDL_GetKeyboardState",
    "SDL_GetModState",
    "SDL_GetMouseState",
    "SDL_GetRelativeMouseState",
    "SDL_GetTouchFingers",
    "SDL_PeepEvents",
    "SDL_PollEvent",
    "SDL_PumpEvents",
    "SDL_PushEvent",
    "SDL_RegisterEvents",
    "SDL_RemoveEventWatch",
    "SDL_SendKeyboardKey",
    "SDL_SendMouseButtonClicks",
    "SDL_SendMouseMotion",
    "SDL_SetEventFilter",
    "SDL_WaitEvent",
    "SDL_WaitEventTimeout",
    "SendInput",
    "SendMessage",
    "SendMessageA",
    "SendMessageCallback",
    "SendMessageCallbackA",
    "SendMessageCallbackW",
    "SendMessageTimeout",
    "SendMessageTimeoutA",
    "SendMessageTimeoutW",
    "SendMessageW",
    "SendNotifyMessage",
    "SendNotifyMessageA",
    "SendNotifyMessageW",
    "ShellDispatchTestAccess",
    "ShellEventDelivery",
    "WindowPollTestAccess",
    "XQueryKeymap",
    "XQueryPointer",
    "XSendEvent",
    "XTestFakeButtonEvent",
    "XTestFakeKeyEvent",
    "XTestFakeMotionEvent",
    "keybd_event",
    "mouse_event",
  });
  static_assert(std::ranges::is_sorted(kNativeInputNames));

  constexpr bool IsNativeInputName(
    const std::string_view word
  )
  {
    return std::ranges::binary_search(kNativeInputNames, word);
  }
} // namespace architecture_check
