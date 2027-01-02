# The map editor (.plans/map-editor): ScfaEditor_x64.exe (x64) / ScfaEditor.exe (x86).
#
# A program of its own on the engine's objects. It links scfa_engine as the engine tests do,
# so every engine object is linked in the same order as scfa_main's; the game's WinMain is
# among them, so the editor starts at its own main() (mainCRTStartup) instead.
#
# The editor runs the game's own app (CScApp) inside its own (editor/EdApp.cpp), limited to
# Direct3D 12 and Vulkan (moho::gAppRenderers); the other backends are linked but never created.

if(NOT TARGET scfa_imgui)
  message(STATUS "scfa_editor: Dear ImGui not found; the map editor is not built")
  return()
endif()

include(sources.cmake)
include(graph/presets/EmbedGraphs.cmake)
scfa_embed_terrain_graphs(_scfa_terrain_graph_files)
list(APPEND SCFA_EDITOR_SOURCES "${_scfa_terrain_graph_files}")
include(tools/data/EmbedData.cmake)
scfa_embed_editor_data(_scfa_editor_data_files)
list(APPEND SCFA_EDITOR_SOURCES "${_scfa_editor_data_files}")

include("${PROJECT_SOURCE_DIR}/cmake/programs/properties/shipped-program.cmake")
scfa_shipped_program(scfa_editor FOR "edits the game's maps and assets" SOURCES ${SCFA_EDITOR_SOURCES})
function(scfa_link_editor_window)
  set_target_properties(scfa_editor PROPERTIES WIN32_EXECUTABLE ON)
  if(SCFA_TARGET_ARCH STREQUAL "x64")
    set_target_properties(scfa_editor PROPERTIES OUTPUT_NAME ScfaEditor_x64)
  else()
    set_target_properties(scfa_editor PROPERTIES OUTPUT_NAME ScfaEditor)
  endif()
  target_link_libraries(scfa_editor PRIVATE scfa_engine scfa_imgui scfa_online)
  scfa_links_commit(scfa_editor BECAUSE "people get it, and its reports name the commit")
  # /memtrace names the call sites of what a play leaves behind (EdMemTrace.cpp).
  target_link_libraries(scfa_editor PRIVATE dbghelp)
  # Height images (tools/EdHeightFile.cpp) through the Windows imaging component; the file dialogs.
  target_link_libraries(scfa_editor PRIVATE ole32 comdlg32 winhttp crypt32 dwmapi)

  # The editor uses the game's window icon because it hosts the game's frame and viewport.
  set(_scfa_editor_app_dir "${CMAKE_CURRENT_SOURCE_DIR}/../moho/app")
  target_sources(scfa_editor PRIVATE "${_scfa_editor_app_dir}/MohoResources.rc")
endfunction()
scfa_link_editor_window()

# The older renderers' DLLs load only if something calls into them, which the editor never
# does: it starts on a machine without the June 2010 DirectX runtime (d3dx9_43.dll, as
# scfa_main's issue #317 delay-load), and Direct3D 9 is never loaded at all. Direct3D 11 stays
# usable on demand: Direct3D 12 and Vulkan decode textures on a private WARP device
# (scfa/gal/backends/common/ImageCodec).
scfa_target_takes(scfa_editor PRIVATE link old-renderers-late)
target_link_libraries(scfa_editor PRIVATE delayimp)

# With SCFA_SERVER_MODE scfa_engine's objects include the client's channel to the server
# (src/remote/client), which needs these, as scfa_main links them.
if(SCFA_SERVER_MODE)
  target_link_libraries(scfa_editor PRIVATE scfa_netchannel scfa_monocypher)
endif()

# DXC's DLLs and the engine's data (scfa.nx2), carried as the game carries them: Direct3D 12 and Vulkan compile their
# shaders with DXC.
include("${PROJECT_SOURCE_DIR}/cmake/assets/carried-in-windows-programs/carry-dxc-and-engine-data.cmake")
scfa_carry_dxc_and_engine_data(scfa_editor)
