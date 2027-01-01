include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The map that the linker writes of a program: which file gave what, and where it lies. It is the only record of that
# for a program whose names lie elsewhere, and each step after the link that needs it reads the same one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties
include("${CMAKE_CURRENT_LIST_DIR}/../../options/named-options.cmake")

# Lets the linker write the map of <program>, and sets <out> to its path. Who asks a second time gets the same map: CMake
# gives the linker an equal option once.
function(scfa_link_map_of out program)
  set(folder "${PROJECT_BINARY_DIR}/link-maps")
  file(MAKE_DIRECTORY "${folder}")
  scfa_target_takes(${program} PRIVATE link link-map WITH "<map>" "${folder}/${program}.map")
  set(${out} "${folder}/${program}.map" PARENT_SCOPE)
endfunction()
