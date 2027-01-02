include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# https://github.com/Draiget/scfa-re/issues/407
#
# The sources of the application shell over SDL3 and of the touch controls: client only (src/sim_sources.cmake). Paths
# are relative to src/, in the order of the link, at whose end src/sources.cmake puts them.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/scripted-input/scripted-input-sources.cmake")

function(scfa_application_shell_sources out)
  scfa_scripted_input_sources(scripted_input)
  set(${out}
  platform/shell/Shell.cpp
  platform/Processors.cpp
  platform/sdl/WindowSdl.cpp
  platform/sdl/ToolWindow.cpp
  ${scripted_input}
  platform/sdl/MemorySdl.cpp
  platform/sdl/PowerSdl.cpp
  platform/speed/SpeedKeeper.cpp
  platform/windows/SpeedWindows.cpp
  platform/windows/ProcessorsWindows.cpp
  platform/windows/ProcessUsageWindows.cpp
  platform/windows/ProgramWatchWindows.cpp
  platform/Edid.cpp
  platform/windows/DisplayWindows.cpp
  platform/windows/WindowSdlWindows.cpp
  # The touch controls (issue #480, docs/playing/TOUCH_CONTROLS.md): the window system's touch host, the gestures, the touch
  # layer and the touch scheme Griff: client only (sim_sources.cmake).
  platform/sdl/TouchSdl.cpp
  platform/touch/Draft.cpp
  platform/touch/PageInput.cpp
  platform/touch/Rail.cpp
  platform/touch/Stroke.cpp
  platform/touch/TouchInput.cpp
  moho/ui/Griff.cpp
  moho/ui/GriffShown.cpp
  moho/ui/TouchHandlers.cpp
  moho/ui/TouchLayer.cpp
  moho/ui/TouchMenus.cpp
  moho/ui/TouchMouse.cpp
  PARENT_SCOPE)
endfunction()
