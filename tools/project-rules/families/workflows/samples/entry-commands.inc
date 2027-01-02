// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Fixture declarations included in the rule that executes them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#rule-coverage

    static constexpr std::string_view path = ".github/workflows/command-plant.yml";
    static constexpr std::array<WorkflowSource, 5> catalog{
      {{"cmake/launch/commands/build.cmake", ""},
       {"cmake/launch/commands/play.cmake", ""},
       {"cmake/launch/commands/test.cmake", ""},
       {"cmake/launch/commands/perf.cmake", ""},
       {"cmake/settings/parts.cmake", "scfa_how(dev daily)\nscfa_part(game game)\nscfa_only(perf release)\n"}}
    };
    static constexpr std::array<PlantedBreach<WorkflowSample>, 6> breaches{
      {{{path, "jobs: {j: {steps: [{run: 'sh ./scfa release --list'}]}}\n", catalog}, {path, 1, "no command release"}},
       {{path, "jobs: {j: {steps: [{run: 'scfa release --list'}]}}\n", catalog}, {path, 1, "no command release"}},
       {{path, "jobs: {j: {steps: [{run: './scfa --quiet play'}]}}\n", catalog}, {path, 1, "play needs to know how"}},
       {{path, "jobs: {j: {steps: [{run: './scfa test -R lua'}]}}\n", catalog}, {path, 1, "test needs to know how"}},
       {{path, "jobs: {j: {steps: [{run: './scfa test dev moon'}]}}\n", catalog}, {path, 1, "no part moon"}},
       {{path, "jobs: {j: {steps: [{run: './scfa perf release'}]}}\n", catalog}, {path, 1, "no part release"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path, "jobs: {j: {steps: [{run: 'echo ./scfa release --list'}]}}\n", catalog},
       {path, "jobs: {j: {steps: [{run: './scfa --quiet test dev game'}]}}\n", catalog},
       {path, "jobs: {j: {steps: [{run: './scfa play $KIND'}]}}\n", catalog}}
    };
