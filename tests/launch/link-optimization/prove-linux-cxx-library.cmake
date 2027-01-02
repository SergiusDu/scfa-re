include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Proves that a Linux program is compiled and linked with the C++ library of the bundle — libc++, libc++abi, libunwind
# and the builtins made from the pinned LLVM source — and with no C++ library from elsewhere. It links a small game
# program the way cmake/base/toolchains/linux-clang-common.cmake tells the compiler to (the fixture throws through a
# separately compiled C callback and a frame of glibc, on a thread), asks judge-linux-cxx-library.cmake about its
# link lines, its linker map and the finished program, then plants each breach on its own and expects the judge to
# refuse it for that breach's reason: the archives found by their bare names in another folder (-l:libc++.a), headers
# from outside the bundle, the recipe's private staging folder used as a consumer's, the program start adapter on
# the simulation, and libstdc++ named beside the bundle. Given REAL_BUILD, it also asks every compile and link line
# of that build (ninja -t commands, with the contents of its response files appended) through the same judge, and
# refuses to skip that branch: a real build that is not asked proves nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")

foreach(word IN ITEMS BUNDLE CXX BUILD TRIPLE NM READELF OLDEST_GLIBC REAL_BUILD)
  if(NOT DEFINED ${word} OR "${${word}}" STREQUAL "")
    scfa_fault(option-effect FOUND "the Linux C++ library proof was not told its ${word}"
      NEEDED "BUNDLE, CXX, BUILD, TRIPLE, NM, READELF, OLDEST_GLIBC and REAL_BUILD (the build whose lines are judged)"
      NEXT "Run it through the test cxx_library_from_llvm_row")
  endif()
endforeach()
if(NOT EXISTS "${REAL_BUILD}/build.ninja")
  scfa_fault(option-effect FOUND "the real build in ${REAL_BUILD} has no build.ninja: its link lines cannot be asked"
    NEEDED "a configured build directory (REAL_BUILD), judged line by line" NEXT "Configure the build first, or pass its folder as REAL_BUILD")
endif()
file(MAKE_DIRECTORY "${BUILD}")
set(fixture "${CMAKE_CURRENT_LIST_DIR}/LinuxCxxLibraryGame.cpp")
set(callback "${CMAKE_CURRENT_LIST_DIR}/LinuxCxxLibraryCallback.c")
set(headers "-stdlib++-isystem" "${BUNDLE}/include/c++/v1")
set(archives "${BUNDLE}/lib/libc++.a" "${BUNDLE}/lib/libc++abi.a" "${BUNDLE}/lib/libunwind.a"
  "${BUNDLE}/lib/${TRIPLE}/libclang_rt.builtins.a")
list(JOIN headers " " header_words)
list(JOIN archives " " archive_words)
set(compile_line "\"${CXX}\" ${header_words} -O2 -pthread -c \"${fixture}\" -o \"${BUILD}/game.o\"")
set(callback_line "\"${CXX}\" -x c -O2 -pthread -c \"${callback}\" -o \"${BUILD}/callback.o\"")
scfa_run(WHY "compile the fixture game with the bundle's headers"
  COMMAND "${CXX}" ${headers} -O2 -pthread -c "${fixture}" -o "${BUILD}/game.o")
scfa_run(WHY "compile the C callback separately, as C"
  COMMAND "${CXX}" -x c -O2 -pthread -c "${callback}" -o "${BUILD}/callback.o")
set(link_line "\"${CXX}\" \"${BUILD}/game.o\" \"${BUILD}/callback.o\" -fuse-ld=lld -nostdlib++ -pthread -Wl,--start-group ${archive_words} -Wl,--end-group -Wl,-Map=${BUILD}/good.map -o \"${BUILD}/good\"")
scfa_run(WHY "link the fixture game with the bundle's archives named in full"
  COMMAND "${CXX}" "${BUILD}/game.o" "${BUILD}/callback.o" -fuse-ld=lld -nostdlib++ -pthread
    -Wl,--start-group ${archives} -Wl,--end-group "-Wl,-Map=${BUILD}/good.map" -o "${BUILD}/good")
scfa_ask(ran WHY "whether the fixture game runs (exception through the C callback and glibc, thread, containers)" ENDS 0
  COMMAND "${BUILD}/good")
