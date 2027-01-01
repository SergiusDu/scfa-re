// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Guards the compiled-cache sequence and the settings it passes to the build.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "inputs.h"

#include <array>

namespace architecture_check
{
  inline constexpr auto kCompiledProducer = ".github/actions/compiled/compiled.cmake";
  inline constexpr auto kCompiledConsumer = "cmake/launch/check-part.cmake";
  inline constexpr auto kCompiledSteps = "cmake/launch/steps.cmake"; ///< of `scfa build` and `scfa test`

  struct CompiledCacheOrder
  {
    using Facts = WorkflowTree;

    static constexpr std::string_view id = "workflow-compiled-cache";
    static constexpr auto workflow = ".github/workflows/linux-client.yml";
    static constexpr auto survey = ".github/workflows/cache-samples.yml";
    static constexpr auto nightly = ".github/workflows/nightly-release.yml";
    static constexpr std::string_view producer =
      R"(file(APPEND "$ENV{GITHUB_ENV}" "SCFA_CHECK_SETTINGS=${options}\n"))";
    static constexpr std::string_view consumer = R"(set(settings -C "$ENV{SCFA_CHECK_SETTINGS}"))";
    static constexpr std::string_view steps = R"(list(APPEND settings -C "$ENV{SCFA_CHECK_SETTINGS}"))";
    static constexpr std::string_view fiveJobs = R"(jobs:
  one: &job
    steps:
      - {'uses': '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - 'run': >-
          ./scfa check
          linux-client --job build-and-test
      - uses: $/.github/actions/compiled
        with: {part: linux-x64-dev, done: "true"}
  two: *job
  three: *job
  four: *job
  five: *job
)";
    static constexpr std::array<WorkflowSource, 3> settings{
      {{kCompiledProducer, producer}, {kCompiledConsumer, consumer}, {kCompiledSteps, steps}},
    };
    static constexpr std::array<WorkflowSource, 4> baseline{
      {{survey, fiveJobs}, {kCompiledProducer, producer}, {kCompiledConsumer, consumer}, {kCompiledSteps, steps}},
    };
    static constexpr std::array<WorkflowSource, 2> noProducer{
      {{kCompiledConsumer, consumer}, {kCompiledSteps, steps}},
    };
    static constexpr std::array<WorkflowSource, 2> noConsumer{
      {{kCompiledProducer, producer}, {kCompiledSteps, steps}},
    };
    static constexpr std::array<WorkflowSource, 2> noConsumerInSteps{
      {{kCompiledProducer, producer}, {kCompiledConsumer, consumer}},
    };
    static constexpr std::array<PlantedBreach<WorkflowSample>, 13> breaches{
      {{{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa check linux-client --job build-and-test'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
)",
         baseline},
        {workflow, 2, "it takes compiled code and does not end it"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - run: |
          echo 'good; ./scfa check linux-client --job build-and-test'
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
)",
         baseline},
        {workflow, 2, "nothing builds with what it takes"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - run: |
          ./scfa check linux-client
          --job build-and-test
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
)",
         baseline},
        {workflow, 2, "nothing builds with what it takes"}},
       {{survey, fiveJobs, noProducer}, {kCompiledProducer, 1, "a configure does not turn the cache on"}},
       {{survey, fiveJobs, noConsumer}, {kCompiledConsumer, 1, "a configure does not turn the cache on"}},
       {{survey, fiveJobs, noConsumerInSteps}, {kCompiledSteps, 1, "a configure does not turn the cache on"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa clean memory'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
)",
         baseline},
        {workflow, 2, "nothing builds with what it takes"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa test --help'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
)",
         baseline},
        {workflow, 2, "nothing builds with what it takes"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa check linux-client --job build-and-test'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
      - uses: $/.github/actions/save-cache
        with:
          path: ${{ steps.compiled.outputs.path }}
          key: compiled-linux-x64-release-${{ steps.compiled.outputs.version }}
)",
         baseline},
        {workflow, 2, "it saves under another name than it reads"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa check linux-client --job build-and-test'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
      - uses: $/.github/actions/save-cache
        with:
          path: tmp/compiled
          key: compiled-linux-x64-dev-${{ steps.compiled.outputs.version }}
)",
         baseline},
        {workflow, 2, "it saves other files than it reads"}},
       {{workflow,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa check linux-client --job build-and-test'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
      - uses: $/.github/actions/save-cache
        with:
          path: ${{ steps.compiled.outputs.path }}
          key: compiled-linux-x64-dev-${{ steps.compiled.outputs.version }}
      - 'run': 'ctest --test-dir a'
)",
         baseline},
        {workflow, 2, "it saves before its last check"}},
       {{nightly,
         R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev}}
      - {run: './scfa check linux-client --job build-and-test'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-dev, done: "true"}}
)",
         baseline},
        {nightly, 2, "it ships or proves what it compiles"}},
       {{.additional = settings}, {workflow, 1, "this rule no longer sees the jobs with compiled code"}}}
    };
    static constexpr std::array<WorkflowSample, 2> clean{
      {{survey, fiveJobs, settings},
       {workflow,
        R"(jobs:
  build:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-release}}
      - {run: './scfa build release'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-release, done: "true"}}
  tests:
    steps:
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-memory}}
      - {run: './scfa test memory'}
      - {uses: '$/.github/actions/compiled', with: {part: linux-x64-memory, done: "true"}}
)",
        baseline}}
    };


    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
