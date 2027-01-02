include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The build for tests/replay_sets (tools/retail-recorder/README.md): the two hooks that every C++ function calls there.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/every-target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")

# Gives the hooks to each program of the build, the small ones that headless is built with too: the row call-hash of
# cmake/settings/diagnose.cmake has every function call them.
function(scfa_add_call_hash_hooks)
  scfa_target(scfa_call_hash_hooks KIND STATIC FOR "records the calls of functions, for a comparison with the original game"
    SOURCES "${PROJECT_SOURCE_DIR}/src/headless/CallHashHooks.cpp")
  scfa_ours(scfa_call_hash_hooks)
  set_target_properties(scfa_call_hash_hooks PROPERTIES FOLDER "Tools")
  scfa_every_target(LINK_LIBRARIES scfa_call_hash_hooks)
endfunction()
