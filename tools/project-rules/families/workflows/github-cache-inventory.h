// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Workflow cache rules and their examples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "inputs.h"

#include <array>

namespace architecture_check
{
  inline constexpr std::string_view kSaveCacheFolder = ".github/actions/save-cache";

  inline bool SavesCache(
    const WorkflowStep& step
  )
  {
    return LocalWorkflowAction(step) == kSaveCacheFolder;
  }

  inline bool RestoresCache(
    const WorkflowStep& step
  )
  {
    return step.uses && step.uses->text.starts_with("actions/cache/restore@");
  }

  inline std::string_view CacheKeyPrefix(
    std::string_view key
  )
  {
    return key.substr(0, key.find("${{"));
  }

  struct CacheStores
  {
    using Facts = WorkflowTree;

    static constexpr std::string_view id = "workflow-cache-stores";
    static constexpr std::string_view workflow = ".github/workflows/cache.yml";
    static constexpr std::string_view saves = R"(jobs:
  cache:
    steps:
      - uses: $/.github/actions/save-cache
        with:
          key: deps-${{ inputs.version }}
)";
    static constexpr std::string_view savesAndDeletes = R"(name: Cache
jobs:
  cache:
    steps:
      - if: github.event_name == 'push'
        uses: $/.github/actions/save-cache
        with: {key: 'deps-${{ inputs.version }}'}
      - if: github.event_name == 'push'
        uses: $/.github/actions/replaced-entries
)";
    static constexpr std::string_view deletesAndSaves = R"(name: Cache
jobs:
  cache:
    steps:
      - if: github.event_name == 'push'
        uses: $/.github/actions/replaced-entries
        with: {key-about-to-be-saved: 'deps-${{ inputs.version }}'}
      - if: github.event_name == 'push'
        uses: $/.github/actions/save-cache
        with: {key: 'deps-${{ inputs.version }}'}
)";
    static constexpr std::string_view named = R"(name: Cache
jobs: {cache: {steps: [{uses: '$/.github/actions/save-cache', with: {key: deps-}}]}}
)";
    static constexpr std::string_view replacedRow =
      R"re(scfa_cache_kind(deps- WRITER cache.yml MOST 200 NEWEST_OF "^deps-"))re";
    static constexpr std::string_view behindRow =
      R"re(scfa_cache_kind(deps- WRITER cache.yml MOST 10000 NEWEST_OF "^deps-" TWICE 240))re";
    static constexpr std::string_view beforeRow =
      R"re(scfa_cache_kind(deps- WRITER cache.yml MOST 10240 NEWEST_OF "^deps-" TWICE 0))re";
    static constexpr std::string_view entriesRun = ".github/workflows/cache-entries.yml";
    static constexpr std::string_view deletesBehindCache = R"(on: {workflow_run: {workflows: [Other, "Cache"]}}
