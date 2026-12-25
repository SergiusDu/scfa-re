include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The engine's libraries for a game over the net on Linux, macOS and Android: the channel to a server (src/remote/net), the
# links between players (src/netlink, issue #233), and FAF's sign-in, lobby and updates (src/online, src/update).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_add_net_objects)
  add_subdirectory("${PROJECT_SOURCE_DIR}/src/remote/net" "${PROJECT_BINARY_DIR}/remote/net")
  if(SCFA_POSIX_CLIENT OR SCFA_HEADLESS_LIVE)
    add_subdirectory("${PROJECT_SOURCE_DIR}/src/netlink" "${PROJECT_BINARY_DIR}/netlink")
  endif()
  # HTTPS and WebSocket on Mbed TLS: in every build, built only for what asks for it. Without its download a build without
  # the client leaves them out.
  if(TARGET scfa_mbedtls)
    add_subdirectory("${PROJECT_SOURCE_DIR}/src/online" "${PROJECT_BINARY_DIR}/online" EXCLUDE_FROM_ALL)
    add_subdirectory("${PROJECT_SOURCE_DIR}/src/update" "${PROJECT_BINARY_DIR}/update" EXCLUDE_FROM_ALL)
  else()
    message(STATUS "scfa_online: left out, no Mbed TLS in ${SCFA_DEPENDENCIES_DIR}/mbedtls (cmake -P cmake/deps/dependencies.cmake)")
  endif()
endfunction()
