# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# cmake/launch/check-plan-paths.cmake refuses a build plan that takes something of this computer alone, and lets the others pass:
# with made-up plans of a few lines (https://github.com/Draiget/scfa-re/issues/1256). ctest runs it as `plan_paths`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/plan-paths.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH source)
cmake_path(GET source PARENT_PATH source)
cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "a folder that an earlier run kept would count for this one")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the test can be written to")
endif()

set(other /opt/homebrew/Cellar/libusb/1.0.30)
set(chosen /mnt/sdk)
set(compiler /opt/llvm)
set(system "-isystem /usr/lib/x86/include")
if(CMAKE_HOST_WIN32)
  set(other C:/vcpkg/installed/libusb)
  set(chosen D:/sdk)
  set(compiler "D:/LLVM 23")
  set(system "\"-imsvc$ENV{ProgramFiles}/Windows Kits/10/Include\"")
endif()

# <says> is what the check has to say about a plan with <line>, "" when it is right.
function(expect says line)
  math(EXPR number "${number} + 1")
  set(number ${number} PARENT_SCOPE)
  set(build "${WORK}/${number}")
  scfa_write("${build}/CMakeCache.txt" WHY "the cache of the made-up build plan"
    CONTENT "CMAKE_COMMAND:INTERNAL=${CMAKE_COMMAND}\nSCFA_GIT:FILEPATH=/own/bin/git\n"
    "SCFA_WINSDK_DIR:PATH=${chosen}\nOTHER_DIR:PATH=${other}\n")
  scfa_write("${build}/CMakeFiles/4.0/CMakeCXXCompiler.cmake" WHY "the compiler of the made-up build plan"
    CONTENT "set(CMAKE_CXX_COMPILER \"${compiler}/bin/clang++\")\n")
  string(REPLACE ":/" "$:/" line "${line}") # as Ninja has it
  scfa_write("${build}/build.ninja" WHY "the made-up build plan that the check has to judge"
    CONTENT "build a.o: CXX a.cpp\n  INCLUDES = -I${source}/src\n${line}\n")
  scfa_write("${build}/CMakeFiles/rules.ninja" WHY "the rules of the made-up build plan"
    CONTENT "rule CXX\n  command = \"${compiler}/bin/clang++\" $FLAGS -c $in\n")
  scfa_ask(said WHY "what the plan check says of the made-up plan"
    EACH_END_BECAUSE "expect looks at the status and at what was said"
    COMMAND "${CMAKE_COMMAND}" "-DBUILD=${build}" -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/check-plan-paths.cmake"
    ERROR_VARIABLE plan_error)
  set(status "${said_END}")
  set(said "${said}${plan_error}")
  if(says STREQUAL "" AND NOT status EQUAL 0)
    scfa_fault(test-inputs FOUND "It refuses a right plan, ${line}:\n${said}"
      NEEDED "a right plan let through"
      NEXT "Look at what the plan check refused, and at the folders it may name")
  elseif(NOT says STREQUAL "")
    string(TOLOWER "${says}" says)
    string(TOLOWER "${said}" lower)
    string(FIND "${lower}" "  ${says}\n" at)
    if(status EQUAL 0 OR at EQUAL -1)
      scfa_fault(test-inputs FOUND "It does not name ${says} in a plan with ${line}:\n${said}"
        NEEDED "the plan check naming ${says}"
        NEXT "Look at what the plan check said, and at the line of the made-up plan")
    endif()
  endif()
endfunction()

set(number 0)
expect("" "  FLAGS = -O2 ${system} -ffile-prefix-map=${source}/=src/")
expect("" "  LINK_LIBRARIES = lib/a.a ../b.a -lm")
expect("" "  DEFINES = -DNAMED=\"${other}/include\"") # a text in the program, and nothing that is taken
expect("" "  INCLUDES = -I${chosen}/include")
expect("${other}/include" "  INCLUDES = -I${source}/src -isystem ${other}/include")
expect("${other}/include" "  INCLUDES = -I${other}/include -I${source}/src")
expect("${other}/lib/libusb.a" "  LINK_LIBRARIES = lib/a.a ${other}/lib/libusb.a -lm")
expect("${other}/lib" "  LINK_PATH = -L${other}/lib")
expect("${other}/lib" "  LINK_FLAGS = -B/usr/bin -Wl,-rpath,${other}/lib")
expect("${other}/bin/tool" "  COMMAND = cd ${source} && ${other}/bin/tool --all")
# A folder that only begins like one that is allowed.
expect("${source}-other/include" "  INCLUDES = -I${source}-other/include")
if(NOT CMAKE_HOST_WIN32)
  expect("" "  COMMAND = cd ${source} && /own/bin/git status")
  expect("/own/bin/tool" "  COMMAND = cd ${source} && /own/bin/tool status")
endif()
if(CMAKE_HOST_APPLE)
  expect("" "  LINK_FLAGS = -pthread \"-B/usr/bin\" -dead_strip")
  expect("LINK_FLAGS = -pthread" "  LINK_FLAGS = -pthread") # any ld that PATH has first
endif()
if(CMAKE_HOST_LINUX)
  expect("/usr/local/include" "  INCLUDES = -isystem /usr/local/include")
endif()
