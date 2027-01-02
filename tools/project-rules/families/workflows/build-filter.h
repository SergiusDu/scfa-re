// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Coverage required of filters for workflows that use the build.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "inputs.h"

#include <array>

namespace architecture_check
{
  struct WorkflowBuildFilter
  {
    using Facts = WorkflowTree;

    static constexpr std::string_view id = "workflow-build-filter";
    static constexpr std::string_view workflow = ".github/workflows/example.yml";
    static constexpr std::string_view net = ".github/workflows/net-compat.yml";
    static constexpr std::string_view settings = ".github/workflows/build-settings.yml";
    static constexpr std::array<WorkflowSource, 1> buildDocs{
      {{"cmake/engine/build-info.cmake", "file(STRINGS \"${SCFA_SOURCE_DIR}/docs/reference/SWITCHES.md\" out)\n"}}
    };
    static constexpr std::array<WorkflowSource, 3> afterInclude{
      {buildDocs.front(),
       {"cmake/entry.cmake", "include(\"${CMAKE_CURRENT_LIST_DIR}/next.cmake\")\n"},
       {"cmake/next.cmake", "message(STATUS ready)\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> checkPart{
      {buildDocs.front(), {"cmake/launch/checks/example.cmake", "scfa_check_configure(linux-x64-dev)\n"}}
    };
    static constexpr std::array<WorkflowSource, 4> actionInputs{
      {afterInclude[0],
       afterInclude[1],
       afterInclude[2],
       {".github/actions/example/action.yml", "runs: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> settingsInputs{
      {buildDocs.front(), {"tests/setup/CMakeLists.txt", "add_custom_target(setup)\n"}}
    };
    static constexpr std::array<WorkflowSource, 3> openedPage{
      {buildDocs.front(),
       {"tests/render/ExampleTests.cpp",
        "std::ifstream file(scfa::tests::InCheckout(\"docs/playing/PANEL.md\"));\n"},
       {"docs/playing/PANEL.md", "# Panel\n"}}
    };
    static constexpr std::array<WorkflowSource, 3> openedFolder{
      {buildDocs.front(),
       {"tests/render/ExampleTests.cpp",
        "std::ifstream file(scfa::tests::InCheckout(\"docs/playing/\") + name);\n"},
       {"docs/playing/PANEL.md", "# Panel\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> openedMissing{
      {buildDocs.front(),
       {"tests/render/ExampleTests.cpp",
        "std::ifstream file(SCFA_SOURCE_DIR \"/docs/playing/PANEL.md\");\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> openedUnread{
      {buildDocs.front(),
       {"tests/render/ExampleTests.cpp", "std::ifstream file(Page(SCFA_SOURCE_DIR));\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> givenFx{
      {buildDocs.front(),
       {"cmake/tests/example.cmake",
        "target_compile_definitions(example_tests PRIVATE SCFA_FX=\"${PROJECT_SOURCE_DIR}/data/scfa/effects/water_hd.fx\")\n"}}
    };
    static constexpr std::array breaches{
      PlantedBreach<WorkflowSample>{
        {net,
         "'on': {push: {'paths': [tools/project-rules/**, CMakeLists.txt, CMakePresets.json]}}\n"
         "jobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         buildDocs},
        {net, 1, "leaves out a part of cmake/"}
      },
      PlantedBreach<WorkflowSample>{
        {net,
         "on: {push: {paths: [cmake/**, CMakeLists.txt, CMakePresets.json]}}\n"
         "jobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         buildDocs},
        {net, 1, "leaves out a part of tools/project-rules/"}
      },
      PlantedBreach<WorkflowSample>{
        {net,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, "
         "'!cmake/a.cmake']}}\n"
         "jobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         buildDocs},
        {net, 1, "takes files out again"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [src/**]}}\njobs: {check: {steps: [{'uses': './.github/actions/example'}]}}\n",
         buildDocs},
        {workflow, 1, "leaves out a part of .github/actions/"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/entry.cmake]}}\n"
         "jobs: {check: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}}\n",
         afterInclude},
        {workflow, 1, "leaves out what it runs, cmake/next.cmake"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [.github/actions/**, cmake/entry.cmake]}}\n"
         "jobs: {check: {steps: [{uses: './.github/actions/example'}]}}\n",
         actionInputs},
        {workflow, 1, "leaves out what it runs, cmake/next.cmake"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         R"yaml(on:
  push:
    paths: [cmake/**]
  pull_request:
    paths: ['cmake/entry.cmake']
jobs:
  check:
    steps:
      - run: |
          cmake "-DVALUE=(ready)" \
            -P cmake/entry.cmake
)yaml",
         afterInclude},
        {workflow, 5, "leaves out what it runs, cmake/next.cmake"}
      },
      PlantedBreach<WorkflowSample>{
        {net,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt]}}\n"
         "jobs: {build: {steps: [{run: './scfa check example'}]}}\n",
         checkPart},
        {net, 1, "leaves out CMakePresets.json"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow, "on: {push: {paths-ignore: [docs]}}\n", buildDocs},
        {workflow, 1, "it uses paths-ignore"}
      },
      PlantedBreach<WorkflowSample>{
        {settings, "on: {push: {paths: ['*/CMakeLists.txt']}}\n", settingsInputs},
        {settings, 1, "leaves out tests/setup/CMakeLists.txt"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
         "dependencies/**, docs/*/other.md]}}\njobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         buildDocs},
        {workflow, 1, "leaves out docs/reference/SWITCHES.md"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
         "dependencies/*, docs/reference/SWITCHES.md]}}\njobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         buildDocs},
        {workflow, 1, "leaves out dependencies/patches"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
         "dependencies/patches/**, docs/reference/SWITCHES.md]}}\njobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         buildDocs},
        {workflow, 1, "leaves out dependencies/zlib"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, '!cmake/next.cmake']}}\n"
         "jobs: {check: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}}\n",
         afterInclude},
        {workflow, 1, "leaves out what it runs, cmake/next.cmake"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
         "dependencies/**, docs/reference/SWITCHES.md]}}\njobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         openedPage},
        {workflow, 1, "leaves out docs/playing/PANEL.md, which a test opens: tests/render/ExampleTests.cpp"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
         "dependencies/**, docs/reference/SWITCHES.md]}}\njobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         openedFolder},
        {workflow, 1, "leaves out docs/playing/**, which a test opens: tests/render/ExampleTests.cpp"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
         "dependencies/**, docs/reference/SWITCHES.md]}}\njobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
         givenFx},
        {workflow, 1, "leaves out data/scfa/effects/water_hd.fx"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow, "jobs: {build: {steps: [{run: 'true'}]}}\n", openedMissing},
        {"tests/render/ExampleTests.cpp", 1, "it opens docs/playing/PANEL.md, which is not there"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow, "jobs: {build: {steps: [{run: 'true'}]}}\n", openedUnread},
        {"tests/render/ExampleTests.cpp", 1, "it uses SCFA_SOURCE_DIR without a path behind it"}
      },
    };
    static constexpr std::array<WorkflowSample, 8> clean{
      {{workflow,
        "on: {push: {paths: [src/**]}}\njobs: {test: {steps: [{run: \"echo './scfa test dev'\"}]}}\n",
        buildDocs},
       {workflow,
        "on: {push: {paths: [cmake/entry.cmake, cmake/next.cmake]}}\n"
        "jobs: {check: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}}\n",
        afterInclude},
       {settings,
        "on: {push: {paths: ['**/CMakeLists.txt', '!tests/**', 'tests/[a-z]+/CMakeLists.txt']}}\n",
        settingsInputs},
       {workflow,
        "on:\n  push: {paths: &paths [cmake/**]}\n  pull_request:\n      'paths': *paths\n"
        "jobs: {check: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}}\n",
        afterInclude},
       {workflow,
        "on: {push: {paths: [cmake/entr?y.cmake, cmake/nextt?.cmake]}}\n"
        "jobs: {check: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}}\n",
        afterInclude},
       {workflow,
        "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
        "dependencies/**, docs/reference/SWITCHES.md, docs/playing/PANEL.md]}}\n"
        "jobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
        openedPage},
       {workflow,
        "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
        "dependencies/**, docs/reference/SWITCHES.md, docs/playing/**]}}\n"
        "jobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
        openedFolder},
       {workflow,
        "on: {push: {paths: [cmake/**, tools/project-rules/**, CMakeLists.txt, CMakePresets.json, .gitmodules, "
        "dependencies/**, docs/reference/SWITCHES.md, data/scfa/effects/water_hd.fx]}}\n"
        "jobs: {build: {steps: [{run: './scfa test dev'}]}}\n",
        givenFx}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
