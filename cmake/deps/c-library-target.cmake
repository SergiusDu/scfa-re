include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What every target has that we compile from the C sources of a downloaded library.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Compiles <target> as C <standard> without the GNU extensions, which clang-cl never has: one language on every system.
function(scfa_c_library_target target standard)
  set_target_properties(${target} PROPERTIES C_STANDARD ${standard} C_EXTENSIONS OFF FOLDER "dependencies")
endfunction()
