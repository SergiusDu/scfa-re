include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The trial checkout of ways-round-a-check.cmake when rules.cmake, marks.cmake, owners.cmake or specific-names.cmake come with
# the change: code that was there before keeps its exception, and what the change adds gets none.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code

# Commits the tree as it was made to be the one before. The change then brings all files of the trial, the history rule and
# <row>. Behind them stand pairs: a file, and the text that the change writes into it or "" when it takes the file out.
function(_scfa_trial_brought way row)
  _scfa_trial_git(commit -qam "the tree before the declarations")
  _scfa_trial_git(checkout -q start^1 -- .)
  set(at 2)
  while(at LESS ARGC)
    set(file "${ARGV${at}}")
    math(EXPR at "${at} + 1")
    if("${ARGV${at}}" STREQUAL "")
      _scfa_trial_git(rm -q "${file}")
    else()
      _scfa_trial_file("${file}" "${ARGV${at}}")
    endif()
    math(EXPR at "${at} + 1")
  endwhile()
  file(READ "${WORK}/cmake/settings/exceptions.cmake" exceptions)
  _scfa_trial_file(cmake/settings/exceptions.cmake "${exceptions}${row}")
  file(READ "${WORK}/cmake/settings/rules.cmake" rules)
  _scfa_trial_file(cmake/settings/rules.cmake
    "${rules}scfa_rule(exception-for-new-code BORDER all HOME text PAGE \"CHECKS.md#checks\" REASON \"it guards the lists\")\n")
  _scfa_trial_git(add -A)
  _scfa_trial_git(commit -qm "the declarations come with the rule")
  _scfa_trial_answer("${way}")
endfunction()

# The tree before has the code of the trial, and neither declarations nor lists in cmake/settings.
function(_scfa_trial_without_declarations)
  _scfa_trial_git(reset -q --hard start^1)
  _scfa_trial_git(rm -q cmake/settings/rules.cmake cmake/settings/marks.cmake cmake/settings/owners.cmake
    cmake/settings/specific-names.cmake cmake/settings/exceptions.cmake cmake/settings/specific-name-exceptions.cmake)
endfunction()

function(_scfa_trial_brought_declarations)
  # Only changed files are judged, so the older code gets a new line elsewhere.
  file(READ "${WORK}/cmake/process.cmake" process)
  set(edited "${process}# The game fixture is explained in a later change.\n")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("older code when all declarations come" "" cmake/process.cmake "${edited}")
  foreach(name IN ITEMS rules marks owners specific-names)
    _scfa_trial_git(reset -q --hard start^1)
    _scfa_trial_git(rm -q "cmake/settings/${name}.cmake")
    _scfa_trial_brought("older code when only ${name}.cmake comes" "" cmake/process.cmake "${edited}")
  endforeach()

  _scfa_trial_row(new_process bare-command cmake/new-process.cmake execute_process=1)
  string(REPLACE "fixture" "new_fixture" process "${process}")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("a new file when the declarations come" "${new_process}" cmake/new-process.cmake "${process}")
  _scfa_trial_row(new_names name-duplicate cmake/one/cache-probe "cmake/three/cache-probe=1")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("a new pair of names when the declarations come" "${new_names}" cmake/three/cache-probe.cmake
    "include_guard(GLOBAL)\n")
  _scfa_trial_row(second_word bare-command cmake/word.cmake message:SEND_ERROR=1)
  file(READ "${WORK}/cmake/word.cmake" word)
  string(REPLACE "original)\n" "original)\n  message(SEND_ERROR another)\n" word "${word}")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("a new breach beside an older one when the declarations come" "${second_word}" cmake/word.cmake "${word}")
  foreach(name IN ITEMS rules marks owners specific-names)
    file(READ "${WORK}/cmake/settings/${name}.cmake" declaration)
    _scfa_trial_row(own bare-command "cmake/settings/${name}.cmake" message:SEND_ERROR=1)
    _scfa_trial_without_declarations()
    _scfa_trial_brought("a breach in ${name}.cmake itself when it comes" "${own}" "cmake/settings/${name}.cmake"
      "${declaration}message(SEND_ERROR own)\n")
  endforeach()

  _scfa_trial_git(reset -q --hard start^1)
  _scfa_trial_git(rm -q -r .)
  _scfa_trial_brought("an empty tree before the declarations" "")

  # An older tree with declarations is judged by them: file(WRITE) was no breach there.
  _scfa_trial_git(reset -q --hard start^1)
  file(READ "${WORK}/cmake/settings/marks.cmake" marks)
  string(REPLACE " file:WRITE" "" marks "${marks}")
  file(READ "${WORK}/cmake/write-sample.cmake" write)
  _scfa_trial_file(cmake/settings/marks.cmake "${marks}")
  _scfa_trial_brought("a mark that only today's declarations have" "" cmake/write-sample.cmake
    "${write}# The game fixture is explained in a later change.\n")
endfunction()
