include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a side of `scfa benchmark` is built from: a folder that nobody edits. This checkout itself is never built, as somebody can
# save a file in it between the two builds, and one side would have it and the other one not. Two states of the game are laid into
# one folder after each other: the compiler puts the path of a source into its object and numbers functions by it.
#
# GUARDED(speed): that both sides come from one commit of this checkout, made once, and that their folders still are what they were
#   when both builds have ended.
#   Why: an edit in between is a difference that nobody asked for, and the sheet of a side that is built already does not have it.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/benchmark-options.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/delete.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

# Sets <out> to a commit of <checkout> as it is now: what is committed, what is changed, and each new file that git does not
# ignore, which `git stash create` leaves out. No branch, index or file of the checkout is touched. --dry-run writes nothing: it has the
# last commit, and lays no folder.
function(scfa_freeze_checkout out checkout)
  set(dirty "")
  set(commit "")
  if(ARGC EQUAL 4)
    set(commit "${ARGV2}")
    set(dirty "${ARGV3}")
  elseif(NOT SCFA_DRY_RUN)
    scfa_ask(dirty WHY "whether the checkout already has an exact revision" ENDS 0
      COMMAND git --no-optional-locks status --porcelain --untracked-files=all WORKING_DIRECTORY "${checkout}")
  endif()
  if(dirty STREQUAL "")
    if(commit STREQUAL "")
      scfa_ask(commit WHY "the checkout's existing revision" ENDS 0 COMMAND git rev-parse HEAD WORKING_DIRECTORY "${checkout}")
    endif()
    set(${out} "${commit}" PARENT_SCOPE)
    return()
  endif()
  scfa_ask(index WHY "where git keeps the list of files" ENDS 0 COMMAND git rev-parse --path-format=absolute --git-path index
    WORKING_DIRECTORY "${checkout}")
  string(RANDOM LENGTH 6 letters)
  set(copy "${index}-of-benchmark-${letters}")
  scfa_made("${copy}")
  file(COPY_FILE "${index}" "${copy}") # with it git knows which files it has read already
  set(own_index "${CMAKE_COMMAND}" -E env "GIT_INDEX_FILE=${copy}" git)
  scfa_run(WHY "the files as they are now" COMMAND ${own_index} add --all WORKING_DIRECTORY "${checkout}")
  scfa_ask(tree WHY "all of them under one name" ENDS 0 COMMAND ${own_index} write-tree WORKING_DIRECTORY "${checkout}")
  cmake_path(GET copy PARENT_PATH folder)
  scfa_delete_made(_ "${folder}" "${copy}")
  if(commit STREQUAL "")
    set(commit HEAD)
  endif()
  scfa_ask(commit WHY "a commit of them, on no branch" ENDS 0
    COMMAND git -c user.name=scfa-re -c user.email=scfa-re@localhost -c commit.gpgSign=false commit-tree "${tree}" -p "${commit}" -m "scfa benchmark"
    WORKING_DIRECTORY "${checkout}")
  set(${out} "${commit}" PARENT_SCOPE)
endfunction()

# Sets <out> to what of <folder> is no more that of <tree>: a line for each file, "" for none. It asks the files, not what git was
# told of them: a change that somebody has added or committed there is one all the same. With "" for <tree>, that of git's own list.
function(scfa_changed_since_frozen out folder tree)
  scfa_ask(changed WHY "which files somebody changed" ENDS 0 COMMAND git diff --name-only ${tree} WORKING_DIRECTORY "${folder}")
  # What git ignores is made by the build itself: the unpacked libraries, what Python keeps. If such a file has a hand in a result, the
  # sheet has it, or the result differs with nothing to explain it: tools/benchmark-report/ResultClosure.h.
  scfa_ask(new WHY "which files somebody added" ENDS 0 COMMAND git ls-files --others --exclude-standard WORKING_DIRECTORY "${folder}")
  string(STRIP "${changed}\n${new}" said)
  set(${out} "${said}" PARENT_SCOPE)
endfunction()

# Makes <folder>, below SCFA_ROOT, a checkout of <frozen>. With <commit>, not empty, its game is the one of that commit: its src with the
# lists of sources, *sources.cmake. What else of the build lies in src, the libraries and the tools stay those of <frozen>. Sets <tree>
# to what then lies there.
function(scfa_make_frozen_checkout tree folder frozen commit)
  if(SCFA_DRY_RUN) # a comparison that runs beside it has its sources in this very folder
    set(${tree} "${frozen}" PARENT_SCOPE)
    return()
  endif()
  if(EXISTS "${folder}/.git")
    scfa_changed_since_frozen(left "${folder}" "")
    if(NOT left STREQUAL "")
      scfa_delete_made(kept "${SCFA_ROOT}" "${folder}")
      if(kept)
        scfa_fault(benchmark-builds FOUND "${folder} has files that are not of the benchmark, and stays: ${kept}"
          NEEDED "a folder that has only what git laid there" NEXT "Close what uses it, then start again")
      endif()
    endif()
  endif()
  if(NOT EXISTS "${folder}/.git")
    scfa_run(WHY "a folder of its own that nobody edits"
      COMMAND git worktree add --quiet --force --detach "${folder}" "${frozen}" WORKING_DIRECTORY "${SCFA_ROOT}")
  endif()
  scfa_run(WHY "this checkout as it was at the start" COMMAND git checkout --quiet --force --detach "${frozen}"
    WORKING_DIRECTORY "${folder}")
  if(NOT commit STREQUAL "")
    _scfa_lay_game("${folder}" "${frozen}" "${commit}")
  endif()
  scfa_ask(laid WHY "all that lies there under one name" ENDS 0 COMMAND git write-tree WORKING_DIRECTORY "${folder}")
  set(${tree} "${laid}" PARENT_SCOPE)
