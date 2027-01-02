include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The trial checkout of ways-round-a-check.cmake when code goes to another file together with the declarations: it stays
# older code, as long as its words are the same and stand there no more often than before.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code

function(_scfa_trial_moved_code)
  file(READ "${WORK}/cmake/word.cmake" word)
  set(emptied "include_guard(GLOBAL)\nfunction(tell_fixture)\nendfunction()\n")
  string(REPLACE "include_guard(GLOBAL)\n" "include_guard(GLOBAL)\n# The report of the fixture.\n\n" split "${word}")
  string(REPLACE "original" "another" reworded "${split}")
  string(REPLACE "report_fixture" "other_fixture" elsewhere "${split}")
  _scfa_trial_row(one bare-command cmake/report/word-split.cmake message:SEND_ERROR=1)
  _scfa_trial_row(two bare-command cmake/report/word-again.cmake message:SEND_ERROR=1)
  _scfa_trial_without_declarations()
  _scfa_trial_brought("older code split off into a new file" "${one}" cmake/word.cmake "${emptied}"
    cmake/report/word-split.cmake "${split}")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("the same words a second time in a new file" "${one}" cmake/word.cmake "${word}# The first one.\n"
    cmake/report/word-split.cmake "${split}")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("older code moved to two files" "${one}${two}" cmake/word.cmake "${emptied}"
    cmake/report/word-split.cmake "${split}" cmake/report/word-again.cmake "${split}# The second one.\n")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("moved code with one word changed" "${one}" cmake/word.cmake "${emptied}"
    cmake/report/word-split.cmake "${reworded}")
  _scfa_trial_without_declarations()
  _scfa_trial_brought("the same words in another function" "${one}" cmake/word.cmake "${emptied}"
    cmake/report/word-split.cmake "${elsewhere}")

  # Its own row knows this command by its program and script, so it may get another option in its place.
  file(READ "${WORK}/cmake/process.cmake" process)
  string(REPLACE "RESULT_VARIABLE result" "OUTPUT_VARIABLE result" edited "${process}")
  _scfa_trial_row(run bare-command cmake/report/process-split.cmake execute_process=1)
  _scfa_trial_without_declarations()
  _scfa_trial_brought("older code edited in its place and copied as it was" "${run}" cmake/process.cmake "${edited}"
    cmake/report/process-split.cmake "${process}# The copy of the process.\n")

  # A breach of a whole file has no words that could go to another file.
  _scfa_trial_row(unguarded form-kind cmake/report/unguarded-split.cmake guard)
  _scfa_trial_without_declarations()
  _scfa_trial_brought("a new file lacks the include_guard that another one got" "${unguarded}"
    cmake/unguarded.cmake "include_guard(GLOBAL)\ninclude(\"first.cmake\")\nfunction(trial_unguarded)\nendfunction()\n"
    cmake/report/unguarded-split.cmake "function(trial_unguarded)\nendfunction()\n")

  # The function around a line of C++ is not read, so an equal line elsewhere can be new.
  file(READ "${WORK}/tests/launch/PatternRules.cpp" pattern)
  _scfa_trial_row(regex check-regex tests/launch/SplitRules.cpp regex=1)
  _scfa_trial_without_declarations()
  _scfa_trial_brought("the same line of C++ in a new file" "${regex}" tests/launch/PatternRules.cpp
    "// The patterns went to another file.\n" tests/launch/SplitRules.cpp "// The split file.\n\n${pattern}")
endfunction()
