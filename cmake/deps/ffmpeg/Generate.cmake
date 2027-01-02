# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1114
#
# Makes generated/ anew, what FFmpeg's configure script and makefiles say for the Windows game:
#
#   cmake -P cmake/deps/ffmpeg/Generate.cmake
#
# On macOS, Linux or Windows, with the compiler and the system layer that the game is built with. It needs a shell, on Windows
# that of Git, which a build there does without: so its answers are kept. A second run gives the same files. The build says when
# it is due: after a change in Options.cmake, or a release of FFmpeg with other parts. It takes a few minutes.
#   generated/all/                 the files that are the same for every processor, and ffmpeg-sources.cmake for CMakeLists.txt here
#   generated/<architecture>/      the other ones
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
include("${CMAKE_CURRENT_LIST_DIR}/Options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Makefiles.cmake")

# ---- FFmpeg, the shell, the compiler and the system layer: those of the build ----
set(SCFA_DEPENDENCIES_ONLY ffmpeg)
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/deps/dependencies.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/deps/cxx-library/make-once-for-windows.cmake")
set(tree "${SCFA_FFMPEG_DIR}")
set(beside_git "")
if(CMAKE_HOST_WIN32)
  cmake_path(GET SCFA_GIT PARENT_PATH git)
  set(beside_git HINTS "${git}/../usr/bin" "${git}/../bin" "${git}/../../usr/bin")
endif()
find_program(shell sh ${beside_git} OPTIONAL)
if(NOT shell)
  scfa_fault(compiler-not-pinned FOUND "No shell: on Windows install Git for Windows, which brings one"
    NEEDED "a sh to run FFmpeg's configure" NEXT "Install Git for Windows, which brings one")
endif()
cmake_path(GET shell PARENT_PATH tools)
set(ENV{LC_ALL} C)

