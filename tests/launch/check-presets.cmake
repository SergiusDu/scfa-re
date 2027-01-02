# cmake/launch/check-presets.cmake with a made-up project of a few lines: cmake -DCASE=<name> -DSCRATCH=<folder> -P
# check-presets.cmake. For the test CheckRules.TheCheckOfThePresetsDeletesItsOwnFolderAlone.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
set(root "${SCRATCH}/checkout")
set(work "${SCRATCH}/work")
file(REMOVE_RECURSE "${SCRATCH}")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/../../cmake/base" DESTINATION "${root}/cmake")
foreach(file IN ITEMS launch/check-presets.cmake launch/check-plan-paths.cmake settings/tools.cmake settings/marks.cmake
    settings/rules.cmake)
  configure_file("${CMAKE_CURRENT_LIST_DIR}/../../cmake/${file}" "${root}/cmake/${file}" COPYONLY)
endforeach()
scfa_write("${root}/cmake/deps/dependencies.cmake" CONTENT "" WHY "an empty dependencies file of the made-up checkout")
scfa_write("${root}/cmake/cache/cache.cmake" WHY "the cache folder of the made-up checkout"
  CONTENT "function(scfa_cache_dir out)\n  set(\${out} \"\" PARENT_SCOPE)\nendfunction()\n")
scfa_write("${root}/cmake/launch/systems/linux.cmake" CONTENT "" WHY "an empty system file of the made-up checkout")
scfa_write("${root}/cmake/launch/steps.cmake" WHY "the machine steps of the made-up checkout" CONTENT [[
function(scfa_machine threads memory cores)
  set(${threads} 2 PARENT_SCOPE)
  set(${memory} 4096 PARENT_SCOPE)
endfunction()
]])

string(TOLOWER "${CMAKE_HOST_SYSTEM_NAME}" system)
string(REPLACE "darwin" "macos" system "${system}")
set(name b)
set(check "")
set(modes ONE)
if(CASE STREQUAL "right") # a mode that no preset has is tried with the preset of the game
  set(modes ONE TWO)
  set(name x64-play)
  if(system STREQUAL "macos")
    set(name arm64-play)
  endif()
elseif(CASE STREQUAL "path")
  set(name "x/../../../2026-notes")
elseif(CASE STREQUAL "worker") # the program that looks at the presets ends badly behind the last of them
  set(name "") # one preset, so one such program: a second one could come too late to find the file at all
  set(check [[COMMAND "${CMAKE_COMMAND}" -E rm -f "${PROJECT_BINARY_DIR}/../next.txt"]])
elseif(CASE STREQUAL "wrong")
  set(check [[COMMAND "${CMAKE_COMMAND}" -E false]])
endif()
scfa_write("${root}/CMakeLists.txt" WHY "the made-up project whose presets are checked" CONTENT "cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(made_up LANGUAGES NONE)
if(PLANTED)
  message(WARNING \"a warning; with [a] bracket\")
endif()
message(STATUS \"mode \${SCFA_MODE}\")
add_custom_target(engine_check ${check})
")
list(JOIN modes " " modes)
scfa_write("${root}/cmake/settings/dimensions.cmake" WHY "the mode dimension of the made-up checkout"
  CONTENT "scfa_dimension(MODE ${modes})\n")
find_program(ninja ninja OPTIONAL) # as our builds; a generator of the system is slower and does as well
if(ninja)
  set(ENV{CMAKE_GENERATOR} Ninja)
endif()
if(name)
  set(name ",\n  {\"name\": \"${system}-${name}\", \"inherits\": [\"${system}-a\"]}")
endif()
scfa_write("${root}/CMakePresets.json" WHY "the presets of the made-up checkout"
  CONTENT "{\"version\": 6, \"configurePresets\": [
  {\"name\": \"${system}-a\", \"cacheVariables\": {\"PLANTED\": \"ON\", \"SCFA_MODE\": \"ONE\"}}${name}]}
")
scfa_write("${work}/2026-notes/mine.txt" CONTENT "" WHY "a file of the neighbour that has to stay")
scfa_write("${work}/start-earlier1/next.txt" CONTENT "" WHY "a file of an earlier start that has to stay")
scfa_ask(preset_said WHY "whether the preset check of the made-up checkout runs"
  EACH_END_BECAUSE "the status is looked at below: 0 and 1 are answers, anything else is told"
  COMMAND "${CMAKE_COMMAND}" "-DWORK=${work}" -P "${root}/cmake/launch/check-presets.cmake"
  WORKING_DIRECTORY "${root}")
set(status "${preset_said_END}")
if(NOT status MATCHES "^[01]$")
  message("IT DID NOT RUN: ${status}")
endif()
foreach(file IN ITEMS 2026-notes/mine.txt start-earlier1/next.txt)
  if(NOT EXISTS "${work}/${file}")
    message("${file} IS GONE")
  endif()
endforeach()
file(GLOB left RELATIVE "${work}" "${work}/*")
list(LENGTH left count)
file(GLOB logs "${work}/start-*/*.log")
list(LENGTH logs count_logs)
file(GLOB builds "${work}/start-*/*/CMakeCache.txt")
list(LENGTH builds count_builds)
message("left: ${count} folders, ${count_logs} logs, ${count_builds} builds")
file(REMOVE_RECURSE "${SCRATCH}")
