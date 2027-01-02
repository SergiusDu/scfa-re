include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The compiler and linker rows that ordinary targets share, including the libraries.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")

function(scfa_add_codegen)
  scfa_target(scfa_codegen KIND INTERFACE FOR "the compiler and linker options shared by libraries and programs" ALIASES scfa::codegen)

  scfa_options_for(_scfa_options compile engine)
  target_compile_options(scfa_codegen INTERFACE ${_scfa_options})

  if(SCFA_PLATFORM_POSIX)
    # What a C++ command gets from the toolchain, the directory's own options and this file, in order, one option a line:
    # codegen-CXX.txt.
    # - Read by: cmake/engine/gates/check-x87-commands.cmake, which allows the software x87 these and the options of
    #   cmake/engine/x87-codegen.cmake only.
    # - Not for a multi-configuration generator: the file would differ between its configurations.
    get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(NOT _multi_config)
      scfa_of_every_target(_everywhere COMPILE_OPTIONS)
      get_target_property(_options scfa_codegen INTERFACE_COMPILE_OPTIONS)
      string(TOUPPER "${CMAKE_BUILD_TYPE}" _config)
      separate_arguments(_flags NATIVE_COMMAND "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${_config}}")
      file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/codegen-$<COMPILE_LANGUAGE>.txt"
           CONTENT "$<$<COMPILE_LANGUAGE:CXX>:$<JOIN:${_flags};${_everywhere};${_options},\n>>\n")
    endif()
  endif()

  scfa_options_for(_scfa_options link programs)
  target_link_options(scfa_codegen INTERFACE ${_scfa_options})
endfunction()

# Options for a test that links nothing of the engine.
function(scfa_add_test_options)
  scfa_target(scfa_test_options KIND INTERFACE FOR "options for tests that link no engine objects")
  scfa_options_for(options compile ours)
  target_compile_options(scfa_test_options INTERFACE ${options})
  target_link_libraries(scfa_test_options INTERFACE scfa_codegen)
endfunction()
