# The compiler cache by behaviour: ccache itself is the launcher (cmake/options/compile/compiler-cache.cmake with the
# settings of cmake/settings/compiler-cache.cmake), and a small project of two sources with one header is compiled in
# two folders through it. What became of each compile is read from the counters of ccache (--print-stats), and whether a
# build took less from the cache than it must, from cmake/cache/judge-use.cmake with the record that ccache wrote.
# No case reads the text of a CMake file of the build. ctest runs it as `compiler_cache`:
#
#   cmake -DBUILD=<a configured build folder> -DCOMPILER=<its C++ compiler> -DWORK=<a folder of its own> -P tests/launch/compiler-cache.cmake
#
# It compiles the two sources three dozen times and writes less than 50 MB, all of it into WORK, the cache too. Without a
# ccache it says so and ends; with SCFA_CCACHE_NEEDED in the environment, as in the workflows, that is a failure.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/options/compile/compiler-cache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/steps-of-the-cache-cases.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/object-without-the-cache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/header-saved-during-a-compile.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/what-the-cache-may-not-hide.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cache-that-is-required.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
load_cache("${BUILD}" READ_WITH_PREFIX THE_ CMAKE_MAKE_PROGRAM CMAKE_TOOLCHAIN_FILE)
file(REMOVE_RECURSE "${WORK}")
scfa_made("${WORK}") # so that scfa_delete takes the objects of the cases for its own
set(ENV{CCACHE_DIR} "${WORK}/cache")
foreach(name CLANG_NO_DEFAULT_CONFIG CCACHE_DISABLE CCACHE_CONFIGPATH CCACHE_NAMESPACE CCACHE_REMOTE_STORAGE CL _CL_)
  unset(ENV{${name}})
endforeach()
set(SUFFIX o)
set(EXE "")
if(CMAKE_HOST_WIN32)
  set(SUFFIX obj)
  set(EXE .exe)
endif()

# Two checkouts of one project, each with cmake/ and a build folder of its own. The second has another name, lies deeper and
# has a space in its path.
set(second "another folder/deeper/checkout")
file(GLOB profiles RELATIVE "${SOURCE}/cmake/options/pgo" "${SOURCE}/cmake/options/pgo/*")
foreach(checkout IN ITEMS first "${second}")
  file(COPY "${SOURCE}/cmake/base" "${SOURCE}/cmake/cache" "${SOURCE}/cmake/settings" "${SOURCE}/cmake/options"
    DESTINATION "${WORK}/${checkout}/cmake" FILES_MATCHING PATTERN "*.cmake" PATTERN pgo EXCLUDE PATTERN try EXCLUDE)
  foreach(profile IN LISTS profiles) # the rows ask that each is there, and none is read here
    scfa_write("${WORK}/${checkout}/cmake/options/pgo/${profile}" CONTENT "" WHY "a row of the settings names the profile")
  endforeach()
  scfa_write("${WORK}/${checkout}/CMakeLists.txt" WHY "the small project of the cache cases"
    CONTENT "cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})\ninclude(cmake/base/least.cmake NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)\ninclude(cmake/options/settings.cmake)\nscfa_choose_mode()\nproject(CompilerCache C CXX)\ninclude(cmake/base/run/run.cmake)\ninclude(cmake/base/marks/every-target.cmake)\nfile(MAKE_DIRECTORY \"\${PROJECT_BINARY_DIR}/record\")\ninclude(cmake/options/compile/compiler-cache.cmake)\nscfa_place_of_rows(SCFA_SETTINGS_SYSTEM)\nset(SCFA_SETTINGS_ARCHITECTURE X64)\nscfa_every_target_takes(compile no-configuration-file)\nscfa_prepare_compiler_cache()\nadd_library(one OBJECT src/one.cpp src/two.cpp)\ntarget_include_directories(one PRIVATE src)\ntarget_compile_options(one PRIVATE \${OPTIONS})\nscfa_give_every_target()\n")
  scfa_write("${WORK}/${checkout}/src/one.h" WHY "the header of the small project"
    CONTENT "#pragma once\n#ifndef SCFA_ADDED\n#define SCFA_ADDED 0\n#endif\nconstexpr int kFactor = 3;\ninline int Times(int number)\n{\n  return number * kFactor;\n}\n")
  scfa_write("${WORK}/${checkout}/src/one.cpp" WHY "a source of the small project"
    CONTENT "#include \"one.h\"\nnamespace\n{\n  int Hidden(int number)\n  {\n    return Times(number);\n  }\n} // namespace\nint One(int number)\n{\n  return Hidden(number) + SCFA_ADDED;\n}\n")
  scfa_write("${WORK}/${checkout}/src/two.cpp" WHY "another source of the small project"
    CONTENT "#include \"one.h\"\nint Two(int number)\n{\n  return Times(number) + 1 + SCFA_ADDED;\n}\n")
