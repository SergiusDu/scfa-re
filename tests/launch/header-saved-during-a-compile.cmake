include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Included by tests/launch/compiler-cache.cmake: a header is saved after ccache has read it and before the compiler does, as
# an editor may do during a build. The object of the new text then lies in the cache under the name of the old text, and
# no later build may get it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/steps-of-the-cache-cases.cmake")

# ccache itself sees a save that comes a tenth of a second after its start or later. So that the case does not hang on the
# speed of the computer, its ccache compares no times: then it sees no save, as with one in that first tenth. The save is
# made by a program that ccache starts before the compiler, and only in the one build that CCACHE_PREFIX is set for.
function(prove_that_no_mixed_object_stays)
  set(root "${WORK}/first")
  set(settings "${root}/cmake/settings/compiler-cache.cmake")
  file(READ "${settings}" rows)
  string(REPLACE " prefix_command= " " " changed "${rows}")
  string(REPLACE "sloppiness=time_macros" "sloppiness=time_macros,include_file_mtime,include_file_ctime" changed "${changed}")
  scfa_write("${settings}" CONTENT "${changed}" WHY "the case takes its own program before the compiler, and no time counts")
  file(READ "${root}/CMakeLists.txt" project)
  string(REPLACE "add_library(one " "include(cmake/base/record/record.cmake)\nscfa_record()\nadd_library(one " changed "${project}")
  scfa_write("${root}/CMakeLists.txt" CONTENT "${changed}" WHY "a build that is measured, as the game's is")
  file(READ "${root}/src/one.cpp" source)
  compile("a build that is measured" first hit)

  set(old "constexpr int kSaved = 3;\n")
  scfa_write("${root}/src/saved.h" CONTENT "${old}" WHY "the header that is saved during the compile")
  scfa_write("${root}/src/one.cpp" CONTENT "#include \"saved.h\"\nint One()\n{\n  return kSaved;\n}\n" WHY "a source with that header")
  # ccache divides the words at spaces and looks for the program in PATH, and it starts it in the build folder.
  scfa_write("${root}/build/one/save.cmake" WHY "saves the header before the compiler reads it" CONTENT
    "math(EXPR last \"\${CMAKE_ARGC} - 1\")\nset(command \"\")\nforeach(at RANGE 4 \${last})\n  string(REPLACE \";\" \"\\\\;\" word \"\${CMAKE_ARGV\${at}}\")\n  list(APPEND command \"\${word}\")\nendforeach()\nif(\"\${command}\" MATCHES \"one[.]cpp\")\n  file(WRITE ../../src/saved.h \"constexpr int kSaved = 5;\\n\")\nendif()\nexecute_process(COMMAND \${command} COMMAND_ERROR_IS_FATAL ANY)\n")
  cmake_path(GET CMAKE_COMMAND PARENT_PATH programs)
  cmake_path(GET CMAKE_COMMAND FILENAME program)
  set(path "$ENV{PATH}")
  set(separator ":")
  if(CMAKE_HOST_WIN32)
    set(separator ";")
  endif()
  set(ENV{PATH} "${programs}${separator}${path}")
  set(ENV{CCACHE_PREFIX} "${program} -P save.cmake --")
  set(CONFIGURED ON)
  compile("a header that is saved during the compile" first one)
  unset(ENV{CCACHE_PREFIX})
  set(ENV{PATH} "${path}")
  set(mixed "${OBJECT}")
  file(READ "${root}/src/saved.h" text)
  expect("it was saved" text MATCHES "= 5")

  scfa_write("${root}/src/saved.h" CONTENT "${old}" WHY "the old text again")
  compile("its old text again is compiled, and what was only taken stays" first one)
  expect("its object is not the one of the other text" NOT OBJECT STREQUAL mixed)
  set(compiled "${OBJECT}")
  compile("nothing is saved: what the build made stays" first hit)
  expect("its object is the one that was made" OBJECT STREQUAL compiled)

  scfa_write("${settings}" CONTENT "${rows}" WHY "the settings of the game again")
  scfa_write("${root}/CMakeLists.txt" CONTENT "${project}" WHY "the project of the other cases again")
  scfa_write("${root}/src/one.cpp" CONTENT "${source}" WHY "the old source again")
endfunction()
