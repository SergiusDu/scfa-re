include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/878
#
# Makes the macOS icon, AppIcon.icns with every size macOS asks for, from the project's logo:
#   cmake -DLOGO=<png> -DICON=<icns> -P cmake/programs/macos-icon.cmake
# The client's bundle (macos-client.cmake) runs it once a build; the packaged app (macos-app.cmake) takes the same file.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
set(set "${ICON}.sizes/AppIcon.iconset") # iconutil wants this ending
file(MAKE_DIRECTORY "${set}")
foreach(size IN ITEMS 16 32 128 256 512)
  math(EXPR double "${size} * 2")
  foreach(pair IN ITEMS "${size};icon_${size}x${size}.png" "${double};icon_${size}x${size}@2x.png")
    list(GET pair 0 pixels)
    list(GET pair 1 file)
    scfa_ask(_ WHY "the icon in ${pixels} pixels" ENDS 0
      COMMAND sips -z ${pixels} ${pixels} "${LOGO}" --out "${set}/${file}")
  endforeach()
endforeach()
scfa_run(WHY "one file of all its sizes" COMMAND iconutil -c icns "${set}" -o "${ICON}")
