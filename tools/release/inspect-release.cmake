# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Inspects packages and produces notes for the game's release.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Looks whether the files of a release are right, and writes the list and the notes that go with them. The release's
# workflow, `scfa package` and people run the same lines, from the root:
#
#   cmake -P tools/release/inspect-release.cmake version <tag> <package or program>...
#     The game's program in each reports the release <tag> as its version, and nothing else (check/ProgramVersion.h).
#   cmake -P tools/release/inspect-release.cmake embedded-data <package or program>...
#     The programs for Windows carry this commit's data/scfa and the textures of the interface (check/EmbeddedData.h),
#     and no package has them loose beside the exe, where only a development build looks.
#   cmake -P tools/release/inspect-release.cmake glibc report|weaken <file>...
#     Nothing for Linux needs a newer glibc than the oldest that players have (check/GlibcVersions.h), the row LINUX
#     oldest-glibc of cmake/settings/tools.cmake. `weaken` first makes the needs of a file weak, in the file.
#   cmake -P tools/release/inspect-release.cmake parity-gate <report.json>
#     Whether the replay checks allow a release (check/ParityGate.h): it prints a line and ends with 0 or, for no, with 3.
#   cmake -P tools/release/inspect-release.cmake unproved <package>...
#     None of them is one that nobody has played the recorded games with (cmake/settings/released.cmake).
#   TAG=... SHA=... [PARITY_RUN=...] [CHANNEL=faf-develop] cmake -P tools/release/inspect-release.cmake manifest <release.json>
#     Writes the list (check/Manifest.h) from SHA256SUMS.txt beside it and from report/report.json, when that is there.
#   TAG=... SHA=... PREVIOUS=... [RELEASE=true] [NOTE=...] [PARITY_RUN=... PARITY_URL=...] [MACOS_NOTARIZED=true]
#     cmake -P tools/release/inspect-release.cmake notes <folder of the packages> <notes.md> <player-notes.md>
#     Writes the page of a nightly or a release and the short notes for players (check/ReleaseNotes.h).
#   cmake -P tools/release/inspect-release.cmake faf-draft [sha=<commit>] [tag=<tag>] [previous=<tag>] [out=<file>]
#     [print] [force]
#     Drafts the notes for FAF (check/FafNotes.h) into tools/release/faf/<tag>.md, or prints them. Without the words: up
#     to origin/master, as this month's next release, since the last release that went to FAF. `force` replaces the file.
#   cmake -P tools/release/inspect-release.cmake faf-notes tag=<tag> in=<file> out=<faf-notes.json> [markdown=<file>]
#     [page=<url>]
#     Checks such a file, once a person has cut it down, and writes from it what FAF's changelog takes.
#
# Paths go by the folder in which it is started. It needs CMake, Ninja and a C++ compiler, and unpacks with CMake.
# The notes also need Git and, to know which releases went to FAF, GitHub's gh.

# Engine addition: https://github.com/Draiget/scfa-re/issues/942
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/host-check-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/long-lists.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/notes-history.cmake")

cmake_path(SET ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SCFA_ROOT "${ROOT}")
set(BUILD "${ROOT}/build/release-tool")

# The programs that a player starts, by the names that they have in the packages, and those with the engine's data.
set(GAMES main_x64.exe main_arm64.exe main.exe ForgedAlliance scfa_client libscfa_client.so)
set(WINDOWS_GAMES main_x64.exe main_arm64.exe main.exe)
set(WITH_DATA ${WINDOWS_GAMES} server_x64.exe server_arm64.exe)

# The words after this script's name.
set(words "")
set(own FALSE)
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(at RANGE ${last})
  if(own)
    list(APPEND words "${CMAKE_ARGV${at}}")
  else()
    cmake_path(GET CMAKE_ARGV${at} FILENAME name)
    if(name STREQUAL "inspect-release.cmake")
      set(own TRUE)
    endif()
  endif()
endforeach()
list(POP_FRONT words check)
set(needed 1)
if("${check}" MATCHES "^(version|glibc)$")
  set(needed 2)
elseif("${check}" MATCHES "^(notes|faf-notes)$")
  set(needed 3)
elseif("${check}" STREQUAL "faf-draft")
  set(needed 0)
elseif(NOT "${check}" MATCHES "^(embedded-data|parity-gate|unproved|manifest)$")
  scfa_fault(program-end FOUND "There is no check '${check}'. This file's first lines list them."
    NEEDED "valid release inputs and a successful inspection" NEXT "Use the command forms in this file")
