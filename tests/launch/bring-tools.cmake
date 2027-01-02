include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# A build tool that is missing or older than its row is fetched, and nothing else is (cmake/cache/bring-tools.cmake): with a
# tool of the test's own, whose archive lies in a folder in place of a server. ctest runs it as `bring_tools`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/bring-tools.cmake
#
# It uses no network and writes some kB, on Windows some MB, all of them into WORK.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/bring-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

scfa_this_computer(computer)
_scfa_tool_program(program starts scfa-try)

# Makes a folder with a scfa-try that says <version>. Windows starts no script by the name of a program: there it is a copy
# of this CMake, which says its own version.
function(make_program folder version)
  file(MAKE_DIRECTORY "${folder}")
  if(CMAKE_HOST_WIN32)
    file(COPY_FILE "${CMAKE_COMMAND}" "${folder}/${program}")
  else()
    scfa_write("${folder}/${program}" WHY "the made-up tool that says its version" CONTENT "#!/bin/sh\necho ${version}\n")
    file(CHMOD "${folder}/${program}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  endif()
endfunction()

# Makes the archive of release <version> and the row that names it.
function(take_row version)
  set(archive "${WORK}/server/scfa-try-${version}.tar.gz")
  if(NOT EXISTS "${archive}")
    make_program("${WORK}/pack/${version}/scfa+try-${version}/bin" ${version}) # a + as in the name of LLVM's archive
    file(MAKE_DIRECTORY "${WORK}/server")
    scfa_run(WHY "pack the made-up tool into its archive"
      COMMAND "${CMAKE_COMMAND}" -E tar czf "${archive}" scfa+try-${version} WORKING_DIRECTORY "${WORK}/pack/${version}")
  endif()
  file(SHA256 "${archive}" digest)
  _scfa_load_tools()
  set(row ALL_scfa-try)
  _scfa_store_tool_field("${row}" RELEASE ${version})
  _scfa_store_tool_field("${row}" URL "${computer} file://${WORK}/server/scfa-try-<release>.tar.gz")
  _scfa_store_tool_field("${row}" SHA256 "${computer} ${digest}")
  _scfa_store_tool_field("${row}" FOLDER "${computer} scfa+try-<release>/bin")
endfunction()

if(ONE) # one of two commands that need the same tool at the same time
  take_row(2.0.0)
  scfa_bring_tools(folders wrong OFF "ALL scfa-try")
  if(wrong OR NOT folders)
    scfa_fault(program-end FOUND "the tool of the test was not brought: ${wrong}"
      NEEDED "the tool fetched for the two commands at once"
      NEXT "Cure what the fetch says")
  endif()
  return()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/loads-of-bring-tools.cmake")
if(LOADS)
  scfa_test_bring_tools_loads()
  return()
endif()
cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "a folder that an earlier run kept would count for this one")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the test can be written to")
endif()
file(MAKE_DIRECTORY "${WORK}/none")
scfa_ask(loads_said WHY "whether the LOADS case of the test stands"
  EACH_END_BECAUSE "its error is told below, with the lines of this test"
  COMMAND "${CMAKE_COMMAND}" "-DWORK=${WORK}" -DLOADS=ON -P "${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake" ERROR_VARIABLE wrong)
if(wrong)
  scfa_fault(test-inputs FOUND "${wrong}"
    NEEDED "the LOADS case standing"
    NEXT "Cure what the LOADS case says")
endif()
set(ENV{SCFA_CACHE_DIR} "${WORK}/cache")
set(path_before "$ENV{PATH}")
set(separator ":")
if(CMAKE_HOST_WIN32)
  set(separator ";")
endif()
set(newest 2.0.0)
set(older 1.0.0)
if(CMAKE_HOST_WIN32) # every one here says CMake's version
  set(own ${CMAKE_VERSION})
else()
  set(own 2.5.0)
endif()

