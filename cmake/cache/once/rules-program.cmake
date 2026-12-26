include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Makes the program of the rules (cmake/base/tools/rules) once for each digest of its sources, and shares it with the other
# checkouts. It is a project of its own, so it is there on a clean checkout and hangs on nothing that it checks.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../cache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")

# Sets <out> to the toolchain file whose programs run on this computer, or to "". That of the build can be a phone's.
function(scfa_own_toolchain out root)
  cmake_host_system_information(RESULT processor QUERY OS_PLATFORM) # CMAKE_HOST_SYSTEM_PROCESSOR is there from project() on
  set(name "")
  if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(name clang-cl-x64)
  elseif("${CMAKE_HOST_SYSTEM_NAME} ${processor}" STREQUAL "Darwin arm64")
    set(name macos-clang-arm64)
  elseif("${CMAKE_HOST_SYSTEM_NAME} ${processor}" STREQUAL "Linux x86_64")
    set(name linux-clang-x64)
  endif()
  if(name)
    string(CONCAT name "${root}/cmake/base/toolchains/" "${name}.cmake")
  endif()
  set(${out} "${name}" PARENT_SCOPE)
endfunction()

# Sets <out> to the program below <folder>, a folder of its own in the build folder of the checkout <root>, which the caller
# has locked. <toolchain> is the file with the compiler of this computer's builds; "", or one that does not work here, takes
# any compiler for C++23. The compiler is not in the digest: the tests of the rules show that the answers are the same.
function(scfa_rules_program out root folder toolchain)
  set(sources "${root}/cmake/base/tools/rules")
  scfa_glob_pattern(pattern "${sources}")
  file(GLOB files "${pattern}/*")
  cmake_host_system_information(RESULT processor QUERY OS_PLATFORM) # a script has no CMAKE_HOST_SYSTEM_PROCESSOR
  set(sums "${CMAKE_HOST_SYSTEM_NAME} ${processor}")
  foreach(file IN LISTS files)
    file(SHA256 "${file}" sum)
    string(APPEND sums " ${sum}")
  endforeach()
  string(SHA256 digest "${sums}")
  string(SUBSTRING "${digest}" 0 16 digest)
  set(name rules)
  if(CMAKE_HOST_WIN32)
    set(name rules.exe)
  endif()
  set(place "${folder}/${digest}")
  set(${out} "${place}/${name}" PARENT_SCOPE)
  if(EXISTS "${place}/${name}")
    return()
  endif()

  set(entry "built/rules-${digest}")
  scfa_cache_use("the program of the rules" "${entry}")
  scfa_cache_lock("${entry}")
  scfa_cache_fetch(found "${entry}" "${place}")
  if(NOT found)
    message(STATUS "Making the program of the rules of the build, once for each change of it")
    set(chosen "")
    if(toolchain)
      set(chosen "-DCMAKE_TOOLCHAIN_FILE=${toolchain}")
      # Where this configure was told that its tools lie: the file above would look for them in their usual place.
      foreach(place_of SCFA_LINUX_LLVM_ROOT SCFA_MACOS_LLVM_ROOT SCFA_LLVM_ROOT SCFA_MSVC_TOOLS_DIR SCFA_WINSDK_DIR
          SCFA_WINSDK_VERSION)
        if(DEFINED ${place_of})
          list(APPEND chosen "-D${place_of}=${${place_of}}")
        endif()
      endforeach()
    endif()
    set(configure "${CMAKE_COMMAND}" -S "${sources}" -B "${folder}/build" -G Ninja --fresh -DCMAKE_BUILD_TYPE=Release)
    scfa_ask(said WHY "whether this compiler makes the program of the rules" ENDS 0 1
      COMMAND ${configure} ${chosen} ERROR_VARIABLE said_wrong)
    if(NOT said_END EQUAL 0 AND toolchain)
      scfa_instead(WANTED "the compiler of the game for the program of the rules" TAKEN "any compiler of this computer"
        RIGHT_BECAUSE "the program only reads text, and its tests show the same answers")
      scfa_ask(said WHY "whether another compiler makes the program of the rules" ENDS 0
        COMMAND ${configure} ERROR_VARIABLE said_wrong)
    elseif(NOT said_END EQUAL 0)
      scfa_fault(program-end FOUND "no compiler makes the program of the rules\n${said}\n${said_wrong}"
        NEEDED "a compiler for C++23 and Ninja" NEXT "Run `scfa health`, which names what this computer lacks")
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