endforeach()
file(READ "${WORK}/first/src/one.h" header)
file(READ "${WORK}/first/src/one.cpp" source)

set(OTHER_COMPILER OFF)
set(CONFIGURED OFF)
set(MODE DEV)
set(FOLDER_OF_ITS_KIND OFF)

# ---- the same sources: the object comes from the cache, in every checkout ----
compile("an empty cache" first miss)
set(compiled "${OBJECT}")
compile("the same folder once more" first hit)
expect("the object from the cache is the compiled one" OBJECT STREQUAL compiled)
set(ninja "${THE_CMAKE_MAKE_PROGRAM}" -C "${WORK}/first/build/one")
set(one "CMakeFiles/one.dir/src/one.cpp.${SUFFIX}")
run(list ${ninja} -t deps "${one}")
expect("Ninja knows its header" list MATCHES "one[.]h")
run(work ${ninja} -n "${one}")
expect("it has nothing to do" work MATCHES "no work to do")
compile("another checkout" "${second}" hit)
expect("its object is the one of the first" OBJECT STREQUAL compiled)

# Configures the second checkout with <now> in the place of <old> in its <file>. What the compiler is told decides, and not
# how the file of ours says it.
function(change_and_compile what wanted file old now)
  set(file "${WORK}/${second}/${file}")
  file(READ "${file}" text)
  string(REPLACE "${old}" "${now}" changed "${text}")
  expect("${what}: it is another text" NOT changed STREQUAL text)
  scfa_write("${file}" CONTENT "${changed}" WHY "the case changes one thing")
  compile("${what}" "${second}" ${wanted})
  scfa_write("${file}" CONTENT "${text}" WHY "the next case begins with the file as it was")
endfunction()
foreach(file IN ITEMS cmake/options/named-options.cmake
    cmake/settings/compiler-cache.cmake cmake/settings/named.cmake)
  change_and_compile("a comment in ${file}" hit "${file}" "\n\n" "\n\n# a remark, \"with a quote\n")
endforeach()
# The recipe file itself counts as it stands: a comment in it is another key, so each source is compiled once again.
change_and_compile("a comment in the recipe of the cache" miss cmake/options/compile/compiler-cache.cmake
  "\n\n" "\n\n# a remark, \"with a quote\n")
# ccache compares only that these options are there. Each of them is another text for a debugger, so another object.
change_and_compile("a map to another name in its row" miss cmake/settings/named.cmake
  "-ffile-prefix-map=<source>/= -ffile-prefix-map=<checkout>/=" "-ffile-prefix-map=<source>/=a/ -ffile-prefix-map=<checkout>/=a/")
change_and_compile("the maps in another order" miss cmake/settings/named.cmake
  "-ffile-prefix-map=<checkout>/= -ffile-prefix-map=<build>/=" "-ffile-prefix-map=<build>/= -ffile-prefix-map=<checkout>/=")
change_and_compile("a map from another folder" miss cmake/options/compile/compiler-cache.cmake
  "\"<source>\" \"\${PROJECT_SOURCE_DIR}\" \"<checkout>\"" "\"<source>\" \"\${PROJECT_SOURCE_DIR}/src\" \"<checkout>\"")
compile("the old text again" "${second}" hit)

# ---- another text ----
string(REPLACE "= 3" "= 5" changed "${header}")
scfa_write("${WORK}/first/src/one.h" CONTENT "${changed}" WHY "another header")
run(work ${ninja} -n "${one}")
expect("Ninja compiles the source for another header" work MATCHES "one[.]cpp")
compile("a changed header" first miss)
expect("its object is another one" NOT OBJECT STREQUAL compiled)
scfa_write("${WORK}/first/src/one.h" CONTENT "${header}" WHY "the old header again")
compile("the old header again" first hit)
expect("its object is the first one" OBJECT STREQUAL compiled)

