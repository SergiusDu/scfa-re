# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1114
#
# FFmpeg for Windows, as static libraries, from its unchanged sources. FFmpeg's own build needs make
# and a shell, which Windows has not, so CMake compiles here what its configure script and makefiles have said once (Generate.cmake). The other
# systems run these themselves (cmake/deps/ffmpeg/configured.cmake). The program takes FFmpeg::FFmpeg; SCFA_FFMPEG_TARGETS names
# the libraries, for options of the build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")

# Declares the FFmpeg libraries. Sets <targets_out> in the caller and <dir_out> to FFmpeg's folder, as the includer
# reads both after this file.
function(scfa_add_ffmpeg_on_windows targets_out dir_out)
include("${CMAKE_CURRENT_LIST_DIR}/Options.cmake")
set(tree "${SCFA_FFMPEG_DIR}")
if(NOT EXISTS "${tree}/FF_VERSION")
  scfa_fault(made-files FOUND "FFmpeg is not in ${tree}. It comes with: cmake -DSCFA_DEPENDENCIES_ONLY=ffmpeg -P cmake/deps/dependencies.cmake"
    NEEDED "the FFmpeg sources in ${tree}" NEXT "Bring them with the command above")
endif()
scfa_ffmpeg_inputs(inputs "${tree}")
scfa_tool_of(generated LIBRARY ffmpeg SHA256 generated)
if(NOT inputs STREQUAL generated)
  scfa_fault(made-files FOUND "This FFmpeg, or what the game takes of it, has other parts than cmake/deps/ffmpeg/generated was made \
for. Make it anew, and commit it: cmake -P cmake/deps/ffmpeg/Generate.cmake"
    NEEDED "generated/ made anew for this FFmpeg" NEXT "Make it anew with the command above, and commit it")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/generated/all/ffmpeg-sources.cmake")
set(arch "${SCFA_TARGET_ARCH}")

# In every configuration FFmpeg's own -O3, which generated/ has: it leaves out calls of parts that are switched off only when
# it is optimized, and does not link otherwise. No NDEBUG either, as in FFmpeg's build.
foreach(config IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set(CMAKE_C_FLAGS_${config} "")
endforeach()

# What the engine may include of the generated files, without config.h.
set(public "${CMAKE_CURRENT_BINARY_DIR}/include")
set(avconfig "${CMAKE_CURRENT_LIST_DIR}/generated/${arch}/libavutil/avconfig.h")
if(NOT EXISTS "${avconfig}") # the same for every processor
  set(avconfig "${CMAKE_CURRENT_LIST_DIR}/generated/all/libavutil/avconfig.h")
endif()
file(READ "${avconfig}" avconfig_text)
scfa_write("${public}/libavutil/avconfig.h" CONTENT "${avconfig_text}"
  WHY "what the engine may include of the generated files, without config.h")
# FFmpeg's makefile writes this one from the same file.
file(STRINGS "${tree}/FF_VERSION" version LIMIT_COUNT 1)
scfa_write("${CMAKE_CURRENT_BINARY_DIR}/own/libavutil/ffversion.h" CONTENT "#define FFMPEG_VERSION \"${version}\"\n"
  WHY "FFmpeg's makefile writes this one from the same file")

# Sets <out> to a list of generated/all/ffmpeg-sources.cmake.
function(scfa_ffmpeg_list out name)
  if(DEFINED SCFA_FFMPEG_${name}_${arch})
    set(${out} "${SCFA_FFMPEG_${name}_${arch}}" PARENT_SCOPE)
  else()
    set(${out} "${SCFA_FFMPEG_${name}}" PARENT_SCOPE)
  endif()
endfunction()

scfa_ffmpeg_list(definitions DEFINITIONS)
scfa_ffmpeg_list(folders FOLDERS)
scfa_ffmpeg_list(options COMPILE)
# FFmpeg writes the names of its sources into the program: from here on, not with a folder of whoever has built it.
list(APPEND options "-ffile-prefix-map=${tree}/=dependencies/ffmpeg/")
list(TRANSFORM folders PREPEND "${tree}/")
set(SCFA_FFMPEG_TARGETS "")
foreach(library IN LISTS SCFA_FFMPEG_LIBRARIES)
  scfa_ffmpeg_list(sources ${library}_SOURCES)
  scfa_ffmpeg_list(system ${library}_SYSTEM)
  list(TRANSFORM sources PREPEND "${tree}/")
  scfa_target(ffmpeg_${library} KIND STATIC FOR "FFmpeg's ${library} library, from its unchanged sources" SOURCES ${sources})
  set_target_properties(ffmpeg_${library} PROPERTIES OUTPUT_NAME ${library} FOLDER "dependencies/ffmpeg")
  target_include_directories(ffmpeg_${library}
    PRIVATE "${CMAKE_CURRENT_LIST_DIR}/generated/${arch}" "${CMAKE_CURRENT_LIST_DIR}/generated/all"
      "${CMAKE_CURRENT_BINARY_DIR}/own" "${tree}" ${folders}
    INTERFACE "${tree}" "${public}")
  target_compile_definitions(ffmpeg_${library} PRIVATE ${definitions} HAVE_AV_CONFIG_H BUILDING_${library})
  target_compile_options(ffmpeg_${library} PRIVATE ${options})
  target_link_libraries(ffmpeg_${library} PUBLIC ${SCFA_FFMPEG_TARGETS} ${system})
  list(PREPEND SCFA_FFMPEG_TARGETS ffmpeg_${library})
endforeach()

scfa_target(ffmpeg KIND INTERFACE FOR "FFmpeg for Windows, as the static libraries CMake compiles here" ALIASES FFmpeg::FFmpeg)
target_link_libraries(ffmpeg INTERFACE ${SCFA_FFMPEG_TARGETS})
set(${targets_out} "${SCFA_FFMPEG_TARGETS}" PARENT_SCOPE)
set(${dir_out} "${SCFA_FFMPEG_DIR}" PARENT_SCOPE)
# The includer reads both after add_subdirectory, when this folder's scope is gone: they stand as global properties
# for it (cmake/deps/ffmpeg/static-on-windows.cmake gives them their variables there).
set_property(GLOBAL PROPERTY SCFA_FFMPEG_TARGETS "${SCFA_FFMPEG_TARGETS}")
set_property(GLOBAL PROPERTY SCFA_FFMPEG_DIR "${SCFA_FFMPEG_DIR}")
endfunction()

scfa_add_ffmpeg_on_windows(_scfa_ffmpeg_targets _scfa_ffmpeg_dir)