endfunction()

# Puts the game of <commit> into <folder>, which has <frozen>.
function(_scfa_lay_game folder frozen commit)
  scfa_ask(of_build WHY "what of the build lies beside the game" ENDS 0
    COMMAND git ls-files -- "src/*CMakeLists.txt" "src/*.cmake" ":(exclude)src/*sources.cmake" WORKING_DIRECTORY "${folder}")
  string(REPLACE "\n" ";" of_build "${of_build}")
  # --no-overlay: a file that the other commit does not have goes.
  scfa_run(WHY "the game of the other commit comes" COMMAND git checkout --quiet --no-overlay "${commit}" -- src
    WORKING_DIRECTORY "${folder}")
  scfa_run(WHY "the build of this checkout stays" COMMAND git checkout --quiet "${frozen}" -- ${of_build}
    WORKING_DIRECTORY "${folder}")
endfunction()

# Stops when a file in <folder> is no more that of <tree>, which lay there when the builds began.
function(scfa_check_still_frozen folder tree)
  if(SCFA_DRY_RUN)
    return()
  endif()
  scfa_changed_since_frozen(said "${folder}" "${tree}")
  if(NOT said STREQUAL "")
    scfa_fault(benchmark-builds FOUND "while both sides were built, somebody changed in ${folder}:\n${said}"
      NEEDED "sources that stay as they are until both builds have ended" NEXT "Leave that folder alone, then start again")
  endif()
endfunction()

# Stops when <candidate> changes the build since the last commit that it shares with <baseline>, or takes such a change of it back: only the game of a commit is laid into
# a frozen folder, so such a change would be left out without a word. The files are those that the configure of one of <folders>, from
# <checkout>, has read, as <ninja> has them: a file that one state alone has is read by its own configure only. What a step of the build alone reads, a page that a header is made from, is not known here:
# scfa_name_what_is_left_out tells it.
function(scfa_refuse_change_of_build baseline candidate ninja folders checkout)
  scfa_ask(shared WHY "the last commit that both states share" ENDS 0 1 COMMAND git merge-base "${baseline}" "${candidate}"
    WORKING_DIRECTORY "${checkout}")
  if(shared STREQUAL "") # two histories: all that differs is the change
    set(shared "${baseline}")
  endif()
  if(shared STREQUAL candidate)
    set(shared "${baseline}")
  endif()
  scfa_ask(changed WHY "what the candidate changes" ENDS 0
    COMMAND git -c core.quotePath=false diff --name-only --no-renames "${shared}" "${candidate}" WORKING_DIRECTORY "${checkout}")
  set(read "")
  foreach(folder IN LISTS folders)
    scfa_ask(of_folder WHY "which files the configure has read" ENDS 0 COMMAND "${ninja}" -C "${folder}" -t query build.ninja)
    string(APPEND read "${of_folder}\n")
  endforeach()
  string(REPLACE "\\" "/" read "${read}")
  string(REPLACE "\n" ";" changed "${changed}")
  set(of_build "")
  foreach(file IN LISTS changed)
    string(FIND "${read}\n" "${checkout}/${file}\n" at)
    if(file STREQUAL "CMakePresets.json" OR (NOT at EQUAL -1 AND NOT file MATCHES "^src/.*sources[.]cmake$")) # Ninja has no presets
      list(APPEND of_build "${file}")
    endif()
  endforeach()
  if(of_build)
    list(JOIN of_build "\n  " of_build)
    scfa_fault(benchmark-builds FOUND "the candidate changes these files of the build, not only the game\n  ${of_build}"
      NEEDED "a change of the game alone, as both sides are made by the build of this checkout"
      NEXT "Compare the change of src by itself, or an option of the build with --option")
  endif()
endfunction()

# Sets <out> to a line of the question, left|<name>, for each file in which the states <baseline> and <candidate> differ, and the trees that
# are built for them, <tree_baseline> and <tree_candidate>, do not: neither side is built with its own one.
function(scfa_name_what_is_left_out out baseline candidate tree_baseline tree_candidate checkout)
  foreach(pair IN ITEMS "left_out;${baseline};${candidate}" "laid;${tree_baseline};${tree_candidate}")
    list(GET pair 0 name)
    list(GET pair 1 one)
    list(GET pair 2 other)
    scfa_ask(${name} WHY "in what two states differ" ENDS 0
      COMMAND git -c core.quotePath=false diff --name-only --no-renames "${one}" "${other}" WORKING_DIRECTORY "${checkout}")
    string(REPLACE "\n" ";" ${name} "${${name}}")
  endforeach()
  list(REMOVE_ITEM left_out "" ${laid})
  list(TRANSFORM left_out PREPEND "left|")
  set(${out} "${left_out}" PARENT_SCOPE)
endfunction()
