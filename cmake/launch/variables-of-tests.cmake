include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The variables that a test gets, and no other: passed-tests.cmake has to know all that can change what a test does.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/environment.cmake")

# Takes the variables away that no test gets, until scfa_give_variables_back. Sets <out> to the text of those that stay, with the
# digest of each file that one of ours names, and <unknown> to ON when one names a folder, whose content nobody knows here, or
# tells GoogleTest to run something else.
function(scfa_keep_variables_of_tests out unknown)
  # The variables that a test gets. It does not see another one, so nobody has to remember what a test could have read.
  string(CONCAT get "^("
    "PATH|HOME|USER|LOGNAME|SHELL|TMPDIR|TMP|TEMP|LANG|LC_[A-Z]+|TZ|DISPLAY|WAYLAND_DISPLAY|XDG_[A-Z_]+"
    "|LD_LIBRARY_PATH|DYLD_[A-Z_]+|MALLOC[A-Z0-9_]+|(A|T|L|M|UB)SAN_[A-Z_]+|LLVM_PROFILE_FILE"
    "|(VK|VULKAN|MVK|MTL|METAL|SDL|SCFA|GTEST|PARTICLE|AO|CMAKE|CCACHE|HOMEBREW)_[A-Z0-9_]+"
    "|CC|CXX|LLVM_ROOT|SDKROOT|DEVELOPER_DIR|MACOSX_DEPLOYMENT_TARGET|JAVA_HOME|ANDROID_[A-Z_]+|CHROME"
    "|PYTHON[A-Z0-9_]*|PKG_CONFIG_PATH|CI|GITHUB_[A-Z_]+|RUNNER_[A-Z_]+"
    # Windows does not start a program without these, and its compiler stands in them.
    "|SYSTEMROOT|SYSTEMDRIVE|WINDIR|COMSPEC|PATHEXT|OS|USERNAME|USERDOMAIN|USERPROFILE|COMPUTERNAME|HOMEDRIVE|HOMEPATH"
    "|(LOCAL)?APPDATA|PUBLIC|ALLUSERSPROFILE|PROGRAMDATA|(COMMON)?PROGRAM(FILES|W6432)(\\(X86\\))?|COMMONPROGRAMW6432"
    # The second names the file with PowerShell's list of all commands. Without it Get-CimInstance looks through each
    # module of the computer: 16.5 s for every question of `clean` and `with` on GitHub's machines, and 0.3 s with it.
    "|PSMODULEPATH|PSMODULEANALYSISCACHEPATH"
    "|NUMBER_OF_PROCESSORS|PROCESSOR_[A-Z0-9]+|INCLUDE|LIB|LIBPATH|(VS|VC|WINDOWSSDK|UCRT|UNIVERSALCRT)[A-Z0-9_]+"
    ")$")
  # What scfa tells its own children, or a person tells scfa: no test may differ by it.
  # Nor by the name of the step of a workflow on GitHub.
  string(CONCAT lack "^SCFA_(PARTS_FOLLOW|TEST_QUICK|OUTPUT|WITH|DOUBLE_CLICK|MOVED_TO|FA_PATH|VAULT_PATH)$"
    "|^GITHUB_ACTION$")
  # Nor by the files through which that step answers. Each step gets new ones in this folder, and a newer runner more of them, so
  # their names are not told here. A test that wrote into one would answer for the step.
  set(answers "[/\\\\]_runner_file_commands[/\\\\]")
  # What ctest gives each test here: row tests-without-a-case in cmake/settings/build-and-test.cmake. All others of GoogleTest choose what runs.
  set(of_each_test "^GTEST_FAIL_IF_NO_TEST_(LINKED|SELECTED)$")
  # Folders of ours, whose content tools.cmake decides.
  set(of_ours "^SCFA_(CACHE_DIR|PATH_FOLDER|PATH_BIN|DEPENDENCIES_PARENT|CMAKE_OF|TOOLS_READY)$")
  scfa_ask(all WHY "the names of the variables" ENDS 0 COMMAND "${CMAKE_COMMAND}" -E environment)
  string(REGEX MATCHALL "\n[A-Za-z_][A-Za-z0-9_()]*=" names "\n${all}")
  list(TRANSFORM names REPLACE "^\n|=$" "")
  list(SORT names)
  list(REMOVE_DUPLICATES names)
  set(text "")
  set(files "")
  set(taken "")
  set(foreign OFF)
  foreach(name IN LISTS names)
    scfa_environment(value "${name}")
    string(TOUPPER "${name}" upper)
    if(NOT upper MATCHES "${get}" OR upper MATCHES "${lack}" OR (upper MATCHES "^GITHUB_" AND value MATCHES "${answers}"))
      if(DEFINED ENV{${name}}) # else it is a line of a value
        set_property(GLOBAL PROPERTY "SCFA_VARIABLE_${name}" "${value}")
        list(APPEND taken "${name}")
        unset(ENV{${name}})
      endif()
      continue()
    endif()
    if(upper STREQUAL "GTEST_COLOR") # set below, whatever it was. A test that runs this has it from the run that started it
      continue()
    endif()
    string(APPEND text "${name}=${value}\n")
    if(upper MATCHES "^GTEST_" AND NOT upper MATCHES "${of_each_test}")
      set(foreign ON)
    elseif(upper MATCHES "^(SCFA|PARTICLE|AO)_" AND NOT upper MATCHES "${of_ours}")
      if(IS_DIRECTORY "${value}")
        set(foreign ON)
      elseif(EXISTS "${value}")
        file(SHA256 "${value}" digest)
        string(APPEND text "${digest}\n")
      endif()
    endif()
  endforeach()
  set_property(GLOBAL PROPERTY SCFA_VARIABLES_TAKEN "${taken}")
  scfa_environment(colour GTEST_COLOR)
  set_property(GLOBAL PROPERTY SCFA_COLOUR_OF_TESTS "${colour}")
  set(ENV{GTEST_COLOR} no) # a skipped case is known by its line
  set(${out} "${text}" PARENT_SCOPE)
  set(${unknown} ${foreign} PARENT_SCOPE)
endfunction()

# Gives this process back what scfa_keep_variables_of_tests took.
function(scfa_give_variables_back)
  get_property(taken GLOBAL PROPERTY SCFA_VARIABLES_TAKEN)
  foreach(name IN LISTS taken)
    get_property(value GLOBAL PROPERTY "SCFA_VARIABLE_${name}")
    set(ENV{${name}} "${value}")
  endforeach()
  set_property(GLOBAL PROPERTY SCFA_VARIABLES_TAKEN "")
  get_property(colour GLOBAL PROPERTY SCFA_COLOUR_OF_TESTS)
  if("${colour}" STREQUAL "")
    unset(ENV{GTEST_COLOR})
  else()
    set(ENV{GTEST_COLOR} "${colour}")
  endif()
endfunction()
