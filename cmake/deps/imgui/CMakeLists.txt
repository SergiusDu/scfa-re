# Dear ImGui, docking branch (MIT, LICENSE.txt in the tree). dependencies/imgui is the tag's
# source archive, its row in cmake/settings/tools.cmake.
#
#   scfa_imgui_core  the core, shared by both users below
#   scfa_imgui       + the Win32 platform backend: the map editor's panels (src/editor), which it
#                   draws through its own gal renderer (src/editor/ui/EdImGuiRenderer.cpp). Windows.
#   scfa_imgui_sdl   + the SDL3 platform backend and SDL's renderer: the developer windows
#                   (src/platform/sdl/ToolWindow.cpp, issue #412), on every platform.
#
# The SDL3 targets (cmake/deps/sdl3, cmake/deps/sdl3/with-audio.cmake) are named, not required here.

# Declares the targets above from the sources of the release.
function(scfa_add_imgui)
set(_imgui "${SCFA_DEPENDENCIES_DIR}/imgui")
if(NOT EXISTS "${_imgui}/imgui.cpp")
  message(STATUS "Dependencies: Dear ImGui not found in ${_imgui}; the map editor and the developer windows are not built")
  return()
endif()

scfa_target(scfa_imgui_core KIND STATIC FOR "the core of Dear ImGui, shared by the map editor and the developer windows" SOURCES
  "${_imgui}/imgui.cpp"
  "${_imgui}/imgui_demo.cpp"
  "${_imgui}/imgui_draw.cpp"
  "${_imgui}/imgui_tables.cpp"
  "${_imgui}/imgui_widgets.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/scfa_imgui_hooks.cpp")
target_include_directories(scfa_imgui_core SYSTEM PUBLIC "${_imgui}" "${_imgui}/backends" "${CMAKE_CURRENT_SOURCE_DIR}")
# The test-engine item hooks (scfa_imgui_hooks.cpp): every item's box and a widget's label, for the map editor's click
# sweep and layout check. ImGui calls them only while a context's TestEngineHookItems is set.
target_compile_definitions(scfa_imgui_core PRIVATE IMGUI_ENABLE_TEST_ENGINE)
# 32-bit indices: the editor's renderer reads them from a structured buffer of uint; SDL's renderer
# takes either size.
target_compile_definitions(scfa_imgui_core PUBLIC "ImDrawIdx=unsigned int" IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_imgui_core PRIVATE -w)
  set_target_properties(scfa_imgui_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
  target_compile_options(scfa_imgui_core PRIVATE -w)
  target_link_libraries(scfa_imgui_core PRIVATE scfa_codegen)
endif()
set_target_properties(scfa_imgui_core PROPERTIES FOLDER "dependencies")

if(NOT SCFA_PLATFORM_POSIX)
  # The editor's panels draw their text through FreeType with hinting (misc/freetype; the editor sets the loader).
  scfa_target(scfa_imgui KIND STATIC FOR "the map editor's panels, with Dear ImGui's Win32 backend" SOURCES "${_imgui}/backends/imgui_impl_win32.cpp" "${_imgui}/misc/freetype/imgui_freetype.cpp")
  target_compile_options(scfa_imgui PRIVATE -w)
  target_link_libraries(scfa_imgui PRIVATE scfa_codegen)
  target_link_libraries(scfa_imgui PUBLIC scfa_imgui_core dwmapi scfa_freetype)
  set_target_properties(scfa_imgui PROPERTIES FOLDER "dependencies")
endif()

scfa_target(scfa_imgui_sdl KIND STATIC FOR "the developer windows, with Dear ImGui's SDL3 backend" SOURCES
  "${_imgui}/backends/imgui_impl_sdl3.cpp"
  "${_imgui}/backends/imgui_impl_sdlrenderer3.cpp")
target_link_libraries(scfa_imgui_sdl PUBLIC scfa_imgui_core SDL3::SDL3-static)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_imgui_sdl PRIVATE -w)
  set_target_properties(scfa_imgui_sdl PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
  target_compile_options(scfa_imgui_sdl PRIVATE -w)
  target_link_libraries(scfa_imgui_sdl PRIVATE scfa_codegen)
endif()
set_target_properties(scfa_imgui_sdl PROPERTIES FOLDER "dependencies")
endfunction()

scfa_add_imgui()
