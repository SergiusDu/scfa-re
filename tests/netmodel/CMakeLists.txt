# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Builds the test or tool used to check the game's release or network model.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

add_subdirectory("${PROJECT_SOURCE_DIR}/tools/netmodel" "${PROJECT_BINARY_DIR}/netmodel-tool")
