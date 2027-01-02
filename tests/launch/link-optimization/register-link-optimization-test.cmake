include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Registers the actual linker fixture on the host, including when the game is built for another system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/deps/cxx-library/triple-of-system.cmake")

function(scfa_register_link_optimization_test)
  set(compiler_target "")
  if(DEFINED CMAKE_C_COMPILER_TARGET)
    set(compiler_target "${CMAKE_C_COMPILER_TARGET}")
  endif()
  set(reader "${CMAKE_AR}")
  set(path_reader "")
  if(SCFA_PLATFORM_WINDOWS)
    set(format COFF)
    set(reader "${SCFA_LLVM_ROOT}/bin/llvm-pdbutil${CMAKE_HOST_EXECUTABLE_SUFFIX}")
    if(CMAKE_HOST_WIN32)
      set(path_reader "$<TARGET_FILE:scfa_gates>")
    endif()
  elseif(SCFA_PLATFORM_MACOS)
    set(format MachO)
  else()
    set(format ELF)
  endif()
  scfa_test_cmake(link_optimization BREAKS "a game link can accept an unexplained native library or retain a stale exclusion" LABEL Launch
    READS tests/launch/link-optimization cmake/engine/links
    COMMAND "-DBUILD=${PROJECT_BINARY_DIR}/link-optimization-test" "-DCOMPILER=${CMAKE_C_COMPILER}"
      "-DCOMPILER_TARGET=${compiler_target}" "-DARCHIVER=${CMAKE_AR}"
      "-DLINK_READER=${reader}" "-DLINK_PATH_READER=${path_reader}" "-DLINK_FORMAT=${format}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/prove-link-optimization.cmake")
  scfa_test_cmake(system_link_inputs BREAKS "a Linux or Android link can stop over a library of the system that has no reason yet" LABEL Launch
    READS tests/launch/link-optimization cmake/engine/links
    COMMAND -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/prove-system-inputs-have-reasons.cmake")
  # On Linux the game's C++ library is the bundle's, made from the pinned LLVM source: the proof links a fixture
  # program with it, asks its map and the finished program, and plants a link from elsewhere through the same judge.
  if(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID AND DEFINED SCFA_CXX_LIBRARY)
    set(triple "")
    if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
      scfa_cxx_library_triple(triple LINUX "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    if(NOT triple STREQUAL "")
      scfa_tool_of(oldest_glibc LINUX oldest-glibc RELEASE)
      set(nm "llvm-nm")
      set(readelf "llvm-readelf")
      if(DEFINED SCFA_LINUX_LLVM_ROOT AND EXISTS "${SCFA_LINUX_LLVM_ROOT}/bin/llvm-nm")
        set(nm "${SCFA_LINUX_LLVM_ROOT}/bin/llvm-nm")
        set(readelf "${SCFA_LINUX_LLVM_ROOT}/bin/llvm-readelf")
      endif()
      scfa_test_cmake(cxx_library_from_llvm_row BREAKS "a Linux link takes its C++ library from an installed LLVM instead of the bundle made from the pinned source" LABEL Launch
        # What the bundle is made of and how it is handed over, whole: a change there alone selects this test, so a
        # breach planted only in the recipe, a settings row or the toolchain still has to pass it to land.
        READS tests/launch/link-optimization cmake/base/toolchains/linux-clang-common.cmake cmake/deps/cxx-library
          cmake/settings/named.cmake cmake/settings/fast.cmake cmake/options/try-settings.cmake
          cmake/engine/links/link-optimization-exclusions.cmake tests/launch/parent-build-tools.cmake cmake/deps/dxc/build.cmake
        COMMAND "-DBUNDLE=${SCFA_CXX_LIBRARY}" "-DCXX=${CMAKE_CXX_COMPILER}"
          "-DBUILD=${PROJECT_BINARY_DIR}/cxx-library-test" "-DTRIPLE=${triple}"
          "-DNM=${nm}" "-DREADELF=${readelf}" "-DOLDEST_GLIBC=${oldest_glibc}"
          "-DREAL_BUILD=${PROJECT_BINARY_DIR}"
          -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/prove-linux-cxx-library.cmake")
    endif()
  endif()
endfunction()
