# meshoptimizer (MIT, LICENSE.md in the tree): simplifies a model's triangles
# (moho/mesh/MeshAutoLod.cpp). dependencies/meshoptimizer is the tag's source archive,
# its row in cmake/settings/tools.cmake. One static library of the parts used, without
# its codecs, tools or install rules. SCFA_MESHOPTIMIZER_DIR, as a variable or in the environment,
# is for a tree that can't write to its dependencies folder.

# Declares scfa_meshoptimizer from the sources of the release.
function(scfa_add_meshoptimizer)
if(DEFINED ENV{SCFA_MESHOPTIMIZER_DIR})
  set(SCFA_MESHOPTIMIZER_DIR "$ENV{SCFA_MESHOPTIMIZER_DIR}" CACHE PATH "Where the meshoptimizer release is unpacked")
else()
  set(SCFA_MESHOPTIMIZER_DIR "${SCFA_DEPENDENCIES_DIR}/meshoptimizer" CACHE PATH "Where the meshoptimizer release is unpacked")
endif()
set(_meshopt_src "${SCFA_MESHOPTIMIZER_DIR}/src")
if(NOT EXISTS "${_meshopt_src}/meshoptimizer.h")
  scfa_fault(made-files FOUND "Dependencies: meshoptimizer not found in ${SCFA_MESHOPTIMIZER_DIR} (cmake -P cmake/deps/dependencies.cmake)"
    NEEDED "meshoptimizer in ${SCFA_MESHOPTIMIZER_DIR}" NEXT "Bring it: cmake -P cmake/deps/dependencies.cmake")
endif()

scfa_target(scfa_meshoptimizer KIND STATIC FOR "simplifies a model's triangles so it can be drawn with fewer of them" SOURCES
  "${_meshopt_src}/allocator.cpp"
  "${_meshopt_src}/simplifier.cpp"
  "${_meshopt_src}/vcacheoptimizer.cpp")
target_include_directories(scfa_meshoptimizer SYSTEM PUBLIC "${_meshopt_src}")
target_compile_options(scfa_meshoptimizer PRIVATE -w)
target_link_libraries(scfa_meshoptimizer PRIVATE scfa_codegen)
set_target_properties(scfa_meshoptimizer PROPERTIES FOLDER "dependencies")
endfunction()

scfa_add_meshoptimizer()
