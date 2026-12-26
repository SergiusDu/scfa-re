# SCFA_COMPILER_CACHE: takes each object that was compiled before from ccache instead of compiling it again, in every
# checkout and build folder of this user. Without ccache the build is the same, only slower.
# Include this before the first target.
#
# What is saved, how it was measured and what guards it:
# https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
option(SCFA_COMPILER_CACHE "Take objects that were compiled before from ccache, when it is installed" OFF)

# An object names its sources from the checkout on, what the build itself makes from the build folder on, and no time.
# So it is the same in every checkout, and on macOS also with this option off. ccache gives the compiler the names as
# they are seen from the build folder, hence the second prefix, of real paths: behind a link `..` leads elsewhere. Where
# two prefixes fit, the compiler takes the later one.
include("${CMAKE_CURRENT_LIST_DIR}/../named-options.cmake")
set(SCFA_OBJECTS_NAME_NO_FOLDER FALSE)
if((SCFA_COMPILER_CACHE AND NOT MSVC) OR APPLE)
  set(SCFA_OBJECTS_NAME_NO_FOLDER TRUE)
  file(REAL_PATH "${PROJECT_SOURCE_DIR}" _scfa_checkout)
  file(REAL_PATH "${PROJECT_BINARY_DIR}" _scfa_build)
  cmake_path(RELATIVE_PATH _scfa_checkout BASE_DIRECTORY "${_scfa_build}")
  # A source that uses a time does not compile. -Werror=date-time would let a dependency pass that has -w.
  scfa_every_target_takes(compile object-folders object-time
    WITH "<source>" "${PROJECT_SOURCE_DIR}" "<checkout>" "${_scfa_checkout}" "<build>" "${PROJECT_BINARY_DIR}")
  # A debugger looks for such names in the folder that it was started in. This file tells it where they are:
  # lldb -S <build folder>/lldbinit -- <program>
  file(CONFIGURE OUTPUT "${PROJECT_BINARY_DIR}/lldbinit" @ONLY CONTENT [[
# Written by cmake/options/compile/compiler-cache.cmake: the folders of the files that the program names.
settings set target.source-map "." "@PROJECT_SOURCE_DIR@" "." "@PROJECT_BINARY_DIR@"
]])
endif()

# Sets <llvm> and <sdk> to the folders of LLVM and of the SDK of macOS, or to a folder that is not there, and links them
# in the build folder: an object has the names of the links (cmake/options/compile/toolchain-names.sh). A compiler of
# the system lies in the same folder on every computer that has it, and the headers of the system would get other names
# with it: it gets no link.
function(scfa_toolchain_links llvm sdk)
  cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH ${llvm})
  cmake_path(GET ${llvm} PARENT_PATH ${llvm})
  if(NOT EXISTS "${${llvm}}/lib/clang" OR ${llvm} STREQUAL "/usr")
    set(${llvm} /no/llvm)
  endif()
  set(${sdk} /no/sdk)
  if(APPLE AND CMAKE_OSX_SYSROOT)
    set(${sdk} "${CMAKE_OSX_SYSROOT}")
  endif()
  scfa_link_toolchain("${PROJECT_BINARY_DIR}" "${${llvm}}" "${${sdk}}")
  return(PROPAGATE ${llvm} ${sdk})
endfunction()

# On Windows: an object names its sources from the checkout on, which <prefix> leads to, the headers of LLVM, of
# Microsoft's library and of the SDK as toolchain\\<name>\\..., and no folder of this computer.
# cmake/options/compile/toolchain-names.h keeps these options from ccache and counts the names.
function(scfa_names_without_folders prefix)
  scfa_every_target_takes(compile object-folders object-time object-command WITH "<checkout>" "${prefix}")
  foreach(name IN ITEMS LLVM_ROOT MSVC_TOOLS_DIR WINSDK_DIR)
    # clang-cl gives a path in the letters that its command has, or, of its own folder, in those of the disk.
    file(REAL_PATH "${SCFA_${name}}" real)
    file(TO_NATIVE_PATH "${SCFA_${name}}" native)
    file(TO_NATIVE_PATH "${real}" real_native)
    set(ways "${SCFA_${name}}" "${real}" "${native}" "${real_native}")
    list(REMOVE_DUPLICATES ways)
    foreach(way IN LISTS ways)
      scfa_every_target_takes(compile object-toolchain WITH "<folder>" "${way}" "<name>" "${name}")
    endforeach()
  endforeach()
endfunction()

# Puts the links to LLVM and to the SDK into <folder>, where the compiler runs
# (cmake/options/compile/toolchain-names.sh).
function(scfa_link_toolchain folder llvm sdk)
  file(MAKE_DIRECTORY "${folder}/toolchain")
  foreach(link IN ITEMS "llvm;${llvm}" "MacOSX.sdk;${sdk}")
    list(GET link 0 name)
    list(GET link 1 to)
    if(EXISTS "${to}")
      file(CREATE_LINK "${to}" "${folder}/toolchain/${name}" SYMBOLIC)
    endif()
  endforeach()
