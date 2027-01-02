include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Checks the game's Windows CRT provider inventory against a PE that imports from three unapproved providers.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/run/run.cmake")

function(scfa_prove_crt_dll_families)
  if(ARCH STREQUAL "x86")
    set(machine i386)
  else()
    set(machine i386:x86-64)
  endif()
  foreach(provider IN ITEMS ucrtbased vcruntime msvcp)
    set(archive "${BUILD}/crt-fixture-${provider}.a")
    set(image "${BUILD}/crt-fixture-${provider}.exe")
    scfa_run(WHY "make the import table entry for a CRT family"
      COMMAND "${DLLTOOL}" -m "${machine}" -d "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/${provider}.def" -l "${archive}")
    scfa_run(WHY "link a Windows image containing this CRT import descriptor"
      COMMAND "${COMPILER}" "--target=${TARGET_TRIPLE}" -fuse-ld=lld -nostdlib -Wl,--entry,ScfaCrtProviderImportEntry
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CrtProviderImports.c" "${archive}" -o "${image}")
    scfa_ask(refused WHY "the linked game verifier must reject the unapproved ${provider} CRT provider" ENDS 1
      COMMAND "${CMAKE_COMMAND}" "-DIMAGE=${image}" "-DREADER=${READER}" "-DARCH=${ARCH}" -DPROGRAM=headless
        -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../../cmake/programs/properties/check-windows-crt-imports.cmake")
  endforeach()
endfunction()

scfa_prove_crt_dll_families()
