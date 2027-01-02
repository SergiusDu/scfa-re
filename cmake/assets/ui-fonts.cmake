include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/882
#
# The files of the interface's typeface, Exo 2 (cmake/deps/dependencies.cmake), with its licence. The archive scfa-ui.nx2
# has them in fonts/, and `scfa package` looks for them there.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <all> to every file, from the folder of the typeface on.
function(scfa_ui_fonts all)
  set(${all} fonts/ttf/Exo2-Bold.ttf fonts/ttf/Exo2-SemiBold.ttf fonts/ttf/Exo2-SemiBoldItalic.ttf OFL.txt PARENT_SCOPE)
endfunction()
