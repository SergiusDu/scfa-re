// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "Rules.h"
#include "tools/architecture-guard/families/workflows/commands.h"
#include "tools/architecture-guard/readers/read-expression.h"
#include "tools/architecture-guard/readers/read-workflow.h"
#include "tools/benchmark-report/BuildProcess.h"

#include <gtest/gtest.h>

namespace
{
  using namespace architecture_check;

  constexpr auto kWorkflow = ".github/workflows/example.yml";
  constexpr auto kAction = ".github/actions/example/action.yaml";

  benchmark_report::BuildCommandResult CheckWorkflowLauncherLines(
    const WorkflowFile& workflow,
    std::size_t& checked
  )
  {
    std::vector<std::string> invocation{
      rules::CMakeProgram(), "-P", (rules::kSource / "tests/launch/workflow-lines.cmake").generic_string(), "--"
    };
    const auto before = checked;
    VisitWorkflowSteps(workflow, [&](const WorkflowStep& step) {
      VisitWorkflowCommands(step, [&](std::span<const Word> words) {
        const auto path = WorkflowArgument(words.front());
        const auto program = path.substr(path.find_last_of("/\\") + 1);
        if (program != "scfa" && program != "scfa.cmd") {
          return false;
        }
        std::vector<std::string_view> arguments;
        for (const auto& word : words.subspan(1)) {
          const auto argument = WorkflowArgument(word);
          if (
            argument.empty() || argument.starts_with('<') || argument.starts_with('>') ||
            (std::isdigit(static_cast<unsigned char>(argument.front())) && argument.contains('>'))
          ) {
            break;
          }
          arguments.push_back(argument.starts_with('$') ? "workflow-value" : argument);
        }
        if (!arguments.empty()) {
          ++checked;
          invocation.push_back(std::to_string(arguments.size()));
          for (const auto argument : arguments) {
            invocation.emplace_back(argument);
          }
        }
        return false;
      });
    });
    if (checked == before) {
      return {};
    }
    std::vector<std::string> environment;
    for (const auto* name : {"PATH", "SystemRoot"}) {
      if (auto value = benchmark_report::BuildEnvironmentValue(name)) {
        environment.push_back(std::string(name) + "=" + *value);
      }
    }
    return benchmark_report::RunBuildCommand(
      rules::kSource,
      rules::WorkFolder("workflow-launcher.log"),
      invocation,
      environment,
      benchmark_report::BuildCommandAccounting::None
    );
  }

  TEST(
    WorkflowReader,
    LauncherReadsEveryWorkflowCommand
  )
  {
    Texts workflows;
    rules::ReadWhere(workflows, ".github/workflows", [](std::string_view name) {
      return name.ends_with(".yml") || name.ends_with(".yaml");
    });
    std::size_t checked = 0;
    for (const auto& [name, text] : workflows) {
      SCOPED_TRACE(name);
      const auto workflow = ReadWorkflow(name, text, WorkflowKind::Workflow);
      ASSERT_TRUE(workflow) << workflow.error().found;
      const auto result = CheckWorkflowLauncherLines(*workflow, checked);
      EXPECT_EQ(result.status, 0U) << result.output;
    }
    EXPECT_GT(checked, 0U);
  }

  TEST(
    WorkflowReader,
    LauncherRefusesAnUnknownWorkflowFlag
  )
  {
    const auto workflow = ReadWorkflow(
      kWorkflow,
      "jobs: {pilot: {steps: [{run: './scfa benchmark --admit-runner --planted-workflow-flag'}]}}",
      WorkflowKind::Workflow
    );
    ASSERT_TRUE(workflow) << workflow.error().found;
    std::size_t checked = 0;
    const auto result = CheckWorkflowLauncherLines(*workflow, checked);
    EXPECT_EQ(result.status, 2U) << result.output;
    EXPECT_EQ(checked, 1U);
  }

