include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Says a wrong line, and counts them all: the count is of the whole run, so it stands in a global property, which a
# variable would not survive, as it would end with the function that a case stands in. One writer only:
# steps-of-the-cache-cases.cmake and raise-tools-running.cmake include this file, and whoever reads the count
# (compiler-cache.cmake, raise-tools-test.cmake, names-of-tool-folders.cmake) reads this one property.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads

# Says a wrong line. The count is of the whole run: a variable would end with the function that a case stands in.
function(wrong text)
  message("WRONG: ${text}")
  set_property(GLOBAL APPEND PROPERTY SCFA_WRONG_LINES one)
endfunction()