file(WRITE "${BUILD}/good.lines" "${compile_line}\n${callback_line}\n${link_line}\n")
set(judge "${CMAKE_CURRENT_LIST_DIR}/judge-linux-cxx-library.cmake")
scfa_ask(verdict WHY "judge the bundle link and its finished program" ENDS 0
  COMMAND "${CMAKE_COMMAND}" "-DMAP=${BUILD}/good.map" "-DPROGRAM=${BUILD}/good" "-DBUNDLE=${BUNDLE}"
    "-DLINES=${BUILD}/good.lines" "-DNM=${NM}" "-DREADELF=${READELF}" "-DOLDEST_GLIBC=${OLDEST_GLIBC}" -P "${judge}")
message(STATUS "good: ${verdict}")

# Asks the judge for lines alone and expects its refusal to name <reason>: each planted breach below is refused
# for its own reason, so a judge that stops at another fault first is seen here for what it is.
function(scfa_expect_lines_refused name lines_file reason)
  scfa_ask(refused WHY "whether the judge refuses ${name} (planted)" ENDS 1
    COMMAND "${CMAKE_COMMAND}" "-DBUNDLE=${BUNDLE}" "-DLINES=${lines_file}"
      "-DNM=${NM}" "-DREADELF=${READELF}" "-DOLDEST_GLIBC=${OLDEST_GLIBC}" -DONLY_LINES=ON -P "${judge}"
    ERROR_VARIABLE rejection)
  if(NOT rejection MATCHES "${reason}")
    scfa_fault(option-effect FOUND "the planted ${name} was refused for another reason, or not at all: ${rejection}"
      NEEDED "a refusal that names ${reason}" NEXT "Look at judge-linux-cxx-library.cmake")
  endif()
  message(STATUS "planted ${name} refused for its own reason")
endfunction()

# The planted fault of the old Linux build: the same archives, but found by their bare names in another folder, as a
# distribution's libc++ was found before the bundle. The content is the bundle's; the origin is not, and the judge
# has to refuse it by path in the map.
file(MAKE_DIRECTORY "${BUILD}/elsewhere")
foreach(archive IN ITEMS libc++.a libc++abi.a libunwind.a)
  file(COPY "${BUNDLE}/lib/${archive}" DESTINATION "${BUILD}/elsewhere")
endforeach()
set(planted_line "\"${CXX}\" \"${BUILD}/game.o\" \"${BUILD}/callback.o\" -fuse-ld=lld -nostdlib++ -pthread -L\"${BUILD}/elsewhere\" -Wl,--start-group -l:libc++.a -l:libc++abi.a -l:libunwind.a \"${BUNDLE}/lib/${TRIPLE}/libclang_rt.builtins.a\" -Wl,--end-group -Wl,-Map=${BUILD}/planted.map -o \"${BUILD}/planted\"")
scfa_run(WHY "link the fixture game with a C++ library from elsewhere (planted)"
  COMMAND "${CXX}" "${BUILD}/game.o" "${BUILD}/callback.o" -fuse-ld=lld -nostdlib++ -pthread "-L${BUILD}/elsewhere"
    -Wl,--start-group -l:libc++.a -l:libc++abi.a -l:libunwind.a "${BUNDLE}/lib/${TRIPLE}/libclang_rt.builtins.a"
    -Wl,--end-group "-Wl,-Map=${BUILD}/planted.map" -o "${BUILD}/planted")
file(WRITE "${BUILD}/planted.lines" "${compile_line}\n${callback_line}\n${planted_line}\n")
scfa_ask(refused WHY "whether the judge refuses a C++ library from elsewhere (planted)" ENDS 1
  COMMAND "${CMAKE_COMMAND}" "-DMAP=${BUILD}/planted.map" "-DPROGRAM=${BUILD}/planted" "-DBUNDLE=${BUNDLE}"
    "-DLINES=${BUILD}/planted.lines" "-DNM=${NM}" "-DREADELF=${READELF}" "-DOLDEST_GLIBC=${OLDEST_GLIBC}" -P "${judge}"
  ERROR_VARIABLE rejection)