# clang prints a text with one kind of line ends, so another kind is the same object: its code does not depend on them.
string(REPLACE "\n" "\r\n" with_two_letters "${header}")
scfa_write_file(not_written "${WORK}/first/src/one.h" "${with_two_letters}")
expect("the header is written" not_written STREQUAL "0")
compile("a header with two letters at the end of each line" first hit)
expect("its object is the first one" OBJECT STREQUAL compiled)
scfa_write("${WORK}/first/src/one.h" CONTENT "${header}" WHY "the old header again")

# An object may hold where a word stands (std::source_location::current() asks this builtin), so a space counts.
set(columns "")
foreach(space IN ITEMS "" " ")
  scfa_write("${WORK}/first/src/one.cpp" WHY "a source that asks for its own column"
    CONTENT "int One()\n{\n  return${space} __builtin_COLUMN();\n}\n")
  compile("a source with its column behind '${space}'" first one)
  list(APPEND columns "${OBJECT}")
endforeach()
list(REMOVE_DUPLICATES columns)
list(LENGTH columns objects)
expect("one more space is another object" objects EQUAL 2)

# The compiler gets the source itself, never a text in which each condition has its result: a counter would start later.
scfa_write("${WORK}/first/src/one.cpp" WHY "a counter in a condition"
  CONTENT "#if __COUNTER__ == 0\nint Counted() { return __COUNTER__; }\n#endif\n")
compile("a source that counts in a condition" first one)
set(counted "${OBJECT}")
compile("the counter once more" first hit)
expect("its object is the compiled one" OBJECT STREQUAL counted)
scfa_write("${WORK}/first/src/one.cpp" CONTENT "int Counted() { return 1; }\n" WHY "the same source with its number written out")
compile("the number that it has to be" first one)
expect("both have the same object" OBJECT STREQUAL counted)

# Windows takes a path of more than 260 letters only in a form of its own. clang uses it, and so finds the file.
string(REPEAT "long" 40 long)
file(WRITE "${WORK}/first/src/${long}/${long}/asked.h" "")
scfa_write("${WORK}/first/src/one.cpp" WHY "a source that asks for a file with a long path"
  CONTENT "#if !__has_include(\"${long}/${long}/asked.h\")\n#error \"not found\"\n#endif\n${source}")
compile("a file with a long path that a source asks for" first one)
compile("the long path once more" first hit)
scfa_write("${WORK}/first/src/one.cpp" CONTENT "${source}" WHY "the old source again")

# ---- another command ----
compile("another macro" first miss -DSCFA_ADDED=7)
expect("its object is another one" NOT OBJECT STREQUAL compiled)
compile("without the macro" first hit)
expect("its object is the first one" OBJECT STREQUAL compiled)
set(option -fwrapv)
if(CMAKE_HOST_WIN32 AND NOT THE_CMAKE_TOOLCHAIN_FILE MATCHES "(^|[/\\\\])windows-clang-x(64|86)[.]cmake$")
  set(option /clang:-fwrapv)
endif()
compile("another option" first miss ${option})

# Windows gives a program at most 32,767 letters, and its shell 8,191.
set(many "")
foreach(number RANGE 400)
  list(APPEND many "-DSCFA_LONG_COMMAND_${number}=1")
endforeach()
compile("a long command" first miss ${many})
set(long_command "${OBJECT}")
compile("the long command once more" first hit ${many})
expect("its object is the compiled one" OBJECT STREQUAL long_command)

# Options that clang would take from a file, and no command shows: the row no-configuration-file keeps them out. ccache
# keeps nothing for a command that names the folder of such a file, so the object here is always a compiled one.
scfa_write("${WORK}/clang/clang++.cfg" CONTENT "-DSCFA_ADDED=7\n" WHY "clang would take an option from it that no command shows")
compile("a configuration file of clang" first refused "--config-user-dir=${WORK}/clang")
expect("its option is not in the object" OBJECT STREQUAL compiled)

# ---- another compiler ----
# What another one makes may be the same bytes, but it is not from the cache.
set(OTHER_COMPILER ON)
compile("another compiler" first miss)
set(OTHER_COMPILER OFF)

# The program alone does not tell a compiler: most of it lies in the libraries beside it.
set(llvm "${WORK}/llvm")
set(beside "${llvm}/lib/clang/1/share/asan_ignorelist.txt" "${llvm}/sdk/SDKSettings.json")
if(CMAKE_HOST_WIN32)
  list(APPEND beside "${llvm}/bin/libLLVM-1.dll" "${llvm}/bin/libclang-cpp.dll")
