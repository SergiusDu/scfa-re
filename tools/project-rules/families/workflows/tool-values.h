// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks that workflow tool and dependency values come from their owning rows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowToolValues
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-tool-values";
    static constexpr auto file = ".github/workflows/example.yml";
    static constexpr std::array<WorkflowSource, 1> glibc{
      {{"cmake/settings/tools.cmake", "scfa_tool(LINUX oldest-glibc RELEASE 2.42)\n"}}
    };
    static constexpr std::array<WorkflowSource, 1> checkoutPin{
      {{".github/workflows/a.yml",
        "jobs: {j: {steps: [{uses: 'actions/checkout@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb'}]}}\n"}}
    };
    static constexpr std::array<WorkflowSource, 1> copiedRows{
      {{"cmake/settings/tools.cmake",
        "scfa_tool(ALL faf-game RELEASE 3841)\nscfa_tool(WINDOWS runner RELEASE windows-2022)\n"}}
    };
    static constexpr std::array<WorkflowSource, 1> switchRows{
      {{"cmake/settings/modes.cmake", "scfa_switch(THINLTO SCFA_THINLTO linker)\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> oneAllowedSwitch{
      {{"cmake/settings/modes.cmake",
        "scfa_switch(THINLTO SCFA_THINLTO linker)\nscfa_switch(WARNINGS SCFA_WARNINGS compiler)\n"},
       {"cmake/settings/tools.cmake",
        "scfa_workflow_writes(example \"-DSCFA_WARNINGS=ON\" \"A mandatory build diagnostic\")\n"}}
    };
    static constexpr std::array<PlantedBreach<WorkflowSample>, 28> breaches{
      {{{file, "jobs: {j: {container: 'ubuntu:99.04'}}\n"}, {file, 1, "an image"}},
       {{file, "jobs: {j: {container: {options: -t, image: 'alpine:3.99'}}}\n"}, {file, 1, "an image"}},
       {{file, "jobs: {j: {steps: [{run: 'npm install -g thing@4.5'}]}}\n"}, {file, 1, "installed by hand"}},
       {{file, R"(jobs:
  j:
    steps:
      - run: >-
          npm install -g
          thing@4.5
)"},
        {file, 4, "installed by hand"}},
       {{file, "env: {SWIFT_VERSION: '6.2'}\n"}, {file, 1, "version in the environment"}},
       {{file, "jobs: {j: {steps: [{uses: 'actions/cache@v6'}]}}\n"}, {file, 1, "without the commit"}},
       {{file, "jobs: {j: {steps: [{run: 'sudo apt-get install ninja-build'}]}}\n"},
        {file, 1, "packages of the system"}},
       {{file, "jobs: {j: {steps: [{run: 'curl --retry 5 --retry-all-errors -o x https://example.com/x'}]}}\n"},
        {file, 1, "new place that downloads"}},
       {{file, "jobs: {j: {steps: [{run: 'x.py --max 2.42 --report'}]}}\n", glibc}, {file, 1, "oldest glibc"}},
       {{file, "jobs: {j: {steps: [{with: {java-version: 21}}]}}\n"}, {file, 1, "version of a language"}},
       {{file, "jobs: {j: {steps: [{uses: 'actions/setup-python@aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'}]}}\n"},
        {file, 1, "Python set up by hand"}},
       {{file, "jobs: {j: {steps: [{run: 'python -m pip install pillow'}]}}\n"}, {file, 1, "packages of Python"}},
       {{file, "jobs: {j: {steps: [{run: 'yes | sdkmanager --install ndk;$NDK'}]}}\n"}, {file, 1, "LLVM or the NDK"}},
       {{file, "jobs: {j: {steps: [{run: 'cmake -DSCFA_DEPENDENCIES_ONLY=zstd -P cmake/deps/dependencies.cmake'}]}}\n"},
        {file, 1, "list of dependencies"}},
       {{file,
         "jobs: {j: {steps: [{uses: 'actions/checkout@aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'}]}}\n",
         checkoutPin},
        {file, 1, "another version of actions/checkout"}},
       {{file, "jobs: {j: {runs-on: windows-2030}}\n", copiedRows}, {file, 1, "windows-2030"}},
       {{file, "jobs:\n  j:\n    runs-on: ${{ inputs.test && 'windows-2030' || 'windows-2022' }}\n", copiedRows},
        {file, 3, "windows-2030"}},
       {{file,
         "jobs:\n  j:\n    runs-on:\n      labels: ${{ inputs.test && 'windows-2030' || 'windows-2022' }}\n",
         copiedRows},
        {file, 4, "windows-2030"}},
       {{file, "jobs: {j: {runs-on: '${{ matrix.os }}', strategy: {matrix: {os: [ubuntu-99.04]}}}}\n", copiedRows},
        {file, 1, "ubuntu-99.04"}},
       {{file, "on: {workflow_dispatch: {inputs: {game_version: {default: '3999'}}}}\n", copiedRows},
        {file, 1, "3999"}},
       {{file, "jobs: {j: {services: {redis: {image: 'redis:99'}}}}\n", copiedRows}, {file, 1, "redis:99"}},
       {{file, "jobs: {j: {steps: [{run: 'clang++ -O3 -c x.cpp'}]}}\n"}, {file, 1, "option of the compiler"}},
       {{file, "jobs: {j: {steps: [{run: 'cmake --preset linux -DCMAKE_CXX_FLAGS=-g'}]}}\n"},
        {file, 1, "flags for the compiler"}},
       {{file, "jobs: {j: {steps: [{run: 'cmake --preset linux -DSCFA_MODE=PLAIN'}]}}\n"},
        {file, 1, "a mode, a processor"}},
       {{file, "jobs: {j: {steps: [{run: 'cmake --preset linux -DSCFA_THINLTO=OFF'}]}}\n", switchRows},
        {file, 1, "-DSCFA_THINLTO= by hand"}},
       {{"cmake/launch/checks/example.cmake", "scfa_run(out COMMAND cmake -DSCFA_THINLTO=OFF)\n", switchRows},
        {"cmake/launch/checks/example.cmake", 1, "-DSCFA_THINLTO= by hand"}},
       {{"cmake/launch/checks/example.cmake",
         "scfa_run(out COMMAND cmake\n  -DSCFA_WARNINGS=ON\n  -DSCFA_THINLTO=OFF)\n",
         oneAllowedSwitch},
        {"cmake/launch/checks/example.cmake", 1, "-DSCFA_THINLTO= by hand"}},
       {{file, R"(jobs: {j: {steps: [{run: '[ "$LLVM_VERSION" = 22.1.7 ]'}]}}
)"},
        {file, 1, "one exact version"}}}
    };
    static constexpr std::array<WorkflowSample, 7> clean{
      {{file, "env: {SWIFT_VERSION: '${{ needs.tools.outputs.swift }}'}\n"},
       {file, "jobs: {j: {steps: [{name: 'npm install -g thing@4.5', run: 'true'}]}}\n"},
       {file, R"(jobs:
  j:
    steps:
      - name: >-
          npm install -g
          thing@4.5
        run: true
)"},
       {file, "jobs: {j: {steps: [{run: 'echo sudo apt-get install ninja-build'}]}}\n"},
       {file, "name: 'Documentation for ubuntu-99.00'\n"},
       {file, "name: 'Example of clang++ -O3 -c x.cpp'\n"},
       {file, R"(jobs: {j: {steps: [{run: "[ \"$LLVM_VERSION\" -ge 22 ]"}]}}
)"}}
    };
    static void Judge(const Facts& tree, Faults& faults);

  private:
    static void JudgeCopies(const Facts& tree, Faults& faults);
    static void JudgeOptions(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
