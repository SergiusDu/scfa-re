# libjuice (MPL-2.0, dependencies/libjuice/LICENSE): the ICE agent
# (RFC 8445, STUN, TURN) behind src/netlink. dependencies/libjuice is the
# unmodified tag archive, see cmake/deps/dependencies.cmake. Built here as one
# static library with the engine's code generation; libjuice's own
# CMakeLists.txt is not used, so its options are the definitions below.
#
#   USE_NETTLE=0   its own SHA-1/SHA-256 and HMAC, no Nettle
#   NO_SERVER      the built-in STUN/TURN server is left out (tests use
#                  tools/turnsrv)

# Declares scfa_juice from the sources of the release.
function(scfa_add_libjuice)
include("${CMAKE_CURRENT_LIST_DIR}/../c-library-target.cmake")
set(_juice_src "${SCFA_DEPENDENCIES_DIR}/libjuice")
if(NOT EXISTS "${_juice_src}/src/agent.c")
  scfa_fault(made-files FOUND "libjuice sources not found in ${_juice_src} (cmake -P cmake/deps/dependencies.cmake)"
    NEEDED "libjuice's sources in ${_juice_src}" NEXT "Bring them: cmake -P cmake/deps/dependencies.cmake")
endif()

scfa_target(scfa_juice KIND STATIC FOR "the ICE agent behind src/netlink, for a peer-to-peer connection" SOURCES
  "${_juice_src}/src/addr.c" "${_juice_src}/src/agent.c" "${_juice_src}/src/crc32.c"
  "${_juice_src}/src/const_time.c" "${_juice_src}/src/conn.c" "${_juice_src}/src/conn_poll.c"
  "${_juice_src}/src/conn_thread.c" "${_juice_src}/src/conn_mux.c" "${_juice_src}/src/base64.c"
  "${_juice_src}/src/hash.c" "${_juice_src}/src/hmac.c" "${_juice_src}/src/ice.c"
  "${_juice_src}/src/juice.c" "${_juice_src}/src/log.c" "${_juice_src}/src/random.c"
  "${_juice_src}/src/server.c" "${_juice_src}/src/stun.c" "${_juice_src}/src/timestamp.c"
  "${_juice_src}/src/tcp.c" "${_juice_src}/src/turn.c" "${_juice_src}/src/udp.c")
target_include_directories(scfa_juice PUBLIC "${_juice_src}/include")
target_include_directories(scfa_juice PRIVATE "${_juice_src}/include/juice" "${_juice_src}/src")
target_compile_definitions(scfa_juice PUBLIC JUICE_STATIC)
target_compile_definitions(scfa_juice PRIVATE JUICE_EXPORTS USE_NETTLE=0 NO_SERVER
  $<$<CONFIG:Release>:RELEASE=1>)
scfa_c_library_target(scfa_juice 11)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_juice PRIVATE -w)
  find_package(Threads REQUIRED)
  target_link_libraries(scfa_juice PRIVATE Threads::Threads)
else()
  target_compile_definitions(scfa_juice PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_compile_options(scfa_juice PRIVATE -w)
  target_link_libraries(scfa_juice PUBLIC ws2_32 bcrypt)
endif()
target_link_libraries(scfa_juice PRIVATE scfa_codegen)
endfunction()

scfa_add_libjuice()
