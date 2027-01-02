// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Each line of ctest that a workflow runs selects a test that some file registers.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  /** That ctest itself takes the other words shows only when it runs: tests/launch/CheckRules.cpp. */
  struct WorkflowTestNames
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-test-names";
    static constexpr auto path = "cmake/launch/checks/windows-commands.cmake";
    static constexpr auto tests = "cmake/tests/sim.cmake";
    static constexpr std::array<WorkflowSource, 1> registered{{{tests, R"(scfa_test(keyframe_file LABEL Core)
scfa_test(online LABEL Core PARTS 4)
scfa_add_test_in_parts(math_dump 8 program)
scfa_test_again(vulkan_library_of_the_variable OF keyframe_file)
scfa_test_binary(x87_visible PROGRAM scfa_x87_visible_tests LABEL Sim)
scfa_test_cmake(kept_edits LABEL Launch COMMAND -P kept-edits.cmake)
add_test(NAME launch_parts COMMAND program)
# scfa_test(gone LABEL Core)
message("scfa_test(said LABEL Core) stands in a text")
)"}}};
    static constexpr std::array<PlantedBreach<WorkflowSample>, 9> breaches{
      {{{path, "scfa_check_run(ctest --test-dir x --no-tests=error -R \"^gone$\")\n", registered},
        {path, 1, "no file registers a test for `^gone$`"}},
       {{path, "scfa_check_run(ctest --test-dir x --no-tests=error -R \"^said\")\n", registered},
        {path, 1, "no file registers a test for `^said`"}},
       {{path, "scfa_check_run(ctest --no-tests=error -R ^keyframe$)\n", registered},
        {path, 1, "no file registers a test for `^keyframe$`"}},
       {{path, "scfa_check_run(ctest --no-tests=error -R ^math_dump_x$)\n", registered},
        {path, 1, "no file registers a test for `^math_dump_x$`"}},
       {{path,
         R"(scfa_check_run(ctest --no-tests=error
  --tests-regex "^keyframe_file$|^gone$")
)",
         registered},
        {path, 1, "no file registers a test for `^gone$`"}},
       {{path, "scfa_check_run(ctest --no-tests=error -R \"key.*file\")\n", registered},
        {path, 1, "`key.*file` is no list of names"}},
       {{path, "scfa_check_run(ctest --test-dir x -R \"^keyframe_file$\")\n", registered},
        {path, 1, "ctest without --no-tests=error"}},
       {{path, "scfa_check_run(ctest --no-tests=errors -R \"^keyframe_file$\")\n", registered},
        {path, 1, "ctest without --no-tests=error"}},
       {{path, "scfa_check_run(cmake -P x.cmake)\n", registered},
        {"cmake/launch/checks", 1, "no line of ctest is left"}}}
    };
    static constexpr std::array<WorkflowSample, 1> clean{
      {{path,
        R"(# scfa_check_run(ctest -R "^gone$")
scfa_check_run(ctest --test-dir x --no-tests=error -L "^Launch$")
scfa_check_run(ctest --test-dir x --no-tests=error -R "^keyframe_file$")
scfa_check_run(ctest --test-dir x --no-tests=error -R "^x87_visible$|^kept_edits$")
scfa_check_run(ctest --no-tests=error -R "^online_4$|^math_dump_|^launch_parts$|^vulkan_library")
)",
        registered}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