# Runs the step with <path> as PATH. It has to fetch <count> times and to say <text>, "" for nothing wrong.
function(expect what path count text)
  set(ENV{PATH} "${path}${separator}${path_before}")
  file(GLOB before "${WORK}/cache/built/tool-*")
  scfa_bring_tools(folders wrong OFF "ALL scfa-try")
  file(GLOB after "${WORK}/cache/built/tool-*")
  if(text STREQUAL "" AND wrong OR NOT "${wrong}" MATCHES "${text}")
    scfa_fault(program-end FOUND "${what}: it says \"${wrong}\""
      NEEDED "the fetch saying what this case expects"
      NEXT "Cure what the fetch says")
  endif()
  list(LENGTH before before)
  list(LENGTH after after)
  math(EXPR made "${after} - ${before}")
  if(NOT made EQUAL count)
    scfa_fault(test-inputs FOUND "${what}: ${made} tools came, and not ${count}"
      NEEDED "${count} tools fetched"
      NEXT "Look at what the fetch brought")
  endif()
  set(folders "${folders}" PARENT_SCOPE)
endfunction()

make_program("${WORK}/new" ${own})
take_row(${newest})

expect("a newer one of the system" "${WORK}/new" 0 "")
if(folders)
  scfa_fault(test-inputs FOUND "a newer one of the system: it is not the one that is used"
    NEEDED "no folder fetched where the system's tool is newer"
    NEXT "Look at which tool the fetch took")
endif()

# Without a network. Nothing is left behind, and the line says what is needed.
file(RENAME "${WORK}/server" "${WORK}/away")
_scfa_load_tools()
expect("no network" "${WORK}/none" 0 "scfa-try 2.0.0 is needed, and this computer has none. It could not be fetched")
file(RENAME "${WORK}/away" "${WORK}/server")

# Other bytes than the row names, as after a download that was cut off.
scfa_tool_field(right ALL scfa-try SHA256)
string(REPEAT "0" 64 zeros)
_scfa_store_tool_field(ALL_scfa-try SHA256 "${computer} ${zeros}")
expect("other bytes" "${WORK}/none" 0 "could not be fetched")
_scfa_store_tool_field(ALL_scfa-try SHA256 "${right}")

# Two commands at once.
# What they print of it is no answer of the command: a workflow reads the answer of `scfa check --kinds` from the output.
set(one "${CMAKE_COMMAND}" "-DWORK=${WORK}" -DONE=ON -P "${CMAKE_CURRENT_LIST_DIR}/bring-tools.cmake")
set(ENV{PATH} "${path_before}")
scfa_ask(answer WHY "whether two commands fetch the same tool at once"
  EACH_END_BECAUSE "the ends and what was said are looked at below"
  COMMAND ${one} COMMAND ${one} ERROR_VARIABLE said)
set(results "${answer_ENDS}")
if(NOT answer STREQUAL "")
  scfa_fault(test-inputs FOUND "what is said about a download stands in the output, where the answer of a command belongs:\n${answer}"
    NEEDED "nothing about a download in the output of the two commands"
    NEXT "Say what is said about a download where it belongs")
endif()
file(GLOB made "${WORK}/cache/built/tool-*")
list(LENGTH made count)
if(NOT results STREQUAL "0;0" OR NOT count EQUAL 1)
  scfa_fault(program-end FOUND "two at once: ${results}, ${count} tools\n${said}"
    NEEDED "both commands ending 0 and one tool fetched"
    NEXT "Cure what the two commands say")
endif()

expect("it is here" "${WORK}/none" 0 "")
scfa_tools_first(${folders})
find_program(first NAMES scfa-try NO_CACHE OPTIONAL)
if(NOT first STREQUAL "${folders}/${program}")
  scfa_fault(test-inputs FOUND "PATH gives ${first} and not the one in ${folders}"
    NEEDED "PATH giving the fetched tool first"
    NEXT "Look at what scfa_tools_first put in PATH")
endif()

# An older commit, another checkout or the bot names another release. The one before stays until the next raise, for a
# command that still runs with it, and one that somebody else's checkout needs stays longer.
if(NOT CMAKE_HOST_WIN32)
  make_program("${WORK}/old" 0.9.0)
  take_row(${older})
  expect("the row names another one, and the system's is older" "${WORK}/old" 1 "")
  file(GLOB notes "${WORK}/cache/used-by/*-built-*")
  list(LENGTH notes count)
  if(NOT count EQUAL 1)
    scfa_fault(test-inputs FOUND "${count} notes for the one checkout: ${notes}"
      NEEDED "one note for the one checkout"
      NEXT "Look at the notes of the cache")
  endif()
  take_row(3.0.0)
  expect("a raise takes the last but one away" "${WORK}/none" 0 "") # one came and 2.0.0 went
  file(GLOB left RELATIVE "${WORK}/cache/built" "${WORK}/cache/built/tool-*")
  if(NOT "${left}" MATCHES "try-1[.]0[.]0-.*try-3[.]0[.]0-" OR "${left}" MATCHES "try-2[.]0[.]0-")
    scfa_fault(test-inputs FOUND "after a raise: ${left}"
      NEEDED "the last but one tool gone after a raise"
      NEXT "Look at which tools the raise kept")
  endif()