else()
  list(APPEND beside "${llvm}/lib/libLLVM.so.1" "${llvm}/lib/libLLVM.dylib" "${llvm}/lib/libclang-cpp.dylib")
endif()
foreach(file IN LISTS beside ITEMS "${llvm}/bin/clang++${EXE}" "${llvm}/lib/libother.so")
  scfa_write("${file}" CONTENT "" WHY "a folder with the names of an LLVM")
endforeach()
scfa_files_beside_the_compiler(found "${llvm}/bin/clang++${EXE}" "${llvm}/sdk")
list(TRANSFORM found REPLACE "^.*/llvm/" "${llvm}/")
list(SORT found)
list(SORT beside)
expect("the files that decide an object beside the compiler are found" found STREQUAL beside)

# They are in a file that counts, or count by themselves as that file does: cmake/options/compile/compiler-cache.cmake.
compile("before one of them changes" first hit)
set(counted_file "${WORK}/first/build/one/CMakeFiles/ScfaObjectRows.txt")
if(CMAKE_HOST_WIN32)
  set(counted_file "${WORK}/first/build/one/CMakeFiles/ScfaCompared.txt")
endif()
file(READ "${counted_file}" counted_text)
scfa_write("${counted_file}" CONTENT "${counted_text}another one\n" WHY "a changed file that counts")
set(CONFIGURED ON) # the configure would write the file again
compile("a changed file beside the compiler" first miss)
set(CONFIGURED OFF)
compile("the old file again" first hit)

# ---- a recorded profile, which lies in each build folder ----
file(REAL_PATH "${COMPILER}" programs)
cmake_path(GET programs PARENT_PATH programs)
find_program(profdata llvm-profdata HINTS "${programs}" NO_DEFAULT_PATH NO_CACHE REQUIRED)
foreach(times IN ITEMS 100 200)
  scfa_write("${WORK}/${times}.proftext" CONTENT ":ir\n_Z3Onei\n1\n1\n${times}\n\n" WHY "a recorded profile")
  run(text "${profdata}" merge "${WORK}/${times}.proftext" -o "${WORK}/${times}.profdata")
endforeach()
foreach(checkout IN ITEMS first "${second}")
  file(COPY_FILE "${WORK}/100.profdata" "${WORK}/${checkout}/build/one/used.profdata")
endforeach()
compile("a profile" first miss "-fprofile-use=${WORK}/first/build/one/used.profdata")
set(profiled "${OBJECT}")
compile("the same profile in another checkout" "${second}" hit "-fprofile-use=${WORK}/${second}/build/one/used.profdata")
expect("its object is the one of the first" OBJECT STREQUAL profiled)
file(COPY_FILE "${WORK}/200.profdata" "${WORK}/first/build/one/used.profdata")
compile("another profile" first miss "-fprofile-use=${WORK}/first/build/one/used.profdata")

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/options/pgo-names.cmake")
# Sets <out> to the name that <compiler> of <version> gives to the profile <times>.
function(name_of_profile out compiler version times)
  set(CMAKE_CXX_COMPILER "${compiler}")
  set(CMAKE_CXX_COMPILER_VERSION ${version})
  scfa_name_of_pgo_profile(name "${WORK}/${times}.profdata")
  set(${out} "${name}" PARENT_SCOPE)
endfunction()
name_of_profile(name /one/clang++ 1 100)
name_of_profile(other_folder /another/clang++ 1 100)
name_of_profile(other_release /one/clang++ 2 100)
name_of_profile(other_profile /one/clang++ 1 200)
expect("the compiler in another folder: the same name of a profile" name STREQUAL other_folder)
expect("another release of it: another name" NOT name STREQUAL other_release)
expect("another profile: another name" NOT name STREQUAL other_profile)

# ---- without the cache: the same object, only slower ----
cmake_path(GET WORK FILENAME folder_of_the_test)
prove_same_object_without_the_cache("${folder_of_the_test}")
prove_that_no_mixed_object_stays()
prove_that_the_cache_hides_nothing()

# ---- lines for a debugger ----
foreach(checkout IN ITEMS first "${second}")
  scfa_write("${WORK}/${checkout}/src/one.cpp" CONTENT "#include <stddef.h>\n#include <stdio.h>\n${source}"
    WHY "headers of the compiler and of the system")
