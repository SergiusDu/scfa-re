# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Hands the recorder of commands the build files of a small simulation, whole and with one thing wrong in each: a record is
# made only when each object has the one command that compiles its own source with the configured compiler.
#
#   cmake -DPROGRAM=<scfa_simulation_includes> -DFLATC=<schema compiler> -DWORK=<folder>
#     -P tests/launch/simulation-includes/configured-commands/prove-own-objects-record.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../record-as-json.cmake")

function(scfa_refuse_own_objects cause)
  cmake_parse_arguments(PARSE_ARGV 1 case "" "DATABASE;SOURCES;OBJECTS" "")
  foreach(input DATABASE SOURCES OBJECTS)
    set(path_${input} "${build}/${input}.txt")
    if(DEFINED case_${input})
      set(path_${input} "${build}/invalid-${input}.txt")
      scfa_write("${path_${input}}" CONTENT "${case_${input}}" WHY "a file of the made-up build")
    endif()
  endforeach()
  scfa_refuse_recording("${cause}" posix "${build}" "${path_DATABASE}" "${path_SOURCES}" "${path_OBJECTS}" "${record}")
endfunction()

function(scfa_prove_own_objects_record scratch)
  set(build "${scratch}/build")
  set(source "${scratch}/checkout")
  set(record "${scratch}/record.fb")
  scfa_name_record_schemas()
  set(compiler "${scratch}/toolchain/clang++")
  set(assembler "${scratch}/toolchain/clang")
  set(metadata "${build}/CMakeFiles/4.3.0")
  set(owner "CMakeFiles/scfa_sim.dir")
  set(asm_flags "'-MD' '-MT' '${owner}/Third.S.o' '-MF' '${owner}/Third.S.o.d'")
  file(MAKE_DIRECTORY "${metadata}" "${source}")
  scfa_write("${build}/CMakeCache.txt" WHY "a file of the made-up build"
    CONTENT "CMAKE_GENERATOR:INTERNAL=Ninja\nCMAKE_BUILD_TYPE:STRING=Release\nCMAKE_HOME_DIRECTORY:INTERNAL=${source}\n\
CMAKE_CACHE_MAJOR_VERSION:INTERNAL=4\nCMAKE_CACHE_MINOR_VERSION:INTERNAL=3\n\
CMAKE_CACHE_PATCH_VERSION:INTERNAL=0\n")
  scfa_write("${metadata}/CMakeSystem.cmake" WHY "a file of the made-up build"
    CONTENT "set(CMAKE_SYSTEM_NAME \"Android\")\n")
  set(cxx_settings "set(CMAKE_CXX_COMPILER \"${compiler}\")\nset(CMAKE_CXX_COMPILER_FRONTEND_VARIANT \"GNU\")")
  scfa_write("${metadata}/CMakeCXXCompiler.cmake" CONTENT "${cxx_settings}\n" WHY "a file of the made-up build")
  scfa_write("${metadata}/CMakeASMCompiler.cmake" WHY "a file of the made-up build"
    CONTENT "set(CMAKE_ASM_COMPILER \"${assembler}\")\nset(CMAKE_ASM_COMPILER_ID \"Clang\")\n")
  set(SOURCES "First.cpp\nSecond.cpp\nThird.S\n")
  set(OBJECTS "${owner}/Second.cpp.o\n${owner}/Third.S.o\n${owner}/First.cpp.o\n")
  string(CONFIGURE [=[
    {"directory":"@build@","file":"@source@/First.cpp","output":"@owner@/First.cpp.o",
     "command":"\"@compiler@\" '-DFLAG=a b' -Xclang -include-pch -Xclang @owner@/cmake_pch.hxx.pch -o @owner@/First.cpp.o -c \"@source@/First.cpp\""}
]=] first @ONLY)
  set(second_words "'${compiler}' '--target=aarch64-linux-android29' '--sysroot=/ndk/sysroot'")
  string(APPEND second_words " '-o' '${owner}/Second.cpp.o' '-c' '${source}/Second.cpp'")
  string(CONFIGURE [=[
    {"directory":"@build@","file":"@source@/Second.cpp","output":"@owner@/Second.cpp.o",
     "command":"@second_words@"}
]=] second @ONLY)
  string(CONFIGURE [=[
    {"directory":"@build@","file":"@source@/Third.S","output":"@owner@/Third.S.o",
     "command":"'@assembler@' @asm_flags@ '-o' '@owner@/Third.S.o' '-c' '@source@/Third.S'"}
]=] assembly @ONLY)
  set(pch_words "'/usr/bin/env' 'CCACHE_CONFIGPATH=/build/ccache.conf' '/toolchain/ccache' '${compiler}'")
  string(APPEND pch_words " '-Xclang' '-emit-pch' '-o' '${owner}/cmake_pch.hxx.pch'"
    " '-c' '${build}/${owner}/cmake_pch.hxx.cxx'")
  string(CONFIGURE [=[
    {"directory":"@build@","file":"@build@/@owner@/cmake_pch.hxx.cxx","output":"@owner@/cmake_pch.hxx.pch",
     "command":"@pch_words@"}
]=] pch @ONLY)
  string(REPLACE "${owner}" "CMakeFiles/foreign.dir" unrelated "${second}")
  string(REPLACE "'${assembler}' " "'${assembler}' '-x' 'assembler-with-cpp' " explicit_assembly "${assembly}")
  scfa_write("${build}/SOURCES.txt" CONTENT "${SOURCES}" WHY "a file of the made-up build")
  scfa_write("${build}/OBJECTS.txt" CONTENT "${OBJECTS}" WHY "a file of the made-up build")
  # The two programs before the compiler: `ctest --instrument` of CMake, and ccache with its settings.
  string(CONCAT launcher "'/toolchain/ccache' 'direct_mode=false' 'ignore_options=' 'extra_files_to_hash=/build/rows.txt' "
    "'compiler_type=auto' 'namespace=scfa-re'")
  string(REPLACE "'${compiler}' '--target"
    "'/cmake/bin/ctest' '--instrument' '--target-name' 'scfa_sim' '--' ${launcher} '${compiler}' '--target"
    wrapped "${second}")
  set(simulation_names First.cpp Second.cpp Third.S)
  foreach(row IN ITEMS "${assembly}" "${explicit_assembly}")
    scfa_write("${build}/DATABASE.txt" WHY "a file of the made-up build"
    CONTENT "[${unrelated},${wrapped},${row},${first},${pch}]")
    scfa_run(WHY "records the commands of the small simulation"
      COMMAND "${PROGRAM}" posix "${build}" "${build}/DATABASE.txt" "${build}/SOURCES.txt"
      "${build}/OBJECTS.txt" "${record}")
    scfa_record_as_json(exported "${COMMANDS_SCHEMA}" "${record}")
    string(JSON target GET "${exported}" target)
    string(JSON count LENGTH "${exported}" commands)
    if(NOT count EQUAL 4)
      scfa_simulation_proof_failed("the record has ${count} rows"
        "three objects of the simulation and one precompiled header")
    endif()
    set(next_source 0)
    foreach(index RANGE 0 3)
      string(JSON file GET "${exported}" commands ${index} source)
      cmake_path(GET file FILENAME name)
      if(name STREQUAL "First.cpp")
        set(expected_row "${first}")
      elseif(name STREQUAL "Second.cpp")
        set(expected_row "${second}")
      elseif(name STREQUAL "Third.S")
        set(expected_row "${row}")
      elseif(name STREQUAL "cmake_pch.hxx.cxx")
        set(expected_row "${pch}")
      else()
        scfa_simulation_proof_failed("the record has the source ${file}" "only those of the small simulation")
      endif()
      if(NOT name STREQUAL "cmake_pch.hxx.cxx")
        list(GET simulation_names ${next_source} expected_name)
        if(NOT name STREQUAL expected_name)
          scfa_simulation_proof_failed("the record has ${name} at this place"
            "${expected_name}, in the order of the simulation")
        endif()
        math(EXPR next_source "${next_source} + 1")
      endif()
      string(JSON precompiled GET "${exported}" commands ${index} precompiled_header)
      set(is_header OFF)
      if(name STREQUAL "cmake_pch.hxx.cxx")
        set(is_header ON)
      endif()
      string(JSON directory GET "${exported}" commands ${index} directory)
      string(JSON output GET "${exported}" commands ${index} output)
      string(JSON expected_source GET "${expected_row}" file)
      string(JSON relative_output GET "${expected_row}" output)
      file(TO_CMAKE_PATH "${file}" file)
      file(TO_CMAKE_PATH "${output}" output)
      if(NOT precompiled STREQUAL is_header OR NOT directory STREQUAL build
          OR NOT target STREQUAL "scfa_sim" OR NOT file STREQUAL expected_source
          OR NOT output STREQUAL "${build}/${relative_output}")
        scfa_simulation_proof_failed("the record says something else of ${file} than the build"
          "its command, target, source and object as they were configured")
      endif()
    endforeach()
    if(NOT next_source EQUAL 3)
      scfa_simulation_proof_failed("the record has ${next_source} sources" "all three of the small simulation")
    endif()
  endforeach()

  file(SHA256 "${record}" accepted)
  scfa_refuse_own_objects("omits its configured precompiled header" DATABASE "[${second},${assembly},${first}]")
  string(REPLACE "${owner}/cmake_pch.hxx.pch -o" "/foreign/other.pch -o" wrong_pch "${first}")
  scfa_refuse_own_objects("precompiled header outside" DATABASE "[${second},${assembly},${wrong_pch},${pch}]")
  scfa_refuse_own_objects("missing compile row" DATABASE "[${unrelated},${assembly},${first},${pch}]")
  scfa_refuse_own_objects("missing compile row" DATABASE "[${second},${first},${pch}]")
  scfa_refuse_own_objects("duplicate or unexpected compile row" DATABASE "[${second},${assembly},${first},${pch},${first}]")
  scfa_refuse_own_objects("duplicate or unexpected compile row" DATABASE "[${second},${assembly},${first},${pch},${assembly}]")
  scfa_refuse_own_objects("absent from its CMake manifest" SOURCES "Second.cpp\nThird.S\n")
  string(REPLACE "${owner}/First.cpp.o" "CMakeFiles/foreign.dir/First.cpp.o" foreign_object "${OBJECTS}")
  scfa_refuse_own_objects("unexpected object owner" OBJECTS "${foreign_object}")
  string(REPLACE "${owner}/First.cpp.o\n" "" omitted_object "${OBJECTS}")
  scfa_refuse_own_objects("unexpected compile row for Ninja object" OBJECTS "${omitted_object}")
  string(REPLACE "'-o' '${owner}/Second.cpp.o'" "'-o' '${owner}/First.cpp.o'" wrong_output "${second}")
  scfa_refuse_own_objects("configured -o path" DATABASE "[${wrong_output},${assembly},${first},${pch}]")
  string(REPLACE "'-c' '${source}/Second.cpp'" "'-include' '${source}/Second.cpp' '-c' '${source}/First.cpp'"
    wrong_source "${second}")
  scfa_refuse_own_objects("compile its configured source" DATABASE "[${wrong_source},${assembly},${first},${pch}]")

  function(scfa_refuse_assembly old replacement reason)
    string(REPLACE "${old}" "${replacement}" wrong_assembly "${assembly}")
    scfa_refuse_own_objects("${reason}" DATABASE "[${second},${wrong_assembly},${first},${pch}]")
  endfunction()
  scfa_refuse_assembly("'${assembler}'" "'${compiler}'" "configured compiler")
  scfa_refuse_assembly("'-MD'" "'-x' 'assembler' '-MD'" "assembler-with-cpp")
  scfa_refuse_assembly("'-MD'" "'-x' 'assembler-with-cpp' '-x' 'none' '-MD'" "assembler-with-cpp")
  scfa_refuse_assembly("'-MD'" "'-MMD'" "compiler-generated dependencies")
  scfa_refuse_assembly("${asm_flags}" "'--MD' '${owner}/Third.S.o.d'" "compiler-generated dependencies")
  scfa_refuse_assembly("'-MT' '${owner}/Third.S.o'" "'-MT' 'unrelated.o'" "configured -MT path")
  scfa_refuse_assembly("'-MF' '${owner}/Third.S.o.d'" "'-MF' 'unrelated.d'" "configured -MF path")
  scfa_refuse_assembly("'-MD'" "'-MF' 'unrelated.d' '-MD'" "configured -MF path")
  scfa_refuse_assembly("'-MD'" "'@unexpanded.rsp' '-MD'" "unexpanded response file")
  string(REPLACE "/toolchain/ccache" "/toolchain/other" other_launcher "${wrapped}")
  scfa_refuse_own_objects("command does not start its configured compiler"
    DATABASE "[${other_launcher},${assembly},${first},${pch}]")
  scfa_write("${metadata}/CMakeASMCompiler.cmake" WHY "a file of the made-up build"
    CONTENT "set(CMAKE_ASM_COMPILER_ID \"Clang\")\n")
  scfa_refuse_own_objects("missing configured setting CMAKE_ASM_COMPILER")
  string(REPLACE "GNU" "MSVC" msvc_settings "${cxx_settings}")
  scfa_write("${metadata}/CMakeCXXCompiler.cmake" CONTENT "${msvc_settings}\n" WHY "a file of the made-up build")
  scfa_refuse_own_objects("unsupported configured simulation compiler: Android/MSVC")
  file(SHA256 "${record}" after_rejections)
  if(NOT accepted STREQUAL after_rejections)
    scfa_simulation_proof_failed("a record that was refused has replaced the whole one"
      "that the last whole record stays")
  endif()
endfunction()

scfa_begin_proof_folder("${WORK}")
file(REAL_PATH "${WORK}" folder)
scfa_prove_own_objects_record("${folder}")
scfa_delete_proof_folder("${WORK}")