endif()

# A tool of two archives: the libraries of the second one come beside it, and another digest of it is another tool.
foreach(content IN ITEMS one other)
  take_row(${newest})
  file(MAKE_DIRECTORY "${WORK}/pack/more/kit/1/lib")
  scfa_write("${WORK}/pack/more/kit/1/lib/libkit.dylib" WHY "a file of the second archive of the made-up tool" CONTENT "${content}")
  scfa_run(WHY "pack the second archive of the made-up tool"
    COMMAND "${CMAKE_COMMAND}" -E tar czf "${WORK}/server/kit-${content}.tar.gz" kit WORKING_DIRECTORY "${WORK}/pack/more")
  file(SHA256 "${WORK}/server/kit-${content}.tar.gz" digest)
  _scfa_append_tool_field(ALL_scfa-try URL
    "${computer}-kit file://${WORK}/server/kit-${content}.tar.gz")
  _scfa_append_tool_field(ALL_scfa-try SHA256 "${computer}-kit ${digest}")
  scfa_fetch_tool(folder why ALL scfa-try "${computer}")
  set(has "")
  if(EXISTS "${folder}/../lib/libkit.dylib")
    file(READ "${folder}/../lib/libkit.dylib" has)
    string(STRIP "${has}" has) # scfa_write ends the line; the content itself has no newline to tell the archives by
  endif()
  if(NOT EXISTS "${folder}/${program}" OR NOT has STREQUAL content)
    scfa_fault(test-inputs FOUND "two archives: \"${folder}\" has \"${has}\" and not \"${content}\". ${why}"
      NEEDED "the libraries of the second archive beside the tool"
      NEXT "Look at what the fetch brought from both archives")
  endif()
endforeach()
take_row(${newest})

# LLVM's own form: packed by zstd with a window that CMake does not open. With that program the small archive is taken, and
# without it the other one, which CMake reads by itself.
find_program(zstd zstd NO_CACHE OPTIONAL)
if(zstd AND NOT CMAKE_HOST_WIN32)
  foreach(version IN ITEMS 4.0.0 5.0.0)
    take_row(${version})
    make_program("${WORK}/pack/small/scfa+try-${version}/bin" ${version}.1)
    scfa_run(WHY "pack the small archive of the made-up tool"
      COMMAND "${CMAKE_COMMAND}" -E tar cf "${WORK}/server/small.tar" scfa+try-${version} WORKING_DIRECTORY "${WORK}/pack/small")
    set(small "${WORK}/server/small-${version}.tar.zst")
    # From a pipe zstd does not know the size, and writes the whole window into the head of the file.
    scfa_run(WHY "pack the small archive with zstd and its long window"
      COMMAND "${CMAKE_COMMAND}" -E cat "${WORK}/server/small.tar" COMMAND "${zstd}" -q --long=30 -o "${small}")
    file(SHA256 "${small}" digest)
    _scfa_append_tool_field(ALL_scfa-try URL "zst-${computer} file://${small}")
    _scfa_append_tool_field(ALL_scfa-try SHA256 "zst-${computer} ${digest}")
    set(wanted ${version}.1)
    if(version STREQUAL "5.0.0") # as on a computer without zstd
      function(find_program)
        if(WITHOUT_ZSTD)
          set(${ARGV0} "${ARGV0}-NOTFOUND" PARENT_SCOPE)
        else()
          _find_program(${ARGV})
          set(${ARGV0} "${${ARGV0}}" PARENT_SCOPE)
        endif()
      endfunction()
      set(WITHOUT_ZSTD ON)
      set(wanted ${version})
    endif()
    scfa_fetch_tool(folder why ALL scfa-try "${computer}")
    set(says "")
    if(folder)
      scfa_ask(says WHY "which version the fetched tool says" ENDS 0 COMMAND "${folder}/${program}")
    endif()
    if(NOT says STREQUAL wanted)
      scfa_fault(test-inputs FOUND "packed by zstd: \"${says}\" came and not \"${wanted}\". ${why}"
        NEEDED "the fetched tool saying ${wanted}"
        NEXT "Look at which archive the fetch took")
    endif()
    file(GLOB left "${CMAKE_CURRENT_LIST_DIR}/../../build/tools/*repacked*")
    if(left)
      scfa_fault(file-stays FOUND "packed by zstd: ${left} stays"
        NEEDED "no repacked archive left behind"
        NEXT "Look at what the fetch left in the build folder")
    endif()
  endforeach()
  set(WITHOUT_ZSTD OFF)
