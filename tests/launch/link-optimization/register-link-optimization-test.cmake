include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Registers the actual linker fixture on the host, including when the game is built for another system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto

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
endfunction()
