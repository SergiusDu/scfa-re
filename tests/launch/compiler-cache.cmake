# The compiler cache with the real ccache and the real compiler, on one small source: cmake/options/compile/compiler-cache.cmake as the
# builds include it, with cmake/options/compile/compile.sh on Linux and macOS and cmake/options/compile/compile.h on Windows. The other tests of the cache
# read the files or ask the programs in memory; here the parts have to fit together. ctest runs it as `compiler_cache`:
#
#   cmake -DBUILD=<a configured build folder> -DWORK=<a folder of its own> -P tests/launch/compiler-cache.cmake
#
# It compiles the source a dozen times and writes less than 10 MB, all of it into WORK, the cache too. Without a ccache
# it says so and ends; with SCFA_CCACHE_NEEDED in the environment, as in the workflows, that is a failure.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
load_cache("${BUILD}" READ_WITH_PREFIX THE_ CMAKE_CXX_COMPILER CMAKE_TOOLCHAIN_FILE CMAKE_MAKE_PROGRAM)
file(REMOVE_RECURSE "${WORK}")
set(ENV{CCACHE_DIR} "${WORK}/cache")
foreach(name CCACHE_DISABLE CCACHE_CONFIGPATH CCACHE_NAMESPACE CCACHE_REMOTE_STORAGE CL _CL_)
  unset(ENV{${name}})
endforeach()
set(WRONG 0)
set(SUFFIX o)
if(CMAKE_HOST_WIN32)
  set(SUFFIX obj)
endif()

# Two checkouts of one project, each with its build folder, as deep as those of the presets.
foreach(checkout first second)
  file(WRITE "${WORK}/${checkout}/CMakeLists.txt" "cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})\nproject(CompilerCache C CXX)\n"
    "set(SCFA_PGO_PROFILE_USED \"\")\nset(SCFA_PGO_NAMES_USED names.txt)\n"
    "file(TOUCH \"\${PROJECT_BINARY_DIR}/names.txt\")\n"
    "include(\"${SOURCE}/cmake/base/run/run.cmake\")\n" # else a toolchain file brings it
    "include(\"${SOURCE}/cmake/base/marks/every-target.cmake\")\n"
    "file(MAKE_DIRECTORY \"\${PROJECT_BINARY_DIR}/record\")\n" # as cmake/base/record/record.cmake: ccache makes none
    "include(\"${SOURCE}/cmake/options/compile/compiler-cache.cmake\")\nadd_library(one OBJECT src/one.cpp)\n"
    "target_include_directories(one PRIVATE src)\ntarget_compile_options(one PRIVATE \${OPTIONS})\nscfa_give_every_target()\n")
  file(WRITE "${WORK}/${checkout}/src/one.cpp" "#include \"one.h\"\nnamespace\n{\n  int Hidden(int number)\n  {\n"
    "    return number * kFactor;\n  }\n} // namespace\nint One(int number)\n{\n  return Hidden(number) + SCFA_ADDED;\n}\n")
  file(WRITE "${WORK}/${checkout}/src/one.h" "#ifndef SCFA_ADDED\n#define SCFA_ADDED 0\n#endif\nconstexpr int kFactor = 3;\n")
endforeach()

