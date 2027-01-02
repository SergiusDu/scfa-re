# Monocypher (BSD-2-Clause or CC0, LICENCE.md in the tree): the net channel's
# authenticated encryption (src/remote/net, issue #145). dependencies/monocypher is the
# tag's source archive, its row in cmake/settings/tools.cmake. One C file.

# Declares scfa_monocypher from the sources of the release.
function(scfa_add_monocypher)
set(_monocypher_src "${SCFA_DEPENDENCIES_DIR}/monocypher/src")
if(NOT EXISTS "${_monocypher_src}/monocypher.c")
  # Every build links it (scfa_engine on Windows, scfa_sim on Linux and macOS), so stop here
  # rather than at the link.
  scfa_fault(made-files FOUND "Dependencies: Monocypher not found in ${_monocypher_src} (cmake -P cmake/deps/dependencies.cmake)"
    NEEDED "Monocypher in ${_monocypher_src}" NEXT "Bring it: cmake -P cmake/deps/dependencies.cmake")
endif()

# The optional Ed25519 (SHA-512) signatures too: the game checks a release's signed release.json
# with them before it installs the release (update/ReleaseSigning.h).
scfa_target(scfa_monocypher KIND STATIC FOR "the net channel's authenticated encryption, and its Ed25519 signatures" SOURCES "${_monocypher_src}/monocypher.c" "${_monocypher_src}/optional/monocypher-ed25519.c")
target_include_directories(scfa_monocypher SYSTEM PUBLIC "${_monocypher_src}" "${_monocypher_src}/optional")
target_compile_options(scfa_monocypher PRIVATE -w)
target_link_libraries(scfa_monocypher PRIVATE scfa_codegen)
set_target_properties(scfa_monocypher PROPERTIES FOLDER "dependencies")
endfunction()

scfa_add_monocypher()