jobs: {replaced: {steps: [{uses: '$/.github/actions/replaced-entries'}]}}
)";
    static constexpr std::string_view sizeAction = ".github/actions/size/action.yml";
    static constexpr std::string_view savesSize = R"(runs:
  using: composite
  steps: [{uses: '$/.github/actions/save-cache', with: {key: 'size-${{ inputs.name }}'}}]
)";
    static constexpr std::string_view takesSize =
      "jobs: {build: {steps: [{uses: '$/.github/actions/size', with: {name: a}}]}}\n";

    static constexpr std::array<WorkflowSource, 1> oversized{
      {{kCacheStores, "scfa_cache_kind(deps- WRITER cache.yml MOST 10241)\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> oversizedWithNew{
      {{kCacheStores, R"re(scfa_cache_kind(deps- WRITER cache.yml MOST 5121 NEWEST_OF "^deps-"))re"},
       {entriesRun, deletesBehindCache}}
    };
    static constexpr std::array<WorkflowSource, 1> invalid{{{kCacheStores, "scfa_cache_kind(deps- MOST 200)\n"}}};
    static constexpr std::array<WorkflowSource, 1> otherCommand{{{kCacheStores, "set(deps 200)\n"}}};
    static constexpr std::array<WorkflowSource, 1> matchesNothing{
      {{kCacheStores, R"re(scfa_cache_kind(deps- WRITER cache.yml MOST 200 NEWEST_OF "^dep-"))re"}}
    };
    static constexpr std::array<WorkflowSource, 1> unused{
      {{kCacheStores, "scfa_cache_kind(old- WRITER cache.yml MOST 1)\n"}}
    };
    static constexpr std::array<WorkflowSource, 1> matching{
      {{kCacheStores, "scfa_cache_kind(deps- WRITER cache.yml MOST 200)\n"}}
    };
    static constexpr std::array<WorkflowSource, 1> tooManyWriters{
      {{kCacheStores, "scfa_cache_kind(deps- WRITER cache.yml\n  other.yml MOST 200)\n"}}
    };
    static constexpr std::array<WorkflowSource, 3> writerThroughActionMissing{
      {{kCacheStores, "\nscfa_cache_kind(size- WRITER cache.yml MOST 1)\n"},
       {sizeAction, savesSize},
       {".github/workflows/other.yml", takesSize}}
    };
    static constexpr std::array<WorkflowSource, 3> writersThroughAction{
      {{kCacheStores, "scfa_cache_kind(size- WRITER other.yml cache.yml MOST 1)\n"},
       {sizeAction, savesSize},
       {".github/workflows/other.yml", takesSize}}
    };
    static constexpr std::array<WorkflowSource, 2> replacedByNobody{
      {{kCacheStores, replacedRow}, {entriesRun, R"(name: Entries
on: {workflow_run: {workflows: [Other]}}
jobs: {replaced: {steps: [{uses: '$/.github/actions/replaced-entries'}]}}
)"}}
    };
    static constexpr std::array<WorkflowSource, 2> replacedInName{
      {{kCacheStores, replacedRow},
       {entriesRun, "on: {workflow_run: {workflows: [Cache]}}\njobs: {replaced: {steps: [{run: true}]}}\n"}}
    };
    static constexpr std::array<WorkflowSource, 2> replacedBehindRun{
      {{kCacheStores, replacedRow}, {entriesRun, deletesBehindCache}}
    };
    static constexpr std::array<WorkflowSource, 1> replacedInItsRun{{{kCacheStores, replacedRow}}};
    static constexpr std::array<WorkflowSource, 1> twiceMoreThanMost{
      {{kCacheStores, R"re(scfa_cache_kind(deps- WRITER cache.yml MOST 200 NEWEST_OF "^deps-" TWICE 201))re"}}
    };
    static constexpr std::array<WorkflowSource, 1> behind{{{kCacheStores, behindRow}}};
    static constexpr std::array<WorkflowSource, 1> before{{{kCacheStores, beforeRow}}};
    static constexpr std::array<PlantedBreach<WorkflowSample>, 20> breaches{
      {{{workflow, saves, oversized}, {kCacheStores, 1, "its rows take 10241 MB"}},
       {{workflow, named, oversizedWithNew}, {kCacheStores, 1, "its rows take 10242 MB"}},
       {{.additional = invalid}, {kCacheStores, 1, "not a row of its own"}},
       {{.additional = otherCommand}, {kCacheStores, 1, "not a row of its own"}},
       {{.additional = matchesNothing}, {kCacheStores, 1, "not a row of its own"}},
       {{workflow, saves, tooManyWriters}, {kCacheStores, 1, "the row of deps- names other workflows than save it"}},
       {{workflow, takesSize, writerThroughActionMissing},
        {kCacheStores, 2, "the row of size- names other workflows than save it"}},
       {{workflow, named, replacedByNobody}, {entriesRun, 2, "nothing deletes what Cache replaced"}},
       {{workflow, named, replacedInName}, {entriesRun, 1, "nothing deletes what Cache replaced"}},
       {{workflow, savesAndDeletes, twiceMoreThanMost}, {kCacheStores, 1, "more of deps- lies there twice than once"}},
       {{workflow, deletesAndSaves, behind},
        {workflow, 9, "no step deletes the old entry of deps- right behind its save"}},
       {{workflow,
         R"(jobs:
  cache: {steps: [{uses: '$/.github/actions/save-cache', with: {key: deps-}}]}
  replaced: {steps: [{uses: '$/.github/actions/replaced-entries'}]}
)",
         behind},
        {workflow, 2, "no step deletes the old entry of deps- right behind its save"}},
       {{workflow, savesAndDeletes, before},
        {workflow, 6, "no step deletes the old entry of deps- right before its save"}},
       {{workflow,
         R"(jobs:
  cache:
    steps:
      - {uses: '$/.github/actions/replaced-entries', with: {key-about-to-be-saved: 'deps-${{ inputs.old }}'}}
      - {uses: '$/.github/actions/save-cache', with: {key: 'deps-${{ inputs.version }}'}}
)",
         before},
        {workflow, 5, "no step deletes the old entry of deps- right before its save"}},
       {{workflow,
         R"(jobs:
  cache:
    steps:
      - {uses: '$/.github/actions/replaced-entries', with: {key-about-to-be-saved: deps-}}
      - {if: success(), uses: '$/.github/actions/save-cache', with: {key: deps-}}
)",
         before},
        {workflow, 5, "no step deletes the old entry of deps- right before its save"}},
       {{.additional = unused}, {kCacheStores, 1, "no step saves old-"}},
       {{workflow, saves}, {workflow, 4, "deps- has no row"}},
       {{workflow, "jobs: {cache: {steps: [{'uses': '$/.github/actions/save-cache', with: {key: unknown-}}]}}"},
        {workflow, 1, "unknown- has no row"}},
       {{workflow, R"(key: &key unknown-
jobs:
  cache:
    steps:
      - uses: $/.github/actions/save-cache
        with:
          key: *key
)"},
        {workflow, 5, "unknown- has no row"}},
       {{workflow, R"(jobs:
  cache:
    steps:
      - uses: $/.github/actions/save-cache # cache budget applies here too
        with:
          key: |-
            unknown-${{ inputs.version }}
)"},
        {workflow, 4, "unknown- has no row"}}}
    };
    static constexpr std::array<WorkflowSample, 7> clean{
      {{workflow, saves, matching},
       {workflow, takesSize, writersThroughAction},
       {workflow, named, replacedBehindRun},
       {workflow, savesAndDeletes, replacedInItsRun},
       {workflow, savesAndDeletes, behind},
       {workflow, deletesAndSaves, before},
       {workflow,
        R"(jobs:
  cache:
    steps:
      - uses: $/.github/actions/save-cache
        with:
          'key': >-
            deps-${{ inputs.version }}
      - run: 'echo "uses: $/.github/actions/save-cache"'
)",
        matching}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };

  struct WorkflowCacheModes
  {
    using Facts = WorkflowTree;

    static constexpr std::string_view id = "workflow-cache-mode";
    static constexpr std::string_view workflow = ".github/workflows/cache.yml";
    static constexpr std::string_view restoreAction = ".github/actions/restore/action.yml";
    static constexpr std::array<WorkflowSource, 1> restores{{
      {restoreAction, "runs: {using: composite, steps: [{uses: 'actions/cache/restore@version'}]}"},
    }};
    static constexpr std::array<PlantedBreach<WorkflowSample>, 11> breaches{
      {{{workflow, "on: push\njobs: {cache: {}}\n"}, {workflow, 1, "it states no cache mode"}},
       {{workflow, "on: push\ncache-mode: write\njobs: {cache: {cache-mode: none}}\n"},
        {workflow, 2, "it lets every job write the cache"}},
       {{workflow,
         R"(on: push
cache-mode: read
jobs:
  cache:
    cache-mode: write-only
    steps: [{uses: '$/.github/actions/restore'}]
)",
         restores},
        {workflow, 5, "it has the cache mode \"write-only\""}},
       {{workflow,
         R"(on: push
cache-mode: read
jobs: {cache: {'cache-mode': 'read', steps: [{uses: '$/.github/actions/restore'}]}}
)",
         restores},
        {workflow, 3, "it has the cache mode \"'read'\""}},
       {{workflow, "on: push\ncache-mode: read\njobs: {cache: {steps: [{run: true}]}}\n"},
        {workflow, 2, "its cache mode does not fit its jobs"}},
       {{workflow, R"('on': [push]
'cache-mode': read
'jobs': {cache: {'cache-mode': none, steps: [{uses: actions/cache/restore@version}]}}
)"},
        {workflow, 3, "reads the cache without the right to"}},
       {{workflow, R"(on: push
cache-mode: read
jobs: {cache: {steps: [{uses: '$/.github/actions/save-cache'}]}}
)"},
        {workflow, 3, "saves in the cache without the right to"}},
       {{workflow, R"(on: push
cache-mode: read
jobs: {cache: {cache-mode: write, steps: [{uses: actions/cache/restore@version}]}}
)"},
        {workflow, 3, "may write the cache and does not save"}},
       {{workflow, R"(on: push
cache-mode: read
jobs:
  cache:
    cache-mode: write
    steps:
      - uses: actions/checkout@version
        with: {'ref': refs/heads/other}
      - uses: $/.github/actions/save-cache
)"},
        {workflow, 4, "may write the cache and names a commit"}},
       {{workflow, R"('on': [push, 'issues']
cache-mode: read
jobs: {cache: {cache-mode: write, steps: [{uses: '$/.github/actions/save-cache'}]}}
)"},
        {workflow, 3, "may write the cache in a run by issues"}},
       {{workflow, "on: push\ncache-mode: none\njobs: {}\n"},
        {workflow, 1, "its jobs stand in a form that this rule cannot read"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{workflow, R"('on': [push, workflow_dispatch]
'cache-mode': read
'jobs': {cache: {'cache-mode': write, steps: [{uses: '$/.github/actions/save-cache'}]}}
)"},
       {workflow,
        R"(mode: &mode read
on: push
cache-mode: *mode # the mode comes from the anchor
jobs: {cache: {steps: [{uses: '$/.github/actions/restore'}]}}
)",
        restores},
       {workflow,
        "on: push\ncache-mode: none\njobs: {cache: {steps: [{run: 'echo actions/cache/restore@version'}]}}\n"}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