# Runs a program, which has to succeed, and sets <out> to what it prints.
function(run out)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE text ERROR_VARIABLE text)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "${ARGN} ended with ${status}:\n${text}")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Compiles the source of <checkout> anew with the options behind it. Its object has to come from the cache when <wanted>
# is hit, and from the compiler when that is miss. Sets OBJECT to the digest of the object.
function(compile what checkout wanted)
  set(build "${WORK}/${checkout}/build/one")
  set(toolchain "")
  if(ELSEWHERE)
    set(toolchain "-DCMAKE_C_COMPILER=${ELSEWHERE}/llvm/bin/clang" "-DCMAKE_CXX_COMPILER=${ELSEWHERE}/llvm/bin/clang++")
    if(EXISTS "${ELSEWHERE}/MacOSX.sdk")
      list(APPEND toolchain "-DCMAKE_OSX_SYSROOT=${ELSEWHERE}/MacOSX.sdk")
    endif()
  elseif(THE_CMAKE_TOOLCHAIN_FILE)
    set(toolchain "-DCMAKE_TOOLCHAIN_FILE=${THE_CMAKE_TOOLCHAIN_FILE}")
  else()
    set(toolchain "-DCMAKE_CXX_COMPILER=${THE_CMAKE_CXX_COMPILER}")
  endif()
  run(text "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${THE_CMAKE_MAKE_PROGRAM}" ${toolchain}
    -DCMAKE_BUILD_TYPE=Release -DSCFA_COMPILER_CACHE=ON "-DOPTIONS=${ARGN}" -S "${WORK}/${checkout}" -B "${build}")
  if(NOT text MATCHES "Compiler cache: ([^\n]+ccache[^\n]*)")
    string(REGEX MATCH "No compiler cache[^\n]*" why "${text}")
    if(DEFINED ENV{SCFA_CCACHE_NEEDED})
      message(FATAL_ERROR "${why}")
    endif()
    message("skipped: ${why}")
    file(REMOVE_RECURSE "${WORK}")
    cmake_language(EXIT 0)
  endif()
  set(ccache "${CMAKE_MATCH_1}")
  set(object "${build}/CMakeFiles/one.dir/src/one.cpp.${SUFFIX}")
  file(REMOVE "${object}")
  run(text "${ccache}" --zero-stats)
  run(text "${CMAKE_COMMAND}" --build "${build}")
  run(stats "${ccache}" --print-stats)
  set(got nothing)
  if("\n${stats}" MATCHES "\ncompile_failed\t1\n") # then the compiler ran once more without the cache
    set(got "a compile that failed")
  elseif("\n${stats}" MATCHES "\nunsupported_compiler_option\t1\n")
    set(got refused)
  elseif("\n${stats}" MATCHES "\npreprocessed_cache_hit\t1\n")
    set(got hit)
  elseif("\n${stats}" MATCHES "\ncache_miss\t1\n")
    set(got miss)
  endif()
  if(got STREQUAL wanted)
    message("ok: ${what}: ${wanted}")
  else()
    string(REGEX REPLACE "[^\n]*\t0\n" "" stats "${stats}")
    message("WRONG: ${what}: ${wanted} expected, got ${got}\n${stats}")
    math(EXPR WRONG "${WRONG} + 1")
    set(WRONG ${WRONG} PARENT_SCOPE)
  endif()
  file(SHA256 "${object}" digest)
  set(OBJECT "${digest}" PARENT_SCOPE)
endfunction()

# Says whether <what> holds.
function(expect what)
  if(${ARGN})
    message("ok: ${what}")
  else()
    message("WRONG: ${what}")
    math(EXPR WRONG "${WRONG} + 1")
    set(WRONG ${WRONG} PARENT_SCOPE)
  endif()
endfunction()

compile("an empty cache" first miss)
set(compiled "${OBJECT}")
compile("the same once more" first hit)
expect("the object from the cache is the compiled one" OBJECT STREQUAL compiled)
set(ninja "${THE_CMAKE_MAKE_PROGRAM}" -C "${WORK}/first/build/one")
set(one "CMakeFiles/one.dir/src/one.cpp.${SUFFIX}")
run(list ${ninja} -t deps "${one}")
expect("Ninja knows its header" list MATCHES "one[.]h")
run(work ${ninja} -n "${one}")
expect("it has nothing to do" work MATCHES "no work to do")
compile("another checkout" second hit)
expect("its object is the one of the first" OBJECT STREQUAL compiled)

file(READ "${WORK}/first/src/one.h" header)
string(REPLACE "= 3" "= 5" changed "${header}")
file(WRITE "${WORK}/first/src/one.h" "${changed}")
run(work ${ninja} -n "${one}")
expect("Ninja compiles the source for another header" work MATCHES "one[.]cpp")
compile("another header" first miss)
expect("its object is another one" NOT OBJECT STREQUAL compiled)
file(WRITE "${WORK}/first/src/one.h" "${header}")
compile("the old header again" first hit)
expect("its object is the first one" OBJECT STREQUAL compiled)

compile("another macro" first miss -DSCFA_ADDED=7)
expect("its object is another one" NOT OBJECT STREQUAL compiled)
set(option -fwrapv)
if(CMAKE_HOST_WIN32) # one that ccache refuses by itself
  set(option /clang:-fwrapv)
endif()
compile("another option" first miss ${option})

# Above 8,192 letters ccache gives the command to cmake/options/compile/compile.h in a file. The other systems have no such limit.
set(many "")
foreach(number RANGE 400)
  list(APPEND many "-DSCFA_LONG_COMMAND_${number}=1")
endforeach()
compile("a long command" first miss ${many})
set(compiled "${OBJECT}")
compile("the long command once more" first hit ${many})
expect("its object is the compiled one" OBJECT STREQUAL compiled)

# Windows takes a path of more than 260 letters only in a form of its own. clang uses it, and so finds the file.
string(REPEAT "long" 40 long)
file(WRITE "${WORK}/first/src/${long}/${long}/asked.h" "")
file(READ "${WORK}/first/src/one.cpp" source)
file(WRITE "${WORK}/first/src/one.cpp" "#if !__has_include(\"${long}/${long}/asked.h\")\n#error \"not found\"\n#endif\n${source}")
compile("a file with a long path that a source asks for" first miss)
compile("the long path once more" first hit)