endfunction()

# Sets <out> to the launcher for a `make` that runs the C compiler in <folder>, as words for a shell; "" without the cache.
function(scfa_launcher_for_make out folder)
  set(words "")
  if(CMAKE_C_COMPILER_LAUNCHER MATCHES "^[^;]*/compile\\.sh;")
    set(words ${CMAKE_C_COMPILER_LAUNCHER})
    list(REMOVE_AT words 1)
    list(INSERT words 1 "${folder}")
    list(GET words 3 llvm)
    list(GET words 4 sdk)
    scfa_link_toolchain("${folder}" "${llvm}" "${sdk}")
    list(TRANSFORM words REPLACE "'" "'\\\\''")
    list(TRANSFORM words REPLACE "(.+)" "'\\1'")
    list(JOIN words " " words)
  endif()
  set(${out} "${words}" PARENT_SCOPE)
endfunction()

# Appends the file that says which SDK of macOS this is to <files>.
function(_scfa_add_description_of_sdk files)
  if(CMAKE_OSX_SYSROOT)
    if(EXISTS "${CMAKE_OSX_SYSROOT}/SDKSettings.json")
      list(APPEND ${files} "${CMAKE_OSX_SYSROOT}/SDKSettings.json")
      return(PROPAGATE ${files})
    endif()
  endif()
endfunction()

# Why no object comes from the cache, or "".
set(SCFA_NO_CCACHE "SCFA_COMPILER_CACHE is off, or the compilers have a launcher already")
if(NOT SCFA_COMPILER_CACHE OR CMAKE_C_COMPILER_LAUNCHER OR CMAKE_CXX_COMPILER_LAUNCHER)
  return() # a launcher of the developer's own stays
endif()

# What decides an object beside the program of the compiler: the libraries that hold most of a clang from a package of
# LLVM, what its sanitizers leave out, and the SDK, whose version is in every object. A file of options of this computer
# decides nothing: the row no-configuration-file in cmake/settings/exact.cmake.
file(REAL_PATH "${CMAKE_CXX_COMPILER}" _scfa_compiler)
cmake_path(GET _scfa_compiler PARENT_PATH _scfa_compiler_folder)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
scfa_glob_pattern(_scfa_pattern "${_scfa_compiler_folder}")
file(GLOB _scfa_found "${_scfa_pattern}/../lib/libLLVM*${CMAKE_SHARED_LIBRARY_SUFFIX}*"
  "${_scfa_pattern}/../lib/libclang-cpp*${CMAKE_SHARED_LIBRARY_SUFFIX}*"
  "${_scfa_pattern}/../lib/clang/*/share/*_ignorelist.txt")
set(_scfa_compiler_files "")
foreach(_scfa_file IN LISTS _scfa_found)
  file(REAL_PATH "${_scfa_file}" _scfa_file)
  list(APPEND _scfa_compiler_files "${_scfa_file}")
endforeach()
list(REMOVE_DUPLICATES _scfa_compiler_files)
_scfa_add_description_of_sdk(_scfa_compiler_files)
# These files count as the compiler does. ccache compares only that an option like -ffile-prefix-map is there, and not
# what it says, which is in the first one: the rows of this file, as cmake/settings has them. And no object outlives a
# mistake in them.
set(_scfa_compared_files "${PROJECT_BINARY_DIR}/CMakeFiles/ScfaObjectRows.txt" "${CMAKE_CURRENT_LIST_FILE}" ${_scfa_compiler_files})
scfa_write_rows("${PROJECT_BINARY_DIR}/CMakeFiles/ScfaObjectRows.txt" object-folders object-toolchain object-time object-command
  cache-text cache-debug-format)
foreach(_scfa_file compile.sh compile-files.json.in preprocess.sh toolchain-names.sh)
  list(APPEND _scfa_compared_files "${CMAKE_CURRENT_LIST_DIR}/${_scfa_file}")
endforeach()
if(MSVC)
  # Windows divides a list of paths by a semicolon, as CMake divides its own. So ccache gets one file with the digests.
  set(_scfa_digests "")
  foreach(_scfa_file IN LISTS _scfa_compared_files ITEMS "${CMAKE_CURRENT_LIST_DIR}/compile.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/compile.h" "${CMAKE_CURRENT_LIST_DIR}/toolchain-names.h"
    "${CMAKE_CURRENT_LIST_DIR}/compiler-cache-windows.cmake")
    file(SHA256 "${_scfa_file}" _scfa_found)
    string(APPEND _scfa_digests "${_scfa_found}\n")
  endforeach()
  set(_scfa_compared_files "${PROJECT_BINARY_DIR}/CMakeFiles/ScfaCompared.txt")
  file(CONFIGURE OUTPUT "${_scfa_compared_files}" CONTENT "${_scfa_digests}")
endif()
list(JOIN _scfa_compared_files ":" _scfa_compared_files)