endif()
list(LENGTH words count)
if(count LESS needed)
  scfa_fault(program-end FOUND "'${check}' needs ${needed} words or more, and got ${count}. This file's first lines list them."
    NEEDED "valid release inputs and a successful inspection" NEXT "Use the command forms in this file")
endif()

scfa_small_tool(program scfa_release_check tools/release/check "${BUILD}")
set(wrong FALSE)

# Starts the program and notes what it refuses.
function(look)
  set(rest ${ARGN})
  scfa_take_part(part rest)
  if(rest)
    scfa_fault(program-end FOUND "the release inspection arguments exceed one invocation"
      NEEDED "a complete argument list for the release inspector" NEXT "Reduce input path lengths or pass fewer files")
  endif()
  scfa_ask(result WHY "inspect the release and report every refused package" ENDS 0 1 COMMAND "${program}" ${part})
  if(NOT result STREQUAL "")
    message("${result}")
  endif()
  if(NOT result_END EQUAL 0)
    set(wrong TRUE PARENT_SCOPE)
  endif()
endfunction()

function(refuse text)
  set(wrong TRUE PARENT_SCOPE)
  if("$ENV{GITHUB_ACTIONS}" STREQUAL "")
    message("FAILED ${text}")
  else()
    message("::error::${text}")
  endif()
endfunction()

# Unpacks <archive> into the empty folder <folder>: all of it, or the files named after them.
function(unpack archive folder)
  scfa_delete("${folder}" IN "${scratch}" WHY "each package is inspected in an empty folder")
  file(MAKE_DIRECTORY "${folder}")
  scfa_made("${folder}")
  set(remaining ${ARGN})
  if(NOT remaining)
    scfa_run(WHY "unpack the package for inspection" COMMAND "${CMAKE_COMMAND}" -E tar xf "${archive}"
      WORKING_DIRECTORY "${folder}")
  endif()
  while(remaining)
    scfa_take_part(part remaining)
    scfa_run(WHY "unpack the named files for inspection" COMMAND "${CMAKE_COMMAND}" -E tar xf "${archive}" -- ${part}
      WORKING_DIRECTORY "${folder}")
  endwhile()
endfunction()

# Sets <names> to what the package <file> holds, and <found> to the files among it with one of the names after them.
function(look_into names found file)
  scfa_ask(list WHY "read the names of the package contents" ENDS 0 COMMAND "${CMAKE_COMMAND}" -E tar tf "${file}")
  string(REPLACE "\n" ";" list "${list}")
  set(programs "")
  foreach(entry IN LISTS list)
    string(REGEX REPLACE "^.*/" "" name "${entry}") # "" for a folder
    if(name IN_LIST ARGN)
      list(APPEND programs "${entry}")
    endif()
  endforeach()
  set(${names} "${list}" PARENT_SCOPE)
  set(${found} "${programs}" PARENT_SCOPE)
endfunction()

set(PACKAGE "\\.(zip|apk|tar\\.gz)$")
set(scratch "${BUILD}/inspection")
if(check MATCHES "^(version|embedded-data|notes|faf-draft)$")
  scfa_delete("${scratch}" IN "${BUILD}" WHY "an inspection begins with its own package inputs")
  scfa_mark(failed "${scratch}")
  if(failed)
    scfa_fault(file-stays FOUND "cannot mark the release inspection folder: ${failed}"
      NEEDED "a scratch folder the inspector owns" NEXT "Check whether the build folder is writable")
  endif()
endif()
set(unpacked "${scratch}/unpacked")

if(check STREQUAL "version")
  list(POP_FRONT words tag)
  foreach(file IN LISTS words)
    cmake_path(ABSOLUTE_PATH file NORMALIZE)
    cmake_path(GET file FILENAME shown)
    if(NOT file MATCHES "${PACKAGE}")
      look(version "tag=${tag}" "name=${shown}: ${shown}" "program=${file}")
      continue()
    endif()
    look_into(names games "${file}" ${GAMES})
    set(count 0)
    if(games)
      unpack("${file}" "${unpacked}" ${games})
    endif()
    foreach(game IN LISTS games)
      file(READ "${unpacked}/${game}" first LIMIT 2 HEX)
      if(first STREQUAL "2321") # "#!": the Mac app starts with a script, ForgedAlliance
        continue()
      endif()
      math(EXPR count "${count} + 1")
      look(version "tag=${tag}" "name=${shown}: ${game}" "program=${unpacked}/${game}")
    endforeach()
    if(count EQUAL 0) # so that one with another name is not passed over
      list(JOIN GAMES ", " games)
      refuse("${shown} has no game program (${games})")
    endif()
  endforeach()

