include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Proves the game's import check recognizes the real Windows sanitizer DLL only in a sanitizer build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#windows-instrumentation-runtimes
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")

function(scfa_prove_headless_sanitizer_import)
  set(image "${BUILD}/sanitizer-import.exe")
  scfa_run(WHY "link a PE with the sanitizer DLL as its only import"
    COMMAND "${COMPILER}" "--target=${TARGET_TRIPLE}" -fuse-ld=lld -nostdlib -Wl,--entry,ScfaSanitizerImportEntry
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SanitizerImport.c" "${ASAN_IMPORT_LIBRARY}" -o "${image}")
  scfa_ask(rejected WHY "a normal headless build must reject the sanitizer DLL" ENDS 1
    COMMAND "${CMAKE_COMMAND}" "-DREADOBJ=${READER}" "-DEXE=${image}" -DASAN=OFF
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../cmake/programs/headless-imports.cmake")
  scfa_run(WHY "the sanitizer headless build must accept its runtime DLL"
    COMMAND "${CMAKE_COMMAND}" "-DREADOBJ=${READER}" "-DEXE=${image}" -DASAN=ON
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../cmake/programs/headless-imports.cmake")
endfunction()

scfa_prove_headless_sanitizer_import()
