include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Links a small game program to prove that missing library bitcode and an unused exclusion stop the build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/engine/links/native-link-coverage.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/prove-build-inputs-keep-their-folder.cmake")

function(scfa_prove_link_optimization)
  if(CMAKE_HOST_WIN32)
    set(stdin_closed NUL)
  else()
    set(stdin_closed /dev/null)
  endif()
  set(PROGRAM link-optimization-fixture)
  set(ELF_ROOTS "")
  set(RUNTIME "")
  set(SOURCES "")
  set(SYSTEM_LAYER "")
  set(ARCH "")
  scfa_windows_link_path(normalized "C:\\kit//sdk/../lib//crt2.o")
  if(NOT normalized STREQUAL "c:/kit/lib/crt2.o")
    scfa_fault(option-effect FOUND "the linker path normalized to ${normalized}"
      NEEDED "one spelling for the MinGW startup object" NEXT "normalize the spelling at the link reader")
  endif()
  if(DEFINED STALE_FIXTURE)
    if(LINK_FORMAT STREQUAL "COFF")
      scfa_windows_link_modules(native "${IMAGE}" "${LINK_READER}")
    else()
      scfa_native_link_map_inputs(native)
    endif()
    scfa_native_link_row(fixture-prebuilt "${BUILD}" "/lib-fixture-prebuilt[.]a[(]fixture-native-two[.]o[)]$" "${PROGRAM}"
      "the fixture archive deliberately has machine code" "compile the fixture library with ThinLTO" "${PROGRAM}")
    scfa_native_link_row(fixture-in-tree "${BUILD}" "/lib-fixture-in-tree[.]a[(]fixture-native[.]o[)]$" "${PROGRAM}"
      "the fixture archive deliberately has machine code" "compile the fixture library with ThinLTO" "${PROGRAM}")
    scfa_enforce_native_link_rows("${native}")
    return()
  endif()

  file(MAKE_DIRECTORY "${BUILD}")
  if(LINK_FORMAT STREQUAL "COFF")
    # The reader gives each input the one spelling of its folder on the disk.
    set(IMAGE "${BUILD}/fixture")
    scfa_windows_expand_link_paths(BUILD "${BUILD}")
    scfa_windows_link_path(BUILD "${BUILD}")
  endif()
  set(target "")
  if(COMPILER_TARGET)
    set(target "--target=${COMPILER_TARGET}")
  endif()
  set(fixture "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  scfa_run(WHY "compile the fixture game with ThinLTO"
    COMMAND "${COMPILER}" ${target} -O2 -flto=thin -c "${fixture}/LinkOptimizationGame.c" -o "${BUILD}/fixture-game.o"
    INPUT_FILE "${stdin_closed}")
  scfa_run(WHY "compile the control library with ThinLTO"
    COMMAND "${COMPILER}" ${target} -O2 -flto=thin -c "${fixture}/LinkOptimizationLibrary.c" -o "${BUILD}/fixture-bitcode.o"
    INPUT_FILE "${stdin_closed}")
  scfa_run(WHY "compile a library without ThinLTO for the negative links"
    COMMAND "${COMPILER}" ${target} -O2 -c "${fixture}/LinkOptimizationLibrary.c" -o "${BUILD}/fixture-native.o"
    INPUT_FILE "${stdin_closed}")
  scfa_run(WHY "compile the game that uses both fixture libraries"
    COMMAND "${COMPILER}" ${target} -O2 -flto=thin -DSCFA_LINK_FIXTURE_SECOND -c "${fixture}/LinkOptimizationGame.c"
      -o "${BUILD}/fixture-game-two.o" INPUT_FILE "${stdin_closed}")
  scfa_run(WHY "compile the second native library"
    COMMAND "${COMPILER}" ${target} -O2 -DSCFA_LINK_FIXTURE_FUNCTION=ScfaLinkFixtureSecondValue
      -c "${fixture}/LinkOptimizationLibrary.c" -o "${BUILD}/fixture-native-two.o" INPUT_FILE "${stdin_closed}")
  file(MAKE_DIRECTORY "${BUILD}/prebuilt")
  set(in_tree "${BUILD}/lib-fixture-in-tree.a")
  set(prebuilt "${BUILD}/prebuilt/lib-fixture-prebuilt.a")
  scfa_run(WHY "archive the second native library"
    COMMAND "${ARCHIVER}" rcs "${prebuilt}" "${BUILD}/fixture-native-two.o" INPUT_FILE "${stdin_closed}")

  foreach(kind IN ITEMS bitcode in-tree both)
    set(member fixture-native.o)
    set(game "${BUILD}/fixture-game.o")
    set(archives "")
    set(expected 1)
    if(kind STREQUAL "bitcode")
      set(member fixture-bitcode.o)
      set(expected 0)
    endif()
    set(archive "${BUILD}/lib-fixture-${kind}.a")
    if(kind STREQUAL "both")
      set(game "${BUILD}/fixture-game-two.o")
      set(archives "${in_tree}" "${prebuilt}")
      set(expected_unknown "${in_tree}(fixture-native.o)" "${prebuilt}(fixture-native-two.o)")
    else()
      scfa_run(WHY "archive a fixture library for the game link"
        COMMAND "${ARCHIVER}" rcs "${archive}" "${BUILD}/${member}" INPUT_FILE "${stdin_closed}")
      set(archives "${archive}")
      set(expected_unknown "${archive}(${member})")
    endif()

    set(IMAGE "${BUILD}/fixture-${kind}")
    set(MAP "${IMAGE}.map")
    if(LINK_FORMAT STREQUAL "COFF")
      string(APPEND IMAGE ".exe")
      set(options -fuse-ld=lld -nostdlib -Wl,--entry,ScfaLinkFixtureEntry -Wl,--pdb=)
    elseif(LINK_FORMAT STREQUAL "MachO")
      set(options "-Wl,-map,${MAP}")
    else()
      set(options -fuse-ld=lld -nostdlib -Wl,-e,main "-Wl,-Map=${MAP}")
    endif()
    scfa_run(WHY "link the fixture game and record the linker's actual inputs"
      COMMAND "${COMPILER}" ${target} -flto=thin ${options} "${game}" ${archives} -o "${IMAGE}"
      WORKING_DIRECTORY "${BUILD}" INPUT_FILE "${stdin_closed}")

    if(LINK_FORMAT STREQUAL "COFF")
      scfa_windows_link_modules(native "${IMAGE}" "${LINK_READER}")
    else()
      scfa_native_link_map_inputs(native)
    endif()
    if(kind STREQUAL "bitcode")
      set(control_image "${IMAGE}")
      set(control_map "${MAP}")
      set(control_native "${native}")
    endif()
    scfa_find_native_link_faults(unknown stale counts "${native}")
    list(SORT unknown)
    list(SORT expected_unknown)
    if(expected EQUAL 1 AND NOT unknown STREQUAL expected_unknown)
      scfa_fault(option-effect FOUND "the ${kind} fixture link reports '${unknown}'"
        NEEDED "${expected_unknown} as the complete native input list" NEXT "Inspect the linker's input list")
    endif()

    scfa_ask(verdict WHY "check the fixture through the production link gate" ENDS ${expected}
      COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=${PROGRAM}" "-DLINK_FORMAT=${LINK_FORMAT}" "-DARCH=${ARCH}"
        "-DBUILD=${BUILD}" -DSOURCES= "-DIMAGE=${IMAGE}" "-DMAP=${MAP}" "-DLINK_READER=${LINK_READER}" "-DLINK_PATH_READER=${LINK_PATH_READER}"
        -DLINK_SYSTEM=Fixture -DELF_ROOTS= -DRUNTIME= -DSYSTEM_LAYER=
        -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../cmake/engine/links/check-link-optimization.cmake"
      INPUT_FILE "${stdin_closed}" ERROR_VARIABLE rejected)
    foreach(input IN LISTS expected_unknown)
      string(REGEX REPLACE "^(.+)[(]([^()]+)[)]$" "\\1 (\\2)" grouped "${input}")
      string(FIND "${rejected}" "${grouped}" found)
      if(expected EQUAL 1 AND found EQUAL -1)
        scfa_fault(option-effect FOUND "the ${kind} fixture diagnosis omits ${grouped}"
          NEEDED "every native archive member in one diagnosis" NEXT "Check the archive grouping in native-link-coverage.cmake")
      endif()
    endforeach()
    message(STATUS "${kind}: ${verdict}${rejected}")
  endforeach()

  scfa_native_link_row(fixture-prebuilt "${BUILD}" "/lib-fixture-prebuilt[.]a[(]fixture-native-two[.]o[)]$" "${PROGRAM}"
    "the fixture archive deliberately has machine code" "compile the fixture library with ThinLTO" "${PROGRAM}")
  scfa_native_link_row(fixture-in-tree "${BUILD}" "/lib-fixture-in-tree[.]a[(]fixture-native[.]o[)]$" "${PROGRAM}"
    "the fixture archive deliberately has machine code" "compile the fixture library with ThinLTO" "${PROGRAM}")
  scfa_find_native_link_faults(unknown stale counts "${native}")
  if(unknown OR stale)
    scfa_fault(option-effect FOUND "the existing fixture row fails with ${unknown}${stale}"
      NEEDED "the exact prebuilt archive and member satisfy its exclusion" NEXT "Inspect how the fixture identity is matched")
  endif()
  block()
    set(PROGRAM unlisted-fixture)
    scfa_find_native_link_faults(unknown stale counts "${native}")
    if(NOT unknown STREQUAL native OR stale OR counts)
      scfa_fault(option-effect FOUND "the native inputs of the unlisted fixture were accepted"
        NEEDED "every linked native input to be unknown outside its scope" NEXT "Check the program scope before matching a row")
    endif()
  endblock()
  scfa_find_native_link_faults(unknown stale counts "${control_native}")
  if(NOT stale STREQUAL "fixture-prebuilt;fixture-in-tree")
    scfa_fault(option-effect FOUND "the unused fixture exclusion was reported as '${stale}'"
      NEEDED "the fixture-prebuilt row named as stale" NEXT "Check each row against its witness link")
  endif()
  scfa_ask(verdict WHY "verify that the stale row stops the check" ENDS 1
    COMMAND "${CMAKE_COMMAND}" "-DBUILD=${BUILD}" -DSTALE_FIXTURE=ON "-DLINK_FORMAT=${LINK_FORMAT}"
      "-DIMAGE=${control_image}" "-DMAP=${control_map}" "-DLINK_READER=${LINK_READER}" "-DLINK_PATH_READER=${LINK_PATH_READER}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/prove-link-optimization.cmake"
    INPUT_FILE "${stdin_closed}" ERROR_VARIABLE rejected)
  if(NOT rejected MATCHES "fixture-prebuilt" OR NOT rejected MATCHES "fixture-in-tree")
    scfa_fault(option-effect FOUND "the fixture diagnosis omits a stale row"
      NEEDED "every stale row in one diagnosis" NEXT "Check the stale list in native-link-coverage.cmake")
  endif()
  message(STATUS "stale: ${rejected}")
  if(LINK_FORMAT STREQUAL "COFF")
    scfa_prove_build_inputs_keep_their_folder("${BUILD}")
  endif()
endfunction()

scfa_prove_link_optimization()
