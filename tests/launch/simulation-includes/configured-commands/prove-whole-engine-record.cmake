# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Hands the recorder the build files of a small engine from whose objects a simulation is cut, as for Windows: whole, and
# with one thing wrong in each. The client's objects stay out, and one that slips in is refused.
#
#   cmake -DPROGRAM=<scfa_simulation_includes> -DFLATC=<schema compiler> -DWORK=<folder>
#     -P tests/launch/simulation-includes/configured-commands/prove-whole-engine-record.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../record-as-json.cmake")

function(scfa_prove_whole_engine_record folder)
  set(build "${folder}/build")
  set(engine "${build}/src/CMakeFiles/scfa_engine.dir")
  set(from "${folder}/src")
  set(commands "${folder}/commands.json")
  set(sources "${folder}/sources.txt")
  set(objects "${folder}/objects.txt")
  set(record "${folder}/record.fb")
  file(MAKE_DIRECTORY "${engine}")
  set(header "${engine}/cmake_pch.hxx.pch")
  set(rows "")
  foreach(row IN ITEMS
      "${from}/simulation.cpp|${engine}/simulation.cpp.obj|clang++ -Xclang -include-pch -Xclang ${header} -c simulation.cpp"
      "${from}/math.S|${engine}/math.S.obj|clang -c math.S"
      "${engine}/cmake_pch.hxx.cxx|${header}|clang++ -Xclang -emit-pch -o ${header}"
      "${from}/client.cpp|${engine}/client.cpp.obj|clang++ -c client.cpp")
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 file)
    list(GET row 1 output)
    list(GET row 2 command)
    list(APPEND rows
      "{\"directory\":\"${build}\",\"file\":\"${file}\",\"output\":\"${output}\",\"command\":\"${command}\"}")
  endforeach()
  list(JOIN rows "," database)
  set(database "[${database}]")
  scfa_write("${commands}" CONTENT "${database}" WHY "a file of the made-up engine")
  scfa_write("${sources}" CONTENT "simulation.cpp\nmath.S\n" WHY "a file of the made-up engine")
  scfa_write("${objects}" WHY "a file of the made-up engine"
    CONTENT "${engine}/simulation.cpp.obj\n${engine}/math.S.obj\n") # the header is no object of a link
  set(where "${from}" "${engine}")
  scfa_run(WHY "records the commands of the small engine"
    COMMAND "${PROGRAM}" windows "${build}" "${commands}" "${sources}" ${where} "${objects}" "${record}")
  scfa_name_record_schemas()
  scfa_record_as_json(json "${COMMANDS_SCHEMA}" "${record}")
  string(JSON count LENGTH "${json}" commands)
  set(found "")
  if(count GREATER 0)
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
      string(JSON output GET "${json}" commands ${index} output)
      string(JSON precompiled GET "${json}" commands ${index} precompiled_header)
      cmake_path(GET output FILENAME output)
      list(APPEND found "${output}=${precompiled}")
    endforeach()
  endif()
  list(SORT found)
  if(NOT found STREQUAL "cmake_pch.hxx.pch=ON;math.S.obj=OFF;simulation.cpp.obj=OFF")
    scfa_simulation_proof_failed("the record holds: ${found}"
      "the simulation and its precompiled header, and nothing of the client")
  endif()
  file(SHA256 "${record}" whole)

  # ---- One thing wrong in each ----
  function(scfa_refuse_commands cause changed)
    scfa_write("${folder}/wrong.json" CONTENT "${changed}" WHY "a file of the made-up engine")
    scfa_refuse_recording("${cause}" windows "${build}" "${folder}/wrong.json" "${sources}" ${where} "${objects}" "${record}")
  endfunction()
  # What Ninja has not said to its end, or says in two ways, is no answer.
  scfa_refuse_commands("cannot be read as JSON" "[")
  scfa_refuse_commands("must be a JSON array" "{}")
  string(REPLACE "\"file\"" "\"output\"" changed "${database}")
  scfa_refuse_commands("has duplicate keys" "${changed}")
  string(JSON changed REMOVE "${database}" 0)
  scfa_refuse_commands("lacks a configured compiler command" "${changed}")
  string(JSON changed SET "${database}" 0 file "\"${from}/client.cpp\"")
  scfa_refuse_commands("outside the configured partition" "${changed}")
  string(JSON changed SET "${database}" 2 file "\"${engine}/other.cxx\"")
  scfa_refuse_commands("unexpected source for the Windows simulation precompiled header" "${changed}")
  string(JSON changed REMOVE "${database}" 2)
  scfa_refuse_commands("has no compiler command for its precompiled header" "${changed}")
  string(JSON row GET "${database}" 0)
  string(JSON changed SET "${database}" 4 "${row}")
  scfa_refuse_commands("ambiguous Windows simulation evidence" "${changed}")
  scfa_write("${objects}" WHY "a file of the made-up engine"
    CONTENT "${engine}/simulation.cpp.obj\n${engine}/math.S.obj\n${engine}/client.cpp.obj\n")
  scfa_refuse_commands("outside the configured partition" "${database}")
  scfa_write("${objects}" WHY "a file of the made-up engine"
    CONTENT "${build}/src/CMakeFiles/other.dir/simulation.cpp.obj\n")
  scfa_refuse_commands("must belong to the configured engine target" "${database}")
  file(SHA256 "${record}" kept)
  if(NOT kept STREQUAL whole)
    scfa_simulation_proof_failed("a record that was refused has replaced the whole one"
      "that the last whole record stays")
  endif()
endfunction()

scfa_begin_proof_folder("${WORK}")
file(REAL_PATH "${WORK}" folder)
scfa_prove_whole_engine_record("${folder}")
scfa_delete_proof_folder("${WORK}")