endif()

# A decoder on PATH may be broken. The other archive still has to match its own digest.
if(NOT CMAKE_HOST_WIN32)
  set(version 6.0.0)
  take_row(${version})
  set(plain "${WORK}/server/fallback.tar.xz")
  set(small "${WORK}/server/fallback.tar.zst")
  scfa_run(WHY "pack the plain archive of the made-up tool"
    COMMAND "${CMAKE_COMMAND}" -E tar cJf "${plain}" scfa+try-${version} WORKING_DIRECTORY "${WORK}/pack/${version}")
  scfa_run(WHY "pack the zstd archive of the made-up tool"
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${small}" --zstd scfa+try-${version} WORKING_DIRECTORY "${WORK}/pack/${version}")
  file(SHA256 "${plain}" plain_digest)
  file(SHA256 "${small}" small_digest)
  _scfa_store_tool_field(ALL_scfa-try URL "${computer} file://${plain}" "zst-${computer} file://${small}")
  file(MAKE_DIRECTORY "${WORK}/broken")
  scfa_write("${WORK}/broken/zstd" WHY "a broken decoder that the test puts on PATH" CONTENT "#!/bin/sh\nexit 1\n")
  file(CHMOD "${WORK}/broken/zstd" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  set(ENV{PATH} "${WORK}/broken${separator}${path_before}")
  _scfa_store_tool_field(ALL_scfa-try SHA256 "${computer} ${zeros}" "zst-${computer} ${small_digest}")
  scfa_fetch_tool(folder why ALL scfa-try "${computer}")
  if(folder OR NOT why MATCHES "expected ${zeros}")
    scfa_fault(test-inputs FOUND "a broken zstd and a wrong fallback digest: ${folder} ${why}"
      NEEDED "no tool where the fallback digest is wrong"
      NEXT "Look at what the fetch said of the fallback archive")
  endif()
  _scfa_store_tool_field(ALL_scfa-try SHA256 "${computer} ${plain_digest}" "zst-${computer} ${small_digest}")
  scfa_fetch_tool(folder why ALL scfa-try "${computer}")
  set(says "")
  if(folder)
    scfa_ask(says WHY "which version the fallback tool says" ENDS 0 COMMAND "${folder}/${program}")
  endif()
  if(NOT says STREQUAL version)
    scfa_fault(test-inputs FOUND "a broken zstd: the fallback tool did not start. ${why}"
      NEEDED "the fallback tool saying its version"
      NEXT "Look at what the fetch brought from the fallback archive")
  endif()
  take_row(${newest})
endif()

# What a job says of its tools (cmake/launch/job-tools.cmake). It has to find the ones in PATH, and to stop at an old or missing one.
function(expect_used what name status_wanted part)
  scfa_ask(said WHY "what the job says of the tool it needs"
    EACH_END_BECAUSE "expect_used looks at the status and at what was said"
    COMMAND "${CMAKE_COMMAND}" "-DUSED=${name}" -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/job-tools.cmake" ERROR_VARIABLE said_error)
  set(status "${said_END}")
  set(said "${said}${said_error}")
  string(REGEX REPLACE "[ \n]+" " " said "${said}")
  if(NOT status EQUAL status_wanted OR NOT "${said}" MATCHES "${part}")
    scfa_fault(test-inputs FOUND "${what}: ended with ${status} and says \"${said}\""
      NEEDED "the job ending as this case expects, saying what it expects"
      NEXT "Look at what the job said of the tool")
  endif()
endfunction()
cmake_path(GET CMAKE_COMMAND PARENT_PATH here)
set(ENV{PATH} "${here}${separator}${path_before}")
expect_used("the CMake of the job" cmake 0 "cmake [0-9.]+, .*cmake")
if(NOT CMAKE_HOST_WIN32) # an LLVM is taken from LLVM_ROOT and not from PATH
  foreach(clang_version IN ITEMS 99.0.0 1.0.0)
    make_program("${WORK}/llvm-${clang_version}/bin" ${clang_version})
    file(RENAME "${WORK}/llvm-${clang_version}/bin/${program}" "${WORK}/llvm-${clang_version}/bin/clang")
  endforeach()
  set(ENV{LLVM_ROOT} "${WORK}/llvm-99.0.0")
  expect_used("the LLVM of the job" llvm 0 "llvm 99.0.0, ")
  set(ENV{LLVM_ROOT} "${WORK}/llvm-1.0.0")
  expect_used("an old LLVM" llvm 1 "The job uses llvm 1.0.0")
  set(ENV{LLVM_ROOT} "${WORK}/none")
  expect_used("no LLVM" llvm 1 "The job has no llvm")
endif()

# Another program writes into the file of the cache, whose digest is known already, before it is unpacked.
if(NOT CMAKE_HOST_WIN32)
  take_row(6.0.0)
  set(CHANGED ON)
  function(scfa_download out)
    _scfa_download(${out} ${ARGN})
    if(CHANGED)
      file(APPEND "${${out}}" "x")
    endif()
    set(${out} "${${out}}" PARENT_SCOPE)
    set(${out}_failure "${${out}_failure}" PARENT_SCOPE)
  endfunction()
  scfa_fetch_tool(folder why ALL scfa-try "${computer}")
  if(folder OR NOT why MATCHES "another program has changed it")
    scfa_fault(test-inputs FOUND "a file that was changed: \"${folder}\" \"${why}\""
      NEEDED "no tool where another program changed its archive"
      NEXT "Look at what the fetch said of the changed file")
  endif()
  set(CHANGED OFF)
  take_row(${newest})
endif()

# Nothing is shared.
set(ENV{SCFA_CACHE_DIR} OFF)
set(ENV{PATH} "${path_before}")
scfa_fetch_tool(folder why ALL scfa-try "${computer}")
if(NOT EXISTS "${folder}/${program}")
  scfa_fault(test-inputs FOUND "without a shared cache: ${why}"
    NEEDED "the tool fetched without a shared cache"
    NEXT "Cure what the fetch says")
endif()
cmake_path(GET folder PARENT_PATH folder)
cmake_path(GET folder PARENT_PATH folder)
if(NOT folder MATCHES "/tool-scfa-try-[^/]*$")
  scfa_fault(test-inputs FOUND "without a shared cache: ${folder} is not the folder of the tool"
    NEEDED "the folder of the fetched tool"
    NEXT "Look at where the fetch put the tool without a shared cache")
endif()
scfa_made("${folder}")
scfa_delete("${folder}" IN "${CMAKE_CURRENT_LIST_DIR}/../.." WHY "nothing is shared")

# A run that ended between the download and the tool: the next takes the file that is there, also without a network.
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SCFA_DEPENDENCIES_DIR)
cmake_path(GET SCFA_DEPENDENCIES_DIR PARENT_PATH SCFA_DEPENDENCIES_DIR)
cmake_path(APPEND SCFA_DEPENDENCIES_DIR "build/tools")
_scfa_get_archive(archive why ALL scfa-try "${computer}")
file(RENAME "${WORK}/server" "${WORK}/no-server")
scfa_fetch_tool(folder why ALL scfa-try "${computer}")
if(NOT EXISTS "${folder}/${program}")
  scfa_fault(test-inputs FOUND "after a run that was interrupted: ${why}"
    NEEDED "the tool fetched from the file of the interrupted run"
    NEXT "Cure what the fetch says")
elseif(EXISTS "${archive}")
  scfa_fault(file-stays FOUND "the archive stays after its tool is there: ${archive}"
    NEEDED "no archive left after its tool is there"
    NEXT "Look at what the fetch left behind")
endif()
cmake_path(GET folder PARENT_PATH folder)
cmake_path(GET folder PARENT_PATH folder)
if(folder MATCHES "/tool-scfa-try-[^/]*$")
  scfa_made("${folder}")
  scfa_delete("${folder}" IN "${CMAKE_CURRENT_LIST_DIR}/../.." WHY "the tool of the interrupted run is read")
endif()
scfa_delete("${WORK}" IN "${around}" WHY "the test is over")

include("${CMAKE_CURRENT_LIST_DIR}/tools-of-a-job.cmake")
scfa_test_tools_of_a_job()
