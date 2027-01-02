include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1090
#
# How the further archives of a tool come into its folder. This file is in the name of the folder of each tool whose row has
# more than one archive for a computer, and of no other. every-tool.cmake beside this file says what that means.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/every-tool.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/long-lists.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

# Makes the programs in <folder>, <...>/bin of an archive of Homebrew, load each library from beside themselves: Homebrew
# writes the places of its other packages into them when it installs. A library names itself by the path that clang writes into
# a program, as LLVM does it: else no program with a sanitizer starts. macOS starts no program for its processors whose
# signature is broken, so each one that is changed is signed again, for this computer alone.
# Guard: PlantedFaultDeathTest in tests/platform/PlantedFaultTests.cpp, which does not start without
function(_scfa_load_libraries_from_beside failed folder)
  set(${failed} "" PARENT_SCOPE)
  cmake_path(GET folder PARENT_PATH root)
  scfa_glob_pattern(pattern "${root}")
  file(GLOB binaries "${pattern}/bin/*")
  file(GLOB_RECURSE libraries "${pattern}/lib/*.dylib") # the runtimes of the sanitizers lie deeper
  list(APPEND binaries ${libraries})
  foreach(binary IN LISTS binaries)
    if(IS_SYMLINK "${binary}")
      continue()
    endif()
    scfa_ask(loads WHY "which libraries this one loads" ENDS 0 COMMAND xcrun otool -L "${binary}")
    string(REGEX MATCHALL "@@HOMEBREW[^ \n]*" loads "${loads}")
    list(REMOVE_DUPLICATES loads)
    set(options "")
    set(identity "")
    cmake_path(GET binary FILENAME own)
    cmake_path(GET binary PARENT_PATH here)
    foreach(library IN LISTS loads)
      cmake_path(GET library FILENAME file)
      if(file STREQUAL own)
        set(identity -id "@rpath/${file}")
        continue()
      endif()
      string(REGEX REPLACE "^@@HOMEBREW_[A-Z]+@@/(opt/[^/]+|[^/]+/[^/]+)/" "${root}/" there "${library}") # one of this package
      if(NOT EXISTS "${there}")
        set(there "${root}/lib/${file}") # one of another package, whose libraries were put there
      endif()
      if(NOT EXISTS "${there}")
        set(${failed} "no archive of the row has ${file}, which ${binary} loads" PARENT_SCOPE)
        return()
      endif()
      cmake_path(RELATIVE_PATH there BASE_DIRECTORY "${here}" OUTPUT_VARIABLE near)
      list(APPEND options -change "${library}" "@loader_path/${near}")
    endforeach()
    if(options OR identity)
      file(CHMOD "${binary}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
      set(told "why it is refused is told with the name of the tool")
      while(options OR identity)
        scfa_take_part(part options 3)
        scfa_ask(said WHY "whether the program takes its libraries from beside itself" EACH_END_BECAUSE "${told}"
          COMMAND xcrun install_name_tool ${identity} ${part} "${binary}" ERROR_VARIABLE error)
        if(NOT said_END EQUAL 0)
          set(${failed} "${error}" PARENT_SCOPE)
          return()
        endif()
        set(identity "")
      endwhile()
      scfa_ask(said WHY "whether macOS will start the changed program" EACH_END_BECAUSE "${told}"
        COMMAND codesign --force --sign - "${binary}" ERROR_VARIABLE error)
      if(NOT said_END EQUAL 0)
        set(${failed} "${error}" PARENT_SCOPE)
        return()
      endif()
    endif()
  endforeach()
endfunction()

# Puts what the archives behind <inside> have beside a tool that is unpacked in <made>, with its programs in <made><inside>:
# its linker, and the libraries that its programs load. Sets <failed> to what went wrong.
function(scfa_add_further_archives failed made inside)
  set(${failed} "" PARENT_SCOPE)
  foreach(archive IN LISTS ARGN)
    set(wanted "*/lib/*.dylib")
    if(archive MATCHES "-lld[.]") # Homebrew packs LLVM's linker apart from LLVM
      list(APPEND wanted "*/bin/*lld")
    endif()
    _scfa_unpack_tool("${archive}" "${made}/more" ${wanted})
  endforeach()
  scfa_glob_pattern(pattern "${made}")
  file(GLOB libraries "${pattern}/more/*/*/lib/*.dylib")
  file(COPY ${libraries} DESTINATION "${made}${inside}/../lib")
  file(GLOB linkers "${pattern}/more/*/*/bin/*lld")
  if(linkers)
    file(COPY ${linkers} DESTINATION "${made}${inside}")
  endif()
  if(CMAKE_HOST_APPLE) # a row with more than one archive has Homebrew's, which are for macOS
    _scfa_load_libraries_from_beside(wrong "${made}${inside}")
    set(${failed} "${wrong}" PARENT_SCOPE)
  endif()
endfunction()
