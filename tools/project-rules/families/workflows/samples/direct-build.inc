// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Fixture declarations included in the rule that executes them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#rule-coverage

    static constexpr auto workflow = ".github/workflows/build.yml";
    static constexpr auto action = ".github/actions/build/action.yml";
    static constexpr std::array<WorkflowSource, 1> script{
      {{"tools/planted-build.sh", "#!/bin/sh\n./scfa build dev\n"}}
    };
    static constexpr std::array<WorkflowSource, 1> echoScript{
      {{"tools/planted-build.sh", "#!/bin/sh\necho './scfa build dev'\n"}}
    };
    static constexpr std::string_view found = "builds or tests by itself";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 15> breaches{
      {{{workflow, "jobs: {j: {steps: [{run: 'cmake --build --preset linux-x64-play'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'cmake --preset linux-x64-play'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'cmake \"-DX=$Y\" -P cmake/x.cmake'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'x=$(ninja -t deps)'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'clang++ -O2 a.cpp'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'cargo test --locked'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: './gradlew assembleRelease'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'cd tools && go test ./...'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'bash ./tools/planted-build.sh'}]}}\n", script}, {workflow, 1, found}},
       {{workflow, R"(jobs:
  j:
    steps:
      - run: >-
          cmake
          --build out
)"},
        {workflow, 4, found}},
       {{action, "runs: {steps: [{run: 'ninja -C out'}]}\n"}, {action, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'if ! cmake --build out; then exit 1; fi'}]}}\n"}, {workflow, 1, found}},
       {{workflow, "jobs: {j: {steps: [{run: 'sudo cmake --build out'}]}}\n"}, {workflow, 1, found}},
       {{workflow, R"yaml(jobs: {j: {steps: [{run: 'out="$(ninja -t deps)"'}]}}
)yaml"},
        {workflow, 1, found}},
       {{workflow, R"(jobs: {j: {steps: [{run: "bash -c 'cmake --build out'"}]}}
)"},
        {workflow, 1, found}}}
    };
    static constexpr std::array<WorkflowSample, 8> clean{
      {{workflow, "jobs: {j: {steps: [{run: 'echo cmake --build'}]}}\n"},
       {workflow, "jobs: {j: {steps: [{name: 'cmake --build', run: './scfa check build --job linux'}]}}\n"},
       {action, "runs: {steps: [{run: 'cmake -P cmake/launch/job-tools.cmake'}]}\n"},
       {workflow, "jobs: {j: {steps: [{run: 'bash ./tools/planted-build.sh'}]}}\n", echoScript},
       {workflow, "jobs: {j: {steps: [{run: 'command -v cmake'}]}}\n"},
       {workflow, R"yaml(jobs: {j: {steps: [{run: "echo '$(ninja -t deps)'"}]}}
)yaml"},
       {workflow, R"(jobs: {j: {steps: [{run: "echo bash -c 'cmake --build out'"}]}}
)"},
       {workflow, R"(jobs: {j: {steps: [{run: 'bash -c "echo cmake --build out"'}]}}
)"}}
    };
