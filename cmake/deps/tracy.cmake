include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Adds the static profiler client, which collects while a profiler is connected.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/sources.cmake")

function(scfa_add_tracy)
  # dependencies.cmake prepares the source under its download and extraction locks.
  scfa_source_folder(tracy_source tracy)
  set(TRACY_ENABLE ON)
  set(TRACY_ON_DEMAND ON)
  set(TRACY_STATIC ON)
  scfa_add_library_folder("${tracy_source}" "${PROJECT_BINARY_DIR}/deps/tracy")
  # Its export cannot reference our interface target.
  target_compile_options(TracyClient PRIVATE $<TARGET_PROPERTY:scfa_codegen,INTERFACE_COMPILE_OPTIONS>)
  target_compile_definitions(TracyClient PRIVATE $<TARGET_PROPERTY:scfa_codegen,INTERFACE_COMPILE_DEFINITIONS>)
endfunction()
