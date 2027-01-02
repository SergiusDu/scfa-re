include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Registers the tests of what a checkout takes from the caches: objects, with the real ccache and compiler, and the names of
# the folders of tools; and of what takes them away again. They write a few MB, some 700 kB and about 30 MB, each into its
# own folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
function(scfa_register_tests_of_caches)
  scfa_test_script(compiler_cache LABEL Launch
    BREAKS "every build compiles the whole game again, or takes an object that was made of other sources"
    CMAKE "-DBUILD=${PROJECT_BINARY_DIR}" "-DCOMPILER=${CMAKE_CXX_COMPILER}"
      "-DWORK=${PROJECT_BINARY_DIR}/compiler-cache-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/compiler-cache.cmake"
    READS cmake/base cmake/cache cmake/settings cmake/options
    NEEDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/steps-of-the-cache-cases.cmake"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/object-without-the-cache.cmake"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/header-saved-during-a-compile.cmake"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/what-the-cache-may-not-hide.cmake"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/cache-that-is-required.cmake"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/parent-build-tools.cmake" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/marks.cmake" "${PROJECT_BINARY_DIR}/CMakeCache.txt")
  set_tests_properties(compiler_cache PROPERTIES SKIP_REGULAR_EXPRESSION "skipped: ")
  scfa_test_script(names_of_tool_folders LABEL Launch
    BREAKS "a comment in a script fetches the compiler again and compiles the whole game again, or an old tool counts as a new one"
    CMAKE "-DWORK=${PROJECT_BINARY_DIR}/names-of-tool-folders-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/names-of-tool-folders.cmake"
    READS cmake/base cmake/cache cmake/settings tests/launch/print-names-of-tool-folders.cmake
    NEEDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/steps-of-the-cache-cases.cmake")
  scfa_test_script(clean_cache LABEL Launch
    BREAKS "scfa clean takes away what other checkouts still use, or leaves the objects of a kind of build lying"
    CMAKE "-DWORK=${PROJECT_BINARY_DIR}/clean-cache-test" "-DCC=${CMAKE_C_COMPILER}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/clean-cache.cmake"
    READS cmake CMakePresets.json scfa)
endfunction()
