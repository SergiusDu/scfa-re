# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# What GitHub's caches of downloads hold: every file that a configure fetches, for each system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include_guard()
function(scfa_run_check_recipe)
scfa_check_job(windows)
scfa_check_only_asked("it only fills GitHub's cache")
scfa_check_needs(SYSTEM windows)
scfa_check_run(cmake "-DSCFA_DEPENDENCIES_BUT=FX11;vulkan;zlib" -P cmake/deps/dependencies.cmake)
scfa_check_job(linux)
scfa_check_only_asked("it only fills GitHub's cache")
scfa_check_run(cmake -DSCFA_DEPENDENCIES_OF_ALL=ON "-DSCFA_DEPENDENCIES_BUT=dxsdk;FX11;vulkan;zlib"
  -P cmake/deps/dependencies.cmake)
endfunction()
