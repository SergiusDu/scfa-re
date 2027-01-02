# DirectXTex (MIT, LICENSE in the tree): decodes and encodes textures when d3dx11_43.dll
# is missing (scfa/gal/backends/common/ImageCodecDirectXTex.cpp, issue #318). dependencies/DirectXTex
# is the tag's source archive, its row in cmake/settings/tools.cmake. A static library of
# its CPU code: no Direct3D 11/12 helpers, no GPU compressor (its shaders aren't built here), no
# OpenMP. SCFA_DIRECTXTEX_DIR is for a tree that can't write to its dependencies folder.

# Declares scfa_directxtex from the sources of the release.
function(scfa_add_directxtex)
set(SCFA_DIRECTXTEX_DIR "${SCFA_DEPENDENCIES_DIR}/DirectXTex" CACHE PATH "Where the DirectXTex release is unpacked")
set(_dxtex "${SCFA_DIRECTXTEX_DIR}/DirectXTex")
if(NOT EXISTS "${_dxtex}/DirectXTex.h")
  scfa_fault(made-files FOUND "Dependencies: DirectXTex not found in ${SCFA_DIRECTXTEX_DIR}"
    NEEDED "DirectXTex in ${SCFA_DIRECTXTEX_DIR}" NEXT "Bring it: cmake -P cmake/deps/dependencies.cmake")
endif()

scfa_target(scfa_directxtex KIND STATIC FOR "decodes and encodes textures when d3dx11_43.dll is missing" SOURCES
  "${_dxtex}/BC.cpp"
  "${_dxtex}/BC4BC5.cpp"
  "${_dxtex}/BC6HBC7.cpp"
  "${_dxtex}/DirectXTexCompress.cpp"
  "${_dxtex}/DirectXTexConvert.cpp"
  "${_dxtex}/DirectXTexDDS.cpp"
  "${_dxtex}/DirectXTexFlipRotate.cpp"
  "${_dxtex}/DirectXTexHDR.cpp"
  "${_dxtex}/DirectXTexImage.cpp"
  "${_dxtex}/DirectXTexMipmaps.cpp"
  "${_dxtex}/DirectXTexMisc.cpp"
  "${_dxtex}/DirectXTexNormalMaps.cpp"
  "${_dxtex}/DirectXTexPMAlpha.cpp"
  "${_dxtex}/DirectXTexResize.cpp"
  "${_dxtex}/DirectXTexTGA.cpp"
  "${_dxtex}/DirectXTexUtil.cpp"
  "${_dxtex}/DirectXTexWIC.cpp")
# DirectXMath of its row in cmake/settings/tools.cmake: the system layer has a few of its types only.
target_include_directories(scfa_directxtex SYSTEM PUBLIC "${_dxtex}" "${SCFA_DEPENDENCIES_DIR}/DirectXMath/Inc")
target_compile_options(scfa_directxtex PRIVATE -w)
target_link_libraries(scfa_directxtex PRIVATE scfa_codegen PUBLIC windowscodecs ole32)
set_target_properties(scfa_directxtex PROPERTIES FOLDER "dependencies")
endfunction()

scfa_add_directxtex()