  TEST(
    WorkflowReader,
    ReadsFlowListsQuotedKeysAndAliasedFields
  )
  {
    const auto parsed = ReadWorkflow(
      kWorkflow,
      R"(name: Example
"on":
  push:
    paths: &paths ['cmake/**', CMakeLists.txt]
  pull_request:
    paths: *paths
permissions: read-all
jobs:
  "build":
    needs: [first, second]
    if: ${{ !cancelled() }}
    permissions: {contents: read}
    "runs-on": {group: trusted, labels: ['self-hosted', linux]}
    container: {image: alpine, env: {CI: true}, ports: [80]}
    steps:
      - name: Build
        uses: &tool owner/action@ref
        with: {mode: fast}
        env: {CI: true}
      - uses: *tool
      - "run": >-
          sh ./scfa check
          script-lint
)",
      WorkflowKind::Workflow
    );
    ASSERT_TRUE(parsed) << parsed.error().found;
    ASSERT_EQ(parsed->triggers.size(), 2U);
    ASSERT_TRUE(parsed->triggers[1].paths);
    const auto& paths = *parsed->triggers[1].paths;
    ASSERT_EQ(paths.value.size(), 2U);
    EXPECT_EQ(paths.line, 6);
    EXPECT_EQ(paths.value[0].text, "cmake/**");
    EXPECT_EQ(paths.value[0].sourceLine, 4);
    ASSERT_EQ(parsed->jobs.size(), 1U);
    const auto& job = parsed->jobs.front();
    EXPECT_EQ(job.id.text, "build");
    ASSERT_TRUE(job.needs);
    EXPECT_EQ(job.needs->value[1].text, "second");
    ASSERT_TRUE(job.condition);
    EXPECT_EQ(job.condition->words.line, 11);
    EXPECT_EQ(Spelled(job.condition->expression), "!cancelled()");
    ASSERT_TRUE(job.permissions && job.permissions->scopes);
    EXPECT_EQ(job.permissions->scopes->value.at("contents").line, 12);
    ASSERT_TRUE(job.runner && job.runner->labels);
    EXPECT_EQ(job.runner->labels->value[1].text, "linux");
    ASSERT_TRUE(job.container && job.container->image && job.container->env);
    EXPECT_EQ(job.container->image->text, "alpine");
    EXPECT_EQ(job.container->env->value.at("CI").text, "true");
    ASSERT_EQ(job.steps.size(), 3U);
    ASSERT_TRUE(job.steps[0].name && job.steps[0].inputs && job.steps[0].env);
    EXPECT_EQ(job.steps[0].inputs->value.at("mode").text, "fast");
    ASSERT_TRUE(job.steps[1].uses && job.steps[2].run);
    EXPECT_EQ(job.steps[1].uses->text, "owner/action@ref");
    EXPECT_EQ(job.steps[1].uses->line, 20);
    EXPECT_EQ(job.steps[1].uses->sourceLine, 17);
    EXPECT_EQ(job.steps[2].run->script.line, 21);
    EXPECT_EQ(job.steps[2].run->script.text, "sh ./scfa check script-lint");
    ASSERT_EQ(job.steps[2].run->commands.size(), 1U);
    EXPECT_EQ(job.steps[2].run->commands.front().At(3), "script-lint");
  }

  TEST(
    WorkflowReader,
    ReadsCompositeActionStepsAtTheirDefinition
  )
  {
    const auto parsed = ReadWorkflow(
      kAction,
      R"(name: Example
runs:
  using: composite
  steps:
    - &show
      name: Show
      shell: bash
      run: |
        echo hello
    - *show
)",
      WorkflowKind::Action
    );
    ASSERT_TRUE(parsed) << parsed.error().found;
    ASSERT_EQ(parsed->steps.size(), 2U);
    EXPECT_EQ(parsed->steps[1].line, 10);
    ASSERT_TRUE(parsed->steps[1].run);
    EXPECT_EQ(parsed->steps[1].run->script.line, 8);
    EXPECT_EQ(parsed->steps[1].run->script.text, "echo hello\n");
  }

  TEST(
    WorkflowReader,
    NamesBadSyntaxTypeAndAlias
  )
  {
    const auto syntax = ReadWorkflow(kWorkflow, "on: push\njobs: [a, b", WorkflowKind::Workflow);
    ASSERT_FALSE(syntax);
    EXPECT_EQ(syntax.error().file, kWorkflow);
    EXPECT_EQ(syntax.error().line, 2);
    EXPECT_FALSE(syntax.error().found.empty());

    const auto type = ReadWorkflow(kWorkflow, "on: push\njobs: [{build: {}}]\n", WorkflowKind::Workflow);
    ASSERT_FALSE(type);
    EXPECT_EQ(type.error().line, 2);

    const auto alias = ReadWorkflow(kWorkflow, "on: push\njobs: *missing\n", WorkflowKind::Workflow);
    ASSERT_FALSE(alias);
    EXPECT_EQ(alias.error().line, 2);
    EXPECT_TRUE(alias.error().found.contains("missing"));
  }

  TEST(
    WorkflowReader,
    RejectsThreePendingAnchorsOrTagsAtTheirThirdLine
  )
  {
    struct Case
    {
      const char* yaml;
      int line;
    };
    for (const auto& [yaml, line] : {
           Case{"&one\n&two\n&three\non: push\n", 3},
           Case{"!one\n!two\n!three\non: push\n", 3},
           Case{"on:\n  &one\n  &two\n  &three\n  push: {}\n", 4},
           Case{"on:\n  !one\n  !two\n  !three\n  push: {}\n", 4},
           Case{"on:\n  -\n    &one\n    &two\n    &three\n    push\n", 5},
           Case{"on:\n  -\n    !one\n    !two\n    !three\n    push\n", 5},
         }) {
      SCOPED_TRACE(yaml);
      const auto parsed = ReadWorkflow(kWorkflow, yaml, WorkflowKind::Workflow);
      ASSERT_FALSE(parsed);
      EXPECT_EQ(parsed.error().rule, kWorkflowSyntax);
      EXPECT_EQ(parsed.error().file, kWorkflow);
      EXPECT_EQ(parsed.error().line, line);
      EXPECT_TRUE(parsed.error().found.contains("dst->num_entries")) << parsed.error().found;
    }
  }

  TEST(
    WorkflowReader,
    ReadsAnExplicitSingleDocumentAndRejectsASecond
  )
  {
    const auto single = ReadWorkflow(kWorkflow, "---\non: push\n...\n", WorkflowKind::Workflow);
    ASSERT_TRUE(single) << single.error().found;
    ASSERT_EQ(single->triggers.size(), 1U);
    EXPECT_EQ(single->triggers.front().event.text, "push");

    const auto multiple = ReadWorkflow(kWorkflow, "---\non: push\n---\non: pull_request\n", WorkflowKind::Workflow);
    ASSERT_FALSE(multiple);
    EXPECT_EQ(multiple.error().rule, kWorkflowSyntax);
    EXPECT_EQ(multiple.error().file, kWorkflow);
    EXPECT_EQ(multiple.error().line, 4); // the first line with a content of its own
    EXPECT_TRUE(multiple.error().found.contains("one YAML document")) << multiple.error().found;
  }

  TEST(
    WorkflowReader,
    ReadsWhatDecidesWhetherAndHowAJobRuns
  )
  {
    const auto parsed = ReadWorkflow(
      kWorkflow,
      R"(on:
  pull_request: {branches: [master], "types": [opened]}
  push:
run-name: Of ${{ github.ref_name }}
defaults: {run: {shell: bash}}
jobs:
  build:
    if: &asked github.ref == 'x'
    environment: {url: y, name: deploy}
    continue-on-error: true
    defaults: {run: {working-directory: z}}
    env: {TEXT: "a ${{ inputs.a }} b ${{ secrets['B'] }}", WHOLE: '${{ inputs.a }}'}
    steps:
      - if: *asked
        continue-on-error: ${{ inputs.a }}
        run: |
          # ${{ secrets.C }}
)",
      WorkflowKind::Workflow
    );
    ASSERT_TRUE(parsed) << parsed.error().found;
    ASSERT_EQ(parsed->triggers.size(), 2U);
    ASSERT_EQ(parsed->triggers[0].settings.size(), 2U);
    EXPECT_EQ(parsed->triggers[0].settings[1].text, "types");
    EXPECT_TRUE(parsed->triggers[1].settings.empty());
    ASSERT_TRUE(parsed->shell);
    EXPECT_EQ(parsed->shell->text, "bash");
    ASSERT_EQ(parsed->expressions.size(), 1U);
    EXPECT_EQ(parsed->expressions[0].field, "run-name");
    ASSERT_EQ(parsed->jobs.size(), 1U);
    const auto& job = parsed->jobs.front();
    ASSERT_TRUE(job.condition && job.environment && job.continueOnError);
    EXPECT_EQ(Spelled(job.condition->expression), "(github.ref == 'x')");
    EXPECT_EQ(job.environment->text, "deploy");
    EXPECT_FALSE(job.shell);
    std::string expressions;
    for (const auto& use : job.expressions) {
      expressions += use.field + (use.whole ? " is " : " has ") + Spelled(use.expression) + "\n";
    }
    EXPECT_EQ(
      expressions,
      "TEXT has inputs.a\nTEXT has secrets.b\nWHOLE is inputs.a\ncontinue-on-error is inputs.a\nrun has secrets.c\n"
    );
    ASSERT_TRUE(job.steps.at(0).condition && job.steps.at(0).continueOnError);
    EXPECT_EQ(job.steps[0].condition->words.line, 14);
    EXPECT_EQ(Spelled(job.steps[0].condition->expression), "(github.ref == 'x')");
  }

  TEST(
    WorkflowReader,
    ReadsTheGrammarOfExpressions
  )
  {
    for (const auto& [text, spelled] : std::vector<std::pair<std::string_view, std::string_view>>{
           {"a || b && !c == d", "(a || (b && (!c == d)))"},
           {"(a||b)&&c", "((a || b) && c)"},
           {"a < -1 == b >= 0x1F", "((a < -1) == (b >= 0x1F))"},
           {"GitHub.Event['Inputs'].Ref", "github.event.inputs.ref"},
           {"needs.*.result", "needs.*.result"},
           {"needs[*].result", "needs.*.result"},
           {"contains(fromJSON('[\"it''s\"]'), Matrix.X )", "contains(fromjson('[\"it''s\"]'), matrix.x)"},
           {"fromJSON(x).y[0]", "fromjson(x)['y'][0]"},
           {"secrets[matrix.name]", "secrets[matrix.name]"},
           {"secrets['a b']", "secrets['a b']"},
           {"true != null", "(true != null)"},
           {"!!always()", "!!always()"},
           {"1.5e-3 || NaN", "(1.5e-3 || NaN)"},
           {"${{ a }}", "a"},
           {"${{ '}}' }}", "'}}'"},
           // GitHub makes a text of these, and a text is true.
           {"${{ a }}\n", "'${{ a }}\n'"},
           {"${{ a }} && ${{ b }}", "'${{ a }} && ${{ b }}'"},
         }) {
      SCOPED_TRACE(text);
      const auto condition = ReadCondition(text);
      ASSERT_TRUE(condition);
      EXPECT_EQ(Spelled(*condition), spelled);
    }
    for (const std::string_view text :
         {"",      "a =",   "a = b", "a | b", "a & b", "(a",     "a)",        "'a",
          "\"a\"", "a.",    "a[",    "a[b",   "f(a",   "f(a,)",  "a b",       "1a",
          "0x",    "1.2.3", "!",     "a == ", "${{ a", "${{ }}", "${{ a } }", "x ${{ \"a\" }}"}) {
      SCOPED_TRACE(text);
      EXPECT_FALSE(ReadCondition(text));
    }
    std::string deep(60, '(');
    deep += "a" + std::string(60, ')');
    EXPECT_FALSE(ReadCondition(deep));
  }

  TEST(
    WorkflowReader,
    NamesAnExpressionThatItCannotRead
  )
  {
    for (const auto& [yaml, line, words] : std::vector<std::tuple<std::string_view, int, std::string_view>>{
           {"on: push\njobs:\n  j:\n    if: a = b\n", 4, "a = b"},
           {"on: push\njobs:\n  j:\n    env:\n      X: ${{ secrets[\"X\"] }}\n", 5, "`X`"},
           {"on: push\nenv: &a\n  X: *a\n", 3, "too deep"},
         }) {
      SCOPED_TRACE(yaml);
      const auto parsed = ReadWorkflow(kWorkflow, yaml, WorkflowKind::Workflow);
      ASSERT_FALSE(parsed);
      EXPECT_EQ(parsed.error().rule, kWorkflowSyntax);
      EXPECT_EQ(parsed.error().line, line);
      EXPECT_TRUE(parsed.error().found.contains(words)) << parsed.error().found;
    }
  }
} // namespace
