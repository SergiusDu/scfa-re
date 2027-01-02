# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1114
#
# What of FFmpeg the game takes, for its configure script on each system: cmake/deps/ffmpeg/configured.cmake runs it in the
# build, and Generate.cmake here once for Windows. The movies of the game need these parts and no others:
# https://github.com/Draiget/scfa-re/blob/master/docs/graphics/SCFA_SFD_COMPATIBILITY.md#ffmpeg-dependency-and-build
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../sources.cmake")
scfa_source_folder(SCFA_FFMPEG_DIR ffmpeg) # its sources

set(SCFA_FFMPEG_OPTIONS
  --disable-autodetect # no library of the computer that builds is picked up
  --disable-x86asm --disable-everything --disable-programs --disable-doc --disable-network
  --enable-static --disable-shared
  --disable-avdevice --disable-avfilter
  --enable-avcodec --enable-avformat --enable-avutil --enable-swscale --enable-swresample
  --enable-decoder=mpeg1video,mpeg2video,adpcm_adx,mp1,mp2,mp3
  --enable-parser=mpegvideo,mpegaudio,adx
  # The game opens MPEG-PS. FFmpeg finds out with the others what the streams in it are.
  --enable-demuxer=mpegps,mpegvideo,adx,mp3
  --enable-protocol=file)

# The libraries, each after those that it needs.
set(SCFA_FFMPEG_LIBRARIES avutil swresample swscale avcodec avformat)

# Binds the generated Windows files to the FFmpeg inputs, the generator and the pinned compiler and system layer.
function(scfa_ffmpeg_inputs out tree)
  set(files configure libavcodec/allcodecs.c libavcodec/bitstream_filters.c libavcodec/hwaccels.h libavcodec/parsers.c
    libavformat/allformats.c libavformat/protocols.c)
  scfa_glob_pattern(pattern "${tree}")
  file(GLOB makefiles RELATIVE "${tree}" "${pattern}/ffbuild/*.mak" "${pattern}/lib*/Makefile"
    "${pattern}/lib*/*/Makefile" "${pattern}/lib*/*/*/Makefile")
  list(APPEND files ${makefiles})
  list(SORT files)
  scfa_tool_of(mingw WINDOWS mingw-w64 RELEASE)
  set(all "${SCFA_FFMPEG_OPTIONS}\nmingw-w64 ${mingw}\n")
  foreach(host IN ITEMS MACOS LINUX WINDOWS)
    scfa_tool_of(compiler ${host} llvm RELEASE)
    string(APPEND all "${host} LLVM ${compiler}\n")
  endforeach()
  foreach(file IN LISTS files)
    file(SHA256 "${tree}/${file}" digest)
    string(APPEND all "${digest}  ${file}\n")
  endforeach()
  set(recipe "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  scfa_glob_pattern(generated_pattern "${recipe}/generated")
  if(DEFINED CMAKE_SCRIPT_MODE_FILE)
    file(GLOB_RECURSE generated LIST_DIRECTORIES OFF RELATIVE "${recipe}" "${generated_pattern}/*")
  else()
    file(GLOB_RECURSE generated LIST_DIRECTORIES OFF RELATIVE "${recipe}" CONFIGURE_DEPENDS "${generated_pattern}/*")
  endif()
  foreach(file IN LISTS generated ITEMS Generate.cmake Makefiles.cmake Options.cmake)
    file(SHA256 "${recipe}/${file}" digest)
    string(APPEND all "${digest}  ${file}\n")
    if(NOT DEFINED CMAKE_SCRIPT_MODE_FILE)
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${recipe}/${file}")
    endif()
  endforeach()
  string(SHA256 all "${all}")
  set(${out} "${all}" PARENT_SCOPE)
endfunction()