if(NOT rejection MATCHES "not from the bundle")
  scfa_fault(option-effect FOUND "the planted library from elsewhere was refused for another reason, or not at all: ${rejection}"
    NEEDED "a refusal that names the library from elsewhere" NEXT "Look at judge-linux-cxx-library.cmake")
endif()
message(STATUS "planted refused: ${rejection}")

# Headers from outside the bundle, beside the bundle's own: one correct folder anywhere satisfies no line.
set(foreign_line "\"${CXX}\" -stdlib++-isystem \"${BUNDLE}/include/c++/v1\" -stdlib++-isystem \"${BUILD}/elsewhere/include/c++/v1\" -O2 -pthread -c \"${fixture}\" -o \"${BUILD}/foreign.o\"")
file(WRITE "${BUILD}/foreign-headers.lines" "${foreign_line}\n${link_line}\n")
scfa_expect_lines_refused("headers from outside the bundle" "${BUILD}/foreign-headers.lines" "headers from outside the bundle")

# The recipe's private staging folder, used as a consumer's include folder.
set(staging_line "\"${CXX}\" -stdlib++-isystem \"${BUILD}/runtimes/patched-source/include/c++/v1\" -O2 -pthread -c \"${fixture}\" -o \"${BUILD}/staging.o\"")
file(WRITE "${BUILD}/staging.lines" "${staging_line}\n${link_line}\n")
scfa_expect_lines_refused("the recipe's staging folder" "${BUILD}/staging.lines" "patched-source")

# The program start adapter on the simulation.
set(sim_line "\"${CXX}\" \"${BUILD}/game.o\" -fuse-ld=lld -nostdlib++ -pthread ${archive_words} \"${BUILD}/elsewhere/libscfa_initializers_in_link_order.a\" -o \"${BUILD}/scfa_sim/fake\"")
file(WRITE "${BUILD}/sim-adapter.lines" "${compile_line}\n${callback_line}\n${sim_line}\n")
scfa_expect_lines_refused("the build adapter on the simulation" "${BUILD}/sim-adapter.lines" "simulation is linked with libscfa_initializers_in_link_order")

# libstdc++ named beside the bundle.
set(std_line "\"${CXX}\" \"${BUILD}/game.o\" -fuse-ld=lld -nostdlib++ -pthread ${archive_words} -lstdc++ -o \"${BUILD}/stdcxx\"")
file(WRITE "${BUILD}/libstdcxx.lines" "${compile_line}\n${callback_line}\n${std_line}\n")
scfa_expect_lines_refused("libstdc++ beside the bundle" "${BUILD}/libstdcxx.lines" "names libstdc[+]\\+")

find_program(ninja NAMES ninja)
if(NOT ninja)
  scfa_fault(option-effect FOUND "no ninja was found to ask the link lines of the real build in ${REAL_BUILD}"
    NEEDED "ninja (the build's own, from the parent build or the pinned row)" NEXT "Run the proof from ctest, which hands over the build's tools")
endif()
execute_process(COMMAND "${ninja}" -C "${REAL_BUILD}" -t commands
  OUTPUT_FILE "${BUILD}/real.lines" COMMAND_ERROR_IS_FATAL ANY)
# What a response file names is part of the line that names it (.rsp carries the archives of a long link unseen):
# append the contents of every one the real build names, so the judge asks them too.
file(READ "${BUILD}/real.lines" real_lines)
string(REGEX MATCHALL "@\"?[^\"]*[.]rsp\"?" response_files "${real_lines}")
foreach(token IN LISTS response_files)
  string(REPLACE "@" "" token "${token}")
  string(REPLACE "\"" "" token "${token}")
  if(EXISTS "${token}")
    file(READ "${token}" contents)
    file(APPEND "${BUILD}/real.lines" "${contents}\n")
  endif()
endforeach()
scfa_ask(real WHY "whether every compile and link line of the real build names the bundle's library" ENDS 0
  COMMAND "${CMAKE_COMMAND}" "-DBUNDLE=${BUNDLE}" "-DLINES=${BUILD}/real.lines"
    "-DNM=${NM}" "-DREADELF=${READELF}" "-DOLDEST_GLIBC=${OLDEST_GLIBC}" -DONLY_LINES=ON -P "${judge}")
message(STATUS "real build: ${real}")
