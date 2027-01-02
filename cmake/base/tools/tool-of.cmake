include("${CMAKE_CURRENT_LIST_DIR}/../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# Gives the versions of cmake/settings/tools.cmake to a shell and to the steps of a workflow.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#one-source
#
#   cmake "-DTOOL=LINUX llvm RELEASE" -P cmake/base/tools/tool-of.cmake             prints one value
#   cmake -DOUTPUTS=<file> [-DCOMMIT=<commit> [-DCHECKOUT=<folder>]] -P cmake/base/tools/tool-of.cmake    for .github/actions/tools: writes
#                                                                          every RELEASE as <system>-<name>=<value>
#   cmake "-DPACKAGES=ninja numpy" -DREQUIREMENTS=<file> -P cmake/base/tools/tool-of.cmake    for pip, with this
#                                                                          system's digests
include("${CMAKE_CURRENT_LIST_DIR}/../git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/python-packages.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../xcode.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

# Whether <value> can go into an address, a cache's name and a container's: a version, or an image with its digest.
function(_scfa_is_plain out value)
  string(REGEX MATCH "^([A-Za-z0-9.-]+|(ubuntu|redis):[0-9.]+@sha256:[0-9a-f]+)$" plain "${value}")
  if(plain STREQUAL "")
    set(${out} FALSE PARENT_SCOPE)
  else()
    set(${out} TRUE PARENT_SCOPE)
  endif()
endfunction()

# Plants what the author of a commit could write in place of a version. Runs before each reading for a workflow.
function(_scfa_prove_plain)
  foreach(bad IN ITEMS "1.2/../../x" "1.2 -x" "$(id)" "`id`" "1.2\nllvm=9" "ubuntu:22.04" "redis:7" "somebody/image@sha256:0a" "1.2'" "%0A" "")
    _scfa_is_plain(plain "${bad}")
    if(plain)
      scfa_fault(guide-tool-version FOUND "cmake/base/tools/tool-of.cmake takes `${bad}` for a version"
        NEEDED "a version that no shell word hides in" NEXT "Refuse it in _scfa_is_plain, as this planted fault proves")
    endif()
  endforeach()
endfunction()

# Sets <out> to this file's rows in <commit> of the repository in <checkout>, "" when it has no such file yet. Anything else that gives no text stops: the
# versions of another commit would be taken for its own.
function(_scfa_rows_of_commit out git commit checkout)
  set(file cmake/settings/tools.cmake)
  scfa_run(WHY "looks for the file of the versions in the commit" COMMAND "${git}" ls-tree --full-tree --name-only
    "${commit}" -- "${file}" WORKING_DIRECTORY "${checkout}" OUTPUT_VARIABLE there)
  set(text "")
  if(there)
    scfa_run(WHY "reads the versions of the commit" COMMAND "${git}" show "${commit}:${file}"
      WORKING_DIRECTORY "${checkout}" OUTPUT_VARIABLE text)
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# For a workflow: every RELEASE as an output, of <commit> when one is given. One from before the file gets this one's.
function(_scfa_tools_for_workflow file commit checkout)
  _scfa_prove_plain()
  file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/tools.cmake" text)
  if(commit)
    find_program(git git REQUIRED)
    file(TO_CMAKE_PATH "${checkout}" checkout)
    if(NOT commit MATCHES "^[0-9a-f]+$")
      message(FATAL_ERROR "Not a commit: ${commit}")
    endif()
    scfa_ask(there WHY "whether the checkout has the commit" ENDS 0 1 128
      COMMAND "${git}" cat-file -e "${commit}^{commit}" WORKING_DIRECTORY "${checkout}" ERROR_QUIET)
    if(NOT there_END EQUAL 0)
      scfa_run(WHY "fetches the commit whose tools are asked" COMMAND "${git}" fetch --quiet --depth=1 origin "${commit}"
        WORKING_DIRECTORY "${checkout}")
    endif()
    _scfa_rows_of_commit(theirs "${git}" "${commit}" "${checkout}")
    if(theirs)
      set(text "${theirs}")
    endif()
  endif()
  _scfa_workflow_outputs(outputs "${text}")
  file(TO_CMAKE_PATH "${file}" file)
  set(_before "")
  if(EXISTS "${file}")
    file(READ "${file}" _before)
  endif()
  scfa_write("${file}" CONTENT "${_before}${outputs}" WHY "the outputs of this command stand in the file that was named")
  message("${outputs}")
  if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin" AND DEFINED ENV{GITHUB_ACTIONS})
    scfa_tool_of(sdk MACOS sdk RELEASE) # of this commit: an older one has no such row
    _scfa_switch_xcode("${sdk}")
  endif()
endfunction()

# Sets <out> to the lines of outputs for <text>, the file of any commit: an open pull request can be of a time with other
# words in its rows, and each workflow of master reads it.
function(_scfa_workflow_outputs out text)
  scfa_read_tools("${text}" names tool OF_ANOTHER_COMMIT)
  set(outputs "")
  list(FILTER names EXCLUDE REGEX "^(LIBRARY|IMAGE) ") # no workflow takes one of these
  foreach(name IN LISTS names)
    string(REPLACE " " "_" place "${name}")
    set(value "${tool_${place}_RELEASE}")
    # They go into addresses, names of caches and of containers.
    _scfa_is_plain(plain "${value}")
    if(NOT plain)
      message(FATAL_ERROR "cmake/settings/tools.cmake, ${name}: `${value}` is neither a plain version nor an image "
        "with its digest")
    endif()
    string(REGEX REPLACE "^ALL " "" name "${name}")
    string(REPLACE " " "-" name "${name}")
    string(TOLOWER "${name}" name)
    string(APPEND outputs "${name}=${value}\n")
  endforeach()
  if(NOT "${tool_WINDOWS_llvm_SHA256}" MATCHES "zst-windows-x64 ([0-9a-f]+)")
    string(REGEX MATCH "windows-x64 ([0-9a-f]+)" _ "${tool_WINDOWS_llvm_SHA256}") # a row from before the second archive
  endif()
  set(windows_llvm "${CMAKE_MATCH_1}")
  string(REGEX MATCH "linux-x64 ([0-9a-f]+)" _ "${tool_ANDROID_ndk_SHA256}")
  set(android_ndk "${CMAKE_MATCH_1}")
  foreach(digest IN ITEMS windows_llvm android_ndk)
    string(LENGTH "${${digest}}" length)
    if(NOT length EQUAL 64) # empty, it would go into the steps as if there were nothing to compare
      message(FATAL_ERROR "cmake/settings/tools.cmake of this commit has no digest for ${digest}")
    endif()
    string(REPLACE "_" "-" name "${digest}")
    string(APPEND outputs "${name}-sha256=${${digest}}\n")
  endforeach()
  set(${out} "${outputs}" PARENT_SCOPE)
endfunction()

# The image of a Mac has several, and the active one changes with the image: the steps after this one get that with the SDK
# of RELEASE, which a release is built with too, else the newest with a newer one.
function(_scfa_switch_xcode version)
  scfa_find_xcode(folder others "${version}" RELEASED)
  if(NOT folder)
    scfa_find_xcode(folder others "${version}")
  endif()
  if(NOT folder)
    scfa_fault(compiler-not-pinned FOUND "No Xcode here has the macOS SDK ${version}: ${others}"
      NEEDED "an Xcode with the macOS SDK ${version}" NEXT "Install such an Xcode on this Mac")
  endif()
  scfa_run(WHY "gives the next steps of the job this Xcode" COMMAND sudo xcode-select --switch "${folder}")
endfunction()

if(NOT CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE) # tests/launch/tool-updates.cmake calls the functions above
  return()
endif()

if(OUTPUTS)
  foreach(word IN ITEMS COMMIT CHECKOUT)
    if(NOT DEFINED ${word})
      set(${word} "")
    endif()
  endforeach()
  _scfa_tools_for_workflow("${OUTPUTS}" "${COMMIT}" "${CHECKOUT}")
elseif(REQUIREMENTS)
  scfa_tools_for_pip("${REQUIREMENTS}" "${PACKAGES}")
elseif(TOOL)
  separate_arguments(TOOL)
  scfa_tool_of(value ${TOOL})
  scfa_run(WHY "prints the version for a shell" COMMAND "${CMAKE_COMMAND}" -E echo "${value}")
else()
  scfa_fault(guide-command FOUND "Usage: cmake \"-DTOOL=LINUX llvm RELEASE\" -P cmake/base/tools/tool-of.cmake"
    NEEDED "-DTOOL=..., -DOUTPUTS=... or -DREQUIREMENTS=..., as the head of this file says"
    NEXT "Call it in one of those three forms")
endif()
