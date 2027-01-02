include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# FFmpeg as the static libraries that CMake compiles for the Windows game: the player of the SFD movies
# (src/moho/movie/sfd) takes it into the program, which then needs no DLL of it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")

# Adds the target FFmpeg::FFmpeg, whose libraries get the code generation rules of every other library.
function(scfa_add_ffmpeg_static)
  add_subdirectory("${PROJECT_SOURCE_DIR}/cmake/deps/ffmpeg" "${PROJECT_BINARY_DIR}/dependencies/ffmpeg")
  scfa_options_for(options compile ffmpeg)
  foreach(library IN LISTS SCFA_FFMPEG_TARGETS)
    target_link_libraries(${library} PRIVATE scfa_codegen)
    target_compile_options(${library} PRIVATE ${options})
  endforeach()
endfunction()
