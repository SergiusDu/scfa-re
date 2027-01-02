// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The workflow that looks at the others, and runs the tests of tests/launch, does so for each pull request.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  /**
   * The other way round, cmake/launch/check-files.cmake fails when these rules or tests no longer run.
   *
   * A list of paths would have to name every file that a rule reads: a pull request that changed only a workflow, a
   * guide or the mode of a script started none of them (https://github.com/Draiget/scfa-re/issues/825).
   */
  struct WorkflowCheckGuard
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-check-guard";
    static constexpr auto path = ".github/workflows/check-files.yml";
    static constexpr auto part = "cmake/launch/checks/check-files.cmake";
    static constexpr std::array<WorkflowSource, 1> whole{{{part, R"(include_guard()
function(scfa_run_check_recipe)
  scfa_check_job(files)
  scfa_check_run(cmake -P cmake/launch/check-rules.cmake)
  scfa_check_run(cmake -P cmake/launch/check-files.cmake)
  scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)
  scfa_check_job(rules)
  scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -LE "^Engine$")
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> withoutRules{{{part, R"(include_guard()
function(scfa_run_check_recipe)
  scfa_check_job(files)
  scfa_check_run(cmake -P cmake/launch/check-files.cmake)
  scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)
  scfa_check_job(rules)
  scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -LE "^Engine$")
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> withoutProof{{{part, R"(include_guard()
function(scfa_run_check_recipe)
  scfa_check_job(files)
  scfa_check_run(cmake -P cmake/launch/check-rules.cmake)
  scfa_check_run(cmake -P cmake/launch/check-files.cmake)
  # scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)
  scfa_check_job(rules)
  scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -LE "^Engine$")
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> inTheOtherJob{{{part, R"(include_guard()
function(scfa_run_check_recipe)
  scfa_check_job(files)
  scfa_check_run(cmake -P cmake/launch/check-rules.cmake)
  scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)
  scfa_check_job(rules)
  scfa_check_run(cmake -P cmake/launch/check-files.cmake)
  scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -LE "^Engine$")
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> fewerTests{{{part, R"(include_guard()
function(scfa_run_check_recipe)
  scfa_check_job(files)
  scfa_check_run(cmake -P cmake/launch/check-rules.cmake)
  scfa_check_run(cmake -P cmake/launch/check-files.cmake)
  scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)
  scfa_check_job(rules)
  scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error --parallel "${SCFA_CHECK_JOBS}" --timeout 1000000000 -LE "^Engine$" -E launch)
endfunction()
)"}}};
    static constexpr std::array<PlantedBreach<WorkflowSample>, 25> breaches{
      {{{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         withoutProof},
        {part, 1, "no longer runs cmake -DPROVE=ON -P"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         withoutRules},
        {part, 1, "no longer runs cmake -P cmake/launch/check-rules.cmake"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         inTheOtherJob},
        {part, 1, "no longer runs cmake -P cmake/launch/check-files.cmake"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         fewerTests},
        {part, 1, "no longer runs ctest"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files}]}, rules: {steps: [{run: 'true'}]}}
)",
         whole},
        {path, 1, "no workflow runs `./scfa check check-files --job rules`"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{name: ./scfa check check-files --job files}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "no workflow runs `./scfa check check-files --job files`"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files || true}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "no workflow runs `./scfa check check-files --job files`"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: "./scfa check check-files --job files\ntrue"}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "no workflow runs `./scfa check check-files --job files`"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files;true}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "no workflow runs `./scfa check check-files --job files`"}},
       {{path,
         R"(on: [pull_request]
jobs: {files: {steps: [{run: "# ./scfa check check-files --job files"}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "no workflow runs `./scfa check check-files --job files`"}},
       {{path,
         R"(on: {pull_request: {paths: ['src/**']}}
jobs: {files: {steps: [{run: ./scfa check check-files --job files}, {run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "`paths` keeps pull requests from it"}},
       {{path,
         R"(on:
  pull_request:
    "paths-ignore":
      - docs/**
jobs: {files: {steps: [{run: ./scfa check check-files --job files}, {run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 3, "`paths-ignore` keeps pull requests from it"}},
       {{path,
         R"(on: {pull_request: {branches: [master]}}
jobs: {files: {steps: [{run: ./scfa check check-files --job files}, {run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "`branches` keeps pull requests from it"}},
       {{path,
         R"(on: {pull_request: {types: [labeled]}}
jobs: {files: {steps: [{run: ./scfa check check-files --job files}, {run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "`types` keeps pull requests from it"}},
       {{path,
         R"(on: {schedule: [{cron: '0 0 * * *'}]}
jobs: {files: {steps: [{run: ./scfa check check-files --job files}, {run: ./scfa check check-files --job rules}]}}
)",
         whole},
        {path, 1, "no pull request starts it"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {if: false, steps: [{run: ./scfa check check-files --job rules}]}
)",
         whole},
        {path, 4, "the job `rules` can be left out"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {if: github.actor == 'somebody', steps: [{run: ./scfa check check-files --job rules}]}
)",
         whole},
        {path, 4, "the job `rules` can be left out"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules:
    'if': >-
      github.event_name == 'workflow_dispatch'
    steps: [{run: ./scfa check check-files --job rules}]
)",
         whole},
        {path, 5, "the job `rules` can be left out"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {if: github.event_name != 'pull_request'}
  rules: {needs: files, steps: [{run: ./scfa check check-files --job rules}, {run: ./scfa check check-files --job files}]}
)",
         whole},
        {path, 4, "the job `rules` can be left out"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {steps: [{run: ./scfa check check-files --job rules, if: steps.a.outputs.b}]}
)",
         whole},
        {path, 4, "the step can be left out"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {continue-on-error: true, steps: [{run: ./scfa check check-files --job rules}]}
)",
         whole},
        {path, 4, "`continue-on-error` hides that it failed"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {steps: [{run: ./scfa check check-files --job rules, "continue-on-error": '${{ inputs.a }}'}]}
)",
         whole},
        {path, 4, "`continue-on-error` hides that it failed"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {steps: [{run: ./scfa check check-files --job rules, shell: 'bash {0} || true'}]}
)",
         whole},
        {path, 4, "the shell `bash {0} || true` can hide that it failed"}},
       {{path,
         R"(on: [pull_request]
jobs:
  files: {steps: [{run: ./scfa check check-files --job files}]}
  rules: {defaults: {run: {shell: 'true {0}'}}, steps: [{run: ./scfa check check-files --job rules}]}
)",
         whole},
        {path, 4, "the shell `true {0}` can hide that it failed"}},
       {{path,
         R"(on: [pull_request]
defaults: {run: {shell: 'true {0}'}}
jobs:
  files: {steps: [{run: ./scfa check check-files --job files, shell: sh}, {run: ./scfa check check-files --job rules}]}
)",
         whole},
        {path, 2, "the shell `true {0}` can hide that it failed"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path,
        R"(on: [push, pull_request]
jobs: {files: {steps: [{run: ./scfa check check-files --job files}]}, rules: {steps: [{run: ./scfa check check-files --job rules}]}}
)",
        whole},
       {path,
        R"(on:
  pull_request:
    # paths: ['src/**']
  workflow_dispatch:
defaults: {run: {shell: bash}}
jobs:
  files:
    if: ${{ github.event_name == 'workflow_dispatch' || github.repository == 'Draiget/scfa-re' }}
    continue-on-error: false
    steps:
      - {run: 'echo first', if: github.event_name == 'push', continue-on-error: true}
      - name: Files
        if: ${{ !cancelled() }}
        run: >
          ./scfa check check-files
          --job files
  rules:
    needs: files
    steps: [{"run": '"./scfa" check check-files --job rules'}]
  other: {if: false}
)",
        whole},
       {path,
        R"(on: {pull_request: {}}
jobs: {files: {steps: [{run: ./scfa check check-files --job files}, {run: ./scfa check check-files --job rules}]}}
)",
        whole}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