elseif(check STREQUAL "embedded-data")
  # Looks at the program <file>, which goes by the name <shown>.
  function(look_at_data file shown)
    scfa_ask(resource WHY "read the game data embedded in the program" ENDS 0 1
      COMMAND "${program}" resource "program=${file}" "name=${shown}" "out=${scratch}/scfa.tar.zst")
    if(NOT resource STREQUAL "")
      message("${resource}")
    endif()
    if(resource_END EQUAL 0)
      unpack("${scratch}/scfa.tar.zst" "${scratch}/archive")
      unpack("${scratch}/archive/scfa.nx2" "${scratch}/carried")
      look(data "carried=${scratch}/carried" "data=${ROOT}/data/scfa" "name=${shown}")
    else()
      set(wrong TRUE)
    endif()
    return(PROPAGATE wrong)
  endfunction()

  foreach(file IN LISTS words)
    cmake_path(ABSOLUTE_PATH file NORMALIZE)
    cmake_path(GET file FILENAME shown)
    if(NOT file MATCHES "${PACKAGE}")
      look_at_data("${file}" "${shown}")
      continue()
    endif()
    look_into(names programs "${file}" ${WITH_DATA})
    set(loose ${names})
    list(FILTER loose INCLUDE REGEX "^(\\./)?(scfa/|scfa-ui\\.nx2)")
    if(loose)
      list(TRANSFORM loose REPLACE "^(\\./)?(scfa/|scfa-ui\\.nx2).*" "\\2")
      list(REMOVE_DUPLICATES loose)
      list(JOIN loose ", " loose)
      refuse("${shown}: carries ${loose} next to the exe")
    endif()
    set(games ${programs})
    list(FILTER games EXCLUDE REGEX "server_(x64|arm64)\\.exe$")
    if(NOT games)
      list(JOIN WINDOWS_GAMES " or " games)
      refuse("${shown}: has no ${games}")
    endif()
    if(programs)
      unpack("${file}" "${unpacked}" ${programs})
    endif()
    foreach(one IN LISTS programs)
      look_at_data("${unpacked}/${one}" "${shown}: ${one}")
    endforeach()
  endforeach()

elseif(check STREQUAL "glibc")
  list(POP_FRONT words how)
  if(NOT how MATCHES "^(report|weaken)$")
    scfa_fault(program-end FOUND "glibc report or glibc weaken, not '${how}'"
      NEEDED "valid release inputs and a successful inspection" NEXT "Use the command forms in this file")
  endif()
  scfa_tool_of(newest LINUX oldest-glibc RELEASE)
  list(TRANSFORM words PREPEND "file=")
  while(words)
    scfa_take_part(part words)
    look(glibc "how=${how}" "newest=${newest}" ${part})
  endwhile()

elseif(check STREQUAL "parity-gate")
  scfa_ask(gate WHY "judge the release replay report" ENDS 0 1 3 COMMAND "${program}" parity-gate "report=${words}")
  if(NOT gate STREQUAL "")
    scfa_run(WHY "write the release replay decision to standard output" COMMAND "${CMAKE_COMMAND}" -E echo "${gate}")
  endif()
  if(gate_END EQUAL 3)
    cmake_language(EXIT 3)
  elseif(NOT gate_END EQUAL 0)
    set(wrong TRUE)
  endif()

elseif(check STREQUAL "unproved")
  list(TRANSFORM words PREPEND "file=")
  while(words)
    scfa_take_part(part words)
    look(unproved ${part})
  endwhile()

elseif(check STREQUAL "manifest")
  cmake_path(GET words PARENT_PATH folder)
  if(folder STREQUAL "")
    set(folder ".")
  endif()
  set(report "")
  if(EXISTS "${CMAKE_CURRENT_BINARY_DIR}/report/report.json") # the folder in which this was started
    set(report "report/report.json")
  endif()
  string(STRIP "$ENV{CHANNEL}" mark)
  string(TIMESTAMP now "%Y-%m-%dT%H:%M:%SZ" UTC)
  look(manifest "out=${words}" "sums=${folder}/SHA256SUMS.txt" "root=${ROOT}" "report=${report}" "written=${now}"
    "tag=$ENV{TAG}" "commit=$ENV{SHA}" "run=$ENV{PARITY_RUN}" "mark=${mark}")

