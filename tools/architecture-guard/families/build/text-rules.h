// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The build's file and inventory checks and their in-memory examples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "build-input.h"

#include <array>
#include <ranges>

namespace architecture_check
{
  struct FileSample
  {
    std::string_view file;
    std::string_view text;
  };

  struct FileCheckCase
  {
    std::string_view id;
    PlantedBreach<FileSample> breach;
    FileSample clean;
  };

  template <const FileCheckCase& Case, auto Check>
  struct FileCheck
  {
    using Facts = BuildFileFacts;
    static constexpr auto id = Case.id;
    static constexpr std::string_view scope = "one build file";
    static constexpr std::array breaches{Case.breach};
    static constexpr std::array clean{Case.clean};
    static void Judge(
      const Facts& file,
      Faults& faults
    )
    {
      Check(file, id, faults);
    }
  };

  template <const FileCheckCase& Case, auto Check>
  struct ContextCheck
  {
    using Facts = BuildFileContexts;
    static constexpr auto id = Case.id;
    static constexpr std::string_view scope = "build files classified against the inventory";
    static constexpr std::array breaches{Case.breach};
    static constexpr std::array clean{Case.clean};
    static void Judge(
      const Facts& contexts,
      Faults& faults
    )
    {
      for (const auto& context : contexts.files) {
        Check(context, id, faults);
      }
    }
  };

  void JudgeContextWay(const BuildFileContext& file, std::string_view rule, Faults& faults);
  void JudgeContextForm(const BuildFileContext& file, std::string_view rule, Faults& faults);
  void JudgeWay(const BuildFileFacts& file, std::string_view rule, Faults& faults);
  void JudgeForm(const BuildFileFacts& file, std::string_view rule, Faults& faults);
  void JudgeContextMarks(const BuildFileContext& file, std::string_view rule, Faults& faults);
  void JudgeMarks(const BuildFileFacts& file, std::string_view rule, Faults& faults);
  void JudgeEnd(const BuildFileFacts& file, std::string_view rule, Faults& faults);

  struct ModeWarnings
  {
    using Facts = BuildFileFacts;
    static constexpr std::string_view id = "mode-warnings";
    static constexpr std::string_view scope = "the build mode rows";
    static constexpr std::string_view fileName = "cmake/settings/modes.cmake";
    static constexpr std::array breaches{
      PlantedBreach<FileSample>{
        {fileName, "scfa_mode(DEV Release \"the default\" LINE_TABLES)"},
        {fileName, 1, "the form DEV lets a warning pass"}
      },
      PlantedBreach<FileSample>{
        {fileName, "scfa_mode(DEV Release \"the default\"\n  # WARNINGS\n  LINE_TABLES)"},
        {fileName, 1, "the form DEV lets a warning pass"}
      },
      PlantedBreach<FileSample>{{fileName, ""}, {fileName, 1, "no form was found"}}
    };
    static constexpr std::array clean{
      FileSample{fileName, "scfa_mode(DEV Release \"the default\"\n  WARNINGS LINE_TABLES)"}
    };

    static void Judge(
      const Facts& file,
      Faults& faults
    )
    {
      if (file.name != fileName) {
        return;
      }
      bool seesMode = false;
      for (const auto& command : file.commands) {
        if (command.name != "scfa_mode") {
          continue;
        }
        seesMode = true;
        if (!std::ranges::contains(command.words | std::views::drop(3), "WARNINGS", &Word::text)) {
          faults.push_back(
            {std::string(id),
             file.name,
             command.line,
             command.At(0),
             "the form " + command.At(0) + " lets a warning pass",
             "Add WARNINGS to its switches"}
          );
        }
      }
      if (!seesMode) {
        faults.push_back({std::string(id), file.name, 1, "empty", "no form was found", "Declare the build modes"});
      }
    }
  };

