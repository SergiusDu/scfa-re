include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Links a small game as Ninja does on Windows, with objects named from the build folder on, and proves that the check of the
# link knows them as the build's own, while an object that lies in the checkout stays unexplained.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto

# Gives <out> the native inputs of a link that has <option>, sorted.
function(_scfa_inputs_of_a_link out option own foreign)
  set(IMAGE "${BUILD}/game.exe")
  scfa_run(WHY "link the fixture game from the folder of its build"
    COMMAND "${COMPILER}" ${target} -flto=thin -fuse-ld=lld -nostdlib -Wl,--entry,ScfaLinkFixtureEntry -Wl,--pdb= ${option}
      "${fixtures}/fixture-game-two.o" "${own}" "${foreign}" icon.res -o "${IMAGE}"
    WORKING_DIRECTORY "${BUILD}" INPUT_FILE "${stdin_closed}")
  scfa_windows_link_modules(native "${IMAGE}" "${LINK_READER}" BUILD)
  list(SORT native)
  set(${out} "${native}" PARENT_SCOPE)
endfunction()

function(scfa_prove_build_inputs_keep_their_folder fixtures)
  set(SOURCES "${fixtures}/checkout")
  set(BUILD "${SOURCES}/build/play")
  file(MAKE_DIRECTORY "${BUILD}/src" "${SOURCES}/src")
  file(COPY_FILE "${fixtures}/fixture-native.o" "${BUILD}/src/own.o")
  file(COPY_FILE "${fixtures}/fixture-native-two.o" "${SOURCES}/src/foreign.o")
  scfa_write("${BUILD}/icon.rc" CONTENT "1 RCDATA { 1 }\n" WHY "give the link a resource")
  cmake_path(GET LINK_READER PARENT_PATH tools)
  cmake_path(GET LINK_READER EXTENSION LAST_ONLY suffix)
  scfa_run(WHY "make a resource, for which the linker writes an object of its own"
    COMMAND "${tools}/llvm-rc${suffix}" /no-preprocess /fo icon.res icon.rc
    WORKING_DIRECTORY "${BUILD}" INPUT_FILE "${stdin_closed}")

  cmake_path(NATIVE_PATH SOURCES checkout)
  set(option "-Wl,-Xlink=/pdbsourcepath:${checkout}")
  set(needed "${BUILD}/internal .obj file created from .res files" "${BUILD}/src/own.o" "${SOURCES}/src/foreign.o")
  foreach(given IN ITEMS "" "${option}")
    _scfa_inputs_of_a_link(found "${given}" src/own.o "${SOURCES}/src/foreign.o")
    if(NOT found STREQUAL needed)
      scfa_fault(option-effect FOUND "a link with '${given}' reports '${found}'" NEEDED "${needed}"
        NEXT "Inspect scfa_windows_input_of_the_build in windows-link-modules.cmake")
    endif()
  endforeach()

  # An object of the checkout that has the name of one of the build is there itself, so it keeps its own folder.
  file(COPY_FILE "${fixtures}/fixture-native.o" "${BUILD}/src/twin.o")
  file(COPY_FILE "${fixtures}/fixture-native-two.o" "${SOURCES}/src/twin.o")
  _scfa_inputs_of_a_link(found "${option}" "${BUILD}/src/twin.o" "${SOURCES}/src/twin.o")
  list(TRANSFORM needed REPLACE "/(own|foreign)[.]o$" "/twin.o")
  if(NOT found STREQUAL needed)
    scfa_fault(option-effect FOUND "two objects of one name are reported as '${found}'" NEEDED "${needed}"
      NEXT "Inspect scfa_windows_input_of_the_build in windows-link-modules.cmake")
  endif()
  message(STATUS "named from the build folder on: ${found}")
endfunction()
