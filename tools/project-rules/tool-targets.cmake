include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The library and host command use the same compiler requirements.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/markdown-target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/adapters/simulation-includes/program-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/glob.cmake")
function(scfa_architecture_options target)
  set_target_properties(${target} PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON)
  if(MSVC)
    target_compile_options(${target} PRIVATE /EHsc)
  endif()
endfunction()

function(_scfa_architecture_layer target kind purpose)
  set(sources "${ARGN}")
  list(TRANSFORM sources PREPEND "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/")
  scfa_target(${target} KIND "${kind}" EXCLUDE_FROM_ALL FOR "${purpose}" SOURCES ${sources})
  scfa_architecture_options(${target})
endfunction()

function(scfa_architecture_layers yaml_include markdown_source markdown_release)
  set(facts
    facts/expression.cpp
    facts/names-before-a-move.cpp)
  set(reader_sources
    readers/includes-with-capital-letters.cpp
    readers/local-operands.cpp
    readers/read-cache-stores.cpp
    readers/cpp-declarations.cpp
    readers/cpp-namespace-objects.cpp
    readers/read-cpp.cpp
    readers/read-expression.cpp
    readers/find-source-uses.cpp
    readers/step-commands.cpp
    readers/unified-diff.cpp
    readers/read-build-text.cpp)
  set(yaml
    readers/presets.cpp
    readers/yaml-comments.cpp
    readers/read-workflow.cpp
    readers/read-target-reply.cpp
    readers/workflow-values.cpp
    readers/yaml-tree.cpp)
  set(markdown
    readers/fold-utf8-case.cpp
    readers/read-markdown.cpp)
  set(families
    families/game-modules/game-module-facts.cpp
    families/game-modules/game-module-rules.cpp
    families/game-modules/native-input-owner.cpp
    families/game-modules/shared-input-includes.cpp
    families/game-modules/telemetry-includes.cpp
    families/inputs/game-modules/judge-game-modules.cpp
    families/includes/include-capitals-policy.cpp
    families/inputs/includes/judge-include-capitals.cpp
    families/names/specific-name-policy.cpp
    families/inputs/names/read-naming-settings.cpp
    families/selectors.cpp
    families/inputs/registry.cpp
    families/inputs/build/resolve-build-paths.cpp
    families/inputs/build/rows.cpp
    families/inputs/build/gather-build-facts.cpp
    families/inputs/build/register-build-rules.cpp
    families/inputs/build/judge-build.cpp
    families/inputs/build/cpp-facts.cpp
    families/inputs/build/read-rule-page.cpp
    families/inputs/documents/read-document-guards.cpp
    families/inputs/documents/judge-documents.cpp
    families/inputs/workflows/read-workflow-starts.cpp
    families/inputs/workflows/read-workflow-paths.cpp
    families/inputs/workflows/judge-workflows.cpp
    families/inputs/build/judge-layer-uses.cpp
    families/inputs/build/classify-build-files.cpp
    families/build/checks.cpp
    families/build/check-boundaries.cpp
    families/build/edges.cpp
    families/build/ends.cpp
    families/build/exception-for-new-code.cpp
    families/build/forms.cpp
    families/build/least-version.cpp
    families/build/written-marks.cpp
    families/build/no-way-round.cpp
    families/build/file-owners.cpp
    families/build/property-owner.cpp
    families/build/rule-page-reductions.cpp
    families/build/source-places.cpp
    families/build/target-uses.cpp
    families/build/uses.cpp
    families/build/ways.cpp
    families/documents/example-commands.cpp
    families/documents/guards.cpp
    families/documents/page-inputs.cpp
    families/documents/link-targets.cpp
    families/documents/names.cpp
    families/documents/paste.cpp
    families/documents/page-shape.cpp
    families/documents/source-copies.cpp
    families/documents/version-catalog.cpp
    families/documents/version-uses.cpp
    families/workflows/branch-input.cpp
    families/workflows/build-filter.cpp
    families/workflows/cache-keys.cpp
    families/workflows/github-cache-inventory.cpp
    families/workflows/check-guard.cpp
    families/workflows/check-start.cpp
    families/workflows/command-triggers.cpp
    families/workflows/commit-containers.cpp
    families/workflows/compiled-cache.cpp
    families/workflows/composite-folders.cpp
    families/workflows/conditions.cpp
    families/workflows/direct-build.cpp
    families/workflows/download-retries.cpp
    families/workflows/entry-commands.cpp
    families/workflows/entry-paths.cpp
    families/workflows/fork-guide.cpp
    families/workflows/job-starts.cpp
    families/workflows/paths.cpp
    families/workflows/policy.cpp
    families/workflows/privileged-start.cpp
    families/workflows/start-before-checkout.cpp
    families/workflows/suppressions.cpp
    families/workflows/test-names.cpp
    families/workflows/tool-copies.cpp
    families/workflows/tool-options.cpp
    families/workflows/tool-order.cpp
    families/workflows/tool-values.cpp
    families/workflows/unfinished-comments.cpp)
  set(adapters
    adapters/judge-source-tree.cpp
    adapters/compare-exceptions-with-before.cpp
    adapters/files.cpp
    adapters/generation-cpp.cpp
    adapters/generation-documents.cpp
    adapters/generation-format.cpp
    adapters/findings-between-checks.cpp
    adapters/hash.cpp
    adapters/match-older-breaches.cpp
    adapters/write-rule-page.cpp
    adapters/saved-source-uses.cpp
    adapters/source-bytes.cpp
    adapters/source-state.cpp
    adapters/check-generated-targets.cpp
    adapters/generation-workflows.cpp)
  set(core
    core/rule.cpp)
  set(application
    application/run-evaluation.cpp)
  _scfa_architecture_layer(architecture_guard_core STATIC "runs rules and samples" ${core})
  _scfa_architecture_layer(architecture_guard_facts STATIC "represents language facts" ${facts})
  _scfa_architecture_layer(architecture_guard_application STATIC "runs the check through its ports" ${application})
  _scfa_architecture_layer(architecture_guard_yaml OBJECT "reads YAML and JSON syntax" ${yaml})
  _scfa_architecture_layer(architecture_guard_markdown OBJECT "reads Markdown syntax" ${markdown})
  _scfa_architecture_layer(architecture_guard_readers STATIC "reads source text into facts" ${reader_sources})
  _scfa_architecture_layer(architecture_guard_families STATIC "judges the project's architecture" ${families})
  _scfa_architecture_layer(architecture_guard_adapters STATIC "connects the check to the host" ${adapters})
  # A program of its own, which the build of the game starts: cmake/engine/gates/simulation-includes.
  scfa_simulation_includes_files(simulation_includes simulation_includes_headers)
  list(TRANSFORM simulation_includes PREPEND "adapters/simulation-includes/")
  set(compiled ${core} ${facts} ${application} ${yaml} ${markdown} ${reader_sources} ${families} ${adapters}
    ${simulation_includes} cli/main.cpp)
  scfa_glob_pattern(pattern "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  file(GLOB_RECURSE sources LIST_DIRECTORIES FALSE RELATIVE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" CONFIGURE_DEPENDS
    "${pattern}/*.cpp" "${pattern}/*.cc" "${pattern}/*.cxx" "${pattern}/*.c" "${pattern}/*.cppm")
  foreach(source IN LISTS sources)
    if(NOT source IN_LIST compiled)
      scfa_fault(source-place FOUND "A checker source has no target" NEEDED "a layer target for each checker source"
        NEXT "Add its source to the layer in tool-targets.cmake")
    endif()
  endforeach()

  target_link_libraries(architecture_guard_facts PRIVATE architecture_guard_core)
  target_link_libraries(architecture_guard_application PRIVATE architecture_guard_facts)
  target_link_libraries(architecture_guard_readers PRIVATE
    architecture_guard_yaml architecture_guard_markdown architecture_guard_facts)
  target_link_libraries(architecture_guard_families PRIVATE
    architecture_guard_readers architecture_guard_application)
  target_link_libraries(architecture_guard_adapters PRIVATE architecture_guard_families)

  # No other translation unit gets the compiler search path to the engine or the parser libraries.
  set(hash_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../src/scfa/core/algorithms/SHA256.cpp")
  target_sources(architecture_guard_adapters PRIVATE "${hash_source}")
  set_property(SOURCE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/adapters/hash.cpp" "${hash_source}" APPEND PROPERTY
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../src")
  target_include_directories(architecture_guard_yaml SYSTEM PRIVATE "${yaml_include}")
  # Runtime assertions guard CVE-2026-120455 in release builds.
  target_compile_definitions(architecture_guard_yaml PRIVATE RYML_USE_ASSERT=1)
  scfa_markdown_target(architecture_guard_markdown "${markdown_source}" "${markdown_release}")
endfunction()
function(scfa_architecture_link target)
  target_link_libraries(${target} PRIVATE architecture_guard_adapters)
endfunction()