  inline constexpr auto kSampleModule = "cmake/base/sample.cmake";
  inline constexpr auto kSampleHead = "# SPDX-License-Identifier: AGPL-3.0-or-later\n"
                                      "# What it is there for.\n"
                                      "# docs/development/build/CHECKS.md\n";
  inline constexpr auto kSampleBody = "include_guard(GLOBAL)\nfunction(scfa_planted)\nendfunction()\n";
  inline constexpr auto kNewWay = "cmake_path(GET b PARENT_PATH a)\n"
                                  "set(a \"${PROJECT_SOURCE_DIR}/src\")\n"
                                  "target_link_libraries(a PRIVATE b)\n"
                                  "find_program(a NAMES b REQUIRED)\n"
                                  "target_compile_options(a PRIVATE -O1)\n"
                                  "file(GLOB a CONFIGURE_DEPENDS \"${b}/*.cpp\")\n"
                                  "cmake_diagnostic(SET CMD_DEPRECATED SEND_ERROR)\n"
                                  "get_property(a GLOBAL PROPERTY A)\n"
                                  "if(\"${a}\" STREQUAL \"\")\nendif()\n"
                                  "set_tests_properties(a PROPERTIES SKIP_REGULAR_EXPRESSION \"skipped: \")\n";

  inline constexpr FileCheckCase kWayPath{
    "way-path",
    {{kSampleModule, "get_filename_component(a \"${b}\" DIRECTORY)"}, {kSampleModule, 1, "get_filename_component"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWayFolder{
    "way-folder",
    {{kSampleModule, "set(a \"${CMAKE_SOURCE_DIR}/src\")"}, {kSampleModule, 1, "CMAKE_SOURCE_DIR"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWayFlag{
    "way-flag",
    {{kSampleModule, "set(a \"$<BOOL:${APPLE}>\")"}, {kSampleModule, 1, "of a flag of CMake"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWayLink{
    "way-link",
    {{kSampleModule, "target_link_libraries(a b)"}, {kSampleModule, 1, "without saying for whom"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWayEmpty{
    "way-empty",
    {{kSampleModule, "get_property(a GLOBAL PROPERTY A) if(a STREQUAL \"\")\nendif()"},
     {kSampleModule, 1, "left unset"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWayFind{
    "way-find",
    {{kSampleModule, "find_program(a NAMES b OPTIONAL)"}, {kSampleModule, 1, "what happens without it"}},
    {kSampleModule, "find_program(a NAMES b OPTIONAL)\nif(NOT a)\nset(a substitute)\nendif()"}
  };
  inline constexpr FileCheckCase kWayMacro{
    "way-macro",
    {{kSampleModule, "macro(scfa_more a)\nendmacro()"}, {kSampleModule, 1, "macro(scfa_more"}},
    {kSampleModule, kSampleBody}
  };
  inline constexpr FileCheckCase kWayOption{
    "way-option",
    {{kSampleModule, "add_compile_options(-O1)"}, {kSampleModule, 1, "for a whole folder"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWayList{
    "way-list",
    {{kSampleModule, "file(GLOB a \"${b}/*.cpp\")"}, {kSampleModule, 1, "lists sources"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWaySilence{
    "way-silence",
    {{kSampleModule, "cmake_diagnostic(SET CMD_DEPRECATED IGNORE)"}, {kSampleModule, 1, "is made weaker"}},
    {kSampleModule, kNewWay}
  };
  inline constexpr FileCheckCase kWaySkip{
    "way-skip",
    {{kSampleModule, "set_tests_properties(a PROPERTIES SKIP_RETURN_CODE 77)"}, {kSampleModule, 1, "SKIP_RETURN_CODE"}},
    {kSampleModule, kNewWay}
  };

  inline constexpr FileCheckCase kFormName{
    "form-name",
    {{"cmake/base/ScfaMore.cmake", kSampleHead}, {"cmake/base/ScfaMore.cmake", 1, "lower case"}},
    {kSampleModule, kSampleHead}
  };
  // A function that defines another one: what stands behind the inner one is still in the outer one.
  inline constexpr auto kSampleNested = "include_guard(GLOBAL)\nfunction(scfa_planted)\n  function(file)\n"
                                        "  endfunction()\n  set(a b)\n  message(\"${a}\")\nendfunction()\n";
  inline constexpr FileCheckCase kFormHead{
    "form-head",
    {{kSampleModule, "# What it is there for.\n# docs/development/build/CHECKS.md\n"},
     {kSampleModule, 1, "the licence"}},
    {kSampleModule, kSampleHead}
  };
  inline constexpr FileCheckCase kFormKind{
    "form-kind",
    {{kSampleModule,
      "include_guard(GLOBAL)\nfunction(scfa_planted)\n  function(file)\n  endfunction()\nendfunction()\n"
      "message(\"loaded\")"},
     {kSampleModule, 6, "message(...) at file level"}},
    {kSampleModule, kSampleNested}
  };
  inline constexpr FileCheckCase kFormConstant{
    "form-constant",
    {{kSampleModule, "include_guard(GLOBAL)\nset(SCFA_MARK x)"}, {kSampleModule, 2, "at file level"}},
    {kSampleModule, kSampleNested}
  };
  inline constexpr auto kLongFile = [] {
    std::array<char, 401> text{};
    text.fill('\n');
    return text;
  }();
  inline constexpr FileCheckCase kFormLength{
    "form-length",
    {{kSampleModule, std::string_view(kLongFile.data(), kLongFile.size())}, {kSampleModule, 400, "are the most"}},
    {kSampleModule, kSampleBody}
  };

  inline constexpr FileCheckCase kBareCommand{
    "bare-command",
    {{kSampleModule, "cmake_language(EVAL CODE [[execute_process(COMMAND sh build.sh COMMAND_ERROR_IS_FATAL ANY)]])"},
     {kSampleModule, 1, "without its marks"}},
    {kSampleModule, "scfa_run(WHY \"prints a word\" COMMAND x)"}
  };
  inline constexpr FileCheckCase kMarkMissing{
    "mark-missing",
    {{kSampleModule, "scfa_run(COMMAND x)"}, {kSampleModule, 1, "says no WHY"}},
    {kSampleModule, "scfa_run(WHY \"prints a word\" COMMAND x)"}
  };
  inline constexpr FileCheckCase kMarkEmpty{
    "mark-empty",
    {{kSampleModule, "scfa_run(WHY \"test\" COMMAND x)"}, {kSampleModule, 1, "says nothing"}},
    {kSampleModule, "scfa_run(WHY \"prints a word\" COMMAND x)"}
  };
  struct MarkPrivate
  {
    using Facts = BuildFileFacts;
    static constexpr std::string_view id = "mark-private";
    static constexpr std::string_view scope = "one build file";
    static constexpr std::array<PlantedBreach<FileSample>, 3> breaches{
      {{{kSampleModule, "scfa_run(WHY \"look at /Users/plant\" COMMAND x)"},
        {kSampleModule, 1, "has a path, a person or a key"}},
       {{kSampleModule, "scfa_run(WHY \"look at D:/plant\" COMMAND x)"},
        {kSampleModule, 1, "has a path, a person or a key"}},
       {{kSampleModule, "scfa_run(WHY \"C:\\plant is the folder\" COMMAND x)"},
        {kSampleModule, 1, "has a path, a person or a key"}}}
    };
    static constexpr std::array<FileSample, 2> clean{
      {{kSampleModule, "scfa_run(WHY \"prints a word\" COMMAND x)"},
       {kSampleModule, "scfa_run(WHY \"the compiler said:\\n${said}\" COMMAND x)"}}
    };
    static void Judge(
      const Facts& file,
      Faults& faults
    )
    {
      JudgeMarks(file, id, faults);
    }
  };
  inline constexpr FileCheckCase kProgramUnjudged{
    "program-unjudged",
    {{kSampleModule, "execute_process(COMMAND x)"}, {kSampleModule, 1, "names no end"}},
    {kSampleModule, "execute_process(COMMAND x COMMAND_ERROR_IS_FATAL ANY)"}
  };

  struct TreeSample
  {
    std::array<FileSample, 6> files;

    constexpr TreeSample With(
      const std::string_view name,
      const FileSample replacement
    ) const
    {
      TreeSample sample = *this;
      *std::ranges::find(sample.files, name, &FileSample::file) = replacement;
      return sample;
    }
  };

  struct FileOwner
  {
    using Facts = BuildTreeFacts;
    static constexpr std::string_view id = "file-owner";
    static constexpr std::string_view scope = "build inventory and owners";
    static constexpr std::array breaches{
      PlantedBreach<TreeSample>{
        {{{{"cmake/helpers/more.cmake", kSampleHead}, {kCodeOwners, ""}, {}}}},
        {"cmake/helpers/more.cmake", 1, "lies in no layer"}
      },
      PlantedBreach<TreeSample>{{}, {kCodeOwners, 1, "CODEOWNERS is missing"}}
    };
    static constexpr std::array clean{TreeSample{
      {{{kSampleModule, kSampleHead}, {kOwners, "scfa_layer(settings)\nscfa_layer(base)"}, {kCodeOwners, ""}}}
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct SourcePlace
  {
    using Facts = BuildTreeFacts;
    static constexpr std::string_view id = "source-place";
    static constexpr std::string_view scope = "source inventory and folder rows";
    static constexpr std::array breaches{
      PlantedBreach<TreeSample>{{{{{"stray.cpp", ""}, {}, {}}}}, {"stray.cpp", 1, "no folder for sources"}}
    };
    static constexpr std::array clean{
      TreeSample{{{{"tests/fresh/FreshTests.cpp", ""}, {kOwners, "scfa_sources(tests/*/)"}, {}}}}
    };
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct CMakeLeast
  {
    using Facts = BuildTreeFacts;
    static constexpr std::string_view id = "cmake-least";
    static constexpr std::string_view scope = "CMake scripts, entry points and presets";
    static constexpr std::array breaches{PlantedBreach<TreeSample>{
      {{{{kSampleModule, "cmake_policy(VERSION 3.25)"}, {}, {}}}},
      {kSampleModule, 1, "a second least CMake"}
    }};
    static constexpr std::array clean{TreeSample{{{{kSampleModule, kSampleBody}, {}, {}}}}};
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct RuleUntested
  {
    using Facts = BuildTreeFacts;
    static constexpr std::string_view id = "rule-untested";
    static constexpr std::string_view scope = "rule rows and their coverage";
    static constexpr auto row = "scfa_rule(sample HOME run PAGE CHECKS.md REASON \"it guards the build\")";
    static constexpr auto project = "add_executable(scfa_launch_tests BuildRules.cpp)\n"
                                    "scfa_add_test_in_parts(launch 8 scfa_launch_tests)";
    static constexpr auto test = "tests/launch/BuildRules.cpp";
    static constexpr auto unregistered = "tools/architecture-guard/families/build/planted.h";
    static constexpr std::array breaches{
      PlantedBreach<TreeSample>{
        {{{{kRules, row}, {"tests/launch/CMakeLists.txt", project}, {test, "TEST(BuildRules, Sample) { KeepsRule(\"sample\");\n// RefusedBy(\"sample\");\n}"}}}},
        {kRules, 1, "has no test with a planted fault"}
      },
      PlantedBreach<TreeSample>{
        {{{{kRules, row}, {"tests/launch/CMakeLists.txt", project}, {test, "TEST(BuildRules, Sample) { return; KeepsRule(\"sample\"); RefusedBy(\"sample\"); }"}}}},
        {test, 1, "returns before its planted fault"}
      },
      PlantedBreach<TreeSample>{
        {{{{unregistered, "struct Sample { static constexpr auto id = \"missing\"; };"}}}},
        {unregistered, 1, "without a family registration"}
      }
    };
    static constexpr std::array clean{TreeSample{
      {{{kRules, row},
        {"tests/launch/CMakeLists.txt", project},
        {"tests/launch/BuildRules.cpp", "TEST(BuildRules, Sample) { KeepsRule(\"sample\"); RefusedBy(\"sample\"); }"}}}
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