# The settings that decide which object is taken stand on ccache's command line, so that neither the environment nor a
# configuration file changes them: cmake/settings/compiler-cache.cmake, with the reason of each. What is not a setting:
#   cmake/options/compile/compile.sh  any other text than the one that names the object, a file that a source embeds, and options
#     that clang takes from the environment, where ccache does not look
#   cmake/options/compile/preprocess.sh  another text: ccache compares the digest that this prints
# One thing does not count on purpose: in which folder LLVM and the SDK lie (cmake/options/compile/toolchain-names.sh). What
# lies there does, by the text of each header, the program of the compiler and the files above.
scfa_named_options(_scfa_ccache_settings cache cache-reads-all cache-knows-the-compiler cache-counts-all cache-time-macros
  cache-account cache-names cache-runs-the-compiler cache-own-files cache-folder cache-of-its-own
  WITH "<compared>" "${_scfa_compared_files}" "<record>" "${PROJECT_BINARY_DIR}/record/ccache.log" "<source>" "${PROJECT_SOURCE_DIR}")

# The path stays in the build folder: a configure from a program with another PATH must not change every command of the
# build.
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/find-ccache.cmake")
set(_scfa_ccache "")
if(DEFINED SCFA_CCACHE)
  set(_scfa_ccache "${SCFA_CCACHE}")
endif()
scfa_find_ccache(_scfa_ccache SCFA_NO_CCACHE "${CMAKE_CXX_COMPILER}" "${PROJECT_BINARY_DIR}/CMakeFiles"
  ${_scfa_ccache_settings})
set(SCFA_CCACHE "${_scfa_ccache}" CACHE FILEPATH "The ccache that SCFA_COMPILER_CACHE uses" FORCE)
if(SCFA_CCACHE AND MSVC)
  include("${CMAKE_CURRENT_LIST_DIR}/compiler-cache-windows.cmake")
endif()
if(NOT SCFA_CCACHE OR SCFA_NO_CCACHE)
  message(STATUS "No compiler cache: ${SCFA_NO_CCACHE}")
  return()
endif()
message(STATUS "Compiler cache: ${SCFA_CCACHE}")

# No precompiled header: the digest is of the whole text of a source (cmake/options/compile/compile.sh, cmake/options/compile/compile.h), and with one the
# compiler would read that in the place of the headers. The objects are the same.
# https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#a-file-that-is-saved-during-a-compile
set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)

if(MSVC)
  # An object names its sources from the checkout on, and no folder, command or time: it is the same in each checkout.
  file(TO_NATIVE_PATH "${_scfa_from_build}/" _scfa_prefix)
  set(SCFA_OBJECTS_NAME_NO_FOLDER TRUE)
  scfa_names_without_folders("${_scfa_prefix}")

  # The linker writes whole paths for the debugger, and would put the build folder before these names.
  file(TO_NATIVE_PATH "${PROJECT_SOURCE_DIR}" _scfa_checkout)
  scfa_every_target_takes(link pdb-folder WITH "<source>" "${_scfa_checkout}")

  foreach(_scfa_language C CXX)
    set(CMAKE_${_scfa_language}_COMPILER_LAUNCHER "${_scfa_program}" "${PROJECT_SOURCE_DIR}"
      "${_scfa_from_build}" "${SCFA_CCACHE}" ${_scfa_ccache_settings})
  endforeach()
  return()
endif()

foreach(_scfa_file SCFA_PGO_PROFILE_USED SCFA_PGO_NAMES_USED)
  if(NOT DEFINED ${_scfa_file}) # without them each profiled source would be compiled past the cache, and nobody told
    message(FATAL_ERROR "cmake/options/compile/compiler-cache.cmake needs ${_scfa_file} of cmake/options/apply-settings.cmake")
  endif()
endforeach()
include("${CMAKE_CURRENT_LIST_DIR}/compile-files.cmake")
set(_scfa_files "${PROJECT_BINARY_DIR}/CMakeFiles/ScfaCompileFiles.json")
scfa_write_compile_files("${_scfa_files}" "${SCFA_PGO_PROFILE_USED}" "${PROJECT_BINARY_DIR}/${SCFA_PGO_NAMES_USED}")
scfa_toolchain_links(_scfa_llvm _scfa_sdk)
foreach(_scfa_language C CXX OBJC OBJCXX)
  set(CMAKE_${_scfa_language}_COMPILER_LAUNCHER "${CMAKE_CURRENT_LIST_DIR}/compile.sh"
    "${PROJECT_BINARY_DIR}" "${_scfa_files}" "${_scfa_llvm}" "${_scfa_sdk}" "${SCFA_CCACHE}" ${_scfa_ccache_settings})
endforeach()

# ccache compares the text of a source with all that it includes, as the compiler prints it. With the first option that
# is the text as it was written, with every space and comment; with the second, every option of the command counts too.
# The others change only what a debugger reads: the fifth version of its format has a digest of each header, which the
# text of a source cannot give, and some builds of clang write their whole command there. The code stays the same.
scfa_every_target_takes(compile cache-text cache-debug-format object-command)