endforeach()
compile("headers of the compiler and of the system, with lines" first miss -gline-tables-only)
set(lines "${OBJECT}")
file(STRINGS "${WORK}/first/build/one/${one}" named REGEX "${folder_of_the_test}")
expect("the object names no folder of its checkout" NOT named)
compile("the lines in another checkout" "${second}" hit -gline-tables-only)
expect("its object is the one of the first" OBJECT STREQUAL lines)
foreach(checkout IN ITEMS first "${second}")
  scfa_write("${WORK}/${checkout}/src/one.cpp" CONTENT "${source}" WHY "the old source again")
endforeach()

# ---- each form in which a command names the checkout ----
# CompilerCacheRules.NoCompileCommandNamesTheCheckoutForTheCache lets through the forms that hit here. A definition never does.
foreach(checkout IN ITEMS first "${second}")
  foreach(name IN ITEMS given after system)
    scfa_write("${WORK}/${checkout}/${name}/${name}.h" CONTENT "inline int ${name}()\n{\n  return 1;\n}\n" WHY "a header of its own folder")
  endforeach()
  scfa_write("${WORK}/${checkout}/src/one.cpp" WHY "a source that uses each folder"
    CONTENT "#include <after.h>\n#include <system.h>\n${source}#ifdef SCFA_WHERE\nconst char* Where()\n{\n  return SCFA_WHERE;\n}\n#endif\nint All()\n{\n  return given() + after() + system();\n}\n")
  set(root "${WORK}/${checkout}")
  if(checkout STREQUAL "first")
    set(forms_first -include "${root}/given/given.h" "-idirafter${root}/after" -isystem "${root}/system")
  else()
    set(forms_second -include "${root}/given/given.h" "-idirafter${root}/after" -isystem "${root}/system")
  endif()
endforeach()
compile("folders and a header of the checkout" first miss ${forms_first})
set(with_folders "${OBJECT}")
compile("those of another checkout" "${second}" hit ${forms_second})
expect("its object is the one of the first" OBJECT STREQUAL with_folders)
compile("a folder in a definition" first miss ${forms_first} "-DSCFA_WHERE=\"${WORK}/first\"")
set(with_folders "${OBJECT}")
compile("that of another checkout" "${second}" miss ${forms_second} "-DSCFA_WHERE=\"${WORK}/${second}\"")
expect("its object is another one" NOT OBJECT STREQUAL with_folders)
foreach(checkout IN ITEMS first "${second}")
  scfa_write("${WORK}/${checkout}/src/one.cpp" CONTENT "${source}" WHY "the old source again")
endforeach()

# ---- a folder for each kind of build ----
# Nobody chose a folder for ccache here. Its settings and the shared folder lie in WORK, so no cache of this user is touched.
# The limit of all kinds together is 2 MB.
set(chosen "$ENV{CCACHE_DIR}")
unset(ENV{CCACHE_DIR})
foreach(name IN ITEMS HOME XDG_CACHE_HOME XDG_CONFIG_HOME LOCALAPPDATA APPDATA)
  set(ENV{${name}} "${WORK}/home")
endforeach()
file(MAKE_DIRECTORY "${WORK}/home")
set(ENV{SCFA_CACHE_DIR} "${WORK}/shared")
set(ENV{CCACHE_MAXSIZE} 2M)
set(FOLDER_OF_ITS_KIND ON)
compile("the kind DEV" first miss)
set(of_dev "${FOLDER_USED}")
set(MODE DEBUG)
compile("the same sources of the kind DEBUG" first miss)
set(of_debug "${FOLDER_USED}")
expect("each kind has a folder of its own" of_dev AND of_debug AND NOT of_dev STREQUAL of_debug)
set(MODE DEV)
compile("DEV again" first hit)
compile("DEV in another checkout" "${second}" hit)
expect("the checkout makes no folder" FOLDER_USED STREQUAL of_dev)