# ---- configure, for all at the same time ----
set(architectures x64 x86)
string(RANDOM LENGTH 8 name)
set(work "${root}/build/ffmpeg-${name}")
set(processor_x64 x86_64)
set(processor_x86 i686)
set(commands "")
foreach(arch IN LISTS architectures)
  scfa_prepare_windows_stack(${arch} "") # the floor: every player gets these files
  set(processor "${processor_${arch}}")
  # configure writes its own words into config.h, so none of them names a folder of this computer: the compiler that it
  # finds first is this script, which has the folders.
  string(CONFIGURE [=[
#!/bin/sh
for word in "$@"; do
  case $word in
    -c | -E | -S) exec '@SCFA_LLVM_ROOT@/bin/clang' --no-default-config --target=@processor@-w64-windows-gnu \
      '--sysroot=@SCFA_SYSTEM_LAYER@' "$@" ;;
    *) ;;
  esac
done
exec '@SCFA_LLVM_ROOT@/bin/clang' --no-default-config --target=@processor@-w64-windows-gnu '--sysroot=@SCFA_SYSTEM_LAYER@' \
  -fuse-ld=lld '-resource-dir=@SCFA_CXX_LIBRARY@' '-L@SCFA_CXX_LIBRARY@/lib' -rtlib=compiler-rt -unwindlib=libunwind "$@"
]=] compiler @ONLY)
  scfa_write("${work}/${arch}/bin/clang" CONTENT "${compiler}" WHY "the compiler as configure finds it")
  file(CHMOD "${work}/${arch}/bin/clang" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  # --disable-debug: how the libraries are debugged is the build's to say. Threads are those of Windows itself, as in the C++
  # library; the layer has another library for them too.
  list(JOIN SCFA_FFMPEG_OPTIONS "' '" options)
  # As the shell reads it: folders between colons. The one of Git for Windows writes the drive C: as /C.
  set(beside "${work}/${arch}/bin" "${SCFA_LLVM_ROOT}/bin" "${tools}")
  if(CMAKE_HOST_WIN32)
    list(TRANSFORM beside REPLACE "^([A-Za-z]):" "/\\1")
  endif()
  list(JOIN beside ":" path)
  set(run_script [=[
cd '@work@/@arch@' || exit
export PATH='@path@':"$PATH"
sh '@tree@/configure' --cc=clang --cxx=clang --ld=clang --ar=llvm-ar --nm=llvm-nm --ranlib=llvm-ranlib \
  --strip=llvm-strip --windres=llvm-windres --enable-cross-compile --target-os=mingw32 --arch=@processor@ \
  --disable-pthreads --enable-w32threads --disable-debug '@options@' > configure.log 2>&1 && : > configured
]=])
  string(CONFIGURE "${run_script}" run_script @ONLY)
  scfa_write("${work}/${arch}/run.sh" CONTENT "${run_script}"
    WHY "FFmpeg's configure for ${arch} runs in its folder with its PATH")
  list(APPEND commands COMMAND "${shell}" "${work}/${arch}/run.sh")
endforeach()
message(STATUS "FFmpeg: its configure script runs for ${architectures}, in ${work}")
# All run at the same time; none reads what the other one writes.
scfa_ask(said WHY "what FFmpeg's configure finds out for ${architectures}"
  EACH_END_BECAUSE "each leaves the file `configured` when it succeeds, and the next lines stop where one is missing" ${commands})
set(failed "")
foreach(arch IN LISTS architectures)
  if(NOT EXISTS "${work}/${arch}/configured")
    file(READ "${work}/${arch}/configure.log" log)
    message("---- ${arch} ----\n${log}")
    list(APPEND failed ${arch})
  endif()
endforeach()
if(failed)
  scfa_fault(program-end FOUND "FFmpeg's configure script failed for ${failed}"
    NEEDED "its config.h for each of ${architectures}" NEXT "Cure what it says above; more is in ffbuild/config.log of each folder in ${work}")
endif()

# ---- The files ----
set(all "${CMAKE_CURRENT_LIST_DIR}/generated")
file(REMOVE_RECURSE "${all}")

function(write_file name text)
  if(name MATCHES "\\.[ch]$") # cmake/engine/gates/license-line-check.h: a generated file gets the line from its generator
    string(PREPEND text "// Written by FFmpeg's configure script for cmake/deps/ffmpeg/Generate.cmake\n"
      "// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later\n")
  endif()
  file(CONFIGURE OUTPUT "${all}/${name}" CONTENT "${text}" @ONLY NEWLINE_STYLE LF)
endfunction()

set(names "")
foreach(arch IN LISTS architectures)
  list(APPEND names config.h config_components.h libavutil/avconfig.h)
  foreach(library IN LISTS SCFA_FFMPEG_LIBRARIES) # not the lists of libraries that the game does not take
    scfa_glob_pattern(pattern "${work}/${arch}/lib${library}")
    file(GLOB some RELATIVE "${work}/${arch}" "${pattern}/*_list.c")
    list(APPEND names ${some})
  endforeach()
endforeach()
list(REMOVE_DUPLICATES names)

# Sets <out> to whether <prefix>_<architecture> is the same for each of them.
function(same out prefix)
  set(${out} YES PARENT_SCOPE)
  foreach(arch IN LISTS architectures)
    if(NOT "${${prefix}_${arch}}" STREQUAL "${${prefix}_x64}")
      set(${out} NO PARENT_SCOPE)
    endif()
  endforeach()
endfunction()

foreach(name IN LISTS names)
  foreach(arch IN LISTS architectures)
    file(READ "${work}/${arch}/${name}" text_${arch})
    # FFmpeg's runtime banner uses a stable compiler name. The generator digest records the compiler release.
    string(REGEX REPLACE "(#define CC_IDENT )[^\n]*" "\\1\"clang\"" text_${arch} "${text_${arch}}")
    # Whether this computer has programs for FFmpeg's manual, which nobody builds.
    string(REGEX REPLACE "(#define (HAVE_(MAKEINFO|MAKEINFO_HTML|PERL|POD2MAN|TEXI2HTML)|CONFIG_[A-Z]+PAGES)) 1" "\\1 0"
      text_${arch} "${text_${arch}}")
    # Whether this computer has rsync and xmllint: configure asks them by name and offers no option or variable for
    # either, so set the lines to the values the checked-in files hold. Neither reaches the libraries: rsync only
    # serves the tests' downloads, xmllint only one fate test of ffprobe's schema.
    string(REGEX REPLACE "(#define HAVE_RSYNC_CONTIMEOUT) [01]" "\\1 0" text_${arch} "${text_${arch}}")
    string(REGEX REPLACE "(#define HAVE_XMLLINT) [01]" "\\1 1" text_${arch} "${text_${arch}}")
    string(REGEX REPLACE "[ \t]+\n" "\n" text_${arch} "${text_${arch}}") # git would complain of them
  endforeach()
  same(one text)
  if(one)
    write_file("all/${name}" "${text_x64}")
  else()
    foreach(arch IN LISTS architectures)
      write_file("${arch}/${name}" "${text_${arch}}")
    endforeach()
  endif()
endforeach()

# ---- ffmpeg-sources.cmake ----
set(text "# Made by cmake/deps/ffmpeg/Generate.cmake, not by hand\n")

# Adds the list <prefix>_<architecture> for CMakeLists.txt to read: once when it is the same for each of them, else with the
# architecture in its name. An empty one is written as "", as set() without a value takes the variable away, and reading it
# stops the configure.
function(add_list name prefix)
  same(one ${prefix})
  set(ends "")
  foreach(arch IN LISTS architectures)
    list(APPEND ends _${arch})
  endforeach()
  if(one)
    set(ends "_x64")
  endif()
  foreach(end IN LISTS ends)
    list(JOIN ${prefix}${end} "\n  " lines)
    if(lines STREQUAL "")
      set(lines "\"\"")
    endif()
    if(one)
      set(end "")
    endif()
    string(APPEND text "\nset(SCFA_FFMPEG_${name}${end}\n  ${lines})\n")
  endforeach()
  set(text "${text}" PARENT_SCOPE)
endfunction()

foreach(library IN LISTS SCFA_FFMPEG_LIBRARIES)
  foreach(arch IN LISTS architectures)
    scfa_ffmpeg_sources(${arch} "${tree}" "${work}/${arch}" ${library} EXTRALIBS-${library} CPPFLAGS CFLAGS)
    set(sources_${arch} "${${arch}_SOURCES}")
    set(libs_${arch} "${${arch}_EXTRALIBS-${library}}")
    list(TRANSFORM libs_${arch} REPLACE "^-l|\\.lib$" "")
  endforeach()
  add_list(${library}_SOURCES sources)
  add_list(${library}_SYSTEM libs)
endforeach()

# FFmpeg's compile command, without what CMakeLists.txt and the build say themselves.
foreach(arch IN LISTS architectures)
  set(definitions_${arch} "${${arch}_CPPFLAGS}")
  list(FILTER definitions_${arch} INCLUDE REGEX "^-D")
  list(TRANSFORM definitions_${arch} REPLACE "^-D" "")
  set(folders_${arch} "${${arch}_CPPFLAGS}")
  list(FILTER folders_${arch} INCLUDE REGEX "^-I")
  string(REPLACE "-I${tree}/" "" folders_${arch} "${folders_${arch}}")
  set(options_${arch} "${${arch}_CFLAGS}")
  # How a number is computed and what stands on the stack is said for every library by cmake/settings.
  list(FILTER options_${arch} EXCLUDE
    REGEX "^(-g|--target=.*|-fno-math-errno|-fno-signed-zeros|-fomit-frame-pointer|-mstack-alignment=.*)$")
  set(other "${${arch}_CPPFLAGS}")
  list(FILTER other EXCLUDE REGEX "^-[DI]")
  if(other OR folders_${arch} MATCHES "-I")
    message(FATAL_ERROR "FFmpeg's CPPFLAGS have what CMakeLists.txt does not know: ${other} ${folders_${arch}}")
  endif()
endforeach()
add_list(DEFINITIONS definitions)
add_list(FOLDERS folders)
add_list(COMPILE options)
write_file(all/sources.cmake "${text}")

# What the files were made from, for the build to compare: cmake/settings/tools.cmake keeps each digest.
scfa_ffmpeg_inputs(inputs "${tree}")
scfa_tool_of(before LIBRARY ffmpeg SHA256 generated)
file(READ "${root}/cmake/settings/tools.cmake" rows)
string(REPLACE "SHA256 generated ${before}" "SHA256 generated ${inputs}" rows "${rows}")
file(WRITE "${root}/cmake/settings/tools.cmake" "${rows}")
file(REMOVE_RECURSE "${work}")
message(STATUS "FFmpeg: ${all} is new")
