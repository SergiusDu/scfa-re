# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# One source list for the engine's gates and the standalone source check.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include_guard(GLOBAL)

function(scfa_gate_program_sources out)
  cmake_path(SET _scfa_gates_root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../..")
  set(${out}
    "${_scfa_gates_root}/cmake/engine/gates/Gates.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/host-system.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/canonical-link-paths.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/faf-game-version-check.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/license-line-check.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/platform-macro-check.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/shared-field-check.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/source-file-lines.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/function-spelling.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/MathCalls.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/math-call-reading.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/nothrow-new-check.cpp"
    "${_scfa_gates_root}/cmake/engine/gates/X87Includes.cpp"
    "${_scfa_gates_root}/src/scfa/core/algorithms/SHA256.cpp" PARENT_SCOPE)
endfunction()
