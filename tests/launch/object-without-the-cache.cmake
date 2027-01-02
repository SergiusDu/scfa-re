include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Included by tests/launch/compiler-cache.cmake: a build without the cache makes the same object as one with it, and the
# object names no folder of the computer.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/steps-of-the-cache-cases.cmake")

# Compiles a source and a header that name themselves, as an assertion does, with the cache and then without it. The header
# is asked for by its whole path. <folder> is the name of the folder of the test, which no object may hold.
function(prove_same_object_without_the_cache folder)
  set(root "${WORK}/first")
  file(READ "${root}/src/one.cpp" source)
  scfa_write("${root}/src/named.h" WHY "a header that names itself"
    CONTENT "inline const char* Named()\n{\n  return __FILE__;\n}\n")
  scfa_write("${root}/src/one.cpp" WHY "a source that names itself and its header"
    CONTENT "#include \"${root}/src/named.h\"\nconst char* One(bool header)\n{\n  return header ? Named() : __FILE__;\n}\n")
  compile("a source that names its file" first one)
  scfa_parent_build_tools(tools "${BUILD}")
  run(_ "${CMAKE_COMMAND}" -G Ninja ${tools} "-DSCFA_MODE=${MODE}" -DCMAKE_BUILD_TYPE=Release -DSCFA_COMPILER_CACHE=OFF
    -DOPTIONS= -S "${root}" -B "${root}/build/two")
  run(_ "${CMAKE_COMMAND}" --build "${root}/build/two")
  set(object "${root}/build/two/CMakeFiles/one.dir/src/one.cpp.${SUFFIX}")
  file(SHA256 "${object}" alone)
  expect("its object without the cache is the same" alone STREQUAL OBJECT)
  foreach(name IN ITEMS one.cpp named.h)
    file(STRINGS "${object}" named REGEX "src/${name}")
    expect("it names ${name}" named)
  endforeach()
  file(STRINGS "${object}" named REGEX "${folder}")
  expect("and no folder of its checkout" NOT named)
  scfa_write("${root}/src/one.cpp" CONTENT "${source}" WHY "the old source again")
endfunction()
