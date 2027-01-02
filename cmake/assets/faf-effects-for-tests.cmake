# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Puts the effect files of FAF's game into a folder, for the tests that apply our changes to them (tests/stock_effects/StockEffects.h):
# LIBRARY faf-effects of cmake/settings/tools.cmake. https://github.com/Draiget/scfa-re/issues/1271
#
#   cmake -DFOLDER=<folder> -P cmake/assets/faf-effects-for-tests.cmake    then run the tests with SCFA_STOCK_FX_DIR=<folder>
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../cache/downloads.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

if(NOT FOLDER)
  scfa_fault(test-inputs FOUND "FOLDER is not set" NEEDED "a folder for the files"
    NEXT "cmake -DFOLDER=<folder> -P cmake/assets/faf-effects-for-tests.cmake")
endif()
cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
if(NOT SCFA_DEPENDENCIES_DIR)
  set(SCFA_DEPENDENCIES_DIR "${root}/dependencies")
endif()
foreach(name IN ITEMS mesh.fx terrain.fx water2.fx particle.fx frame.fx)
  scfa_library_of(effect ${name})
  scfa_use_download("faf-effects-${name}" "${effect_FILE}" "${effect_SHA256}")
  scfa_download(file "${effect_FILE}" "${effect_SHA256}" ${effect_URLS})
  if(NOT file)
    scfa_fault(test-inputs FOUND "${name} of FAF's game could not be downloaded:${file_failure}"
      NEEDED "the file with its pinned digest" NEXT "Start it again when the network answers")
  endif()
  scfa_run(WHY "the tests read the files of the game by their own names"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${file}" "${FOLDER}/${name}")
endforeach()
message(STATUS "The effect files of FAF's game ${effect_RELEASE} are in ${FOLDER}")
