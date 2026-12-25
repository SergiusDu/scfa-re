include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Asks the rules of the build of this checkout: `scfa test dev scripts` and check-rules.cmake beside it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../cache/once/rules-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../ScfaLock.cmake")

# Sets <broken> to ON when a file breaks a rule, after the program has said which and why. It asks all files that git knows,
# and new ones that it does not ignore. <toolchain> as for scfa_rules_program.
function(scfa_ask_rules broken root toolchain)
  scfa_wait_for_lock("${root}/build/rules-tool.lock" "the rules of the build")
  scfa_rules_program(program "${root}" "${root}/build/rules-tool" "${toolchain}")
  scfa_release_locks("${root}/build/rules-tool.lock")
  scfa_ask(said WHY "which files break a rule of the build" ENDS 0 1
    COMMAND git -c core.quotePath=false ls-files --cached --others --exclude-standard
    COMMAND "${program}" "${root}" WORKING_DIRECTORY "${root}")
  message("${said}")
  set(${broken} OFF PARENT_SCOPE)
  if(NOT said_END EQUAL 0)
    set(${broken} ON PARENT_SCOPE)
  endif()
endfunction()
