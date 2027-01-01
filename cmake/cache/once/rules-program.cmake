include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Makes the program of the rules (tools/architecture-guard) once for each digest of its sources, and shares it with the other
# checkouts. It is a project of its own, so it is there on a clean checkout and hangs on nothing that it checks.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../cache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/toolchains/toolchain-of-this-computer.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../bring-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../workflow-yaml.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../markdown.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/words-for-own-toolchain.cmake")

# Covers the executable, library and inputs to their configure.
function(_scfa_rules_digest out root toolchain)
  scfa_glob_pattern(pattern "${root}")
  file(GLOB_RECURSE files "${pattern}/tools/architecture-guard/*")
  list(APPEND files "${root}/src/scfa/core/algorithms/SHA256.cpp" "${root}/src/scfa/core/algorithms/SHA256.h")
  if(NOT DEFINED CMAKE_SCRIPT_MODE_FILE)
    foreach(file IN LISTS files)
      cmake_path(GET file EXTENSION LAST_ONLY ext)
      cmake_path(GET file FILENAME name)
      if(NOT ext STREQUAL ".cmake" AND NOT name STREQUAL "CMakeLists.txt")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
      endif()
    endforeach()
  endif()
  file(GLOB_RECURSE helpers "${pattern}/cmake/base/*.cmake" "${pattern}/cmake/settings/*.cmake")
  list(APPEND files ${helpers} "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../workflow-yaml.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../markdown.cmake")
  cmake_host_system_information(RESULT processor QUERY OS_PLATFORM) # a script has no CMAKE_HOST_SYSTEM_PROCESSOR
  set(sums "${CMAKE_HOST_SYSTEM_NAME} ${processor} ${CMAKE_VERSION}")
  if(EXISTS "${toolchain}")
    file(SHA256 "${toolchain}" sum)
    string(APPEND sums "\n${sum}")
  endif()
  foreach(file IN LISTS files)
    file(RELATIVE_PATH path "${root}" "${file}")
    file(SHA256 "${file}" sum)
    string(APPEND sums "\n${path} ${sum}")
  endforeach()
  string(SHA256 digest "${sums}")
  string(SUBSTRING "${digest}" 0 16 digest)
  set(${out} "${digest}" PARENT_SCOPE)
endfunction()

# Stops, as the compiler of this computer's builds cannot make the program of the rules: <found> says why, in one line. What
# CMake said, <words>, goes whole into <report>, which the fault names.
function(_scfa_no_pinned_compiler found report words)
  if(NOT words STREQUAL "")
    scfa_write("${report}" CONTENT "${words}" WHY "the fault names it: all that CMake said")
    string(APPEND found "\n  Report: ${report}")
  endif()
  scfa_fault(compiler-not-pinned FOUND "${found}"
    NEEDED "the LLVM of cmake/settings/tools.cmake for this computer; no other compiler is taken"
    NEXT "Run `scfa fetch`. See docs/rules/everything-is-built-with-the-pinned-tools-or-not-at-all.md")
endfunction()

# Sets <out> to the first fault in <words>, what a configure has printed: its whole sentence in one line, without the calls
# and the advice that stand below it.
function(_scfa_configure_fault out words)
  string(FIND "${words}" "CMake Error" start)
  if(start EQUAL -1)
    set(${out} "CMake ended without naming a fault" PARENT_SCOPE)
    return()
  endif()
  string(SUBSTRING "${words}" ${start} -1 fault)
  string(REGEX REPLACE "^CMake Error( at [^\n]*:[0-9]+ \\([^\n]*\\))?:[ \n]*" "" fault "${fault}")
  string(REGEX REPLACE "\n(\n\n|Call Stack|CMake Error|--| *Needed:| *Tell CMake).*$" "" fault "${fault}")
  string(REGEX REPLACE "[ \n]+" " " fault "${fault}")
  string(STRIP "${fault}" fault)
  set(${out} "${fault}" PARENT_SCOPE)
endfunction()

# Sets <out> to the program below <folder>, a folder of its own in the build folder of the checkout <root>, which the caller
# has locked. <toolchain> is the file with the compiler of this computer's builds, "" where none is pinned: then it stops, as
# with one that does not work here. The compiler binary is interchangeable between checkouts of the same host.
function(scfa_rules_program out root folder toolchain)
  set(sources "${root}/tools/architecture-guard")
  _scfa_rules_digest(digest "${root}" "${toolchain}")
  set(name architecture-guard)
  if(CMAKE_HOST_WIN32)
    set(name architecture-guard.exe)
  endif()
  set(place "${folder}/${digest}")
  set(${out} "${place}/${name}" PARENT_SCOPE)
  if(EXISTS "${place}/${name}")
    return()
  endif()

  set(yaml_include "${folder}/include")
  scfa_workflow_yaml("${root}" "${yaml_include}")
  scfa_markdown_source(markdown "${root}" "${folder}/markdown")
  set(entry "built/architecture-guard-${digest}")
  scfa_cache_use("the program of the rules" "${entry}")
  scfa_cache_lock("${entry}")
  scfa_cache_fetch(found "${entry}" "${place}")
  if(NOT found)
    message(STATUS "Making the program of the rules of the build, once for each change of it")
    if(NOT toolchain)
      cmake_host_system_information(RESULT processor QUERY OS_PLATFORM)
      _scfa_no_pinned_compiler("no LLVM is pinned for ${CMAKE_HOST_SYSTEM_NAME} on ${processor}" "" "")
    endif()
    scfa_words_for_own_toolchain(chosen "${toolchain}")
    set(configure "${CMAKE_COMMAND}" -S "${sources}" -B "${folder}/build" -G Ninja --fresh -DCMAKE_BUILD_TYPE=Release
      "-DSCFA_ARCHITECTURE_YAML_INCLUDE=${yaml_include}" "-DSCFA_ARCHITECTURE_MARKDOWN_SOURCE=${markdown}"
      "-DSCFA_ARCHITECTURE_MARKDOWN_RELEASE=${markdown_RELEASE}")
    scfa_ask(said WHY "whether the pinned compiler makes the program of the rules" ENDS 0 1
      COMMAND ${configure} ${chosen} ERROR_VARIABLE said_wrong)
    if(NOT said_END EQUAL 0)
      _scfa_configure_fault(fault "${said_wrong}")
      _scfa_no_pinned_compiler("${fault}" "${folder}/compiler-not-pinned.txt" "${said}\n${said_wrong}")
    endif()
    scfa_run(WHY "makes the program of the rules" COMMAND "${CMAKE_COMMAND}" --build "${folder}/build"
      OUTPUT_VARIABLE built) # Ninja gives a compiler's words here, and the fault shows them
    file(COPY_FILE "${folder}/build/${name}" "${place}.new")
    file(MAKE_DIRECTORY "${place}")
    file(RENAME "${place}.new" "${place}/${name}")
    scfa_cache_store("${entry}" "${place}" ${name})
  endif()
  scfa_cache_unlock("${entry}")
endfunction()
