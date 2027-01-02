include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Added in our engine implementation (https://github.com/Draiget/scfa-re/issues/610): reads the versions of the tools,
# libraries and images, which stand in cmake/settings/tools.cmake and nowhere else.
#
# The build and the commands include this file and ask with scfa_tool_of, or with scfa_library_of for a library. A shell
# asks cmake/base/tools/tool-of.cmake. What brings the right CMake reads the row here too, so an older one has to be able
# to run this file and what it includes: https://github.com/Draiget/scfa-re/issues/1090
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#one-source
include("${CMAKE_CURRENT_LIST_DIR}/../rows/owners.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../text/matched.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../text/value-of.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

# The rows:
#
# scfa_tool(<system, or ALL> <name> RELEASE <what the workflows download and a release is built with>
#   NEWEST <where tool-updates.yml asks for the newest one each night: cmake/base/tools/updates.cmake has the kinds>
#   NOTES <where its maker tells what each release brings, when that is not the page of releases on GitHub>
#   HELD "<why RELEASE is not the newest one, or why nobody asks>"
#   SHA256 <platform, or pypi-<platform> for Python packages> <digest of the download>
#   SIGNED <the fingerprint of the key that signs what is downloaded, in place of a digest>
#   FREE "<why a raise cannot change what the simulation computes, nor what is read of the original game>"
#   PROOF "<what a raise has to show before a merge: that all still works with the original game>"
#     One of the two stands in each row. The condition, and what is behind it: docs/development/TOOLCHAINS.md
#   TAG <owner>/<name> <its tag, with <release>, <release-> for one with dashes, or <version> for the number in the name
#     of an image: where OSV finds the release, when neither URL nor SUBMODULE is the project itself>
#   UNASKED "<why nobody asks OSV about it>", in each row that has no question for it
#   JUDGED <id>[,<id>...] "<why these known vulnerabilities do not reach us>"
#   UNCHECKED "<why there is neither: what is it that nobody here can compare>")
#
# scfa_library(<name> RELEASE <the release, or the commit where a project makes none>
#   NEWEST, HELD: as above. pin:<library>:<path> is the commit that this library's release names there
#   LICENSE "<its licence>"
#   TEXT <the systems whose package holds the library, with commas, or all> <the file with the licence, below dependencies/>
#   UNTOLD "<why no package holds such a file>", in place of TEXT
#   FOR "<what it does here>"
#   PATCH <a file of dependencies/patches, without .patch; in the order of the lines>
#   URL <address; <release> stands for the release, <short> for the first 8 digits of a commit>
#   MIRROR <another address of the same file>
#   FOLDER <the one that the archive has inside, without it none>
#   FILE <its name in the cache, without it the one in the address>
#   SHA256 any <digest>
#   SUBMODULE <its folder>   COMMIT <the one that git has for it>, in place of an address and a digest)

# Sets <once> to the words that a row of tools.cmake can have one time, and <several> to those that it can repeat. The only
# list of them: the reader refuses each other word, and gives every row a value for each of these.
function(_scfa_tool_words once several)
  set(${once} RELEASE NEWEST HELD PACKAGE SIGNED UNCHECKED UNASKED LICENSE UNTOLD FOR SUBMODULE COMMIT TAG FREE PROOF NOTES
    PARENT_SCOPE)
  set(${several} SHA256 URL MIRROR FOLDER FILE PATCH JUDGED TEXT PARENT_SCOPE)
endfunction()

# Sets <names> to the rows of <text>, a tools.cmake, as "<SYSTEM> <name>", and <out>_<SYSTEM>_<name>_<KEY> to each value.
# A library's system is LIBRARY, that of a server's image IMAGE.
#
# GUARDED(security): the file is read as text and never included.
#   Why: Replay check and Nightly release take the versions of the commit that they build, with rights that the commit's
#     author does not have. An included file runs whatever is in it.
#   Guard: ToolRules.NobodyRunsTheFile in https://github.com/Draiget/scfa-re/blob/master/tests/launch/ToolRules.cpp
function(scfa_read_tools text names out) # OF_ANOTHER_COMMIT behind them: a word that this commit does not know is passed over
  string(REGEX REPLACE "\n *#[^\n]*" "" text "\n${text}") # a comment between the words of a row too
  # And one behind a word, as CMake reads it: else it would belong to the address or digest before it.
  string(REGEX REPLACE "(\n([^\"\n#]|\"[^\"\n]*\")*[^ \n#]) +#[^\n]*" "\\1" text "${text}")
  string(REPLACE ";" "," text "${text}")
  string(REGEX REPLACE "\nscfa_library\\(" "\nscfa_tool(LIBRARY " text "${text}")
  string(REGEX REPLACE "\nscfa_image\\(" "\nscfa_tool(IMAGE " text "${text}")
  string(REGEX MATCHALL "(^|\n)scfa_tool\\([^\n]+(\n  [A-Z0-9]+ [^\n]+)*" rows "${text}")
  _scfa_tool_words(once several)
  set(all "")
  foreach(row IN LISTS rows)
    if(NOT row MATCHES "scfa_tool\\(([A-Z]+) ([A-Za-z0-9-]+) (RELEASE [^\n]+.*)\\)[ \n]*$")
      message(FATAL_ERROR "cmake/settings/tools.cmake: not `scfa_tool(<SYSTEM> <name> RELEASE <value>`:${row}")
    endif()
    set(name "${CMAKE_MATCH_1} ${CMAKE_MATCH_2}")
    set(place "${out}_${CMAKE_MATCH_1}_${CMAKE_MATCH_2}")
    foreach(key IN LISTS once) # a word that the row does not have is empty: whoever asks needs no question before it
      set("${place}_${key}" "" PARENT_SCOPE)
    endforeach()
    string(REGEX REPLACE "\n *" ";" words "${CMAKE_MATCH_3}")
    foreach(key IN LISTS several)
      set(all_${key} "")
    endforeach()
    foreach(word IN LISTS words)
      string(REGEX MATCH "^([A-Z0-9]+) \"?([^\"]*)" _ "${word}")
      set(key "${CMAKE_MATCH_1}")
      scfa_matched(value 2)
      if(key STREQUAL "JUDGED") # an id, then a text in quotes
        string(REGEX REPLACE "^JUDGED +|\"" "" value "${word}")
      endif()
      if(key IN_LIST several)
        list(APPEND all_${key} "${value}")
      elseif(key IN_LIST once)
        set("${place}_${key}" "${value}" PARENT_SCOPE)
      elseif(NOT "${ARGN}" STREQUAL "OF_ANOTHER_COMMIT")
        message(FATAL_ERROR "cmake/settings/tools.cmake, ${name}: no such word as in `${word}`")
      endif()
    endforeach()
    foreach(key IN LISTS several)
      set("${place}_${key}" "${all_${key}}" PARENT_SCOPE)
    endforeach()
    list(APPEND all "${name}")
  endforeach()
  set(${names} "${all}" PARENT_SCOPE)
endfunction()

# Issue rows are scalar text: CMake lists can split or join their literal punctuation.
function(scfa_keep_tool_rows rows seen tool unanswered heading header)
  scfa_value_of(file BEFORE)
  if(NOT unanswered OR NOT EXISTS "${file}")
    return()
  endif()
  file(READ "${file}" before)
  set(before "\n${before}\n")
  set(section "\n## ${heading}\n")
  string(FIND "${before}" "${section}" at)
  if(at EQUAL -1)
    return()
  endif()
  string(LENGTH "${section}" width)
  math(EXPR at "${at} + ${width} - 1")
  string(SUBSTRING "${before}" ${at} -1 before)
  string(FIND "${before}" "\n${header}" at)
  string(FIND "${before}" "\n## " next)
  if(at EQUAL -1 OR (NOT next EQUAL -1 AND next LESS at))
    return()
  endif()
  string(LENGTH "\n${header}" width)
  math(EXPR at "${at} + ${width}")
  string(SUBSTRING "${before}" ${at} -1 before)

  set(shape "^[|] `([A-Z]+ [A-Za-z0-9-]+)` [|] ([^ \n|]+) [|]")
  set(cell " ([^\n|]|\\\\[|])* [|]")
  if(heading STREQUAL "Known vulnerabilities")
    string(APPEND shape " \\[([A-Za-z0-9-]+)\\]\\(https://osv[.]dev/vulnerability/([A-Za-z0-9-]+)\\) [|]${cell}${cell}${cell}")
  else()
    string(APPEND shape " [^ \n|]+ [|]${cell}")
  endif()
  while(before MATCHES "^[|][^\n]*\n")
    set(line "${CMAKE_MATCH_0}")
    string(LENGTH "${line}" width)
    string(SUBSTRING "${before}" ${width} -1 before)
    if(NOT line MATCHES "${shape}\n$")
      continue()
    endif()
    set(name "${CMAKE_MATCH_1}")
    set(now "${CMAKE_MATCH_2}")
    set(key "${name}")
    if(heading STREQUAL "Known vulnerabilities")
      set(id "${CMAKE_MATCH_3}")
      if(NOT id STREQUAL CMAKE_MATCH_4)
        continue()
      endif()
      string(REPLACE " " "_" place "${tool}_${name}")
      scfa_value_of(judged ${place}_JUDGED)
      list(FILTER judged INCLUDE REGEX "^([^ ]*,)?${id}(,[^ ]*)? ")
      if(judged)
        continue()
      endif()
      string(APPEND key " ${id}")
    endif()
    if("${name}|${now}" IN_LIST unanswered AND NOT key IN_LIST ${seen})
      string(APPEND ${rows} "${line}")
      list(APPEND ${seen} "${key}")
    endif()
  endwhile()
  set(${rows} "${${rows}}" PARENT_SCOPE)
  set(${seen} "${${seen}}" PARENT_SCOPE)
endfunction()

# Stores one field in the tool row selected by its system and name.
function(_scfa_store_tool_field place key)
  set_property(GLOBAL PROPERTY "SCFA_TOOL_${place}_${key}" "${ARGN}")
endfunction()

function(_scfa_append_tool_field place key)
  set_property(GLOBAL APPEND PROPERTY "SCFA_TOOL_${place}_${key}" ${ARGN})
endfunction()

# Reads the file once in a run of CMake, into the properties SCFA_TOOL_<SYSTEM>_<name>_<KEY>, and into
# SCFA_LIBRARY_OF_<folder> the library that each folder of dependencies/ belongs to.
function(_scfa_load_tools)
  set(file "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/tools.cmake")
  if(NOT CMAKE_SCRIPT_MODE_FILE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
  endif()
  get_property(names GLOBAL PROPERTY SCFA_TOOL_NAMES)
  if(names)
    return()
  endif()
  file(READ "${file}" text)
  scfa_read_tools("${text}" names tool)
  _scfa_tool_words(once several)
  foreach(name IN LISTS names)
    string(REPLACE " " "_" place "${name}")
    foreach(key IN LISTS once several)
      _scfa_store_tool_field("${place}" "${key}" "${tool_${place}_${key}}")
    endforeach()
    if(name MATCHES "^LIBRARY (.*)$")
      scfa_matched(library 1)
      set_property(GLOBAL PROPERTY "SCFA_LIBRARY_OF_${library}" "${library}")
      set(folder "${tool_${place}_SUBMODULE}")
      cmake_path(GET folder FILENAME folder)
      set_property(GLOBAL PROPERTY "SCFA_LIBRARY_OF_${folder}" "${library}")
      foreach(url IN LISTS tool_${place}_URL)
        if(url MATCHES "^([^ ]+) ")
          set_property(GLOBAL PROPERTY "SCFA_LIBRARY_OF_${CMAKE_MATCH_1}" "${library}")
        endif()
      endforeach()
    endif()
  endforeach()
  set_property(GLOBAL PROPERTY SCFA_TOOL_NAMES "${names}")
endfunction()

# Reads an optional field, with all platform entries still in it.
function(scfa_tool_field out system name key)
  _scfa_load_tools()
  get_property(value GLOBAL PROPERTY "SCFA_TOOL_${system}_${name}_${key}")
  set(${out} "${value}" PARENT_SCOPE)
endfunction()

# Sets <out> to the <key> of a row, SHA256 with the platform behind it: scfa_tool_of(version WINDOWS llvm RELEASE),
# scfa_tool_of(sum ALL ninja SHA256 linux-x64). Stops when there is none, so that a misspelt name is no empty version.
function(scfa_tool_of out system name key)
  scfa_tool_field(value "${system}" "${name}" "${key}")
  if(ARGC EQUAL 5)
    list(FILTER value INCLUDE REGEX "^${ARGV4} ")
    string(REGEX REPLACE "^[^ ]+ " "" value "${value}")
  endif()
  if("${value}" STREQUAL "")
    message(FATAL_ERROR "cmake/settings/tools.cmake has no ${key} ${ARGN} for ${system} ${name}")
  endif()
  set(${out} "${value}" PARENT_SCOPE)
endfunction()

# What fetches the library whose place is dependencies/<folder>, from its row; of a submodule, which git fetches, only the
# release and the patches. Sets
#   <out>_RELEASE   its release
#   <out>_URLS      its address, then those of the same file elsewhere
#   <out>_SHA256    the digest of the archive
#   <out>_FILE      the archive's name in the cache
#   <out>_FOLDER    the folder inside the archive, or ""
#   <out>_PATCHES   the files of dependencies/patches, in their order
function(scfa_library_of out folder)
  _scfa_load_tools()
  get_property(library GLOBAL PROPERTY "SCFA_LIBRARY_OF_${folder}")
  if(NOT library)
    message(FATAL_ERROR "cmake/settings/tools.cmake has no library ${folder}")
  endif()
  foreach(key IN ITEMS RELEASE URL MIRROR SHA256 FILE FOLDER PATCH)
    get_property(${key} GLOBAL PROPERTY "SCFA_TOOL_LIBRARY_${library}_${key}")
  endforeach()
  string(SUBSTRING "${RELEASE}" 0 8 short)
  foreach(key IN ITEMS URL MIRROR SHA256 FILE FOLDER)
    set(own "")
    foreach(value IN LISTS ${key})
      # A library with one download names no folder; SHA256 always has a word before the digest.
      if(value MATCHES "^([^ ]+) (.+)$")
        if(CMAKE_MATCH_1 STREQUAL folder OR (key STREQUAL "SHA256" AND CMAKE_MATCH_1 STREQUAL "any"))
          list(APPEND own "${CMAKE_MATCH_2}")
        endif()
      else()
        list(APPEND own "${value}")
      endif()
    endforeach()
    string(REPLACE "<release>" "${RELEASE}" own "${own}")
    string(REPLACE "<short>" "${short}" own "${own}")
    set(${key} "${own}")
  endforeach()
  get_property(submodule GLOBAL PROPERTY "SCFA_TOOL_LIBRARY_${library}_SUBMODULE")
  if(NOT submodule AND (URL STREQUAL "" OR NOT SHA256 MATCHES "^[0-9a-f]+$"))
    message(FATAL_ERROR "cmake/settings/tools.cmake, LIBRARY ${library}: no URL or no SHA256 for ${folder}")
  endif()
  if(FILE STREQUAL "")
    cmake_path(GET URL FILENAME FILE)
  endif()
  list(TRANSFORM PATCH APPEND ".patch")
  set(${out}_RELEASE "${RELEASE}" PARENT_SCOPE)
  set(${out}_URLS "${URL};${MIRROR}" PARENT_SCOPE)
  if(MIRROR STREQUAL "")
    set(${out}_URLS "${URL}" PARENT_SCOPE)
  endif()
  set(${out}_SHA256 "${SHA256}" PARENT_SCOPE)
  set(${out}_FILE "${FILE}" PARENT_SCOPE)
  set(${out}_FOLDER "${FOLDER}" PARENT_SCOPE)
  set(${out}_PATCHES "${PATCH}" PARENT_SCOPE)
endfunction()

# Sets <number> to the numbers of the version <found>, and <early> to ON when it is a state before that release, as
# 5.2.0-rc1 or 6.0.0git are.
function(_scfa_version_parts number early found)
  string(REGEX MATCH "^[0-9]+([.][0-9]+)*" numbers "${found}")
  set(${number} "${numbers}" PARENT_SCOPE)
  set(${early} OFF PARENT_SCOPE)
  if(found MATCHES "^[0-9.]+-?(alpha|beta|rc|git|svn|dev|trunk)")
    set(${early} ON PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to the version in <banner>, which a clang prints for --version, with what marks a state before a release.
function(scfa_clang_version out banner)
  string(REGEX MATCH "clang version ([0-9]+[.][0-9]+[.][0-9]+(-?(alpha|beta|rc|git|svn|dev|trunk)[0-9]*)?)" _ "${banner}")
  set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

# Sets <out> to what is wrong with <found>, the version that this computer has of a row's tool: "" from its RELEASE on, with
# no upper end. <what> names the tool for people, <install> the command that brings it.
#
# GUARDED(design): a version is only ever a minimum.
#   Why: https://github.com/Draiget/scfa-re/blob/master/docs/rules/a-version-is-a-minimum.md
#   Guard: ToolRules.AVersionIsOnlyAMinimum in https://github.com/Draiget/scfa-re/blob/master/tests/launch/ToolRules.cpp
function(scfa_too_old out system name found what install)
  scfa_tool_of(release ${system} ${name} RELEASE)
  _scfa_version_parts(number early "${found}")
  set(${out} "" PARENT_SCOPE)
  if(found STREQUAL "")
    set(${out} "${what} ${release} or newer, and none is here. To install it:\n  ${install}" PARENT_SCOPE)
  elseif(number VERSION_LESS release OR (early AND NOT number VERSION_GREATER release))
    set(${out} "${what} ${release} or newer, and this one is ${found}. To install it:\n  ${install}" PARENT_SCOPE)
  endif()
endfunction()

# The same for <python>, the program that is to run a script of the project; also when it does not start.
function(scfa_python_lacks out python install)
  get_property(known GLOBAL PROPERTY "SCFA_VERSION_OF_${python}" SET)
  if(NOT known) # a command can ask for each script that it starts
    scfa_ask(found WHY "which version this Python has" EACH_END_BECAUSE "without a version it is refused as one that is too old"
      COMMAND "${python}" -c "import platform; print(platform.python_version())" ERROR_QUIET)
    set_property(GLOBAL PROPERTY "SCFA_VERSION_OF_${python}" "${found}")
  endif()
  get_property(found GLOBAL PROPERTY "SCFA_VERSION_OF_${python}")
  scfa_too_old(wrong ALL python "${found}" "Python" "${install}")
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()

# Stops the build for a tool that is too old, and a package with the version of a release (`scfa package` with
# --version, which sets SCFA_EXPECT_VERSION, or of a release's commit, which sets SCFA_TOOLS_OF_RELEASE) for each other
# one than RELEASE: all its players get what was played before. For another one
# in any other build it leaves a line for `scfa health`, in the list SCFA_OTHER_THAN_RELEASED, a property.
function(scfa_at_least system name found what install)
  set(as_released "")
  foreach(given IN ITEMS SCFA_TOOLS_OF_RELEASE SCFA_EXPECT_VERSION) # read in each build, else CMake calls them unused
    if(DEFINED ${given})
      string(APPEND as_released "${${given}}")
    endif()
  endforeach()
  scfa_too_old(wrong ${system} ${name} "${found}" "${what}" "${install}")
  if(wrong)
    message(FATAL_ERROR "The build needs ${wrong}")
  endif()
  scfa_tool_of(release ${system} ${name} RELEASE)
  _scfa_version_parts(number early "${found}")
  if(early OR number VERSION_LESS release OR number VERSION_GREATER release)
    if(as_released)
      message(FATAL_ERROR "A package with the version of a release is made with ${what} ${release}, and this one is "
        "${found}. To install it:\n  ${install}")
    endif()
    set_property(GLOBAL APPEND PROPERTY SCFA_OTHER_THAN_RELEASED
      "${what} ${found}. The released game is built with ${release}, and both are right")
  endif()
endfunction()

# Sets <out> to the first of the folders <...> whose tool is new enough, else to the first of them, so that its version can
# be named, or to "" without any. The function <reader> sets its first argument to the version in the folder that is its
# second.
function(scfa_first_new_enough out system name reader)
  set(first "")
  foreach(folder IN LISTS ARGN)
    if(first STREQUAL "")
      set(first "${folder}")
    endif()
    scfa_allow_dispatch("${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${reader}")
    cmake_language(CALL "${reader}" version "${folder}")
    scfa_too_old(wrong ${system} ${name} "${version}" "" "")
    if(NOT wrong)
      set(first "${folder}")
      break()
    endif()
  endforeach()
  set(${out} "${first}" PARENT_SCOPE)
endfunction()

# Sets <out> to what is wrong with the Ninja <program>, or to "". <install> is as for scfa_too_old.
function(scfa_ninja_too_old out program install)
  scfa_ask(version WHY "which version this Ninja has" EACH_END_BECAUSE "without a version it is refused as one that is too old"
    COMMAND "${program}" --version ERROR_QUIET)
  scfa_too_old(wrong ALL ninja "${version}" "Ninja" "${install}")
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()
