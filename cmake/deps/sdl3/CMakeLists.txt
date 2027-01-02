# SDL (zlib), static, for the Windows client (issue #407): the windows, input, clipboard,
# message boxes, file and folder pickers (platform/Window.h, src/platform/sdl) and the renderer
# the developer windows draw Dear ImGui with (src/platform/sdl/ToolWindow.cpp). dependencies/SDL3
# is the release archive, its row in cmake/settings/tools.cmake. The Linux client
# builds the same tree with its audio, for FAudio (cmake/deps/sdl3/with-audio.cmake).

set(_sdl "${SCFA_DEPENDENCIES_DIR}/SDL3")
if(NOT EXISTS "${_sdl}/CMakeLists.txt")
  message(FATAL_ERROR "SDL3 sources not found in ${_sdl} (configure with SCFA_FETCH_DEPENDENCIES=ON)")
endif()

# The game's sound is XACT and DirectSound on Windows for x86 and x64, the only ones that take this folder.
include("${CMAKE_CURRENT_LIST_DIR}/parts-that-the-game-uses.cmake")
scfa_sdl_parts(OFF)
scfa_add_library_folder("${_sdl}" "${PROJECT_BINARY_DIR}/deps/SDL3" EXCLUDE_FROM_ALL SYSTEM)
set_target_properties(SDL3-static PROPERTIES FOLDER "dependencies")
