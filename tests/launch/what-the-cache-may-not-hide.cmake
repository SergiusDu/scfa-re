include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Included by tests/launch/compiler-cache.cmake: the faults that the older launchers of this project had. An error of the
# compiler, the bytes that the assembler reads, and a checkout or a ccache that the cache cannot work with.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/steps-of-the-cache-cases.cmake")

# Configures the first checkout's sources in <folder> and expects a build without the cache, for the reason that <why> is.
function(_configure_without_a_cache what folder why)
  scfa_parent_build_tools(tools "${BUILD}")
  run(text "${CMAKE_COMMAND}" -G Ninja ${tools} "-DSCFA_MODE=${MODE}" -DCMAKE_BUILD_TYPE=Release -DSCFA_COMPILER_CACHE=ON
    -DOPTIONS= -S "${folder}" -B "${folder}/build/without")
  string(REGEX MATCH "No compiler cache: [^\n]*" said "${text}")
  expect("${what}: it says why there is no cache" said MATCHES "${why}")
  run(_ "${CMAKE_COMMAND}" --build "${folder}/build/without")
  file(STRINGS "${folder}/build/without/build.ninja" launched REGEX "LAUNCHER = .*ccache")
  expect("${what}: it builds without one" NOT launched)
endfunction()

function(prove_that_the_cache_hides_nothing)
  set(root "${WORK}/first")
  file(READ "${root}/src/one.cpp" source)

  # https://github.com/Draiget/scfa-re/issues/1033: clang says it where it leaves the header, and a text whose includes are
  # replaced already has no such place. So the compiler has to get the source itself.
  compile("the option that refuses a header which leaves its packing" first miss -Werror=pragma-pack)
  scfa_write("${root}/src/packed.h" WHY "a header that leaves its packing to whoever includes it"
    CONTENT "#pragma once\n#pragma pack(2)\nstruct Packed\n{\n  char letter;\n  int number;\n};\n")
  scfa_write("${root}/src/one.cpp" WHY "a source behind that header"
    CONTENT "#include \"packed.h\"\nstruct Behind\n{\n  char letter;\n  int number;\n};\nint One()\n{\n  return static_cast<int>(sizeof(Behind) + sizeof(Packed));\n}\n")
  foreach(time IN ITEMS "the first time" "and every time")
    scfa_ask(said WHY "does the compiler refuse the header" ENDS 0 1 COMMAND "${CMAKE_COMMAND}" --build "${root}/build/one")
    expect("a header that leaves its packing is an error, ${time}" said_END EQUAL 1 AND said MATCHES "#pragma pack alignment value is modified")
  endforeach()

  # https://github.com/Draiget/scfa-re/issues/1031: the assembler reads the file, so its bytes are in no text that ccache has.
  scfa_write("${root}/build/one/bytes.bin" CONTENT "AAAA" WHY "the file that the assembler reads")
  scfa_write("${root}/src/one.cpp" WHY "a source with a file in it"
    CONTENT "__asm__(\".data\\n.incbin \\\"bytes.bin\\\"\\n.text\");\nint One()\n{\n  return 1;\n}\n")
  compile("a file that the assembler reads" first refused)
  set(before "${OBJECT}")
  scfa_write("${root}/build/one/bytes.bin" CONTENT "BBBB" WHY "other bytes in the same file")
  compile("other bytes in it" first refused)
  expect("the object has the other bytes" NOT OBJECT STREQUAL before)
  scfa_write("${root}/src/one.cpp" CONTENT "${source}" WHY "the old source again")

  # An older ccache ignores a setting that it does not know and says nothing.
  set(finder "${root}/cmake/cache/find-ccache.cmake")
  file(READ "${finder}" text)
  set(release "scfa_tool_of(SCFA_CCACHE_OLDEST ALL ccache RELEASE)\n")
  string(REPLACE "${release}" "${release}set(SCFA_CCACHE_OLDEST 999.0)\n" changed "${text}")
  expect("the finder asks for a newer ccache than there is" NOT changed STREQUAL text)
  scfa_write("${finder}" CONTENT "${changed}" WHY "every ccache is older than this one")
  _configure_without_a_cache("a ccache that is too old" "${root}" "is not ccache 999[.]0 or newer")
  scfa_write("${finder}" CONTENT "${text}" WHY "the release that the builds ask for again")

  if(NOT CMAKE_HOST_WIN32) # no name of Windows holds a colon
    set(with_colon "${WORK}/a:colon")
    file(COPY "${root}/cmake" "${root}/src" "${root}/CMakeLists.txt" DESTINATION "${with_colon}")
    _configure_without_a_cache("a checkout with a colon in its path" "${with_colon}" "the path of this checkout holds a colon")
  endif()
endfunction()
