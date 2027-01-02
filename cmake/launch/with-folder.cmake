include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The folder beside the checkout that `with <pull requests>` makes: whether it is ours, what works in it, what in it is not
# finished or not kept elsewhere, and its removal. It asks git; who calls it includes change.cmake as well.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/text/matched.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/crash-reports.cmake")

# Sets <out> to the folder beside the checkout that `with <pull requests>` makes.
function(scfa_with_folder out)
  set(${out} "${SCFA_ROOT}-with" PARENT_SCOPE)
endfunction()

# Runs git in that folder; else like scfa_ask_git.
function(scfa_ask_git_there status text)
  scfa_with_folder(SCFA_WITH_FOLDER)
  scfa_ask_git(_status _text -C "${SCFA_WITH_FOLDER}" ${ARGN})
  set(${status} "${_status}" PARENT_SCOPE)
  set(${text} "${_text}" PARENT_SCOPE)
endfunction()

# refs/worktree/scfa-unfinished of the checkout names the folder's commit while the folder is made or deleted. When that was ended in
# between, it is still there: what the folder lacks then is no change of a person.

# Sets the reference refs/worktree/<name> of the folder <where> to <commit>, or deletes it with "". Only a line that has
# the lock of tmp/with does this, so git's lock file for it is from one that was ended.
function(scfa_with_reference status text where name commit)
  set(change "refs/worktree/${name}" "${commit}")
  if(commit STREQUAL "")
    set(change -d "refs/worktree/${name}")
  endif()
  scfa_ask_git(result said -C "${where}" update-ref ${change})
  if(NOT result EQUAL 0)
    scfa_ask_git(result_of_lock lock -C "${where}" rev-parse --git-path "refs/worktree/${name}.lock")
    cmake_path(ABSOLUTE_PATH lock BASE_DIRECTORY "${where}")
    if(result_of_lock EQUAL 0 AND EXISTS "${lock}")
      cmake_path(GET lock PARENT_PATH folder)
      scfa_made("${lock}")
      scfa_delete_made(_ "${folder}" "${lock}")
      scfa_ask_git(result said -C "${where}" update-ref ${change})
    endif()
  endif()
  set(${status} "${result}" PARENT_SCOPE)
  set(${text} "${said}" PARENT_SCOPE)
endfunction()

# Sets <out> to that commit, "" when the folder is whole.
function(scfa_with_folder_unfinished out)
  scfa_ask_git(status commit rev-parse --verify --quiet refs/worktree/scfa-unfinished)
  if(NOT status EQUAL 0)
    set(commit "")
  endif()
  set(${out} "${commit}" PARENT_SCOPE)
endfunction()

# Sets <out> to ON for an unfinished folder, whose commit is <unfinished>, with nothing in it but git's own link to this
# repository, or not even that. git may not work in it.
function(_scfa_with_folder_is_empty out unfinished)
  scfa_with_folder(SCFA_WITH_FOLDER)
  set(${out} OFF PARENT_SCOPE)
  if(NOT unfinished OR NOT IS_DIRECTORY "${SCFA_WITH_FOLDER}" OR IS_SYMLINK "${SCFA_WITH_FOLDER}")
    return()
  endif()
  scfa_glob_pattern(pattern "${SCFA_WITH_FOLDER}")
  file(GLOB entries LIST_DIRECTORIES ON RELATIVE "${SCFA_WITH_FOLDER}" "${pattern}/*" "${pattern}/.*")
  list(FILTER entries EXCLUDE REGEX "^(\\./?|\\.\\./?)$")
  if(entries STREQUAL ".git" AND NOT IS_DIRECTORY "${SCFA_WITH_FOLDER}/.git")
    file(READ "${SCFA_WITH_FOLDER}/.git" link)
    if(link STREQUAL "") # git was ended before it wrote it
      set(${out} ON PARENT_SCOPE)
      return()
    endif()
    string(REGEX REPLACE "^gitdir: (.*)/worktrees/[^/]*$" "\\1" link "${link}")
    scfa_ask_git(status here rev-parse --git-common-dir)
    file(REAL_PATH "${here}" here BASE_DIRECTORY "${SCFA_ROOT}")
    file(REAL_PATH "${link}" link BASE_DIRECTORY "${SCFA_WITH_FOLDER}")
    if(CMAKE_HOST_WIN32)
      string(TOLOWER "${here}" here)
      string(TOLOWER "${link}" link)
    endif()
    scfa_ask_git_there(status head rev-parse HEAD) # a person can commit even there
    if(here STREQUAL link AND (NOT status EQUAL 0 OR head STREQUAL unfinished))
      set(entries "")
    endif()
  endif()
  if(entries STREQUAL "")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

