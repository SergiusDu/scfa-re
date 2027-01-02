include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Effects 11 is compiled into the engine. Its sources stay together in their link order.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_fx11_sources out)
  set(names d3dxGlobal EffectAPI EffectLoad EffectNonRuntime EffectReflection EffectRuntime)
  list(TRANSFORM names PREPEND "${SCFA_DEPENDENCIES_DIR}/FX11/")
  list(TRANSFORM names APPEND ".cpp")
  set(${out} "${names}" PARENT_SCOPE)
endfunction()
