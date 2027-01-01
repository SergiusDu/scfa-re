include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# How many words an option of cmake/settings is for a compiler: one, or two that belong together.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <out> to whether <option> is two words that belong together, as `-mllvm -x`: each place that gives it to a compiler has
# to part them, the trial (try-settings.cmake) as the build does. A blank anywhere else would make one word of two unseen.
# <option> is as its row has it, before the place of a folder is filled: a blank in `Games - old` divides nothing.
function(scfa_option_has_two_words out option)
  set(two OFF)
  if(option MATCHES "^-[a-z]+ ")
    set(two ON)
  elseif(option MATCHES "^-[^ ]* -")
    scfa_fault(option-row FOUND "the option `${option}` has a blank, and nobody parts it"
      NEEDED "one word, or two of which the first has small letters alone" NEXT "Write -Xclang=<word>, one option for each word")
  endif()
  set(${out} ${two} PARENT_SCOPE)
endfunction()
