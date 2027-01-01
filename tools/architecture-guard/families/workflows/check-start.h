// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A check of a pull request runs for each one here, and in a fork for whoever starts it by hand.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowCheckStart
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-check-start";

    /** The one that plans by the graphs that this repository's builds of master keep. A fork has none, so its plan
     * there would always be everything. */
    static constexpr std::string_view hereAloneOnPurpose = ".github/workflows/change-plan.yml";

    static constexpr auto path = ".github/workflows/netmodel.yml";
    static constexpr std::array<WorkflowSource, 1> owner{{{kCheckCondition, R"(function(scfa_check_condition out)
  set(${out} "github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'" PARENT_SCOPE)
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> byHandAlone{{{kCheckCondition, R"(function(scfa_check_condition out)
  set(${out} "github.event_name == 'workflow_dispatch'" PARENT_SCOPE)
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> nobody{{{kCheckCondition, R"(function(scfa_check_condition out)
  set(${out} "false" PARENT_SCOPE)
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> byPush{{{kCheckCondition, R"(function(scfa_check_condition out)
  set(${out} "github.repository == 'Draiget/scfa-re' || github.event_name == 'push'" PARENT_SCOPE)
endfunction()
)"}}};
    static constexpr std::array<WorkflowSource, 1> twoAnswers{{{kCheckCondition, R"(function(scfa_check_condition out)
  set(${out} "github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'" PARENT_SCOPE)
  set(${out} "true" PARENT_SCOPE)
endfunction()
)"}}};
    static constexpr std::array<PlantedBreach<WorkflowSample>, 19> breaches{
      {{{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: github.repository == 'Draiget/scfa-re'
)",
         owner},
        {path, 5, "nobody can start it by hand in a fork"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    runs-on: ubuntu-latest
)",
         owner},
        {path, 4, "starts in a fork by itself"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check: {if: false}
)",
         owner},
        {path, 4, "`pull_request` does not start it here"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch') && false
)",
         owner},
        {path, 5, "`pull_request` does not start it here"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch' || true
)",
         owner},
        {path, 5, "starts in a fork by itself"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  build:
    if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'
  test:
    needs: build
    # Without brackets a start by hand alone is asked for the parts.
    if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch' && needs.build.outputs.parts != '[]'
)",
         owner},
        {path, 9, "asks one run for more than another"}},
       // It would check only what has failed already.
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: failure() && (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch')
)",
         owner},
        {path, 5, "`pull_request` does not start it here"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch') && github.actor != 'x'
)",
         owner},
        {path, 5, "asks for `github.actor`"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch') && needs.build.result != 'x'
)",
         owner},
        {path, 5, "asks for `needs.build.result`"}},
       // The line break behind the brackets makes a text of it, and a text is always true.
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: |
      ${{ github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch' }}
)",
         owner},
        {path, 5, "starts in a fork by itself"}},
       {{path,
         R"(on: {pull_request: {}, repository_dispatch: {}}
permissions: {contents: read}
jobs:
  check:
    if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'
)",
         owner},
        {path, 1, "nobody can start its checks by hand"}},
       {{path,
         R"(on: [pull_request]
permissions: {contents: read}
jobs:
  check:
    if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'
)",
         owner},
        {path, 1, "nobody can start its checks by hand"}},
       {{path,
         R"("on": {'pull_request': , "workflow_dispatch": }
permissions: {contents: read}
jobs:
  pages:
    if: github.repository == 'Draiget/scfa-re'
    permissions: {pages: write}
  links: {needs: [pages]}
)",
         owner},
        {path, 7, "waits for `pages`"}},
       {{path,
         R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs:
  pages:
    if: github.repository == 'Draiget/scfa-re'
    environment: pages
  links:
    needs: pages
    if: always() && (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch')
)",
         owner},
        {path, 9, "waits for `pages`"}},
       {{{}, {}, byHandAlone}, {kCheckCondition, 2, "who may start a check"}},
       {{{}, {}, nobody}, {kCheckCondition, 2, "who may start a check"}},
       {{{}, {}, byPush}, {kCheckCondition, 2, "who may start a check"}},
       {{{}, {}, twoAnswers}, {kCheckCondition, 1, "who may start a check"}},
       {{}, {kCheckCondition, 1, "who may start a check"}}}
    };
    static constexpr std::array<WorkflowSample, 4> clean{
      {{path,
        R"(on: [pull_request, workflow_dispatch]
permissions: {contents: read}
jobs:
  owner: {if: &who "github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'"}
  alias: {'if': *who}
  # if: false
  other-order:
    if: ${{ github.event_name == 'workflow_dispatch' || github['repository'] == 'draiget/scfa-re' }}
  folded:
    if: >
      github.repository == 'Draiget/scfa-re' ||
      (github.event_name == 'workflow_dispatch')
  after: {needs: owner}
  asks: {needs: [owner], if: needs.owner.outputs.kinds != ''}
  both:
    needs: [owner]
    if: (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch') && needs.owner.outputs.parts != '[]'
  not-cancelled:
    if: ${{ !cancelled() && (github.event_name == 'workflow_dispatch' || github.repository == 'Draiget/scfa-re') }}
  whatever-it-says:
    needs: [owner]
    if: always() && (github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch')
)",
        owner},
       {path,
        R"(on: {push: {}}
permissions: {contents: read}
jobs: {check: {if: github.ref == 'refs/heads/master'}}
)",
        owner},
       {path,
        R"(on: {pull_request: {}}
permissions: {contents: read}
jobs: {writes: {if: github.repository == 'Draiget/scfa-re', permissions: {issues: write}}}
)",
        owner},
       {hereAloneOnPurpose,
        R"(on: {pull_request: {}, workflow_dispatch: {}}
permissions: {contents: read}
jobs: {plan: {if: github.repository == 'Draiget/scfa-re'}}
)",
        owner}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
