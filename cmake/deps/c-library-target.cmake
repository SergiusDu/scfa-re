include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What every target has that we compile from the C sources of a downloaded library.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Compiles <target> as C <standard> with the GNU extensions of the compiler: without them the headers of Linux hide
# what belongs to POSIX, such as getaddrinfo.
function(scfa_c_library_target target standard)
  set_target_properties(${target} PROPERTIES C_STANDARD ${standard} FOLDER "dependencies")
endfunction()
