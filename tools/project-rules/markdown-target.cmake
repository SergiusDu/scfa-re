include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds the pinned Markdown parser as a target without the upstream directory-wide configuration.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/target.cmake")

function(scfa_markdown_target target source release)
  set(binary "${CMAKE_CURRENT_BINARY_DIR}/cmark-gfm")
  if(NOT TARGET scfa_cmark_gfm)
    # The upstream build uses directory-wide properties. Carry its library sources and feature probes in a target.
    include(CheckIncludeFile)
    include(CheckCSourceCompiles)
    include(GenerateExportHeader)
    check_include_file(stdbool.h HAVE_STDBOOL_H)
    check_c_source_compiles("int main(void) { return __builtin_expect(0, 0); }" HAVE___BUILTIN_EXPECT)
    check_c_source_compiles("int f(void) __attribute__(()); int main(void) { return 0; }" HAVE___ATTRIBUTE__)
    string(REPLACE "." ";" parts "${release}")
    list(GET parts 0 PROJECT_VERSION_MAJOR)
    list(GET parts 1 PROJECT_VERSION_MINOR)
    list(GET parts 2 PROJECT_VERSION_PATCH)
    list(GET parts 4 PROJECT_VERSION_GFM)
    set(PROJECT_VERSION "${release}")
    foreach(header config cmark-gfm_version)
      file(READ "${source}/src/${header}.h.in" template)
      string(CONFIGURE "${template}" header_text @ONLY)
      scfa_write("${binary}/${header}.h" CONTENT "${header_text}"
        WHY "records the parser release and the features of the host compiler")
    endforeach()
    set(core cmark.c node.c iterator.c blocks.c inlines.c scanners.c utf8.c buffer.c references.c footnotes.c
      map.c render.c man.c xml.c html.c commonmark.c plaintext.c latex.c houdini_href_e.c houdini_html_e.c
      houdini_html_u.c cmark_ctype.c arena.c linked_list.c syntax_extension.c registry.c plugin.c)
    set(extensions core-extensions.c table.c strikethrough.c autolink.c tagfilter.c ext_scanners.c tasklist.c)
    list(TRANSFORM core PREPEND "${source}/src/")
    list(TRANSFORM extensions PREPEND "${source}/extensions/")
    scfa_target(scfa_cmark_gfm KIND STATIC FOR "reads GitHub Flavored Markdown in the architecture checker"
      EXCLUDE_FROM_ALL SOURCES ${core} ${extensions})
    set_target_properties(scfa_cmark_gfm PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    generate_export_header(scfa_cmark_gfm BASE_NAME CMARK_GFM EXPORT_FILE_NAME "${binary}/cmark-gfm_export.h")
    target_include_directories(scfa_cmark_gfm SYSTEM PUBLIC "${source}/src" "${source}/extensions" "${binary}")
    target_compile_definitions(scfa_cmark_gfm PUBLIC CMARK_GFM_STATIC_DEFINE)
  endif()
  target_link_libraries(${target} PRIVATE scfa_cmark_gfm)
endfunction()
