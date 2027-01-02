// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A job with a secret or a right to write starts in this repository alone, whatever starts it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowPrivilegedStart
  {
    using Facts = WorkflowFile;
    static constexpr std::string_view id = "workflow-privileged-start";
    static constexpr auto path = ".github/workflows/planted.yml";
    static constexpr auto benchmarkPath = ".github/workflows/benchmark-in-fork.yml";
    static constexpr auto renamedBenchmark = ".github/workflows/measure.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 39> breaches{
      {{{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {steps: [{run: x, env: {X: '${{ secrets.X }}'}}]}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {steps: [{run: x, env: {X: "${{ secrets['X'] }}"}}]}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {steps: [{run: x, env: {X: '${{ toJSON(secrets) }}'}}]}}
)"},
        {path, 3, "a secret, `secrets`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {steps: [{run: x, env: {X: '${{ SECRETS[matrix.name] }}'}}]}}
)"},
        {path, 3, "a secret, `secrets`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {env: {X: "prefix # ${{ secrets.X }}"}, steps: [{run: x}]}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {steps: [{run: x, env: {X: "${{ '}}' == '' || secrets.X }}"}}]}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
env: {X: '${{ secrets.X }}'}
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 4, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {steps: [{run: x}]}}
defaults: {run: {shell: "bash ${{ secrets.X }} {0}"}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs:
  j:
    env:
      X: |
        # ${{ secrets.X }}
    steps: [{run: x}]
)"},
        {path, 4, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs:
  j:
    steps:
      - run: >-
          publish
          --token ${{
          secrets.X }}
)"},
        {path, 4, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {container: {image: x, credentials: {username: x, password: '${{ secrets.X }}'}}, steps: [{run: x}]}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {uses: ./.github/workflows/called.yml, secrets: inherit}}
)"},
        {path, 3, "what the workflow `./.github/workflows/called.yml` is given"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {uses: owner/repo/.github/workflows/called.yml@ref}}
)"},
        {path, 3, "what the workflow"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {environment: deploy, steps: [{run: x}]}}
)"},
        {path, 3, "the environment `deploy`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {'environment': {url: x, name: deploy}, steps: [{run: x}]}}
)"},
        {path, 3, "the environment `deploy`"}},
       {{path, R"(on: [pull_request]
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 2, "nothing names them"}},
       {{path, R"(on: [pull_request]
permissions: write-all
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 3, "`write-all`"}},
       {{path, R"(on: [pull_request]
permissions: {"contents":"write"}
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 3, "`contents: write`"}},
       {{path, R"(on: [pull_request]
permissions:

  contents: write
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 5, "`contents: write`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs: {j: {permissions: write-all, steps: [{run: x}]}}
)"},
        {path, 3, "`write-all`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: read}
jobs:
  j:
    permissions:

     contents: read
     issues: write
    steps: [{run: x, env: {TOKEN: '${{ github.token }}'}}]
)"},
        {path, 4, "`issues: write`"}},
       {{path, R"(on: [pull_request]
permissions: &all {contents: write}
jobs: {j: {permissions: *all, steps: [{run: x}]}}
)"},
        {path, 3, "`contents: write`"}},
       {{path, R"(on: [pull_request]
permissions: {contents: '${{ inputs.right }}'}
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 3, "a right to write"}},
       {{path, R"(on: [pull_request_target]
permissions: {contents: read}
jobs: {j: {permissions: {pull-requests: write}, steps: [{run: x}]}}
)"},
        {path, 3, "`pull-requests: write`"}},
       {{path, R"(on: {workflow_run: {workflows: [Example], types: [completed]}}
permissions: {contents: read}
jobs: {j: {steps: [{run: x, env: {X: "${{ secrets['X'] }}"}}]}}
)"},
        {path, 3, "a secret, `secrets.x`"}},
       // A push starts it in a fork as well.
       {{path, R"(on: {push: {}, schedule: [{cron: '0 0 * * *'}]}
permissions: {contents: write}
jobs: {j: {steps: [{run: x}]}}
)"},
        {path, 3, "`contents: write`"}},
       {{path, R"(on: [workflow_dispatch]
permissions: {contents: write}
jobs:
  j:
    if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'
)"},
        {path, 5, "can start in a fork"}},
       {{path, R"(on: [push]
permissions: {contents: write}
jobs: {j: {if: "github.repository == 'Draiget/scfa-re' && inputs.a || github.ref == 'refs/heads/master'"}}
)"},
        {path, 3, "can start in a fork"}},
       {{path, R"(on: [push]
permissions: {contents: write}
jobs: {j: {if: "github.repository != 'somebody/scfa-re'"}}
)"},
        {path, 3, "can start in a fork"}},
       {{path, R"(on: [push]
permissions: {contents: write}
jobs:
  j:
    if: ${{ !(github.repository == 'Draiget/scfa-re') }}
)"},
        {path, 5, "can start in a fork"}},
       // The line break behind the brackets makes a text of it, and a text is always true.
       {{path, R"(on: [push]
permissions: {contents: write}
jobs:
  j:
    if: >
      ${{ github.repository == 'Draiget/scfa-re' }}
)"},
        {path, 5, "can start in a fork"}},
       {{path, R"(on: [push]
permissions: {contents: write}
jobs: {j: {if: "${{ github.repository == 'Draiget/scfa-re' }} && true"}}
)"},
        {path, 3, "can start in a fork"}},
       // It asks more than can be tried, so it counts as one that holds.
       {{path, R"(on: [push]
permissions: {contents: write}
jobs:
  j:
    if: >-
      github.repository == 'Draiget/scfa-re' && (inputs.a || inputs.b || inputs.c || inputs.d || inputs.e || inputs.f
      || inputs.g || inputs.h || inputs.i || inputs.j || inputs.k || inputs.l || inputs.m || inputs.n || inputs.o
      || inputs.p || inputs.q)
)"},
        {path, 5, "can start in a fork"}},
       // Said by the job itself: another job's condition is changed without a look at this one.
       {{path, R"(on: [push]
permissions: {contents: write}
jobs:
  first: {if: github.repository == 'Draiget/scfa-re'}
  j: {needs: first}
)"},
        {path, 5, "can start in a fork"}},
       {{benchmarkPath, "permissions: write-all\njobs: {j: {permissions: {contents: read}, steps: [{run: x}]}}\n"},
        {benchmarkPath, 1, "workflow-wide permissions must be empty"}},
       {{benchmarkPath, "jobs: {j: {permissions: {contents: read}, steps: [{run: x}]}}\n"},
        {benchmarkPath, 1, "workflow-wide permissions must be empty"}},
       {{renamedBenchmark, R"(permissions: {}
jobs:
  measure:
    if: github.repository == 'Draiget/scfa-re'
    permissions: {contents: write}
    steps: [{run: 'sh ./scfa benchmark --asked-by-commit --measure out'}]
)"},
        {renamedBenchmark, 5, "a right to write"}},
       {{renamedBenchmark, R"(permissions: {}
jobs:
  measure:
    if: github.repository == 'Draiget/scfa-re'
    steps:
      - run: .\scfa.cmd benchmark --asked-by-commit --measure out
        env: {DATA: "${{ secrets['DATA'] }}"}
)"},
        {renamedBenchmark, 7, "a secret"}},
       {{benchmarkPath, R"(permissions: {}
jobs:
  measure:
    if: github.repository == 'Draiget/scfa-re'
    uses: ./.github/workflows/called.yml
    secrets: inherit
)"},
        {benchmarkPath, 5, "what the workflow"}}}
    };
    static constexpr std::array<WorkflowSample, 8> clean{
      {{path, R"(on: [pull_request, workflow_dispatch]
permissions: write-all
jobs: {j: {permissions: read-all, steps: [{run: x, env: {TOKEN: '${{ github.token }}'}}]}}
)"},
       {path, R"(on: [push]
permissions: write-all
jobs:
  plain: {if: github.repository == 'Draiget/scfa-re'}
  brackets: {if: "${{ (github.repository == 'Draiget/scfa-re') }}"}
  other-order: {if: "!cancelled() && github.event_name != 'x' && 'draiget/SCFA-RE' == github['repository']"}
  inside: {if: "(failure() || inputs.publish) && github.repository == 'Draiget/scfa-re'"}
  each-way: {if: "github.repository == 'Draiget/scfa-re' && inputs.a || inputs.b && github.repository == 'Draiget/scfa-re'"}
  twice-not:
    if: ${{ !(github.repository != 'Draiget/scfa-re' || cancelled()) }}
  folded:
    "if": >-
      github.repository == 'Draiget/scfa-re'
      && github.ref == 'refs/heads/master'
)"},
       {path, R"(on: [pull_request]
permissions: &none {}
jobs:
  j:
    permissions: *none
    # A comment may name ${{ secrets.X }}.
    steps: [{name: 'secrets.X, permissions: write-all', run: "echo ${{ 'secrets.X' }} ${{ matrix.secrets }}"}]
)"},
       {path, R"(on: [push]
permissions: {contents: read}
jobs: {j: {permissions: {contents: read, issues: none}, steps: [{run: x}]}}
)"},
       {path, R"(on: [pull_request]
permissions: read-all
jobs: {j: {steps: [{uses: 'owner/action@ref', with: {environment: x, uses: x, permissions: write-all}}]}}
)"},
       {".github/actions/example/action.yml",
        "runs: {using: composite, steps: [{run: 'echo ${{ inputs.token }}', shell: bash}]}\n"},
       {benchmarkPath, R"(permissions: {}
jobs: {measure: {permissions: {contents: read}, steps: [{run: './scfa benchmark --measure out'}]}}
)"},
       {renamedBenchmark,
        "permissions: write-all\njobs: {j: {if: github.repository == 'Draiget/scfa-re', steps: [{run: 'echo scfa "
        "benchmark'}]}}\n"}}
    };

    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