# On each computer LLVM and the SDK lie in another folder, often below the user's own. Neither the text of a source nor
# the object with its lines for a debugger may name it, or no computer finds what another one has compiled.
if(NOT CMAKE_HOST_WIN32)
  file(READ "${WORK}/second/src/one.cpp" source)
  # What a toolchain file chose is not in the cache.
  file(STRINGS "${WORK}/first/build/one/CMakeFiles/rules.ninja" text REGEX "^  command = .*clang[+][+]")
  if(NOT text MATCHES "([^ \"}]+)/bin/clang[+][+]")
    message(FATAL_ERROR "no clang++ in the commands of ${WORK}/first/build/one")
  endif()
  set(llvm "${CMAKE_MATCH_1}")
  file(STRINGS "${WORK}/first/build/one/build.ninja" text REGEX "^  FLAGS = ")
  set(sdk "")
  if(text MATCHES " -isysroot ([^ ]+)")
    set(sdk "${CMAKE_MATCH_1}")
  endif()
  foreach(checkout first second)
    file(WRITE "${WORK}/${checkout}/src/one.cpp" "#include <stddef.h>\n#include <stdio.h>\n${source}")
    file(REMOVE_RECURSE "${WORK}/${checkout}/build")
    file(MAKE_DIRECTORY "${WORK}/home of ${checkout}")
    file(CREATE_LINK "${llvm}" "${WORK}/home of ${checkout}/llvm" SYMBOLIC)
    if(sdk)
      file(CREATE_LINK "${sdk}" "${WORK}/home of ${checkout}/MacOSX.sdk" SYMBOLIC)
    endif()
  endforeach()
  set(ELSEWHERE "${WORK}/home of first")
  compile("headers of LLVM and of the system, with lines" first miss -gline-tables-only)
  set(compiled "${OBJECT}")
  file(STRINGS "${WORK}/first/build/one/CMakeFiles/one.dir/src/one.cpp.o" named REGEX "home of")
  expect("the object names no folder of this computer" NOT named MATCHES "home of")
  set(ELSEWHERE "${WORK}/home of second")
  compile("LLVM and the SDK in the folder of somebody else" second hit -gline-tables-only)
  expect("its object is the one of the first" OBJECT STREQUAL compiled)
  file(REMOVE "${WORK}/second/build/one/CMakeFiles/one.dir/src/one.cpp.o")
  set(ENV{CCACHE_RECACHE} 1) # compiles, and does not look
  run(text "${CMAKE_COMMAND}" --build "${WORK}/second/build/one")
  unset(ENV{CCACHE_RECACHE})
  file(SHA256 "${WORK}/second/build/one/CMakeFiles/one.dir/src/one.cpp.o" OBJECT)
  expect("compiled there it is the same too" OBJECT STREQUAL compiled)
  set(ELSEWHERE "")
  file(REMOVE_RECURSE "${WORK}/first/build")
  compile("the usual build once more" first miss)
  compile("and from the cache" first hit)
endif()

# A job with the cache stops at each compile that ccache let go past it, and names it: cmake/cache/judge-use.cmake.
function(judge out)
  execute_process(COMMAND "${CMAKE_COMMAND}" "-DCASE=cache of a build" "-DCCACHE=${ccache}"
    "-DRECORD=${WORK}/first/build/one/record" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/marks.cmake"
    OUTPUT_VARIABLE text ERROR_VARIABLE text RESULT_VARIABLE status)
  string(REGEX REPLACE "[ \n]+" " " text "${text}")
  set(${out} "${text} status ${status}" PARENT_SCOPE)
endfunction()
load_cache("${WORK}/first/build/one" READ_WITH_PREFIX ITS_ SCFA_CCACHE)
set(ccache "${ITS_SCFA_CCACHE}")
judge(said)
expect("a build that used its cache passes" said MATCHES "1 taken, 0 compiled")
compile("an option that ccache refuses" first refused -ftime-trace)
judge(said)
expect("it stops, with the source and the reason" said MATCHES
  "cache-used: .* src/one[.]cpp: unsupported_compiler_option Needed")

file(REMOVE_RECURSE "${WORK}")
if(WRONG)
  message(FATAL_ERROR "${WRONG} of the lines above are wrong. The compiler cache would compile everything again, or hand out "
    "an object of other sources: docs/reference/SWITCHES.md, \"Compiler cache\".")
endif()
