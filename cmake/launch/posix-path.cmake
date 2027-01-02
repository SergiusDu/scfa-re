# `path` on macOS and Linux, whose files in systems/ include this: a small script in the folder for a person's own
# programs and, when PATH lacks that folder, a line in the start file of their shell.

include("${CMAKE_CURRENT_LIST_DIR}/../base/run/environment.cmake")

include("${CMAKE_CURRENT_LIST_DIR}/../base/command-name.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <out> to the folder for a person's own programs. SCFA_LINK_FOLDER when the system set it (Windows sets it
# after including this file), else that folder of this system.
# https://specifications.freedesktop.org/basedir-spec/latest/
function(scfa_link_folder out)
  if(DEFINED SCFA_LINK_FOLDER)
    set(${out} "${SCFA_LINK_FOLDER}" PARENT_SCOPE)
    return()
  endif()
  scfa_environment(env_home HOME)
  set(${out} "${env_home}/.local/bin" PARENT_SCOPE)
endfunction()

# Sets <out> to the end of the line in the start file, which is found again by it.
function(scfa_path_mark out)
  scfa_command_name(name)
  set(${out} "# added by ${name} path" PARENT_SCOPE)
endfunction()

# Sets <out> to that end, with the names that the command had before today's.
function(scfa_path_marks out)
  scfa_command_names(names)
  set(${out} "# added by ${names} path" PARENT_SCOPE)
endfunction()

# Without a home folder these would be files of the whole system.
scfa_environment(env_home HOME)
if(NOT IS_ABSOLUTE "${env_home}")
  set(SCFA_NO_PATH "HOME does not name your home folder, so nothing can be put there.")
endif()

# The script finds the checkout, so that nobody builds another one than they are in, and says so when it is gone: a link
# would leave that to the shell, which only names a file that it cannot find.
set(SCFA_PATH_SCRIPT [[
#!/bin/sh
# Made by `scfa path`; `scfa path --remove` deletes it. It works on the checkout around the current folder,
# and outside of every checkout on this one:
checkout=@checkout@
folder=$(pwd -P)
while [ -n "$folder" ] && ! { [ -f "$folder/scfa" ] && [ -f "$folder/cmake/launch/scfa.cmake" ]; }; do
  folder=${folder%/*}
done
# A program that somebody else put above this folder, as in /tmp, does not run in this person's name. git asks the same.
if [ -n "$folder" ]; then
  for each in "$folder" "$folder/scfa" "$folder/cmake" "$folder/cmake/launch" "$folder/cmake/launch/scfa.cmake"; do
    if [ ! -O "$each" ] && [ -z "$(find "$each" -prune -user root)" ]; then
      echo "scfa: $each belongs to $(ls -ld "$each" | awk '{ print $3 }')." >&2
      echo "When you trust that checkout, run its own: $folder/scfa" >&2
      exit 1
    fi
  done
fi
if [ -z "$folder" ]; then
  if [ ! -f "$checkout/scfa" ]; then
    echo "scfa: its checkout is gone: $checkout" >&2
    echo "Go into another checkout and run: ./scfa path" >&2
    exit 1
  fi
  echo "No checkout around the current folder: working in $checkout." >&2
  folder=$checkout
fi
SCFA_COMMAND=scfa exec sh "$folder/scfa" "$@"
]])

# Sets <out> to the program that `path` makes: the command in the folder for a person's own programs.
function(scfa_link out)
  scfa_link_folder(folder)
  scfa_command_name(name)
  set(${out} "${folder}/${name}" PARENT_SCOPE)
endfunction()

# Sets <out> to the checkout that `scfa` works on outside of others, "" when there is none or `path` did not make it.
function(scfa_linked_checkout out)
  scfa_link(SCFA_LINK)
  set(${out} "" PARENT_SCOPE)
  if(EXISTS "${SCFA_LINK}" AND NOT IS_DIRECTORY "${SCFA_LINK}")
    scfa_command_names(command)
    file(READ "${SCFA_LINK}" text)
    if(text MATCHES "^#!/bin/sh\n# Made by `${command} path`.*\ncheckout='([^\n]*)'\n")
      string(REPLACE "'\\''" "'" checkout "${CMAKE_MATCH_3}")
      set(${out} "${checkout}" PARENT_SCOPE)
    endif()
  endif()
endfunction()

# Deletes the programs that `path` made when the command had another name. Somebody else's stays.
function(scfa_remove_old_programs)
  scfa_link_folder(SCFA_LINK_FOLDER)
  scfa_command_old_programs(names)
  foreach(name IN LISTS names)
    foreach(file IN ITEMS "${SCFA_LINK_FOLDER}/${name}" "${SCFA_LINK_FOLDER}/${name}.cmd")
      scfa_why_it_stays(stays "${SCFA_LINK_FOLDER}" "${file}")
      if(EXISTS "${file}" AND NOT stays)
        scfa_print("> cmake -E rm -f ${file}")
        if(NOT SCFA_DRY_RUN)
          scfa_delete_made(kept "${SCFA_LINK_FOLDER}" "${file}")
        endif()
      endif()
    endforeach()
  endforeach()
endfunction()

# Sets <out> to the files that can add to PATH when a new terminal starts <shell>, "" for a shell not known here. The
# line belongs into the first one that exists; when none does, into a new one, the last. Where the shells look:
# https://zsh.sourceforge.io/Doc/Release/Files.html
# https://www.gnu.org/software/bash/manual/html_node/Bash-Startup-Files.html
# https://fishshell.com/docs/current/language.html#configuration-files
function(scfa_start_files shell out)
  scfa_environment(env_home HOME)
  set(home "${env_home}")
  set(files "")
  if(shell STREQUAL "zsh")
    # Every zsh reads one .zshenv: that of the folder ZDOTDIR when the system sets it. Where the one in the home folder
    # sets it, zsh has read that one, and reads no second.
    set(files "${home}/.zshenv")
    scfa_environment(env_zdotdir ZDOTDIR)
    if(NOT "${env_zdotdir}" STREQUAL "")
      set(text "")
      if(EXISTS "${files}")
        file(READ "${files}" text)
      endif()
      if(NOT text MATCHES "ZDOTDIR")
        scfa_environment(env_zdotdir ZDOTDIR)
        set(files "${env_zdotdir}/.zshenv")
      endif()
    endif()
  elseif(shell STREQUAL "bash" AND SCFA_LOGIN_SHELL)
    # A login shell reads only the first one that exists: a new .bash_profile would hide a .profile.
    set(files "${home}/.bash_profile" "${home}/.bash_login" "${home}/.profile")
  elseif(shell STREQUAL "bash")
    set(files "${home}/.bashrc")
  elseif(shell STREQUAL "fish")
    scfa_environment(env_xdg_config_home XDG_CONFIG_HOME)
    set(config "${env_xdg_config_home}")
    if(NOT IS_ABSOLUTE "${config}")
      set(config "${home}/.config")
    endif()
    set(files "${config}/fish/config.fish")
  endif()
  set(${out} "${files}" PARENT_SCOPE)
endfunction()

# Gives <file> this text and the rights ARGN, by default those it has. <old> is the SHA-256 of what is there and was
# read, "" when nothing is. The file is never half written: a start file has all that a person set up for their shell. A
# link, as dotfiles often are, stays one.
function(scfa_replace_file file old text)
  set(real "${file}")
  if(EXISTS "${file}")
    file(REAL_PATH "${file}" real)
  endif()
  cmake_path(GET real PARENT_PATH folder)
  file(MAKE_DIRECTORY "${folder}")
  string(RANDOM LENGTH 12 random)
  set(new "${real}.scfa-re-${random}") # a name that is nobody's
  scfa_made("${new}")
  if(NOT ARGN)
    execute_process(COMMAND cp -p "${real}" "${new}" RESULT_VARIABLE failed ERROR_VARIABLE said)
    if(failed)
      scfa_fault(file-stays FOUND "${real} was not changed: ${said}" NEEDED "the file ${real} changed as asked"
        NEXT "Look for room on the disk and for a program that has the file open")
    endif()
  endif()
  file(WRITE "${new}" "${text}")
  file(READ "${new}" now) # of a full disk file(WRITE) says nothing
  if(NOT now STREQUAL text)
    scfa_delete_made(kept "${folder}" "${new}")
    scfa_fault(file-stays FOUND "${real} was not changed: the disk is full"
      NEEDED "the file ${real} changed as asked"
      NEXT "Look for room on the disk and for a program that has the file open")
  endif()
  if(ARGN)
    file(CHMOD "${new}" PERMISSIONS ${ARGN})
  endif()
  scfa_replace(failed "${folder}" "${new}" "${real}" "${old}")
  if(failed)
    scfa_delete_made(kept "${folder}" "${new}")
    scfa_fault(file-stays FOUND "${real} was not changed: ${failed}" NEEDED "the file ${real} changed as asked"
      NEXT "Look for room on the disk and for a program that has the file open")
  endif()
endfunction()

# Adds the line to the start file of the user's shell. It puts the folder last, where it changes the meaning of no other
# command, and only when PATH lacks it, because a shell inside a shell reads the file again.
function(scfa_add_to_start_file)
  scfa_link_folder(SCFA_LINK_FOLDER)
  scfa_path_mark(SCFA_PATH_MARK)
  scfa_path_marks(SCFA_PATH_MARKS)
  scfa_environment(env_shell SHELL)
  set(shell "${env_shell}")
  cmake_path(GET shell FILENAME shell)
  if(shell STREQUAL "fish")
    set(line "fish_add_path --path --append \"$HOME/.local/bin\"")
  else()
    set(line "case \":$PATH:\" in *\":$HOME/.local/bin:\"*) ;; *) export PATH=\"$PATH:$HOME/.local/bin\" ;; esac")
  endif()
  string(APPEND line " ${SCFA_PATH_MARK}")

  set(file "")
  set(text "")
  scfa_start_files("${shell}" files)
  foreach(candidate IN LISTS files)
    set(file "${candidate}")
    if(EXISTS "${file}")
      file(READ "${file}" text)
      break()
    endif()
  endforeach()
  set(found -1)
  if(text MATCHES "${SCFA_PATH_MARKS}")
    set(found 0)
  endif()
  set(locked OFF)
  if(EXISTS "${file}")
    execute_process(COMMAND test -w "${file}" RESULT_VARIABLE locked)
  endif()

  if(NOT found EQUAL -1)
    scfa_show_answer("${file} already adds ${SCFA_LINK_FOLDER} to PATH: open a new terminal. When `scfa` is not found \
there either, a file that ${shell} reads later sets PATH anew.")
  elseif(NOT files)
    scfa_show_answer("PATH lacks ${SCFA_LINK_FOLDER}, and where \"${shell}\" reads its settings is not known here. \
Add the folder there; the line for sh:\n  ${line}")
  elseif(locked)
    scfa_show_answer("PATH lacks ${SCFA_LINK_FOLDER}, and ${file} cannot be written. Add this line where that file comes from:
  ${line}")
  elseif(SCFA_DRY_RUN)
    scfa_show_answer("It would add this line to ${file}:\n  ${line}")
  else()
    if(text MATCHES "[^\n]$")
      file(APPEND "${file}" "\n")
    endif()
    file(APPEND "${file}" "${line}\n")
    scfa_show_answer("Added this line to ${file}:\n  ${line}\nOpen a new terminal: `scfa` works there in every folder.")
  endif()
endfunction()

function(scfa_path_add)
  scfa_link_folder(SCFA_LINK_FOLDER)
  scfa_link(SCFA_LINK)
  scfa_linked_checkout(linked)
  if(NOT linked AND (EXISTS "${SCFA_LINK}" OR IS_SYMLINK "${SCFA_LINK}"))
    message("${SCFA_LINK} is there already, and `path` did not make it. Nothing was changed.")
    scfa_exit(1)
  endif()
  scfa_remove_old_programs()
  string(REPLACE "'" "'\\''" checkout "${SCFA_ROOT}")
  string(REPLACE "@checkout@" "'${checkout}'" script "${SCFA_PATH_SCRIPT}")
  set(there "")
  if(linked)
    file(READ "${SCFA_LINK}" there)
  endif()
  if(NOT there STREQUAL script) # of another checkout, or as an earlier version of these commands wrote it
    if(linked AND NOT linked STREQUAL SCFA_ROOT)
      scfa_show_answer("So far `scfa` worked on ${linked}.")
    endif()
    scfa_show_answer("${SCFA_LINK} works on ${SCFA_ROOT}")
    if(NOT SCFA_DRY_RUN)
      set(old "")
      if(linked)
        file(SHA256 "${SCFA_LINK}" old)
      endif()
      scfa_replace_file("${SCFA_LINK}" "${old}" "${script}" OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE)
    endif()
  endif()

  scfa_environment(env_path PATH)
  string(REPLACE "/:" ":" path ":${env_path}:")
  string(FIND "${path}" ":${SCFA_LINK_FOLDER}:" found)
  if(found EQUAL -1)
    scfa_add_to_start_file()
  else()
    scfa_show_answer("PATH has ${SCFA_LINK_FOLDER}: `scfa` works in every folder.")
  endif()
endfunction()

# Takes away the script and the line, whatever shell and checkout they were for. The start file stays, even an empty
# one: `path` cannot know whether it was there before.
function(scfa_path_remove)
  scfa_link_folder(SCFA_LINK_FOLDER)
  scfa_path_mark(SCFA_PATH_MARK)
  scfa_path_marks(SCFA_PATH_MARKS)
  scfa_link(SCFA_LINK)
  set(removed OFF)
  scfa_remove_old_programs()
  scfa_linked_checkout(linked)
  if(linked)
    set(removed ON)
    scfa_show_answer("> cmake -E rm -f ${SCFA_LINK}")
    if(NOT SCFA_DRY_RUN)
      scfa_delete_made(kept "${SCFA_LINK_FOLDER}" "${SCFA_LINK}")
      if(kept)
        message("${kept}")
        scfa_exit(1)
      endif()
    endif()
  endif()
  set(all "")
  foreach(shell zsh bash fish)
    scfa_start_files("${shell}" files)
    list(APPEND all ${files})
  endforeach()
  scfa_environment(env_home HOME)
  scfa_environment(env_zdotdir ZDOTDIR)
  list(APPEND all "${env_home}/.zshenv" "${env_zdotdir}/.zshenv") # ZDOTDIR can have been set since
  list(REMOVE_DUPLICATES all)
  foreach(file IN LISTS all)
    if(NOT EXISTS "${file}")
      continue()
    endif()
    file(SHA256 "${file}" old)
    file(READ "${file}" text)
    string(REGEX REPLACE "[^\n]*${SCFA_PATH_MARKS}(\n|$)" "" rest "${text}")
    if(rest STREQUAL text)
      continue()
    endif()
    set(removed ON)
    execute_process(COMMAND test -w "${file}" RESULT_VARIABLE locked)
    if(locked)
      message("${file} cannot be written. Take the line with \"${SCFA_PATH_MARK}\" out where that file comes from.")
      scfa_exit(1)
    elseif(SCFA_DRY_RUN)
      scfa_show_answer("It would take its line out of ${file}.")
    else()
      scfa_replace_file("${file}" "${old}" "${rest}")
      scfa_show_answer("Took its line out of ${file}.")
    endif()
  endforeach()
  if(NOT removed)
    scfa_show_answer("There is nothing of `path` to remove.")
  endif()
endfunction()