# DEBUG makes more than it may hold, then more than all kinds together may, and takes away nothing of DEV. ccache looks for
# what to take only in a folder of some 300 files, there in the part with the most of them, the oldest first
# (https://github.com/ccache/ccache/blob/master/src/ccache/storage/local/localstorage.cpp, perform_automatic_cleanup):
# so files lie in the part where DEV has an object, newer than that, and ccache counts them.
file(GLOB objects RELATIVE "${of_dev}" "${of_dev}/[0-9a-f]/[0-9a-f]/*")
list(FILTER objects EXCLUDE REGEX "stats|\\.lock")
list(GET objects 0 part)
cmake_path(GET part PARENT_PATH part)
file(GLOB of_debug_objects "${of_debug}/[0-9a-f]/[0-9a-f]/*")
list(FILTER of_debug_objects EXCLUDE REGEX "/stats$|\\.lock")
foreach(bytes IN ITEMS 4096 8192) # 300 of them: 1.2 MB and 2.4 MB, the limit of all kinds between the two
  set(MODE DEBUG)
  string(RANDOM LENGTH ${bytes} text)
  foreach(number RANGE 100 399)
    scfa_write("${of_debug}/${part}/${number}aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" CONTENT "${text}" WHY "what DEBUG made before")
  endforeach()
  file(TOUCH_NOCREATE ${of_debug_objects}) # newer than those 300, which go first then, in whichever part its objects lie
  set(ENV{CCACHE_MAXSIZE} 0)
  run(counted "${CCACHE_USED}" --dir "${of_debug}" --cleanup)
  set(ENV{CCACHE_MAXSIZE} 2M)
  scfa_write("${WORK}/first/src/one.cpp" CONTENT "int Of${bytes}() { return ${bytes}; }\n${source}" WHY "a source that is new")
  compile("DEBUG makes one object more, over 300 files of ${bytes} bytes" first one)
  file(GLOB left "${of_debug}/${part}/*aaaaaaaaaa")
  list(LENGTH left left)
  expect("its own go, as they are more than the share of one kind: ${left} are left" left LESS 10)
  scfa_write("${WORK}/first/src/one.cpp" CONTENT "${source}" WHY "the old source again")
  set(MODE DEV)
  compile("DEV kept its objects" first hit)
endforeach()

# What the owner of the computer chose for ccache stays: one folder, for every kind.
set(FOLDER_OF_ITS_KIND OFF)
unset(ENV{CCACHE_MAXSIZE})
set(ENV{CCACHE_DIR} "${chosen}")
compile("a folder that CCACHE_DIR names" first hit)
set(MODE DEBUG)
compile("another kind takes from it too" first hit)
unset(ENV{CCACHE_DIR})
scfa_write("${WORK}/chosen.conf" CONTENT "cache_dir = ${chosen}\n" WHY "the settings of the owner of a computer")
set(ENV{CCACHE_CONFIGPATH} "${WORK}/chosen.conf")
compile("a folder that the settings of ccache name" first hit)
unset(ENV{CCACHE_CONFIGPATH})
set(ENV{SCFA_CACHE_DIR} OFF)
compile("nothing is shared: the folder that ccache has by itself" first miss)
unset(ENV{SCFA_CACHE_DIR})
set(MODE DEV)
set(ENV{CCACHE_DIR} "${chosen}")

# ---- the judge ----
# A build that took less from the cache than it must says so, with the counters of ccache: the judge
# (cmake/cache/judge-use.cmake, through the marks case "cache of a build") passes the hit build above and stops
# at the build whose compiles ccache let go past it, naming the source and the reason ccache counted.
function(judge out)
  scfa_ask(text WHY "what the judge says of this build" EACH_END_BECAUSE "the end is a part of the answer"
    COMMAND "${CMAKE_COMMAND}" "-DCASE=cache of a build" "-DCCACHE=${CCACHE_USED}"
    "-DRECORD=${WORK}/first/build/one/record" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/marks.cmake" ERROR_VARIABLE wrong)
  string(REGEX REPLACE "[ \n]+" " " text "${text} ${wrong}")
  set(${out} "${text} status ${text_END}" PARENT_SCOPE)
endfunction()
compile("the hit build once more" first hit)
judge(said)
expect("a build that used its cache passes" said MATCHES "2 taken, 0 compiled")
compile("an option that ccache refuses" first refused -ftime-trace)
judge(said)
expect("it stops, with the source and the reason" said MATCHES "src/one[.]cpp: unsupported_compiler_option")
expect("and with the number ccache counted" said MATCHES "unsupported_compiler_option 2")

prove_that_a_required_cache_is_there()

file(REMOVE_RECURSE "${WORK}")
get_property(wrong_lines GLOBAL PROPERTY SCFA_WRONG_LINES)
list(LENGTH wrong_lines wrong_count)
if(wrong_count)
  scfa_fault(cache-used FOUND "${wrong_count} of the lines above are wrong" NEEDED "every line says ok"
    NEXT "Cure the case that is wrong: the cache would compile everything again, or hand out an object of other sources")
endif()
message("compiler_cache: all cases hold")