# Asks git once for all that the functions below want to know of the folder, as each question starts a program. Sets in
# the caller <it>_OURS to ON when the folder is there and `with` made it for this checkout: a worktree of its repository
# that has the reference to the master. <it>_UNFINISHED is the commit of scfa_with_folder_unfinished, <it>_EMPTY says
# that nothing is in the folder, <it>_HEAD, <it>_MASTER, <it>_MADE and <it>_COMING are commits, "" for one that is not
# there, and <it>_INDEX and <it>_LOCKED two files of git. Whoever changes the folder or waits for a person looks again.
function(scfa_look_at_with_folder it)
  scfa_with_folder(SCFA_WITH_FOLDER)
  scfa_with_folder_unfinished(unfinished)
  _scfa_with_folder_is_empty(empty "${unfinished}")
  set(${it}_UNFINISHED "${unfinished}" PARENT_SCOPE)
  set(${it}_EMPTY ${empty} PARENT_SCOPE)
  set(${it}_OURS ${empty} PARENT_SCOPE)
  foreach(name HEAD MASTER MADE COMING INDEX LOCKED)
    set(${it}_${name} "" PARENT_SCOPE)
  endforeach()
  if(empty OR NOT EXISTS "${SCFA_WITH_FOLDER}/.git" OR IS_DIRECTORY "${SCFA_WITH_FOLDER}/.git" OR IS_SYMLINK "${SCFA_WITH_FOLDER}")
    return()
  endif()
  scfa_ask_git(status here rev-parse --path-format=absolute --git-common-dir)
  set(places --path-format=absolute --git-common-dir --git-path index --git-path locked)
  scfa_ask_git_there(status_there there rev-parse ${places} HEAD)
  if(NOT status_there EQUAL 0) # a branch without a commit
    scfa_ask_git_there(status_there there rev-parse ${places})
  endif()
  scfa_ask_git_there(status_refs refs for-each-ref "--format=%(refname) %(objectname)" refs/worktree)
  if(NOT status EQUAL 0 OR NOT status_there EQUAL 0 OR NOT status_refs EQUAL 0
      OR NOT there MATCHES "^([^\n]+)\n([^\n]+)\n([^\n]+)\n?([0-9a-f]*)$")
    return()
  endif()
  scfa_matched(there 1 INDEX 2 LOCKED 3 HEAD 4)
  foreach(name MASTER MADE COMING)
    string(TOLOWER "${name}" ref)
    string(REGEX MATCH "refs/worktree/scfa-${ref} ([0-9a-f]+)" _ "${refs}")
    scfa_matched(${name} 1)
  endforeach()
  foreach(name HEAD MASTER MADE COMING INDEX LOCKED)
    set(${it}_${name} "${${name}}" PARENT_SCOPE)
  endforeach()
  file(REAL_PATH "${here}" here)
  file(REAL_PATH "${there}" there)
  if(CMAKE_HOST_WIN32) # C: and c: are one disk
    string(TOLOWER "${here}" here)
    string(TOLOWER "${there}" there)
  endif()
  if(here STREQUAL there AND NOT MASTER STREQUAL "")
    set(${it}_OURS ON PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to who works in the folder, "" when nobody does: a line with `with`, a command that was typed there, or a
# program that runs from it.
function(scfa_with_folder_user out)
  scfa_with_folder(SCFA_WITH_FOLDER)
  scfa_lock_file(lease tmp/with)
  scfa_glob_pattern(here "${lease}")
  scfa_glob_pattern(there "${SCFA_WITH_FOLDER}")
  file(GLOB locks "${here}-*" "${there}/tmp/locks/*")
  list(FILTER locks EXCLUDE REGEX "\\.holder$")
  set(who "")
  foreach(lock IN LISTS locks)
    if(NOT who)
      scfa_lock_holder(who "${lock}")
    endif()
  endforeach()
  if(NOT who)
    scfa_program_in("${SCFA_WITH_FOLDER}" who)
  endif()
  set(${out} "${who}" PARENT_SCOPE)
endfunction()

# For an unfinished folder: sets <changes> to the files that a person changed in it, against the list of files that
# GIT_INDEX_FILE names. One that is missing is none of them, nor one that git was ended in while it wrote it (<half_made>).
function(_scfa_changes_of_unfinished status changes half_made)
  scfa_with_folder(SCFA_WITH_FOLDER)
  scfa_ask_git_there(_ text update-index -q --refresh) # fails when a file differs
  scfa_ask_git_there(result text -c core.quotePath=off diff-files --name-only --diff-filter=d --ignore-submodules=all)
  scfa_git_names(names "${text}")
  set(theirs "")
  foreach(name IN LISTS names)
    scfa_unpack(file "${name}")
    set(is_theirs ON)
    if(half_made)
      # git's own is the beginning of what the file has to be, with the line ends that git writes here. Read as bytes, in
      # hexadecimal digits.
      scfa_environment(env_git_index_file GIT_INDEX_FILE)
      set(whole "${env_git_index_file}-file")
      scfa_made("${whole}")
      execute_process(COMMAND git cat-file --filters "HEAD:${file}" WORKING_DIRECTORY "${SCFA_WITH_FOLDER}"
        OUTPUT_FILE "${whole}" RESULT_VARIABLE unknown ERROR_QUIET) # git does not have each file in HEAD
      file(READ "${SCFA_WITH_FOLDER}/${file}" now HEX)
      file(READ "${whole}" whole_bytes HEX)
      string(FIND "${whole_bytes}" "${now}" at)
      if((unknown EQUAL 0 AND at EQUAL 0) OR now STREQUAL "")
        set(is_theirs OFF)
      endif()
      cmake_path(GET whole PARENT_PATH folder)
      scfa_delete_made(_ "${folder}" "${whole}")
    endif()
    if(is_theirs)
      list(APPEND theirs "${name}")
    endif()
  endforeach()
  set(${status} "${result}" PARENT_SCOPE)
  set(${changes} "${theirs}" PARENT_SCOPE)
endfunction()

# scfa_with_folder_work; <half_made> is set for a folder that is unfinished.
function(_scfa_with_folder_work out it master)
  scfa_with_folder(SCFA_WITH_FOLDER)
  set(${out} "" PARENT_SCOPE)
  if("NEW_FILES" IN_LIST ARGN)
    scfa_ask_git_there(status new -c core.quotePath=off ls-files --others --exclude-standard --exclude=.DS_Store
      "--exclude=/scfa_crash_[0-9]*.*" --exclude=/scfa_crash_latest.txt
      "--exclude=/scfa_freeze_[0-9]*.*") # scfa_keep_crash_reports takes these along
    if(status EQUAL 0 AND new STREQUAL "") # one that .gitignore names can be a person's too, such as CMakeUserPresets.json
      scfa_ask_git_there(status new -c core.quotePath=off ls-files --others --ignored --exclude-standard --directory)
      # What builds and commands make. Not as patterns of git, which names a folder in spite of them.
      scfa_pack(new "${new}")
      string(REPLACE "\n" ";" new "${new}")
      list(FILTER new EXCLUDE REGEX "^((build|tmp|dependencies)/|scfa_crash_([0-9]|latest\\.txt$)|scfa_freeze_[0-9])|(^|/)(__pycache__/|\\.DS_Store)$")
      list(JOIN new "\n" new)
      scfa_unpack(new "${new}")
    endif()
    if(NOT status EQUAL 0 OR NOT new STREQUAL "")
      string(REGEX REPLACE "\n.*" "" new "${new}")
      set(${out} "there is a file in ${SCFA_WITH_FOLDER} that is no part of a pull request: ${new}" PARENT_SCOPE)
      return()
    endif()
  endif()
  # HEAD of the same moment or a later one, never what <it> has: a person can commit meanwhile, and then no change is
  # left.
  if(DEFINED half_made)
    _scfa_changes_of_unfinished(status changes ${half_made})
    scfa_ask_git_there(_ head rev-parse HEAD)
  else()
    scfa_ask_git_there(status text status --porcelain=v2 --branch --untracked-files=no --ignore-submodules=all)
    string(REGEX MATCH "# branch\\.oid ([0-9a-f]+)" _ "${text}")
    scfa_matched(head 1)
    string(REGEX REPLACE "(^|\n)#[^\n]*" "" changes "${text}")
    if(status EQUAL 0 AND changes STREQUAL "") # files that git was told to take for unchanged: git update-index
      scfa_ask_git_there(status files ls-files -v)
      string(REGEX MATCH "(^|\n)[a-z] [^\n]*" changes "${files}")
      if(changes STREQUAL "" AND files MATCHES "(^|\n)S [^\n]*")
        set(changes "${CMAKE_MATCH_0}")
        scfa_ask_git_there(_ sparse config --type=bool core.sparseCheckout)
        if(sparse STREQUAL "true") # there S is a file that the person does not want on the disk
          set(changes "")
        endif()
      endif()
    endif()
  endif()
  if(NOT status EQUAL 0 OR NOT changes STREQUAL "")
    set(${out} "there are changes in ${SCFA_WITH_FOLDER} that are not committed" PARENT_SCOPE)
    return()
  endif()
  # Not by the author: `git commit --amend` keeps it.
  if(head STREQUAL "" OR (NOT head STREQUAL "${${it}_MADE}" AND NOT head STREQUAL "${${it}_COMING}"))
    scfa_ask_git_there(outside text merge-base --is-ancestor HEAD "${master}")
    if(NOT outside EQUAL 0)
      set(${out} "there are commits in ${SCFA_WITH_FOLDER} that no pull request has" PARENT_SCOPE)
    endif()
  endif()
endfunction()

# Sets <out> to what of a person is in the folder, "" when nothing is: a change that is not committed, or a commit.
# <it> is what scfa_look_at_with_folder set, <master> a commit of upstream's master. With NEW_FILES also a file that git
# does not know: it stays when the folder moves, and goes when the folder does.
function(scfa_with_folder_work out it master)
  scfa_with_folder(SCFA_WITH_FOLDER)
  if("${${it}_UNFINISHED}" STREQUAL "" OR NOT "${${it}_UNFINISHED}" STREQUAL "${${it}_HEAD}")
    _scfa_with_folder_work(work ${it} "${master}" ${ARGN})
  else() # git's own list of the files may be missing or locked
    set(index "${${it}_INDEX}")
    set(half_made ON) # git writes that list last
    set(staged "")
    if(EXISTS "${index}")
      set(half_made OFF)
      scfa_ask_git_there(status staged diff-index --cached --name-only --ignore-submodules=all HEAD)
    endif()
    string(RANDOM LENGTH 6 letters)
    string(APPEND index "-of-scfa-${letters}")
    scfa_made("${index}")
    set(ENV{GIT_INDEX_FILE} "${index}")
    scfa_ask_git_there(status text read-tree HEAD)
    _scfa_with_folder_work(work ${it} "${master}" NEW_FILES)
    if(NOT staged STREQUAL "")
      set(work "there are changes in ${SCFA_WITH_FOLDER} that are not committed")
    endif()
    unset(ENV{GIT_INDEX_FILE})
    cmake_path(GET index PARENT_PATH folder)
    scfa_delete_made(_ "${folder}" "${index}")
  endif()
  set(${out} "${work}" PARENT_SCOPE)
endfunction()

# Sets <out> to why the folder may not be deleted, "" when it may.
function(scfa_why_with_folder_stays out)
  set(${out} "" PARENT_SCOPE)
  scfa_with_folder_user(why)
  if(why)
    string(PREPEND why "in use by ")
  else()
    scfa_look_at_with_folder(now)
    if(NOT now_OURS)
      set(why "git does not say any more that it is the folder of `with`")
    elseif(EXISTS "${now_LOCKED}")
      set(why "you locked it: git worktree unlock")
    elseif(NOT now_EMPTY)
      scfa_with_folder_work(why now refs/worktree/scfa-master NEW_FILES)
    endif()
  endif()
  set(${out} "${why}" PARENT_SCOPE)
endfunction()

# Ends the deletion of a folder that is gone: git forgets it, and that it was unfinished. <noted> is where git keeps what it
# knows of it, "" when nobody can say.
function(_scfa_forget_with_folder kept noted)
  scfa_with_folder(SCFA_WITH_FOLDER)
  # Twice, as git locks a folder while it makes it; a person's lock was asked for.
  scfa_ask_git(status text worktree remove --force --force "${SCFA_WITH_FOLDER}")
  if(status EQUAL 0 OR NOT EXISTS "${noted}") # git may never have known this one
    scfa_with_reference(status text "${SCFA_ROOT}" scfa-unfinished "")
  endif()
  if(status EQUAL 0)
    set(text "")
  endif()
  set(${kept} "${text}" PARENT_SCOPE)
endfunction()

# Deletes the folder, after scfa_why_with_folder_stays said "", and what git knows about it. Sets <kept> to why something
# is left, or to "". Ended in between, the next line with `with` or the next `clean` goes on with it.
function(scfa_remove_with_folder kept)
  scfa_with_folder(SCFA_WITH_FOLDER)
  set(${kept} "" PARENT_SCOPE)
  scfa_with_folder_unfinished(unfinished)
  if(NOT unfinished)
    scfa_ask_git_there(status head rev-parse HEAD)
    if(status EQUAL 0)
      scfa_with_reference(status head "${SCFA_ROOT}" scfa-unfinished "${head}")
    endif()
    if(NOT status EQUAL 0)
      set(${kept} "${head}" PARENT_SCOPE)
      return()
    endif()
  endif()
  set(noted "")
  if(EXISTS "${SCFA_WITH_FOLDER}/.git")
    file(READ "${SCFA_WITH_FOLDER}/.git" noted)
    string(REGEX REPLACE "^gitdir: |\n$" "" noted "${noted}")
  endif()
  cmake_path(GET SCFA_WITH_FOLDER PARENT_PATH parent)
  scfa_made("${SCFA_WITH_FOLDER}") # <it>_OURS of scfa_look_at_with_folder was the proof
  scfa_glob_pattern(pattern "${SCFA_WITH_FOLDER}")
  file(GLOB paths LIST_DIRECTORIES ON "${pattern}/*" "${pattern}/.*")
  list(FILTER paths EXCLUDE REGEX "/\\.(\\.|git)?$") # .git goes last: without it nobody could tell whose folder it is
  scfa_delete_made(left "${SCFA_WITH_FOLDER}" ${paths})
  if(left STREQUAL "")
    scfa_delete_made(left "${parent}" "${SCFA_WITH_FOLDER}")
  endif()
  if(left STREQUAL "")
    _scfa_forget_with_folder(left "${noted}")
  endif()
  set(${kept} "${left}" PARENT_SCOPE)
endfunction()
