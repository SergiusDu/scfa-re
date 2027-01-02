include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Sets <out> to all that `scfa ... with <pull requests>` and `scfa clean` read of a checkout. The checkout that
# tests/launch/with.cmake makes has nothing else, so a new file that they read fails there until it stands here; and its
# tests run again only when one of these changed (tests/launch/register-tests-of-pull-requests.cmake).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
function(scfa_with_reads out)
  set(${out} cmake/base cmake/cache cmake/launch cmake/settings/exceptions.cmake cmake/settings/flags.cmake
    cmake/settings/marks.cmake cmake/settings/owners.cmake cmake/settings/parts.cmake cmake/settings/rules.cmake
    cmake/settings/test-parts.cmake cmake/settings/tools.cmake CMakePresets.json PARENT_SCOPE)
endfunction()
