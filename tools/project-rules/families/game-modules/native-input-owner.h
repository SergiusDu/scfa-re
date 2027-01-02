// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The game's mouse, keyboard and touch input is read by the platform's input adapters alone.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "game-module-facts.h"

namespace architecture_check
{
  struct NativeInputOwner
  {
    using Facts = GameModuleFacts;
    static constexpr std::string_view id = "native-input-owner";
    static constexpr std::string_view consumer = "src/moho/renderer-control.cpp";
    static constexpr std::string_view window = "src/platform/sdl/WindowSdl.cpp";
    static constexpr std::string_view module = "src/input/InputEvent.h";

    static constexpr auto Use = [](std::string_view text, int line, std::string_view name) {
      return PlantedBreach<GameModuleSample>{{consumer, text, module}, {consumer, line, name}};
    };
    static constexpr std::array breaches{
      Use("SDL_PushEvent(&event);", 1, "SDL_PushEvent"),
      Use("SDL_PollEvent(&event);", 1, "SDL_PollEvent"),
      Use("\nauto currentKeys = &::SDL_GetKeyboardState;", 2, "SDL_GetKeyboardState"),
      Use("auto submit = &::SendInput;", 1, "SendInput"),
      Use("auto submit = &::PostMessageW;", 1, "PostMessageW"),
      Use("::GetAsyncKeyState(VK_SHIFT);", 1, "GetAsyncKeyState"),
      Use("::GetKeyState(VK_SHIFT);", 1, "GetKeyState"),
      Use("::GetCursorPos(&point);", 1, "GetCursorPos"),
      Use("auto query = &::CGEventSourceKeyState;", 1, "CGEventSourceKeyState"),
      Use("platform::window::sdl::QueueEvent(event);", 1, "QueueEvent"),
      Use("struct ShellDispatchTestAccess;", 1, "ShellDispatchTestAccess"),
      Use("WindowInputPoll::PollNextShellEvent(event);", 1, "PollNextShellEvent"),
      Use("InputPollReceipt::PollObservedWindowEvent(event, receipt);", 1, "PollObservedWindowEvent"),
      Use("WindowInputPoll::PollEventWithAcquisition(event, acquisition, reserve);", 1, "PollEventWithAcquisition"),
      Use("WindowPollTestAccess::PollTranslated(event);", 1, "WindowPollTestAccess"),
      // An owner of one call is none of another.
      PlantedBreach<GameModuleSample>{
        {window,
         "SDL_PollEvent(&event);\nSDL_WaitEvent(&event);",
         module,
         "scfa_native_input_owner(src/platform/sdl/WindowSdl.cpp SDL_PollEvent)"},
        {window, 2, "SDL_WaitEvent"}
      },
      PlantedBreach<GameModuleSample>{
        {window, "", module, "scfa_native_input_owner(src/platform/sdl/WindowSdl.cpp SDL_PollEvent)"},
        {kNativeInputOwners, 1, "nothing there uses"}
      },
      PlantedBreach<GameModuleSample>{
        {consumer, "", module, "scfa_native_input_owner(src/platform/sdl/Gone.cpp SDL_PollEvent)"},
        {kNativeInputOwners, 1, "src/platform/sdl/Gone.cpp"}
      }
    };
    static constexpr std::array clean{
      GameModuleSample{
        window,
        "SDL_PollEvent(&event);\nSDL_PushEvent(&notification);",
        module,
        "scfa_native_input_owner(src/platform/sdl/WindowSdl.cpp SDL_PollEvent SDL_PushEvent)"
      },
      GameModuleSample{consumer, "UserNotification::Register();", module},
      GameModuleSample{consumer, "// SDL_PollEvent(&event);\nauto text = \"SDL_PollEvent\";", module},
      // Before the input module is there, the engine reads its input as it did.
      GameModuleSample{
        consumer,
        "SDL_PollEvent(&event);",
        {},
        "scfa_native_input_owner(src/platform/sdl/Gone.cpp SDL_PollEvent)"
      },
      GameModuleSample{"tests/planted.cpp", "SDL_PollEvent(&event);", module}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