elseif(check STREQUAL "notes")
  list(GET words 0 packages)
  list(GET words 1 out)
  list(GET words 2 players)
  set(report "")
  if(EXISTS "${CMAKE_CURRENT_BINARY_DIR}/report/report.json")
    set(report "report/report.json")
  endif()
  # A release says what changed since the release before it, a nightly since the nightly or release before it.
  set(since "$ENV{PREVIOUS}")
  if("$ENV{RELEASE}" STREQUAL "true" OR since STREQUAL "")
    releases_before(releases "$ENV{SHA}")
    if(releases)
      list(GET releases 0 since)
    endif()
  endif()
  read_log("${scratch}/log" "$ENV{PREVIOUS}" "$ENV{SHA}")
  read_log("${scratch}/changes" "${since}" "$ENV{SHA}")
  look(notes "packages=${packages}" "out=${out}" "players=${players}" "report=${report}" "root=${ROOT}" "since=${since}"
    "tag=$ENV{TAG}" "commit=$ENV{SHA}" "log=${scratch}/log" "changes=${scratch}/changes")

elseif(check STREQUAL "faf-draft")
  set(sha origin/master)
  set(tag "")
  set(previous "")
  set(out "")
  set(print FALSE)
  set(force FALSE)
  foreach(word IN LISTS words)
    if(word MATCHES "^(print|force)$")
      set(${word} TRUE)
    elseif(word MATCHES "^(sha|tag|previous|out)=(.+)$")
      set(${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
    else()
      scfa_fault(program-end FOUND "faf-draft has no word '${word}'. This file's first lines list them."
        NEEDED "valid release inputs and a successful inspection" NEXT "Use the command forms in this file")
    endif()
  endforeach()
  ask_git(commit rev-parse --verify "${sha}^{commit}")
  if(tag STREQUAL "") # releases and nightlies share the numbers of a month, as in the job `plan` of the workflow
    string(TIMESTAMP month "%Y.%m" UTC)
    ask_git(tags tag --list "${month}.*")
    set(newest 0)
    string(REPLACE "\n" ";" tags "${tags}")
    foreach(name IN LISTS tags)
      if(name MATCHES "^[0-9]+\\.[0-9]+\\.([0-9]+)(-nightly)?$" AND CMAKE_MATCH_1 GREATER newest)
        set(newest "${CMAKE_MATCH_1}")
      endif()
    endforeach()
    math(EXPR number "${newest} + 1001")
    string(REGEX REPLACE "^1(...)$" "\\1" number "${number}")
    set(tag "${month}.${number}")
  endif()
  if(previous STREQUAL "")
    releases_before(releases "${commit}")
    foreach(release IN LISTS releases)
      # One without a file of its own went to FAF with a draft that nobody cut down: GitHub has its notes then.
      scfa_ask(note WHY "see whether the release carries committed FAF notes" ENDS 0 128
        COMMAND git cat-file -e "${commit}:tools/release/faf/${release}.md" WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" ERROR_QUIET)
      if(note_END EQUAL 0)
        set(previous "${release}")
        break()
      endif()
      scfa_ask(files WHY "find the previous FAF notes asset" ENDS 0 1
        COMMAND gh release view "${release}" -R Draiget/scfa-re --json assets --jq ".assets[].name" ERROR_QUIET)
      if(files_END EQUAL 0 AND "\n${files}\n" MATCHES "\nfaf-notes[.]json\n")
        set(previous "${release}")
        break()
      endif()
    endforeach()
    if(previous STREQUAL "" AND releases)
      list(GET releases 0 previous)
    endif()
  endif()
  if(NOT print)
    if(out STREQUAL "")
      set(out "${ROOT}/tools/release/faf/${tag}.md")
    endif()
    cmake_path(ABSOLUTE_PATH out NORMALIZE)
    if(EXISTS "${out}" AND NOT force)
      scfa_fault(program-end FOUND "${out} exists: read it, or add the word force to draft it again"
        NEEDED "valid release inputs and a successful inspection" NEXT "Use the command forms in this file")
    endif()
    cmake_path(GET out PARENT_PATH folder)
    file(MAKE_DIRECTORY "${folder}")
  endif()
  read_log("${scratch}/log" "${previous}" "${commit}" --name-only)
  look(faf-draft "tag=${tag}" "previous=${previous}" "out=${out}" "log=${scratch}/log")

elseif(check STREQUAL "faf-notes")
  look(faf-notes ${words})
endif()

scfa_delete("${scratch}" IN "${BUILD}" WHY "the release check finished reading its scratch files")
if(wrong)
  scfa_fault(program-end FOUND "${check}: not right, see above"
    NEEDED "valid release inputs and a successful inspection" NEXT "Use the command forms in this file")
endif()
