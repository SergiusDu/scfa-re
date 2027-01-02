// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Each rule of the build (cmake/settings/rules.cmake) lets the files as they are pass, and refuses each planted fault
// by its own name at the right place. tools/project-rules has the rules themselves, which its program calls as
// well. https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
//
// The names of the rules below are read by the rule `rule-untested`: one without KeepsRule or RefusedBy stops the
// build.
#include "Rules.h"

#include "tools/project-rules/adapters/ask-the-rules.h"
#include "tools/project-rules/adapters/write-rule-page.h"
#include "tools/project-rules/core/excused-findings.h"
#include "tools/project-rules/readers/find-source-uses.h"
#include "tools/project-rules/readers/read-markdown.h"

#if SCFA_PLATFORM_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h> // SetEnvironmentVariableA
#endif

namespace
{
  using rules::Breaches;
  using rules::Command;
  using rules::Fault;
  using rules::Texts;
  using rules::Tree;

  constexpr const char* kToday = "2026-12-25";
  constexpr const char* kModule = "cmake/base/planted.cmake";
  constexpr const char* kEntry = "tests/planted/CMakeLists.txt";
  constexpr const char* kExceptions = "cmake/settings/exceptions.cmake";
  constexpr const char* kOwners = "cmake/settings/owners.cmake";
  constexpr const char* kRules = "cmake/settings/rules.cmake";
  constexpr const char* kTools = "cmake/settings/tools.cmake";
  constexpr const char* kPresets = "CMakePresets.json";

  /**
   * The files that git knows, and new ones.
   */
  const Tree& Real()
  {
    static const Tree tree = [] {
      std::istringstream names(
        rules::CaptureOutput(
          "git -C \"" + rules::kSource.generic_string() + "\" ls-files -z --cached --others --exclude-standard", true
        )
      );
      return rules::ReadTree(rules::kSource, names);
    }();
    return tree;
  }

  std::string Told(
    const std::vector<Fault>& faults
  )
  {
    std::string text;
    for (const Fault& fault : faults) {
      text += fault.file + ":" + std::to_string(fault.line) + ": " + fault.rule + ": " + fault.found + "\n";
    }
    return text;
  }

  /**
   * The faults of `rule` in the files as they are.
   */
  void KeepsRule(
    const std::string& rule
  )
  {
    static const rules::Verdict verdict = rules::Judge(Real(), kToday);
    EXPECT_GT(verdict.files, 400U) << "the rules did not see the files of the build";
    std::vector<Fault> own;
    std::ranges::copy_if(verdict.faults, std::back_inserter(own), [&](const Fault& fault) {
      return fault.rule == rule;
    });
    EXPECT_TRUE(own.empty()) << Told(own);
  }

  /**
   * The files with a planted fault: `rule` alone refuses it, in `file` at `line`, in words that have `part`.
   */
  void RefusedBy(
    const std::string& rule,
    const std::string& file,
    const int line,
    const std::string& part,
    const std::function<void(Tree&)>& plant
  )
  {
    SCOPED_TRACE(rule + ", planted in " + file + ": " + part);
    Tree tree = Real();
    plant(tree);
    const rules::Verdict verdict = rules::Judge(tree, kToday);
    EXPECT_TRUE(
      std::ranges::any_of(
        verdict.faults,
        [&](const Fault& fault) {
      return fault.rule == rule && fault.file == file && (line == 0 || fault.line == line) &&
        fault.found.contains(part);
    }
      )
    ) << "it was refused by:\n"
      << Told(verdict.faults);
    EXPECT_TRUE(
      std::ranges::all_of(
        verdict.faults,
        [&](const Fault& fault) {
      return fault.rule == rule;
    }
      )
    ) << "another rule refuses it too:\n"
      << Told(verdict.faults);
  }

  /**
   * The files with something added that no rule refuses.
   */
  void Passes(
    const std::function<void(Tree&)>& add
  )
  {
    Tree tree = Real();
    add(tree);
    const rules::Verdict verdict = rules::Judge(tree, kToday);
    EXPECT_TRUE(verdict.faults.empty()) << Told(verdict.faults);
  }

  void Put(
    Tree& tree,
    const std::string& file,
    const std::string& text
  )
  {
    tree.names.insert(file);
    tree.texts[file] = text;
  }

  void Add(
    Tree& tree,
    const std::string& file,
    const std::string& text
  )
  {
    tree.texts.at(file) += text;
  }

  // Plant a row in the existing file without also planting a file-length violation.
  void AddException(
    Tree& tree,
    const std::string& row
  )
  {
    auto& text = tree.texts.at(kExceptions);
    const auto blank = text.find("\n\n");
    ASSERT_NE(blank, std::string::npos);
    text.insert(blank + 1, "scfa_exception(" + row + ")");
  }

  void Replace(
    Tree& tree,
    const std::string& file,
    const std::string& from,
    const std::string& to
  )
  {
    std::string& text = tree.texts.at(file);
    const std::size_t at = text.find(from);
    ASSERT_NE(at, std::string::npos) << file << " has no longer the text in which this test plants its fault: " << from;
    text.replace(at, from.size(), to);
  }

  /**
   * The number of the line in which `file` has `text`.
   */
  int LineOf(
    const std::string& file,
    const std::string& text
  )
  {
    return rules::LineAt(Real().texts.at(file), Real().texts.at(file).find(text));
  }

  const std::string kHead =
    "# SPDX-License-Identifier: AGPL-3.0-or-later\n# What it is there for.\n"
    "# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers\n";

  /**
   * A module that keeps every rule, with one more function, whose first line is the 6th of the file.
   */
  std::string Module(
    const std::string& body
  )
  {
    return "include_guard(GLOBAL)\n" + kHead + "function(scfa_planted)\n" + body + "\nendfunction()\n";
  }

  /**
   * What a file of C++ below cmake/ begins with.
   */
  std::string Entry(
    const std::string& body
  )
  {
    return kHead + body + "\n";
  }

  /**
   * Many modules, each with one fault in its 6th line: `rule` alone refuses each, in words that have the second text.
   */
  void RefusedBy(
    const std::string& rule,
    const std::vector<std::pair<std::string, std::string>>& planted
  )
  {
    Tree tree = Real();
    std::map<std::string, std::string> parts;
    for (const auto& [text, part] : planted) {
      const std::string file = "cmake/launch/rule-breach-" + std::to_string(parts.size()) + "-sample.cmake";
      parts[file] = part;
      Put(tree, file, text);
    }
    const rules::Verdict verdict = rules::Judge(tree, kToday);
    EXPECT_EQ(verdict.faults.size(), planted.size()) << Told(verdict.faults);
    for (const auto& [file, part] : parts) {
      EXPECT_EQ(
        std::ranges::count_if(
          verdict.faults,
          [&](const Fault& fault) {
        return fault.rule == rule && fault.file == file && fault.line == 6 && fault.found.contains(part);
      }
        ),
        1
      ) << rule
        << " does not refuse " << tree.texts.at(file);
    }
  }

  // ---- What the rules let pass ----

  TEST(
    BuildRules,
    WhatIsRightPasses
  )
  {
    Tree tree = Real();
    Put(tree, kModule, Module("  scfa_run(WHY \"prints a word\" COMMAND x)"));
    Put(
      tree,
      "cmake/base/more-of-it.cmake",
      "include_guard(GLOBAL)\n" + kHead + "include(\"${CMAKE_CURRENT_LIST_DIR}/planted.cmake\")\n"
    );
    Put(tree, kEntry, Entry("scfa_test(path_finder SOURCES x.cpp ENGINE none BREAKS \"units walk through walls\")"));
    Put(
      tree,
      "cmake/launch/ask.cmake",
      "include(\"${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake\" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)\n" + kHead +
        "include(\"${CMAKE_CURRENT_LIST_DIR}/../base/planted.cmake\")\nset(x 1)\n"
    );
    const auto verdict = rules::Judge(tree, kToday);
    EXPECT_TRUE(verdict.faults.empty()) << Told(verdict.faults);
    EXPECT_EQ(verdict.files, rules::Judge(Real(), kToday).files + 4);
  }

  // ---- Files ----

  TEST(
    BuildRules,
    EachFileHasALayer
  )
  {
    SCOPED_TRACE("docs/rules/folders-have-many-levels.md");
    KeepsRule("file-owner");
    RefusedBy("file-owner", "cmake/more.cmake", 1, "lies in no layer", [](Tree& tree) {
      Put(tree, "cmake/more.cmake", Module(""));
    });
    RefusedBy("file-owner", "cmake/notes.txt", 1, "lies in no layer", [](Tree& tree) {
      Put(tree, "cmake/notes.txt", "");
    });
    RefusedBy("file-owner", "cmake/base/link.cmake", 1, "it is a link", [](Tree& tree) {
      tree.names.insert("cmake/base/link.cmake");
      tree.links.insert("cmake/base/link.cmake");
    });
    for (const char* const file : {"Dockerfile", "engine/CMakeLists.txt"}) { // an entry of each kind, in a new place
      RefusedBy("file-owner", file, 1, "lies in no layer", [&](Tree& tree) {
        Put(tree, file, file == std::string("Dockerfile") ? "" : Entry(""));
      });
    }
    RefusedBy("file-owner", kOwners, 0, "names no file any more", [](Tree& tree) {
      Add(tree, kOwners, "scfa_entry(gone/ LAYER tests KIND entry FOR \"what is gone\")\n");
    });
    RefusedBy("file-owner", ".github/CODEOWNERS", 1, "other people", [](Tree& tree) {
      Add(tree, ".github/CODEOWNERS", "/cmake/ @somebody\n");
    });
  }

  TEST(
    BuildRules,
    EachSourceLiesInAFolderForIt
  )
  {
    KeepsRule("source-place");
    for (const char* const file :
         {"src/stray.cpp",
          "src/stray.h",
          "src/helpers/stray.cpp",
          "tests/StrayTests.cpp",
          "tools/stray.c",
          "data/stray.fx",
          "android/Stray.java",
          "docs/stray.cpp"}) {
      RefusedBy("source-place", file, 1, "no folder for sources", [&](Tree& tree) {
        tree.names.insert(file);
      });
    }
    Passes([](Tree& tree) { // in a folder for it; of a library; and what is no source
      tree.names.insert(
        {"src/moho/new/part/Fresh.cpp", "tests/fresh/FreshTests.cpp", "dependencies/x/x.c", "src/notes.md"}
      );
    });
    RefusedBy("source-place", kOwners, 0, "has no source any more", [](Tree& tree) {
      Add(tree, kOwners, "scfa_sources(src/gone/ FOR \"what is gone\")\n");
    });
  }

  TEST(
    BuildRules,
    AFileHasItsForm
  )
  {
    SCOPED_TRACE("docs/rules/every-name-is-specific.md");
    KeepsRule("form-name");
    for (const char* const file : {"cmake/base/more_of_it.cmake", "tests/launch/More.cmake"}) {
      RefusedBy("form-name", file, 1, "lower case", [&](Tree& tree) {
        Put(
          tree,
          file,
          std::string(file).starts_with("tests") ? "include(\"${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake\" "
                                                   "NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)\n" +
              kHead
                                                 : Module("")
        );
      });
    }

    KeepsRule("form-head");
    for (const auto& [line, lacks] : std::vector<std::pair<std::string, std::string>>{
           {"# SPDX-License-Identifier: AGPL-3.0-or-later\n", "the licence"},
           {"# What it is there for.\n", "a sentence"},
           {"# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers\n", "the link"},
         }) {
      RefusedBy("form-head", kModule, 1, lacks, [&](Tree& tree) {
        Put(tree, kModule, Module(""));
        Replace(tree, kModule, line, "");
      });
    }

    // What a library's configure wrote keeps its form, in this one folder and in no other of that name.
    Passes([](Tree& tree) {
      Put(tree, "cmake/deps/planted/generated/Its_List.h", std::string(500, '\n'));
    });
    RefusedBy("form-name", "cmake/engine/generated/Its_List.h", 1, "lower case", [](Tree& tree) {
      Put(tree, "cmake/engine/generated/Its_List.h", kHead);
    });

    KeepsRule("form-kind");
    RefusedBy("form-kind", kModule, 4, "without include_guard", [](Tree& tree) {
      Put(tree, kModule, kHead + "function(scfa_planted)\nendfunction()\n");
    });
    RefusedBy("form-kind", kRules, 0, "in a table", [](Tree& tree) {
      Add(tree, kRules, "message(\"rows\")\n");
    });
    RefusedBy("form-kind", kEntry, 4, "file(...) at file level", [](Tree& tree) {
      Put(tree, kEntry, Entry("file(MAKE_DIRECTORY x)"));
    });
    RefusedBy("form-kind", kOwners, 0, "no kind", [](Tree& tree) {
      Replace(tree, kOwners, "scfa_entry(tests/ LAYER tests KIND entry", "scfa_entry(tests/ LAYER tests KIND thing");
    });

    KeepsRule("form-constant");
    for (const char* const line :
         {"set(SCFA_MARK x)", "option(SCFA_X \"x\" ON)", "list(APPEND SCFA_X y)", "string(APPEND SCFA_X y)"}) {
      RefusedBy("form-constant", kModule, 8, "at file level", [&](Tree& tree) {
        Put(tree, kModule, Module("") + line + "\n");
      });
    }

    KeepsRule("form-length");
    RefusedBy("form-length", "cmake/deps/dependencies.cmake", 400, "its row allows", [](Tree& tree) {
      Add(tree, "cmake/deps/dependencies.cmake", std::string(200, '\n'));
    });
  }

  // ---- Uses ----

  TEST(
    BuildRules,
    UsePathsAreWrittenOut
  )
  {
    KeepsRule("path-computed");
    for (const char* const line :
         {"include(ScfaCache)",
          "include(\"${CMAKE_CURRENT_LIST_DIR}/gone.cmake\")",
          "scfa_run(WHY \"runs it\" COMMAND x -P \"${script}\")"}) {
      RefusedBy("path-computed", kModule, 6, "no text shows", [&](Tree& tree) {
        Put(tree, kModule, Module(line));
      });
    }
  }

  TEST(
    BuildRules,
    TheLeastCMakeIsSaidOnce
  )
  {
    KeepsRule("cmake-least");
    for (const auto& [line, part] : std::vector<std::pair<std::string, std::string>>{
           {"cmake_policy(SET CMP0156 OLD)", "a second least CMake"},
           {"cmake_minimum_required(VERSION 3.25)", "a second least CMake"},
           {"if(CMAKE_VERSION VERSION_LESS 4.5)\nendif()", "asks which CMake runs"},
           {"if(\"${CMAKE_VERSION}\" VERSION_LESS 4.5)\nendif()", "asks which CMake runs"},
         }) {
      RefusedBy("cmake-least", kModule, 6, part, [&](Tree& tree) {
        Put(tree, kModule, Module(line));
      });
    }
    // Only the two scripts that bring the right CMake may ask which one runs; the least one stays a fault there too.
    Passes([](Tree& tree) {
      Add(tree, "cmake/launch/scfa.cmake", "if(CMAKE_VERSION VERSION_LESS 4.5)\nendif()\n");
    });
    RefusedBy("cmake-least", "cmake/launch/scfa.cmake", 0, "a second least CMake", [](Tree& tree) {
      Add(tree, "cmake/launch/scfa.cmake", "cmake_policy(VERSION 3.25)\n");
    });
    RefusedBy("cmake-least", kEntry, 1, "does not say the least CMake", [](Tree& tree) {
      Put(tree, kEntry, Entry("project(planted)"));
    });
    RefusedBy("cmake-least", kEntry, 5, "not said in the first line", [](Tree& tree) {
      Put(
        tree,
        kEntry,
        Entry(
          "project(planted)\ninclude(\"${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake\" NO_POLICY_SCOPE "
          "NO_DIAGNOSTIC_SCOPE)"
        )
      );
    });
    RefusedBy(
      "cmake-least", kModule, 1, "does not say the least CMake", [](Tree& tree) { // a script, as something starts it
      Put(tree, kModule, Module(""));
      Put(
        tree,
        "cmake/base/more.cmake",
        Module("scfa_run(WHY \"runs it\" COMMAND x -P \"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/planted.cmake\")")
      );
    }
    );
    RefusedBy("cmake-least", kPresets, 1, "cmakeMinimumRequired is not", [](Tree& tree) {
      Replace(tree, kPresets, "\"cmakeMinimumRequired\": { \"major\": ", "\"cmakeMinimumRequired\": { \"major\": 1");
    });
    RefusedBy("cmake-least", kPresets, 1, "cmakeMinimumRequired is not 1", [](Tree& tree) {
      Replace(tree, kTools, "scfa_tool(ALL cmake RELEASE ", "scfa_tool(ALL cmake RELEASE 1");
    });
  }

  TEST(
    BuildRules,
    RulesCarryTheirSamples
  )
  {
    SCOPED_TRACE("docs/rules/an-architecture-guard-reads-words.md, docs/rules/a-check-is-never-weakened.md");
    const auto markdown = rules::ReadMarkdown(
      "fixture.md",
      "# Hi, `There`!\n\n> The rule.\n\n# Hi, There!\n\n[link](target.md) ![image](picture.png)\n\n"
      "| A | B |\n| - | - |\n| x | y |\n\n```sh\necho here\n```\n"
    );
    ASSERT_EQ(markdown.headings.size(), 2);
    EXPECT_EQ(markdown.headings[0].anchor, "hi-there");
    EXPECT_EQ(markdown.headings[1].anchor, "hi-there-1");
    EXPECT_TRUE(markdown.introductoryQuote);
    ASSERT_EQ(markdown.links.size(), 2);
    EXPECT_EQ(markdown.links[0].line, 7);
    EXPECT_EQ(markdown.links[0].target, "target.md");
    EXPECT_TRUE(markdown.links[1].image);
    EXPECT_EQ(markdown.links[1].target, "picture.png");
    ASSERT_EQ(markdown.tables.size(), 1);
    ASSERT_EQ(markdown.tables[0].rows.size(), 2);
    ASSERT_EQ(markdown.tables[0].rows[1].size(), 2);
    EXPECT_EQ(markdown.tables[0].rows[1][1].text, "y");
    EXPECT_EQ(markdown.tables[0].rows[1][1].line, 11);
    ASSERT_EQ(markdown.code.size(), 2);
    EXPECT_EQ(markdown.code[0].line, 1);
    EXPECT_EQ(markdown.code[1].line, 13);
    EXPECT_TRUE(markdown.code[1].block);
    const auto page = rules::DescribeRulePage(Real());
    const auto declarations = rules::ReadCommands(kRules, Real().texts.at(kRules));
    const auto ruleCount = std::ranges::count_if(declarations, [](const auto& row) {
      return row.name == "scfa_rule";
    });
    EXPECT_EQ(std::ranges::count(page, '\n'), ruleCount + 1);
    Tree added = Real();
    added.names.insert("cmake/base/another-file.cmake");
    added.texts.emplace("cmake/base/another-file.cmake", "# A source file with no new rule.\n");
    EXPECT_EQ(rules::DescribeRulePage(added), page);
    const auto samples = rules::CheckRuleSamples();
    ASSERT_FALSE(samples.empty());
    for (const auto& sample : samples) {
      SCOPED_TRACE(sample.rule);
      if (sample.evaluations == 0 && sample.expected.empty()) {
        EXPECT_TRUE(sample.found.empty()) << Told(sample.found);
      } else {
        EXPECT_TRUE(rules::SamplePassed(sample)) << Told(sample.found);
      }
    }
  }

  struct InputSample
  {
    using Scope = rules::FileScope;
    std::string_view file;
    bool foreign;
  };

  struct InputRule
  {
    using Facts = InputSample;
    static constexpr std::string_view id = "input-device-owner";
    static constexpr std::string_view scope = "input sources";
    static constexpr std::array breaches{
      rules::PlantedBreach<InputSample>{{"input/handler.cpp", true}, {"input/handler.cpp", 1, "foreign device"}}
    };
    static constexpr std::array clean{InputSample{"input/handler.cpp", false}};

    static void Judge(
      const Facts& file,
      rules::Faults& faults
    )
    {
      if (file.foreign) {
        faults.push_back(
          {std::string(id), std::string(file.file), 1, "device", "foreign device", "Use the input device port"}
        );
      }
    }
  };

  TEST(
    BuildRules,
    TheSameEvaluatorRunsAnInputPolicy
  )
  {
    using Policy = rules::RuleList<rules::FileRule<InputRule>>;
    const std::array files{InputRule::breaches.front().input, InputRule::clean.front()};
    rules::Evaluation result;
    Policy::Judge([&](std::type_identity<InputSample>) -> const auto& {
      return files;
    }, result.faults);
    ASSERT_EQ(result.faults.size(), 1U);
    EXPECT_EQ(result.faults.front().rule, InputRule::id);
    const auto samples = Policy::CheckSamples([](const InputSample& sample, const auto& visit) {
      visit(sample);
    });
    ASSERT_EQ(samples.size(), 2U);
    EXPECT_EQ(samples[0].found.front().file, files.front().file);
    EXPECT_TRUE(samples[1].found.empty());
    const std::vector<rules::Exception> exceptions{
      {"input-device-owner",
       {"input/handler.cpp"},
       {{"device", 1}},
       "the fixture needs one device",
       "when ownership is assigned",
       {},
       1}
    };
    rules::ApplyExceptions(
      exceptions,
      std::set<std::string>{"input-device-owner"},
      {"input-exception", "input/allow.txt", "input/rules.txt", {}, {}},
      [](const auto&, const auto&) {
      return true;
    },
      kToday,
      result
    );
    EXPECT_TRUE(result.faults.empty());
    EXPECT_EQ(result.exceptions.at("input-device-owner").declared, 1U);
    EXPECT_EQ(result.exceptions.at("input-device-owner").suppressed, 1U);
  }

  TEST(
    BuildRules,
    GitInventoryKeepsEveryByteOfAName
  )
  {
    const auto folder = rules::WorkFolder("git-inventory");
    std::filesystem::create_directories(folder);
    const std::string file = "a\t\"quoted\"\r.cmake";
    if constexpr (!SCFA_PLATFORM_WINDOWS) {
      std::ofstream(folder / file) << "# a module with an unusual name\n";
      std::string input = file;
      input += '\0';
      std::istringstream paths(input);
      const auto tree = rules::ReadTree(folder, paths);
      EXPECT_TRUE(tree.names.contains(file));
      EXPECT_TRUE(tree.texts.contains(file));
    }
  }

  TEST(
    BuildRules,
    CodeOwnersMustExist
  )
  {
    RefusedBy("file-owner", ".github/CODEOWNERS", 1, "missing", [](Tree& tree) {
      tree.texts.erase(".github/CODEOWNERS");
      tree.names.erase(".github/CODEOWNERS");
    });
  }

  TEST(
    BuildRules,
    InventoryDoesNotDependOnItsWorkers
  )
  {
    constexpr char paths[] = "CMakeLists.txt\0tests/checkout/Checkout.cpp\0"
                             "tests/checkout/Checkout.h\0CMakeLists.txt\0no-such-file.cmake\0";
    const std::string names(paths, sizeof paths - 1);
    const auto select = [](const std::string& file) {
      return file.ends_with(".cpp");
    };
    std::istringstream single(names);
    std::istringstream parallel(names);
    const auto one = rules::ReadTree(rules::kSource, single, select);
    const auto many = rules::ReadTree(rules::kSource, parallel, select, 4);
    EXPECT_EQ(one.names, many.names);
    EXPECT_EQ(one.links, many.links);
    EXPECT_EQ(one.texts, many.texts);
    EXPECT_EQ(one.names.size(), 3U);
    ASSERT_EQ(one.texts.size(), 1U);
    EXPECT_TRUE(one.texts.contains("tests/checkout/Checkout.cpp"));
  }

  TEST(
    BuildRules,
    FileRulesIgnoreOtherFiles
  )
  {
    Tree before = Real();
    Put(
      before,
      kModule,
      "include(cmake/base/least.cmake NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)\n" + std::string(kHead) +
        "message(STATUS \"work at file scope\")\n"
    );
    Tree after = before;
    const std::string shadow = "cmake/base/cmake/base/least.cmake";
    Put(after, shadow, Module("set(value 1)"));
    auto unchangedFiles = rules::JudgeFiles(after);
    std::erase_if(unchangedFiles, [&](const Fault& fault) {
      return fault.file == shadow;
    });
    EXPECT_EQ(rules::JudgeFiles(before), unchangedFiles);

    const auto kind = [](const Tree& tree) {
      auto faults = rules::Judge(tree, kToday).faults;
      std::erase_if(faults, [](const Fault& fault) {
        return fault.file != kModule || fault.rule != "form-kind";
      });
      return faults;
    };
    EXPECT_TRUE(kind(before).empty());
    EXPECT_EQ(kind(after).size(), 2U);
  }

  TEST(
    BuildRules,
    NoOldWayComesBack
  )
  {
    KeepsRule("way-path");
    KeepsRule("way-folder");
    KeepsRule("way-flag");
    KeepsRule("way-link");
    KeepsRule("way-empty");
    KeepsRule("way-find");
    KeepsRule("way-macro");
    KeepsRule("way-option");
    KeepsRule("way-list");
    KeepsRule("way-silence");
    KeepsRule("way-skip");
    RefusedBy(
      "way-folder",
      {{Module("set(a \"${CMAKE_SOURCE_DIR}/src\")"), "CMAKE_SOURCE_DIR"},
       {Module("cmake_path(GET CMAKE_BINARY_DIR FILENAME a)"), "CMAKE_BINARY_DIR"}}
    );
    RefusedBy(
      "way-flag",
      {{Module("set(a \"$<BOOL:${APPLE}>\")"), "of a flag of CMake"},
       {Module("list(APPEND a ${CMAKE_HOST_WIN32})"), "of a flag of CMake"}}
    );
    RefusedBy(
      "way-link",
      {{Module("target_link_libraries(a b)"), "without saying for whom"},
       {Module("target_link_libraries(a \"$<$<BOOL:1>:b>\")"), "without saying for whom"}}
    );
    RefusedBy(
      "way-empty",
      {{Module("get_property(a GLOBAL PROPERTY A) if(a STREQUAL \"\")\nendif()"), "left unset"},
       {Module("get_property(a GLOBAL PROPERTY A) if(b AND NOT b STREQUAL a)\nendif()"), "left unset"},
       {Module("get_property(a GLOBAL PROPERTY A) if(b) elseif(a MATCHES x)\nendif()"), "left unset"}}
    );
    RefusedBy(
      "way-find",
      {{Module("find_program(a NAMES b)"), "what happens without it"},
       {Module("find_program(a NAMES b OPTIONAL)"), "what happens without it"},
       {Module("find_program(a NAMES b OPTIONAL)\nif(\"a\")\nset(a substitute)\nendif()"), "what happens without it"},
       {Module("find_package(A QUIET)"), "what happens without it"},
       {Module("find_library(a b)"), "what happens without it"}}
    );
    RefusedBy(
      "way-option",
      {{Module("add_compile_options(-O1)"), "for a whole folder"},
       {Module("add_link_options(-s)"), "for a whole folder"},
       {Module("include_directories(a)"), "for a whole folder"},
       {Module("set(CMAKE_CXX_FLAGS -O1)"), "CMAKE_CXX_FLAGS"},
       {Module("string(APPEND CMAKE_C_FLAGS_RELEASE \" -O1\")"), "CMAKE_C_FLAGS_RELEASE"},
       {Module("list(APPEND CMAKE_EXE_LINKER_FLAGS -s)"), "CMAKE_EXE_LINKER_FLAGS"}}
    );
    RefusedBy(
      "way-skip",
      {{Module("set_tests_properties(a PROPERTIES SKIP_RETURN_CODE 77)"), "SKIP_RETURN_CODE"},
       {Module("set_property(TEST a PROPERTY DISABLED ON)"), "DISABLED"},
       {Module("set_tests_properties(a PROPERTIES SKIP_REGULAR_EXPRESSION \"no server\")"), "no server"}}
    );
    // The new way of each, and what only looks like an old one.
    Passes([](Tree& tree) {
      Put(
        tree,
        kModule,
        Module(
          "cmake_path(GET b PARENT_PATH a)\nset(a \"${PROJECT_SOURCE_DIR}/src\")\ntarget_link_libraries(a PRIVATE b)\n"
          "find_program(a NAMES b OPTIONAL)\nif(NOT a)\nset(a substitute)\nendif()\n"
          "find_package(A REQUIRED)\ntarget_compile_options(a PRIVATE -O1)\n"
          "set(CMAKE_REQUIRED_FLAGS -O1)\nfile(GLOB a CONFIGURE_DEPENDS \"${b}/*.cpp\")\nfile(GLOB a \"${b}/*.txt\")\n"
          "cmake_diagnostic(SET CMD_DEPRECATED SEND_ERROR)\nget_property(a GLOBAL PROPERTY A)\n"
          "if(\"${a}\" STREQUAL \"\")\nendif()\nget_property(b GLOBAL PROPERTY B SET)\nif(b EQUAL "
          "1)\nendif()\nif(\"${c}\" STREQUAL \"a\")\nendif()"
        )
      );
    });
  }

  // ---- Marks ----

  TEST(
    BuildRules,
    NobodyCallsTheBareCommand
  )
  {
    KeepsRule("bare-command");
    std::set<std::string> commands;
    for (const auto& [function, marks] : rules::ReadRows(Real().texts).marks) {
      commands.insert(marks.standsFor.begin(), marks.standsFor.end());
    }
    EXPECT_GT(commands.size(), 15U);
    std::vector<std::pair<std::string, std::string>> bare;
    for (const std::string& command : commands) {
      const std::size_t part = command.find(':');
      bare.emplace_back(
        Module(
          part == std::string::npos ? command + "(x COMMAND_ERROR_IS_FATAL)" // else another rule asks for its end
                                    : command.substr(0, part) + "(" + command.substr(part + 1) + " y)"
        ),
        "without its marks"
      );
    }
    RefusedBy("bare-command", bare);
  }

  // CMake says nothing of a program that failed when the call does not ask.
  TEST(
    BuildRules,
    AProgramWhoseEndNobodyLooksAtIsRefused
  )
  {
    KeepsRule("program-unjudged");
    const std::string file = "cmake/base/run/planted.cmake"; // the one folder where the bare command may stand
    const std::vector<std::pair<std::string, std::string>> calls{
      {"execute_process(COMMAND a OUTPUT_VARIABLE said ERROR_QUIET)", "names no end"},
      {"execute_process(${ARGV})", "names no end"},
      {"execute_process(COMMAND a RESULT_VARIABLE end)", "`end`, and nothing looks at it"},
      {"execute_process(COMMAND a RESULTS_VARIABLE ends) set(ends 0)", "`ends`, and nothing looks at it"},
      {"execute_process(COMMAND a RESULT_VARIABLE end) execute_process(COMMAND b RESULT_VARIABLE end)",
       "`end`, and nothing looks at it"},
      {"execute_process(COMMAND a RESULT_VARIABLE end) if(ending)\nendif()", "`end`, and nothing looks at it"},
      {"execute_process(COMMAND a RESULT_VARIABLE end) message(STATUS \"a ended with ${end}\")",
       "`end`, and nothing looks at it"},
      {"execute_process(COMMAND a RESULT_VARIABLE end) file(GENERATE OUTPUT a.log CONTENT \"${end}\")",
       "`end`, and nothing looks at it"},
      {"execute_process(COMMAND a RESULT_VARIABLE end) set(said \"a: ${end}\") string(APPEND all \"${said}\") "
       "message(\"${all}\")",
       "`end`, and nothing looks at it"},
      {"execute_process(COMMAND a OUTPUT_VARIABLE said RESULT_VARIABLE end) if(NOT said)\nmessage(\"${end}\")\nendif()",
       "`end`, and nothing looks at it"},
      {"cmake_language(EVAL CODE \"execute_process(COMMAND a OUTPUT_VARIABLE b)\")", "names no end"},
      {"cmake_language(EVAL CODE \"execute_process(COMMAND a RESULT_VARIABLE b) execute_process(COMMAND a)\")",
       "names no end"}
    };
    for (const auto& [call, words] : calls) {
      SCOPED_TRACE(call);
      RefusedBy("program-unjudged", file, 0, words, [&file, body = call](Tree& tree) {
        Put(tree, file, Module(body));
      });
    }
    for (const std::string call :
         {"execute_process(COMMAND a COMMAND_ERROR_IS_FATAL ANY)",
          "execute_process(COMMAND a RESULT_VARIABLE end) if(NOT end EQUAL 0)\nendif()",
          "while(end)\nexecute_process(COMMAND a RESULT_VARIABLE end)\nendwhile()",
          "execute_process(COMMAND a RESULTS_VARIABLE ends) set(said \"${ends}\" PARENT_SCOPE)",
          "execute_process(COMMAND a RESULT_VARIABLE end) set(bad \"${end}\") list(REMOVE_ITEM bad 0) if(bad)\nendif()",
          "execute_process(COMMAND a RESULT_VARIABLE end) set(BAD \"${end}\") if(BAD)\nendif()",
          "execute_process(COMMAND a RESULT_VARIABLE end) scfa_judge(\"${end}\")",
          "execute_process(COMMAND a RESULT_VARIABLE ${out})",
          "cmake_language(EVAL CODE \"execute_process(COMMAND a RESULT_VARIABLE b)\")"}) {
      SCOPED_TRACE(call);
      Passes([&](Tree& tree) {
        Put(tree, file, Module(call));
      });
    }
  }

  TEST(
    BuildRules,
    EachMarkIsThereAndSaysSomething
  )
  {
    KeepsRule("mark-missing");
    KeepsRule("mark-empty");
    KeepsRule("mark-private");
    std::vector<std::pair<std::string, std::string>> missing;
    std::vector<std::pair<std::string, std::string>> empty;
    std::vector<std::pair<std::string, std::string>> named;
    for (const auto& [function, marks] : rules::ReadRows(Real().texts).marks) {
      std::vector<std::string> words = marks.given;
      if (!marks.oneOf.empty()) {
        words.push_back(marks.oneOf.front());
      }
      // The call of `function` with all its marks, one of them left out or changed.
      const auto call = [&](const std::string& other, const std::string& instead) {
        std::string text = function + "(planted-one";
        for (const std::string& word : words) {
          text += word == other ? instead : " " + word + " \"some words that say it\"";
        }
        return Module(text + ")");
      };
      for (const std::string& word : words) {
        missing.emplace_back(call(word, ""), word);
        empty.emplace_back(call(word, " " + word), word);
        if (marks.plain.contains(word)) {
          continue;
        }
        for (const char* const text : {"", "test", "misc", "Planted one", "???"}) {
          empty.emplace_back(call(word, " " + word + " \"" + text + "\""), word);
        }
        for (const char* const text :
             {"copies /Users/me/x", "of $ENV{USER} alone", "in ${PROJECT_SOURCE_DIR} somewhere"}) {
          named.emplace_back(call(word, " " + word + " \"" + text + "\""), word);
        }
      }
    }
    EXPECT_GT(missing.size(), 20U);
    RefusedBy("mark-missing", missing);
    RefusedBy("mark-empty", empty);
    RefusedBy("mark-private", named);
  }

  // ---- What runs ----

  std::string Said(
    const std::string& name
  )
  {
    return rules::Prints(
      "\"-DCASE=" + name + "\" -P \"" + (rules::kSource / "tests/launch/marks.cmake").generic_string() + "\""
    );
  }

  /**
   * What is said about a build in whose folder ccache refused `calls`, when it counted `counters` beside them.
   */
  std::string SaidOfRefusedCalls(
    const std::string& calls,
    const std::string& counters
  )
  {
    const auto record = rules::WorkFolder("refused-calls");
    std::filesystem::create_directories(record);
    std::ofstream(record / "refused.txt") << calls; // the name that cmake/base/record/caches.cmake gives it
    return rules::Prints(
      "\"-DCASE=cache with refused calls: " + counters + "\" \"-DRECORD=" + record.generic_string() + "\" -P \"" +
      (rules::kSource / "tests/launch/marks.cmake").generic_string() + "\""
    );
  }

  /**
   * What is said about `call`, a wrong call of a mark. It is a text here, so that the checks read no wrong call in a
   * script.
   */
  std::string SaidOfCall(
    const std::string& call
  )
  {
    const auto folder = rules::WorkFolder("wrong-calls");
    std::filesystem::create_directories(folder);
    std::ofstream(folder / "wrong-call.cmake")
      << "include(\"" << (rules::kSource / "tests/launch/marks.cmake").generic_string() << "\")\n"
      << call << "\nmessage(\"it went on\")\n";
    return rules::Prints("-P \"" + (folder / "wrong-call.cmake").generic_string() + "\"");
  }

  /**
   * What is said about the case `name` of declared-tests.cmake.
   */
  std::string SaidOfTests(
    const std::string& name
  )
  {
    return rules::Prints(
      "\"-DCASE=" + name + "\" -P \"" + (rules::kSource / "tests/launch/declared-tests.cmake").generic_string() + "\""
    );
  }

  /**
   * What the checks of the options say about the case `name` of option-rows.cmake.
   */
  std::string SaidOfOptions(
    const std::string& name
  )
  {
    return rules::Prints(
      "\"-DCASE=" + name + "\" -P \"" + (rules::kSource / "tests/launch/option-rows.cmake").generic_string() + "\""
    );
  }

  /**
   * What a script said that keeps the rule `rule`.
   */
  void KeepsRule(
    const std::string& rule,
    const std::string& said
  )
  {
    EXPECT_TRUE(!said.contains(rule + ": ") && said.contains("it went on") && !said.contains("CMake Error")) << said;
  }

  /**
   * What a script said that the rule `rule` stopped: it did not go on.
   */
  void RefusedBy(
    const std::string& rule,
    const std::string& said
  )
  {
    EXPECT_TRUE(
      said.contains("  " + rule + ": ") && said.contains("What to do: ") && said.contains("docs/development/build/")
    ) << said;
    EXPECT_FALSE(said.contains("it went on")) << said;
  }

  /**
   * What is said on the computer `name` of no-pinned-compiler.cmake, with the cache of this build.
   */
  std::string SaidOnComputer(
    const std::string& name
  )
  {
    return rules::Prints(
      "-DCASE=" + name + " \"-DBUILD=" + rules::BuildFolder() + "\" \"-DWORK=" + rules::BuildFolder() +
      "/tests/launch/no-pinned-compiler/" + name + "\" \"-DSCFA_CACHE_DIR=" + scfa::tests::PathFromBuild("cache") +
      "\" -P \"" + (rules::kSource / "tests/launch/no-pinned-compiler.cmake").generic_string() + "\""
    );
  }

  // The one cause stands in the fault, all of CMake's words in the file that it names.
  TEST(
    BuildRules,
    NoOtherCompilerMakesTheChecker
  )
  {
    SCOPED_TRACE("docs/rules/everything-is-built-with-the-pinned-tools-or-not-at-all.md");
    KeepsRule("compiler-not-pinned", SaidOnComputer("right"));
    RefusedBy("compiler-not-pinned", SaidOnComputer("none"));
    RefusedBy("compiler-not-pinned", SaidOnComputer("unasked"));
    const std::string missing = SaidOnComputer("missing");
    RefusedBy("compiler-not-pinned", missing);
    EXPECT_TRUE(missing.contains("no-clang is not a full path to an existing")) << missing;
    EXPECT_TRUE(missing.contains("/compiler-not-pinned.txt")) << missing;
    EXPECT_FALSE(missing.contains("CMAKE_CXX_COMPILER")) << missing << "what only follows belongs into the file";
  }

  // CMake looks for unset variables only below the folder in which it was started.
  TEST(
    BuildRules,
    AScriptStartsWhereItsVariablesAreSeen
  )
  {
    const std::string script = " -DCASE=right -P \"" + (rules::kSource / "tests/launch/marks.cmake").generic_string();
    const auto from = [&](const std::filesystem::path& folder) {
      return rules::Prints(
        "-E chdir \"" + folder.generic_string() + "\" \"" + rules::CMakeProgram() + "\"" + script + "\""
      );
    };
    KeepsRule("script-place", from(rules::kSource));
    RefusedBy("script-place", from(rules::kSource / "cmake"));
  }

  // A script says it goes on, as CMake ends it only behind its last line: what counts is the error and the end.
  TEST(
    BuildRules,
    WhatCMakeWarnsOfEndsTheRun
  )
  {
    for (const auto& [name, says] : std::initializer_list<std::pair<const char*, const char*>>{
           {"an author warning", "CMake Error (author)"},
           {"an old way", "CMake Error (deprecated)"},
           {"an old command", "CMake Error (deprecated)"},
           {"an unset variable", "CMake Error (uninitialized)"}
         }) {
      SCOPED_TRACE(name);
      const std::string said = Said(name);
      EXPECT_TRUE(said.contains(says)) << said;
      EXPECT_FALSE(said.contains("CMake Warning")) << said;
    }
  }

  TEST(
    BuildRules,
    AFunctionRefusesACallWithoutItsMarks
  )
  {
    const std::string right = Said("right");
    KeepsRule("mark-missing", right);
    KeepsRule("folder-in-test", right);
    for (const char* const line :
         {"add_executable: prog;EXCLUDE_FROM_ALL;a.cpp;b.cpp\n",
          "SCFA_FOR;stands for a program;SCFA_NUMBER;launch/target/prog\n",
          "-E;rm;-f;--;/build/out.txt;COMMAND;copy;a;b;;out.txt;COMMAND;second;COMMAND;",
          "-E;compare_files;/build/out.txt;/build/out.txt;DEPENDS;in.txt;COMMENT;Copying the text;WORKING_DIRECTORY;",
          "add_custom_command: TARGET;prog;POST_BUILD;COMMAND;sign;it;COMMENT;Signing the program;WORKING_DIRECTORY;",
          "add_custom_target: app;BYPRODUCTS;app.txt;COMMAND;pack;a;b;COMMENT;Making the app;WORKING_DIRECTORY;",
          "add_test: NAME;walls;COMMAND;scfa_walls_tests;BUILD_DEPENDS;prog\n",
          "add_dependencies: scfa_walls_tests;prog\n",
          "SCFA_BREAKS;units walk through walls\n",
          "set_tests_properties: walls;PROPERTIES;COST;1000\n",
          "run: a;b  c d\n",
          "ask: yes 0\n",
          "ask: 1\n",
          "Another way: a dog, not a cat. It is right too: both have four legs\n"}) {
      EXPECT_TRUE(right.contains(line)) << line << " is missing in:\n" << right;
    }
    for (
      const char* const call :
      {R"cmake(scfa_target(prog KIND EXECUTABLE SOURCES a.cpp))cmake",
       R"cmake(scfa_step(copy DOES "Copying the text" IN in.txt OUT out.txt COMMAND copy))cmake",
       R"cmake(scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" OUT out.txt COMMAND copy))cmake",
       R"cmake(scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" IN in.txt COMMAND copy))cmake",
       R"cmake(scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" IN in.txt OUT out.txt))cmake",
       R"cmake(scfa_step(copy DOES "Copying the text" BECAUSE "the program reads it" IN in.txt AFTER prog COMMAND copy))cmake",
       R"cmake(scfa_step_each_time(app DOES "Making the app" BECAUSE "the system starts nothing else" COMMAND pack))cmake",
       R"cmake(scfa_step_each_time(app DOES "Making the app" BECAUSE "the system starts nothing else" EACH_TIME "it is asked for" COMMAND pack ""))cmake",
       R"cmake(scfa_test(walls SOURCES a.cpp ENGINE none))cmake",
       R"cmake(scfa_test(walls SOURCES a.cpp ENGINE simulation BREAKS "units walk through walls"))cmake",
       R"cmake(scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls" ONLY linux))cmake",
       R"cmake(scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls" ON linux SOURCES b.cpp))cmake",
       R"cmake(scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls" ON SOURCES b.cpp BECAUSE "it is so there"))cmake",
       R"cmake(scfa_test(walls SOURCES a.cpp ENGINE none BREAKS "units walk through walls" ONLY roof))cmake",
       R"cmake(scfa_test(walls b.cpp SOURCES a.cpp ENGINE none BREAKS "units walk through walls"))cmake",
       R"cmake(scfa_test_again(walls_again OF walls BREAKS "units walk through walls" ARGUMENTS --gtest_filter=Walls.*))cmake",
       R"cmake(scfa_test_again(walls_again OF walls BREAKS "units walk through walls"))cmake",
       R"cmake(scfa_test_script(walls PYTHON walls.py))cmake",
       R"cmake(scfa_run(COMMAND "${cmake}" -E true))cmake",
       R"cmake(scfa_ask(answer WHY "whether it is there" COMMAND "${cmake}" -E true))cmake",
       R"cmake(scfa_write(/nowhere/a.txt CONTENT "text"))cmake",
       R"cmake(scfa_delete(/nowhere/a.txt))cmake",
       R"cmake(scfa_instead(WANTED "a cat" TAKEN "a dog"))cmake"}) {
      SCOPED_TRACE(call);
      RefusedBy("mark-missing", SaidOfCall(call));
    }
    const auto client_engine = [](const char* name) {
      return rules::Prints(
        std::string("\"-DCASE=") + name + "\" -P \"" +
        (rules::kSource / "tests/launch/client-engine-marks.cmake").generic_string() + "\""
      );
    };
    RefusedBy("mark-missing", client_engine("unguarded"));
    RefusedBy("mark-missing", client_engine("override"));
    KeepsRule("mark-missing", client_engine("right"));
    // ON reads none of these: without the client, a test that it alone can build ended the configure on Android.
    for (const std::string word :
         {"PROGRAM", "BREAKS", "LABEL", "EACH_BUILD", "ALONE", "PARTS", "FIRST", "EACH_RUN", "ONLY"}) {
      RefusedBy("mark-missing", client_engine((word + " behind ON").c_str()));
    }
    KeepsRule("mark-missing", client_engine("SOURCES behind ON"));
    EXPECT_TRUE(SaidOfCall(R"cmake(scfa_fault(program-end FOUND "one thing" NEEDED "another"))cmake")
                  .contains("mark-missing: scfa_fault(program-end ...) says no NEXT"));
    RefusedBy(
      "mark-empty", SaidOfCall(R"cmake(scfa_target(copy-text KIND EXECUTABLE FOR "Copy text" SOURCES a.cpp))cmake")
    );
    RefusedBy("mark-empty", SaidOfCall(R"cmake(scfa_run(WHY "test" COMMAND "${cmake}" -E true))cmake"));
    RefusedBy(
      "mark-private",
      SaidOfCall(R"cmake(scfa_run(WHY "copies it to /home/somebody/x" COMMAND "${cmake}" -E true))cmake")
    );
    RefusedBy(
      "folder-in-test",
      SaidOfCall(
        R"cmake(scfa_engine_for_tests(none options)
scfa_test(walls SOURCES a.cpp DEFINES "DATA=\"${PROJECT_SOURCE_DIR}/data\"" ENGINE none BREAKS "units walk through walls"))cmake"
      )
    );
    RefusedBy(
      "folder-in-test",
      SaidOfCall(
        R"cmake(scfa_engine_for_tests(none options)
scfa_test(walls SOURCES a.cpp DEFINES "OUT=\"${PROJECT_BINARY_DIR}/a\"" ENGINE none BREAKS "units walk through walls"))cmake"
      )
    );
    RefusedBy("folder-in-test", SaidOfTests("a file with the build folder in a define"));
    RefusedBy("folder-in-test", SaidOfTests("a file with a program in a define"));
    RefusedBy("folder-in-test", SaidOfTests("a file with the checkout in a define"));
    RefusedBy(
      "folder-in-test",
      SaidOfCall(
        R"cmake(scfa_engine_for_tests(none options)
scfa_test(walls SOURCES a.cpp DEFINES "GAME=\"$<TARGET_FILE:game>\"" ENGINE none BREAKS "units walk through walls"))cmake"
      )
    );
  }

  /**
   * One row of the tests makes on each system what it says of that one, and nothing of another.
   */
  TEST(
    BuildRules,
    AHeaderIsIncludedWithTheLettersOfItsFile
  )
  {
    SCOPED_TRACE("docs/rules/what-is-known-early-is-checked-first.md");
    KeepsRule("include-capitals");
    EXPECT_GT(Real().capitalIncludes.size(), 1000U) << "the rule did not see the sources of the engine";
    const std::string file = "src/moho/app/WinMain.cpp";
    for (const std::string header : {"<Windows.h>", "<um/Windows.h>", "\"Windows.h\""}) {
      RefusedBy("include-capitals", file, 2, header, [&](Tree& tree) {
        tree.capitalIncludes[file] = rules::ReadSourceUses(file, "\n#include " + header + "\n").capitals;
      });
    }
    RefusedBy("include-capitals", "src/platform/posix/win32/Psapi.h", 1, "a stand-in", [](Tree& tree) {
      tree.names.emplace("src/platform/posix/win32/Psapi.h");
    });
  }

  TEST(
    BuildRules,
    ATestIsWrittenOnceForAllSystems
  )
  {
    const auto expect = [](
                          const std::string& system,
                          const std::vector<std::string>& there,
                          const std::initializer_list<std::string_view> gone
                        ) {
      SCOPED_TRACE(system);
      const std::string said = Said("rows on " + system);
      for (const std::string& part : there) {
        EXPECT_TRUE(said.contains(part)) << part << "\n" << said;
      }
      for (const auto word : gone) {
        EXPECT_FALSE(said.contains(word)) << word << "\n" << said;
      }
    };
    const std::string tested = "add_test: NAME;walls;COMMAND;scfa_walls_tests;two words\n";
    const std::string doors = "add_test: NAME;doors_again;COMMAND;scfa_doors_tests;--gtest_filter=Doors.Again*;"
                              "--gtest_fail_if_no_test_selected\n"; // a filter whose test is gone fails
    expect(
      "WINDOWS",
      {"/src/a.cpp;/src/w.cpp\n",
       "PRIVATE;one;two;scfa_checkout_for_tests;gtest\n",
       "ROOF=1",
       "WALLS=set:1",
       "LABELS;Sim",
       tested},
      {"posix", "doors", "wine", "CELLAR"}
    );
    expect(
      "LINUX",
      {"/src/a.cpp\n", "PRIVATE;options;posix;scfa_checkout_for_tests;gtest_main\n", "ROOF=1", tested, doors},
      {"w.cpp", "wine", "CELLAR"}
    );
    expect(
      "MACOS",
      {"/src/a.cpp\n", "PRIVATE;options;posix;scfa_checkout_for_tests;gtest_main\n", "ROOF=1", tested, doors},
      {"w.cpp", "wine", "CELLAR"}
    );
    expect(
      "ANDROID",
      {"/src/a.cpp\n", "PRIVATE;options;posix;scfa_checkout_for_tests;gtest_main\n", tested},
      {"w.cpp", "doors", "wine", "CELLAR"}
    );
  }

  /**
   * Each way round a check that is known, planted in a checkout with a history: ways-round-a-check.cmake beside this.
   */
  TEST(
    BuildRules,
    NoExceptionIsForCodeYoungerThanItsCheck
  )
  {
    SCOPED_TRACE("docs/rules/no-check-is-bypassed.md");
    const auto work = rules::WorkFolder("ways-round-a-check");
    std::filesystem::remove_all(work); // a history of an earlier run
    std::filesystem::create_directories(work);
    const auto said = rules::Prints(
      "\"-DWORK=" + work.generic_string() + "\" \"-DPROGRAM=" + rules::RulesProgram() + "\" -P \"" +
      (rules::kSource / "tests/launch/ways-round-a-check.cmake").generic_string() + "\""
    );
    for (const char* const right :
         {"nothing changed",
          "an unchanged pair of filenames with edited contents",
          "a lower count",
          "a row less",
          "a true move",
          "the same constant moved and formatted",
          "an already long file grows within its row",
          "the same target gets another source",
          "the same process gets a working directory",
          "the same post-build command declares its byproduct",
          "the same list constant gets another argument",
          "the same output file gets another argument",
          "the same declared list with no rows",
          "a declared list without entries",
          "the lists out of one pattern",
          "a guarded file edited in place",
          "the second file of a pair of names moved",
          "the first file of a pair of names moved",
          "a moved name gets another file",
          "a name with signs that a key escapes moved",
          "a pair of neighbours moved",
          "a file without include_guard begins with another command",
          "older code when all declarations come",
          "older code when only rules.cmake comes",
          "older code when only marks.cmake comes",
          "older code when only owners.cmake comes",
          "older code when only specific-names.cmake comes",
          "older code split off into a new file",
          "cmake/settings/exceptions.cmake only moved",
          "cmake/settings/specific-name-exceptions.cmake only moved",
          "cmake/launch/linters/not-clean.txt only moved",
          "tests/launch/exception-lists.txt only moved"}) {
      EXPECT_TRUE(said.contains(std::string(right) + ": accepted\n")) << right << "\n" << said;
    }
    for (const char* const round :
         {"a new file with its row",
          "a new filename takes an existing naming allowance",
          "the same, committed",
          "a higher count",
          "a place given to another file",
          "a copy",
          "a move that allows more",
          "the list of names",
          "not-clean.txt",
          "kBuildThemselves",
          "kStillThere",
          "kShortLists",
          "a constant exchanged within its file",
          "a constant exchanged in a renamed file",
          "another target takes the allowance",
          "another program takes the allowance",
          "another script takes the allowance",
          "another computed path takes the allowance",
          "another word takes the allowance",
          "another list constant takes the allowance",
          "another output file takes the allowance",
          "a row in a list with a new name",
          "a file more than the pattern names",
          "a function that the pattern names with another variable",
          "a variable more than the pattern names",
          "a pattern that matches more than it names",
          "an allowance in a different form",
          "the variable and declaration of a list renamed",
          "a guarded file deleted",
          "a guarded file renamed",
          "a row introduced with the history check",
          "a pair of names with another file",
          "a third file beside a moved pair of names",
          "a new file takes the allowance of a moved name",
          "one file of a name moved and the other stayed",
          "two names became one",
          "a file loses its include_guard",
          "a new file without include_guard takes the place of a moved one",
          "a new file when the declarations come",
          "a new breach beside an older one when the declarations come",
          "a breach in rules.cmake itself when it comes",
          "a breach in marks.cmake itself when it comes",
          "a breach in owners.cmake itself when it comes",
          "a breach in specific-names.cmake itself when it comes",
          "a new pair of names when the declarations come",
          "the same words a second time in a new file",
          "older code moved to two files",
          "moved code with one word changed",
          "the same words in another function",
          "older code edited in its place and copied as it was",
          "a new file lacks the include_guard that another one got",
          "the same line of C++ in a new file",
          "exceptions.cmake moved with a new row",
          "specific-name-exceptions.cmake moved with a new row",
          "not-clean.txt moved with a new row",
          "exception-lists.txt moved with a new row",
          "marks.cmake moved with a new mark",
          "an empty tree before the declarations",
          "a mark that only today's declarations have"}) {
      EXPECT_TRUE(said.contains(std::string(round) + ": refused\n")) << round << "\n" << said;
    }
    EXPECT_TRUE(said.contains(rules::kNoWayRound)) << said;
    EXPECT_TRUE(said.contains("a right shallow checkout judged twice at once: accepted, 1 fetches\n")) << said;
    EXPECT_TRUE(said.contains("a wrong shallow merge: refused, 1 fetches\n")) << said;
    EXPECT_TRUE(said.contains("a shallow checkout with its remote gone: missing, 1 fetches\n")) << said;
    EXPECT_TRUE(said.contains("a full checkout: accepted, 0 fetches\n")) << said;
    EXPECT_TRUE(said.contains("the commit before the change")) << said;
    EXPECT_TRUE(said.contains("Git answered: git fetch from origin ended with 128.")) << said;
    EXPECT_TRUE(said.contains("fatal:") && said.contains("not-a-remote")) << said;
    EXPECT_TRUE(said.contains("Allowance history read 1 changed source files")) << said;
    EXPECT_FALSE(said.contains("(it ended with a failure)")) << said;
  }

  // An older result in the folder would be told as that of the new builds, and a folder that a command empties loses
  // them.
  TEST(
    BuildRules,
    TwoBuildsToBeTimedLieAloneInTheirFolder
  )
  {
    const auto work = rules::WorkFolder("folder-for-two-builds");
    std::filesystem::remove_all(work); // the links of an earlier run
    std::filesystem::create_directories(work);
    const auto said = rules::Prints(
      "\"-DWORK=" + work.generic_string() + "\" -P \"" +
      (rules::kSource / "tests/launch/every-kind-of-folder-for-two-builds.cmake").generic_string() + "\""
    );
    for (const char* const right :
         {"a new one",
          "a new one with a slash behind it",
          "an empty one",
          "one of its own among the results",
          "one that a refused command had"}) {
      EXPECT_TRUE(said.contains(std::string(right) + ": accepted\n")) << right << "\n" << said;
    }
    for (const char* const wrong :
         {"an older pair",
          "an older result below a star",
          "the builds",
          "the builds behind their link",
          "the played games",
          "the scratch of the sheet",
          "the frozen checkout",
          "the scratch in capitals",
          "all results",
          "one that another command has just taken",
          "a bracket",
          "a semicolon"}) {
      EXPECT_TRUE(said.contains(std::string(wrong) + ": refused\n")) << wrong << "\n" << said;
    }
    EXPECT_TRUE(said.contains("above a link: as the system\n")) << said;
  }

  // `scfa benchmark` asks for something, and times no two builds that differ in more: benchmark-options.cmake beside
  // this file.
  TEST(
    BuildRules,
    ABenchmarkComparesWhatWasAskedAndNothingElse
  )
  {
    const auto said = [](const std::string& name) {
      return rules::Prints(
        "\"-DWORK=" + rules::WorkFolder("benchmark-options").generic_string() + "\" \"-DCASE=" + name + "\" -P \"" +
        (rules::kSource / "tests/launch/benchmark-options.cmake").generic_string() + "\""
      );
    };
    KeepsRule("benchmark-question", said("right"));
    KeepsRule("benchmark-builds", said("right"));
    for (const char* const name :
         {"two words",
          "no-such-row",
          "optimize=-O3",
          "x87-inline=-mllvm,-inline-threshold=2500",
          "optimize-link=-O2,-Wl,-mllvm,-fp-contract=fast",
          "optimize-link=-Wl,--plugin-opt=-fp-contract=fast",
          "optimize=-O3,-mllvm,-inline-threshold=9",
          "optimize=-O3,-Xclang,-menable-no-nans"}) {
      SCOPED_TRACE(name);
      RefusedBy("benchmark-question", said(name));
    }
    RefusedBy("benchmark-builds", said("a difference that nobody named"));
    RefusedBy("benchmark-builds", said("somebody edits a file"));
    RefusedBy("benchmark-builds", said("somebody edits and stages a file"));
    RefusedBy("benchmark-builds", said("somebody adds a file"));
    RefusedBy("benchmark-builds", said("a candidate that changes the build"));
    RefusedBy("benchmark-builds", said("a candidate that adds a file to the build"));
    RefusedBy("benchmark-builds", said("a candidate that changes the presets"));
    RefusedBy("benchmark-builds", said("a sheet that could not look"));
    RefusedBy("benchmark-builds", said("a sheet without a start"));
    KeepsRule("benchmark-builds", said("package-intact"));
    for (const char* const name :
         {"package-missing-program",
          "package-duplicate-program",
          "package-different-sheet",
          "package-other-side-sheet",
          "package-replaced-program",
          "package-missing-file",
          "package-workflow-game"}) {
      SCOPED_TRACE(name);
      RefusedBy("benchmark-builds", said(name));
    }
  }

  TEST(
    BuildRules,
    NoEndOfAProgramIsPassedBy
  )
  {
    KeepsRule("program-end", Said("right"));
    KeepsRule("program-end", Said("any end"));
    EXPECT_TRUE(Said("any end").contains("ends: ")); // the words for it are the system's
    for (const char* const name :
         {"another end",
          "no program",
          "first of a chain",
          "its own verdict",
          "run that fails",
          "run without a program",
          "run whose first fails"}) {
      SCOPED_TRACE(name);
      RefusedBy("program-end", Said(name));
    }
    KeepsRule("file-stays", Said("right"));
    RefusedBy("file-stays", Said("a file that stays"));
    // With a real ctest: passed-tests.cmake beside this file.
    KeepsRule("test-inputs", SaidOfTests("a test with files"));
    RefusedBy("test-inputs", SaidOfTests("a test without files"));
    KeepsRule("test-inputs", SaidOfTests("a test of another program"));
    RefusedBy("test-inputs", SaidOfTests("a test of another program that says nothing"));
    const std::string reads = Said("a row that reads cmake/base");
    KeepsRule("mark-missing", reads);
    EXPECT_TRUE(reads.contains("walls;PROPERTIES;SCFA_READS;cmake/base;.;tests/launch")) << reads;
    EXPECT_TRUE(reads.contains("walls;PROPERTIES;SCFA_EACH_RUN;it asks the moon")) << reads;
    RefusedBy("mark-missing", Said("a row that reads no/such/file"));
  }

  TEST(
    BuildRules,
    AMadeFileHasItsReaderAndAScriptItsPart
  )
  {
    KeepsRule("test-part", SaidOfTests("a script with a part"));
    RefusedBy("test-part", SaidOfTests("a script without a part"));
    KeepsRule("made-files", SaidOfTests("made files, all named"));
    for (const char* const name :
         {"made files, one not named",
          "made files, one not compiled",
          "made files, no target",
          "made files, nothing seen"}) {
      SCOPED_TRACE(name);
      RefusedBy("made-files", SaidOfTests(name));
    }
  }

  TEST(
    BuildRules,
    OnlyWhatPeopleGetHasTheCommit
  )
  {
    KeepsRule("commit-reach", SaidOfTests("the commit, only where it belongs"));
    for (const char* const name :
         {"the commit, in a test", "the commit, not found where it is", "the commit, no program"}) {
      SCOPED_TRACE(name);
      RefusedBy("commit-reach", SaidOfTests(name));
    }
    const std::string said = SaidOfTests("the commit, in a test"); // CMake breaks the line where it likes
    EXPECT_TRUE(said.contains("these 2 programs again: walls_tests,") && said.contains("roof_tests")) << said;
  }

  // ---- The rules themselves ----

  TEST(
    BuildRules,
    AnExceptionIsNeededAndSaysWhy
  )
  {
    KeepsRule("exception-needless");
    const std::string why = " BECAUSE \"the text says why\" ENDS \"with the next step\"";
    for (const auto& [row, part] : std::vector<std::pair<std::string, std::string>>{
           {"form-name FILE cmake/base/least.cmake" + why, "does not break form-name any more"},
           {"form-name FILE cmake/base/gone.cmake" + why, "does not break form-name any more"},
           {"bare-command FILE cmake/base/least.cmake USES execute_process=1" + why, "with execute_process any more"},
           {"bare-command FILE cmake/base/least.cmake USES execute_process" + why, "needs an operand or count"},
           {"no-such-rule FILE cmake/base/least.cmake" + why, "is no rule"},
           {"rule-untested FILE cmake/settings/rules.cmake" + why, "is no rule that may be broken"},
           {"form-name FILE cmake/base/least.cmake ENDS \"with the next step\"", "does not say BECAUSE"},
           {"form-name FILE cmake/base/least.cmake BECAUSE \"the text says why\"", "does not say BECAUSE"},
           {"form-name" + why, "without a last day"},
           {"file-owner FILE cmake/base/least.cmake" + why, "no LAYER answers"},
           {"file-owner" + why + " UNTIL 2099-12-31", "cannot be turned off"},
           {"layer-upwards" + why + " UNTIL 2099-12-31", "cannot be turned off"},
           {"form-name" + why + " UNTIL 2026-12-24", "is over"},
           {"form-name" + why + " UNTIL soon", "not a calendar date"},
         }) {
      RefusedBy("exception-needless", kExceptions, 0, part, [&](Tree& tree) {
        AddException(tree, row);
      });
    }
    // One fault less than the row allows: it has to get shorter.
    const std::string file = "cmake/planted/x.cmake";
    RefusedBy("exception-needless", kExceptions, 0, "needs execute_process=1 and has 2", [&](Tree& tree) {
      Put(tree, kModule, Module("execute_process(COMMAND x COMMAND_ERROR_IS_FATAL ANY)"));
      AddException(tree, std::string("bare-command FILE ") + kModule + " USES execute_process=2" + why);
    });
    // One more than it allows is a fault of the rule itself.
    RefusedBy("bare-command", kModule, 6, "its row allows execute_process=1 of 2", [&](Tree& tree) {
      Put(
        tree,
        kModule,
        Module(
          "execute_process(COMMAND x COMMAND_ERROR_IS_FATAL ANY)\nexecute_process(COMMAND y COMMAND_ERROR_IS_FATAL ANY)"
        )
      );
      AddException(tree, std::string("bare-command FILE ") + kModule + " USES execute_process=1" + why);
    });
    RefusedBy("form-kind", "src/editor/CMakeLists.txt", 0, "its row allows work=", [](Tree& tree) {
      auto& text = tree.texts.at("src/editor/CMakeLists.txt");
      const auto blank = text.rfind("\n\n");
      ASSERT_NE(blank, std::string::npos);
      text.replace(blank, 2, "\nmessage(STATUS \"one more top-level command\")\n");
    });
    RefusedBy("way-silence", "cmake/base/run/environment.cmake", 0, "allows CMD_UNINITIALIZED=1 of 2", [](Tree& tree) {
      Add(
        tree,
        "cmake/base/run/environment.cmake",
        "\nfunction(scfa_more)\n"
        "cmake_diagnostic(SET CMD_UNINITIALIZED IGNORE)\nendfunction()\n"
      );
    });
  }

  TEST(
    BuildRules,
    ARuleThatIsOffIsToldAndComesBack
  )
  {
    Tree tree = Real();
    const std::string file = "cmake/base/run/planted.cmake";
    Put(tree, file, Module("execute_process(COMMAND x)"));
    AddException(
      tree, "program-unjudged COUNT 1 BECAUSE \"it stops the release\" ENDS \"with its cure\" UNTIL 2026-12-26"
    );
    const auto off = rules::Judge(tree, "2026-12-26");
    EXPECT_TRUE(off.faults.empty()) << Told(off.faults);
    // The tree's own notes stand in the same list: a rule of a game module is off until that module has a file.
    ASSERT_EQ(off.told.size(), rules::Judge(Real(), "2026-12-26").told.size() + 1);
    EXPECT_TRUE(
      architecture_check::Tell(off).contains(
        "A rule is off: program-unjudged is off until 2026-12-26: it stops the release"
      )
    );
    const auto later = rules::Judge(tree, "2026-12-27");
    EXPECT_TRUE(
      std::ranges::any_of(later.faults, [&](const Fault& fault) {
      return fault.rule == "program-unjudged" && fault.file == file;
    })
    ) << Told(later.faults);
  }

  TEST(
    BuildRules,
    EachRuleHasItsTest
  )
  {
    SCOPED_TRACE("docs/rules/a-hole-in-a-check-is-closed-at-once.md");
    KeepsRule("rule-untested");
    RefusedBy("rule-untested", kRules, 0, "has no test with a clean case", [](Tree& tree) {
      Add(tree, kRules, "scfa_rule(planted BORDER all HOME text PAGE \"README.md#layers\" REASON \"it is new\")\n");
    });
    RefusedBy("rule-untested", kRules, LineOf(kRules, "scfa_rule(form-name"), "REASON", [](Tree& tree) {
      Replace(tree, kRules, "REASON \"a name of another kind", "BORDER \"a name of another kind");
    });
    RefusedBy("rule-untested", kRules, 0, "has no test with a planted fault", [](Tree& tree) {
      Add(tree, kRules, "scfa_rule(planted BORDER all HOME text PAGE \"README.md#layers\" REASON \"it is new\")\n");
      Add(tree, "tests/launch/EntryRules.cpp", "\n// KeepsRule(\"planted\"); RefusedBy(\"planted\");\n");
      Put(
        tree,
        "tests/launch/Unregistered.cpp",
        "TEST(BuildRules, Unregistered) { KeepsRule(\"planted\"); "
        "RefusedBy(\"planted\"); }\n"
      );
    });
    // A rule whose only planted fault is taken out of the tests.
    RefusedBy(
      "rule-untested",
      kRules,
      LineOf(kRules, "scfa_rule(files-judged"),
      "no test with a planted fault",
      [](Tree& tree) {
      std::string& text = tree.texts.at("tests/launch/BuildRules.cpp");
      const std::string fault = "RefusedBy(\"files-judged\"";
      for (std::size_t at = text.find(fault); at != std::string::npos; at = text.find(fault)) {
        text.replace(at, fault.size(), "Nothing(\"files-judged\"");
      }
    }
    );
  }

  TEST(
    BuildRules,
    AConfigureAsksTheRulesFirst
  )
  {
    const std::string kept = Said("configure where nothing breaks");
    KeepsRule("files-judged", kept);
    EXPECT_TRUE(kept.contains("The rules of the build took ")) << kept;
    RefusedBy("files-judged", Said("configure where something breaks"));
    const std::string copied = Said("configure where git is not"); // told, and not passed by
    KeepsRule("files-judged", copied);
    EXPECT_TRUE(copied.contains("asked of every file that git knows")) << copied;

    const std::string& project = Real().texts.at("CMakeLists.txt");
    const std::size_t asked = project.find("\nscfa_judge_files()\n");
    ASSERT_NE(asked, std::string::npos) << "CMakeLists.txt does not ask the rules";
    EXPECT_LT(asked, project.find("project(scfa_engine"))
      << "it asks them after it has begun to work: docs/rules/what-is-known-early-is-checked-first.md";
  }

  TEST(
    BuildRules,
    AnOldPlanAndAnotherOrderOfTheEngineAreRefused
  )
  {
    KeepsRule("plan-old", Said("plan 5"));
    RefusedBy("plan-old", Said("plan 6"));
    KeepsRule("plan-warned", Said("plan 5"));
    const std::string warned = Said("plan 5 that warned");
    RefusedBy("plan-warned", warned);
    EXPECT_TRUE(warned.contains("d/CMakeLists.txt: too old") && warned.contains("CMake: of no file")) << warned;
    EXPECT_FALSE(warned.contains("stops by itself")) << warned; // an error: plan-old finds that one
    RefusedBy("plan-warned", Said("plan 5 that has told nothing"));
    KeepsRule("engine-order", Said("archive a.o b.o c.o"));
    for (const char* const listed : {"c.o b.o a.o", "a.o c.o b.o", "a.o b.o", "a.o b.o c.o c.o", "nothing"}) {
      SCOPED_TRACE(listed);
      RefusedBy("engine-order", Said(std::string("archive ") + listed));
    }
    KeepsRule("engine-order", Said("thin archive with the objects of one name kept"));
    RefusedBy("engine-order", Said("thin archive with the objects of one name swapped"));
    KeepsRule("engine-thin", Said("thin archive where a thin one is needed"));
    RefusedBy("engine-thin", Said("full archive where a thin one is needed"));
    KeepsRule("engine-whole", Said("linker ON"));
    RefusedBy("engine-whole", Said("linker OFF"));
  }

  // The tests that need no engine run in a job of their own, which would wait for all of it if one of them took it.
  TEST(
    BuildRules,
    ATestGetsItsJobByWhatItsProgramTakes
  )
  {
    const std::string said = Said("programs with an engine");
    KeepsRule("engine-known", said);
    EXPECT_TRUE(said.contains("add_dependencies: scfa_quick_tests;plain_tests\n")) << said;
    EXPECT_FALSE(said.contains("Engine: plain\n")) << said;
    for (const char* const name : {"direct", "whole", "hidden", "far", "near", "debug", "waits"}) {
      EXPECT_TRUE(said.contains(std::string("Engine: ") + name + "\n")) << name << "\n" << said;
    }
    RefusedBy("engine-known", Said("programs with no engine"));
  }

  // The faults of each field are planted by cmake/options/check-rows.cmake, which every build runs.
  TEST(
    BuildRules,
    AnOptionSaysWhyAndHowThatWasShown
  )
  {
    const std::string read = SaidOfOptions("row that is right");
    KeepsRule("option-row", read);
    EXPECT_TRUE(read.contains("the row was read")) << read;
    RefusedBy("option-row", SaidOfOptions("row without a reason"));
    RefusedBy("option-row", SaidOfOptions("row without a reason, and faults may pass"));

    const std::string files = SaidOfOptions("file as its rows");
    KeepsRule("option-row", files);
    EXPECT_TRUE(files.contains("the files passed")) << files;
    for (const char* const file :
         {"of clang-tidy with one check more",
          "of clang-tidy with one check less",
          "of a preset with one word more",
          "of a preset without its words",
          "with a call of CTest that no row knows",
          "with another variable of CMake",
          "of the linker's cache with another size"}) {
      SCOPED_TRACE(file);
      RefusedBy("option-row", SaidOfOptions(std::string("file ") + file));
    }

    KeepsRule("option-page", SaidOfOptions("page that is new"));
    RefusedBy("option-page", SaidOfOptions("page that is old"));
    EXPECT_TRUE(SaidOfOptions("page with Windows LLVM proofs").contains("current ON, unqualified OFF, stale OFF"));
    KeepsRule("option-row", SaidOfOptions("page with a Windows-only Windows LLVM proof"));
    RefusedBy("option-row", SaidOfOptions("page with a mixed Windows LLVM proof"));
    RefusedBy("option-row", SaidOfOptions("page with a legacy Windows LLVM proof"));

    const std::string list = SaidOfOptions("list of a help");
    EXPECT_TRUE(list.contains("the names are --other;-fsome-thing=")) << list;
    EXPECT_TRUE(list.contains("1 came: -new")) << list;
    EXPECT_TRUE(list.contains("1 changed: --other")) << list;
    RefusedBy("option-page", SaidOfOptions("list of an older release"));

    for (const char* const change : {"of nothing", "with a new proof"}) {
      const std::string said = SaidOfOptions(std::string("change ") + change);
      KeepsRule("option-change", said);
      EXPECT_TRUE(said.contains("the change passed")) << said;
    }
    for (const char* const change :
         {"with the old proof",
          "without a proof",
          "of a proved one that lost its proof",
          "of the verdict alone",
          "that deletes a row",
          "that forbids less",
          "with a reason without a source"}) {
      SCOPED_TRACE(change);
      RefusedBy("option-change", SaidOfOptions(std::string("change ") + change));
    }

    const std::string settings = SaidOfOptions("settings of the rows");
    KeepsRule("option-row", settings);
    EXPECT_TRUE(settings.contains("x86-sse2 on windows: -march=pentium4 -mtune=generic")) << settings;
    EXPECT_TRUE(settings.contains("volatile for everything")) << settings;
    EXPECT_TRUE(settings.contains("volatile on windows x86: -fms-volatile")) << settings;
    EXPECT_TRUE(settings.contains("function-sections for everything")) << settings;
    EXPECT_TRUE(settings.contains("data-sections for everything")) << settings;
    EXPECT_TRUE(settings.contains("integer-overflow for everything")) << settings;
    EXPECT_TRUE(settings.contains("aliasing for everything")) << settings;
    EXPECT_TRUE(
      settings.contains("no-library-checks on windows x64: -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE")
    ) << settings;
    EXPECT_TRUE(settings.contains("effects11 sources standard 17: yes")) << settings;
    RefusedBy("option-row", SaidOfOptions("settings of no row"));
  }

  TEST(
    BuildRules,
    AnAppThatNoPhoneCanStartIsRefused
  )
  {
    KeepsRule("app-whole", Said("app whole"));
    for (const char* const app : {
           "without a file", "for small pages", "without its start", "without Java", "that hides a function from Java"
         }) {
      SCOPED_TRACE(app);
      RefusedBy("app-whole", Said(std::string("app ") + app));
    }
  }

  // `scfa test dev scripts` ended with 0 and without a word when no script had changed, as if it had looked at files.
  TEST(
    BuildRules,
    ACommandThatSaysNothingOfItsWorkIsRefused
  )
  {
    const auto ends = [](const std::string& work) {
      return rules::Prints(
        "\"-DCASE=" + work + "\" -P \"" + (rules::kSource / "tests/launch/end-a-command.cmake").generic_string() + "\""
      );
    };
    const std::vector<std::pair<const char*, const char*>> says{
      {"one that did something", "ok: 7 files"},
      {"one that answered", "shell python"},
      {"a part", "scripts: 7 files"},
      {"nothing to do in a dry run", "dry run: nothing to delete"},
      {"a step with a log", "ok: dev-test ("},
      {"linters for none",
       "ok: no script, workflow or Python file is changed (every one: scfa test dev scripts --all)"},
      {"linters for one.sh", "ok: 1 of shell (shellcheck shfmt)"},
      {"linters for one.sh;two.sh", "ok: 2 of shell (shellcheck shfmt)"},
      {"a check whose part runs nothing", "ok: launcher ran nothing here"},
    };
    for (const auto& [work, words] : says) {
      SCOPED_TRACE(work);
      const std::string said = ends(work);
      KeepsRule("command-silent", said);
      EXPECT_TRUE(said.contains(words)) << said;
    }
    for (const char* const work : {"nothing", "nothing in a dry run", "a step that is only shown"}) {
      SCOPED_TRACE(work);
      RefusedBy("command-silent", ends(work));
    }
  }

  // CMake gives the option by a property of the target, and says nothing where it knows none for the linker.
  TEST(
    BuildRules,
    APlantedWarningStopsTheTrialAndOnlyWithItsRow
  )
  {
    const std::string file = SaidOfOptions("compiler defaults read");
    KeepsRule("options-of-this-computer", file);
    for (const char* const line :
         {"writes /build/try/of-this-computer/clang.cfg: @a-file-that-is-not-there\n",
          "writes /build/try/of-this-computer/clang++.cfg: @a-file-that-is-not-there\n",
          "tries Library.c;own.obj;no-configuration-file\n"}) {
      EXPECT_TRUE(file.contains(line)) << line << file;
    }
    RefusedBy("options-of-this-computer", SaidOfOptions("compiler defaults"));
    const std::string windows = SaidOfOptions("compiler defaults read with driver defaults disabled");
    KeepsRule("options-of-this-computer", windows);
    EXPECT_TRUE(windows.contains("tries --target=i686-w64-windows-gnu;Library.c;own.obj;no-configuration-file\n"))
      << windows;
    RefusedBy("options-of-this-computer", SaidOfOptions("compiler defaults with driver defaults disabled"));

    KeepsRule("option-row", SaidOfOptions("Windows paths"));
    const std::string slashOptions = SaidOfOptions("Windows options");
    RefusedBy("option-row", slashOptions);
    EXPECT_TRUE(slashOptions.contains("/clang:-finvented is in no row")) << slashOptions;
    EXPECT_TRUE(slashOptions.contains("/FoC:/build/game.obj is in no row")) << slashOptions;

    const std::string right = Said("warnings stops link_stops");
    KeepsRule("warning-stops", right);
    for (const char* const line :
         {"tries passes: Warns.cpp;Warns.obj\n",
          "tries stops: Warns.cpp;Warns-stops.obj;-warnings-stop\n",
          "tries link_passes: Warns.dll;;Warns.obj;",
          "tries link_stops: -warnings-stop-link;Warns-stops.dll;;Warns.obj;"}) {
      EXPECT_TRUE(right.contains(line)) << line << right;
    }
    for (const char* const says :
         {"", " stops", " link_stops", " stops link_stops passes", " stops link_stops link_passes"}) {
      SCOPED_TRACE(says);
      RefusedBy("warning-stops", Said(std::string("warnings") + says));
    }
  }

  /**
   * An option is asked for its blanks after a folder was put into it, which can have a blank in its name.
   */
  Breaches OptionsAskedWithAFolderInThem(
    const Texts& texts
  )
  {
    Breaches breaches;
    std::string file;
    std::set<std::string> filled; // the variables that hold an option with its folder, in this turn of the loop
    for (const Command& command : rules::CommandsOf(texts, R"(cmake/.*(\.cmake|CMakeLists\.txt))")) {
      if (command.file != file || command.name == "foreach" || command.name == "function") {
        file = command.file;
        filled.clear();
      }
      if (command.name == "scfa_fill_option" || command.name == "_scfa_filled_words") {
        filled.insert(command.At(0));
      } else if (command.name == "string" && command.At(0) == "REPLACE" && command.At(2).contains("${")) {
        filled.insert(command.At(3));
      } else if (command.name == "scfa_option_has_two_words") {
        for (const std::string& variable : filled) {
          if (command.At(1) == "${" + variable + "}") {
            breaches.push_back(
              {command.file,
               command.line,
               command.name + " is asked about " + command.At(1) + " after a folder was put into it",
               "in a folder such as `Games - old` the configure stops: the blank of the folder counts as one of the "
               "option",
               "Ask before the folder is put in, about the option as its row has it"}
            );
          }
        }
      }
    }
    return breaches;
  }

  // A player's folder can be `Games - old`. Each program that gets its name among others in one text still gets it
  // whole.
  TEST(
    BuildRules,
    AFolderWithABlankIsOneWord
  )
  {
    const auto words = [](const std::string& folder) {
      std::string said = SaidOfOptions("words with the folders of " + folder);
      for (std::size_t at = 0; (at = said.find(folder, at)) != std::string::npos;) {
        said.replace(at, folder.size(), "<folder>");
      }
      return said;
    };
    const std::string right = words("C:/Games");
    KeepsRule("option-row", right);
    for (const char* const word :
         {"CMAKE_C_FLAGS, UNIX_COMMAND: -ffile-prefix-map=<folder>/source=llvm\n",
          "CMAKE_CXX_FLAGS, WINDOWS_COMMAND: -ffile-prefix-map=<folder>/layer=mingw-w64\n",
          "CMAKE_CXX_FLAGS, WINDOWS_COMMAND: <folder>/made/include/c++/v1\n",
          "CMAKE_ASM_FLAGS, WINDOWS_COMMAND: -ffile-prefix-map=<folder>/work=made\n",
          "CMAKE_EXE_LINKER_FLAGS, WINDOWS_COMMAND: -resource-dir=<folder>/made\n",
          "CMAKE_SHARED_LINKER_FLAGS, WINDOWS_COMMAND: -L<folder>/made/lib\n",
          "starts: -ffile-prefix-map=<folder>/work=made\n",
          ":-ffile-prefix-map=<folder>/build/=>\n"}) {
      EXPECT_TRUE(right.contains(word)) << word << right;
    }
    for (const char* const folder : {"C:/Program Files (x86)/g", "C:/Games - old", "C:/a  b/c d"}) {
      SCOPED_TRACE(folder);
      EXPECT_EQ(words(folder), right);
    }
    // Linux, with its empty system layer: the pairs after the empty value keep their words, in a folder with a
    // blank in its name as in one without, and no layer folder is named at all.
    const auto words_linux = [](const std::string& folder) {
      std::string said = SaidOfOptions("words with the folders of " + folder + " for Linux");
      for (std::size_t at = 0; (at = said.find(folder, at)) != std::string::npos;) {
        said.replace(at, folder.size(), "<folder>");
      }
      return said;
    };
    const std::string right_linux = words_linux("C:/Games");
    KeepsRule("option-row", right_linux);
    EXPECT_TRUE(right_linux.contains("-ffile-prefix-map=<folder>/work=made")) << right_linux;
    EXPECT_TRUE(right_linux.contains("-ffile-prefix-map=<folder>/source=llvm")) << right_linux;
    EXPECT_FALSE(right_linux.contains("<folder>/layer")) << right_linux;
    EXPECT_FALSE(right_linux.contains("<work>")) << right_linux;
    EXPECT_FALSE(right_linux.contains("<layer>")) << right_linux;
    for (const char* const folder : {"C:/Program Files (x86)/g", "C:/Games - old", "C:/a  b/c d"}) {
      SCOPED_TRACE(folder);
      EXPECT_EQ(words_linux(folder), right_linux);
    }
  }

  TEST(
    BuildRules,
    AnOptionIsAskedForItsWordsBeforeItHasAFolder
  )
  {
    rules::ExpectKept(OptionsAskedWithAFolderInThem);
    const std::string asked = "scfa_option_has_two_words(two \"${option}\")";
    for (const auto& [file, fills] : {
           std::pair{"cmake/options/named-options.cmake", "set(words ${s_WITH})"},
           std::pair{"cmake/options/apply-settings.cmake", "scfa_fill_option(option \"${option}\""},
           std::pair{"cmake/options/try-settings.cmake", "scfa_fill_option(option \"${option}\""},
         }) {
      SCOPED_TRACE(file);
      const Texts without = rules::Planted(rules::Checkout(), file, asked, "");
      EXPECT_TRUE(without.at(file).contains(fills)) << "the option is filled in another way now";
      rules::ExpectFound(
        OptionsAskedWithAFolderInThem, rules::Planted(without, file, "if(two)", asked + "\nif(two)"), file, "asked"
      );
    }
  }

  // The linker sees one class of the library in our files, and the others lie in its finished file.
  TEST(
    BuildRules,
    ACallIntoTheLibraryStaysOpen
  )
  {
    KeepsRule("option-row", SaidOfOptions("words of -mllvm -x"));
    KeepsRule("option-row", SaidOfOptions("words of -Xclang=-x"));
    RefusedBy("option-row", SaidOfOptions("words of -Xclang -x")); // it went to clang as one word
    KeepsRule("option-effect", SaidOfOptions("class of the library: direct open"));
    for (const char* const became : {" direct closed", " direct closed open", " direct", ""}) {
      SCOPED_TRACE(became);
      RefusedBy("option-effect", SaidOfOptions(std::string("class of the library:") + became));
    }
  }

  // The C++ library of the game for Windows is optimized with it and made for its processor. Each way to lose that
  // links and runs.
  TEST(
    BuildRules,
    TheCxxLibraryIsAPartOfTheGame
  )
  {
    KeepsRule("option-effect", SaidOfOptions("function in the C++ library: joined, without the row: apart"));
    KeepsRule("option-effect", SaidOfOptions("processor of the C++ library: x86-64-v3, of the game: x86-64-v3"));
    KeepsRule("option-effect", SaidOfOptions("part of the C++ library: libc++.a|||both"));
    KeepsRule("option-effect", SaidOfOptions("part of the C++ library: libunwind.a|||machine"));
    for (const char* const plant :
         {"function in the C++ library: apart, without the row: apart",
          "function in the C++ library: joined, without the row: joined", // a trial that sees nothing
          "function in the C++ library: , without the row: apart",
          "processor of the C++ library: x86-64, of the game: x86-64-v3",
          "processor of the C++ library: x86-64-v3, of the game: x86-64",
          "part of the C++ library: libc++.a|/home/somebody/work||both",
          "part of the C++ library: libc++.a|||machine",
          "part of the C++ library: libc++.a|||bitcode",
          "part of the C++ library: libunwind.a|||bitcode",
          "part of the C++ library: libunwind.a||LIBUNWIND_PRINT_APIS|machine",
          "part of the C++ library: libunwind.a|||both",
          "part of the C++ library: libclang_rt.builtins.a|||both"}) {
      SCOPED_TRACE(plant);
      RefusedBy("option-effect", SaidOfOptions(plant));
    }
  }

  // LLVM asks the compiler what it can do. A folder that is divided at a blank makes a no of each such question,
  // nothing stops, and the library has other functions than that of the next player.
  TEST(
    BuildRules,
    AFolderWithABlankIsWholeInTheQuestionsOfLlvm
  )
  {
    const std::string runtimes = "configure of LLVM for runtimes said: ";
    const std::string builtins = "configure of LLVM for builtins said: ";
    KeepsRule("option-effect", SaidOfOptions(runtimes + "fatal error: 'sys/auxv.h' file not found"));
    KeepsRule("option-effect", SaidOfOptions(runtimes + "clang: error: no such file or directory: '/Zl'"));
    KeepsRule("option-effect", SaidOfOptions(builtins + "COMPILER_RT_HAS_STD_C11_FLAG:INTERNAL=True"));
    RefusedBy("option-effect", SaidOfOptions(builtins + "COMPILER_RT_HAS_STD_C11_FLAG:INTERNAL=False"));
    RefusedBy("option-effect", SaidOfOptions(builtins + "nothing of it"));
    for (const char* const half : {"old/work/runtimes/patched-source/libc", "Files", "(x86)/g/source"}) {
      SCOPED_TRACE(half);
      RefusedBy("option-effect", SaidOfOptions(runtimes + "clang: error: no such file or directory: '" + half + "'"));
    }
  }

  TEST(
    BuildRules,
    WhatOneSystemAloneReadsIsReadOnEach
  )
  {
    for (const char* const read : {"linux", "ndk"}) {
      const std::string said = rules::Prints(
        "-E chdir \"" + rules::kSource.generic_string() + "\" \"" + rules::CMakeProgram() + "\" -DCASE=" + read +
        " -P tests/launch/alone.cmake"
      );
      EXPECT_TRUE(said.contains("it went on") && !said.contains("CMake Error")) << read << ":\n" << said;
      // Started elsewhere it would pass for nothing.
      EXPECT_TRUE(read != std::string("ndk") || said.contains("unset variables of these files: ON")) << said;
    }
  }

  TEST(
    BuildRules,
    ABuildThatGoesPastItsCacheStops
  )
  {
    KeepsRule("cache-used", Said("compiled 1400 3 3 stats_updated_timestamp"));
    KeepsRule("cache-used", Said("compiled 1403 0 0 stats_updated_timestamp"));    // all of it was there
    KeepsRule("cache-used", Said("compiled 0 1403 1403 stats_updated_timestamp")); // the first one with this compiler
    // It asked for nothing, it was refused each time, nothing that it compiled was kept, and nobody can tell.
    for (const char* const build :
         {"compiled 0 0 0 stats_updated_timestamp",
          "compiled 0 0 0 bad_compiler_arguments",
          "compiled 0 1403 0 disabled",
          "compiled without counters"}) {
      SCOPED_TRACE(build);
      RefusedBy("cache-used", Said(build));
    }
    EXPECT_TRUE(Said("compiled 0 0 0 internal_error").contains("internal_error 1441"));
    // Most of it used the cache, and a part did not: each such compile has a row, or stops with its source.
    const std::string hasRow = "3 recache /home/runner/build/dev/CMakeFiles/scfa-ccache.cpp\n";
    const std::string hasNone = "1 recache /home/runner/build/dev/CMakeFiles/scfa-ccache.cpp\n"
                                "2 unsupported_compiler_option /home/runner/src/moho/sim/Sim.cpp\n";
    KeepsRule("cache-used", SaidOfRefusedCalls(hasRow, "local_storage_write 6 recache 3"));
    for (const auto& [calls, counters, named] :
         std::initializer_list<std::tuple<const std::string&, const char*, const char*>>{
           {hasNone,
            "local_storage_write 4 recache 1 unsupported_compiler_option 2",
            "/src/moho/sim/Sim.cpp: unsupported_compiler_option"},
           {hasRow,
            "local_storage_write 6 recache 3 a_reason_of_a_newer_ccache 1",
            "a_reason_of_a_newer_ccache: ccache counted 1, the records of the build folders have 0"},
           {hasRow, "local_storage_write 6 recache 4", "recache: ccache counted 4"},
           {hasRow, "local_storage_write 2 recache 3", "3 objects for its cache"}
         }) {
      SCOPED_TRACE(calls + counters);
      const std::string said = SaidOfRefusedCalls(calls, counters);
      RefusedBy("cache-used", said);
      EXPECT_TRUE(said.contains(named)) << said;
    }
    // What never came to ccache has no counter there. CMake's own measurement of each compile has it.
    EXPECT_TRUE(
      Said("compiles beside the calls ON").contains("missed: 1 not_handed /src/two.cpp;1 not_handed /src/three.c\n")
    );
    EXPECT_TRUE(Said("compiles beside the calls OFF").contains("missed: 4 cache_off /b\n"));
    RefusedBy(
      "cache-used", SaidOfRefusedCalls("1 not_handed /home/runner/src/moho/sim/Sim.cpp\n", "local_storage_write 3")
    );
    // An entry of master that gives nothing, though all that can change each object is the same.
    RefusedBy("cache-used", Said("0 taken of an entry made with rows-1"));
    for (const char* const right :
         {"1 taken of an entry made with rows-1",
          "0 taken of an entry made with rows-2",
          "0 taken of an entry made with nothing"}) {
      SCOPED_TRACE(right);
      KeepsRule("cache-used", Said(right));
    }
    const std::string& script = Real().texts.at(".github/actions/compiled/compiled.cmake");
    EXPECT_TRUE(script.contains("\nscfa_judge_cache_use(")) << "the jobs with a cache do not ask it";
    EXPECT_TRUE(script.contains("\nscfa_judge_cache_reuse(")) << "nor whether the entry of master was of use";
  }

  // GitHub sets a variable of `env:` that has no value to nothing. On Windows CMake calls it defined and stops when it
  // is read, and only this call makes one there: `set` and the runtime library take the variable away.
  TEST(
    BuildRules,
    AVariableThatIsSetToNothingIsRead
  )
  {
#if SCFA_PLATFORM_WINDOWS
    ASSERT_TRUE(SetEnvironmentVariableA("SCFA_TEST_EMPTY", "") && SetEnvironmentVariableA("SCFA_TEST_FULL", "full"));
#else
    ASSERT_TRUE(setenv("SCFA_TEST_EMPTY", "", 1) == 0 && setenv("SCFA_TEST_FULL", "full", 1) == 0);
#endif
    const std::string said = rules::Prints(
      "-E chdir \"" + rules::kSource.generic_string() + "\" \"" + rules::CMakeProgram() + "\" -DCASE=environment" +
      " -P tests/launch/alone.cmake"
    );
    EXPECT_TRUE(said.contains("a variable that is set to nothing")) << "it did not reach the script:\n" << said;
    EXPECT_TRUE(said.contains("read: '' 'full' ''") && said.contains("it went on")) << said;
  }

  TEST(
    BuildRules,
    NothingSeenIsAFault
  )
  {
    EXPECT_EQ(rules::Judge(Tree{}, kToday).faults.size(), 1U);
    Tree tree = Real();
    tree.names.clear();
    EXPECT_EQ(rules::Judge(tree, kToday).faults.size(), 1U);
  }
} // namespace

namespace
{
  TEST(
    BuildRules,
    DispatchDoesNotHideALayerUse
  )
  {
    RefusedBy("layer-upwards", kModule, 6, "of a layer above its own", [](Tree& tree) {
      Put(
        tree,
        kModule,
        Module("cmake_language(CALL INCLUDE \"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../launch/rules.cmake\")")
      );
    });
    RefusedBy("layer-upwards", kModule, 6, "of a layer above its own", [](Tree& tree) {
      Put(
        tree,
        kModule,
        Module("cmake_language(EVAL CODE [=[include(\"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../launch/rules.cmake\")]=])")
      );
    });
    KeepsRule("call-upwards");
    RefusedBy("call-upwards", kModule, 6, "it calls scfa_judge_files", [](Tree& tree) {
      Put(tree, kModule, Module("SCFA_JUDGE_FILES()"));
    });
    RefusedBy("call-upwards", kModule, 6, "it calls scfa_judge_files", [](Tree& tree) {
      Put(tree, kModule, Module("cmake_language(DEFER ID deferred CALL scfa_judge_files)"));
    });
    KeepsRule("dispatch-computed");
    RefusedBy("dispatch-computed", kModule, 6, "is computed", [](Tree& tree) {
      Put(tree, kModule, Module("cmake_language(CALL \"${command}\")"));
    });
    RefusedBy("dispatch-computed", kModule, 6, "is computed", [](Tree& tree) {
      Put(tree, kModule, Module("cmake_language(DEFER \"${operation}\" scfa_judge_files)"));
    });
    RefusedBy("dispatch-computed", kModule, 6, "is computed", [](Tree& tree) {
      Put(tree, kModule, Module("cmake_language(EVAL CODE \"${code}\")"));
    });
  }

  TEST(
    BuildRules,
    TargetsAndPropertiesHaveLayersAndOwners
  )
  {
    KeepsRule("target-upwards");
    RefusedBy("target-upwards", kModule, 6, "it uses target scfa_client_objs", [](Tree& tree) {
      Put(tree, kModule, Module("target_link_libraries(scfa_planted PRIVATE \"$<$<BOOL:0>:scfa_client_objs>\")"));
    });
    KeepsRule("global-owner");
    RefusedBy(
      "global-owner",
      "cmake/base/planted.cmake",
      6,
      "global property SCFA_EVERY_TARGET_${kind} is also written by",
      [](Tree& tree) {
      Put(tree, kModule, Module("set_property(GLOBAL PROPERTY SCFA_EVERY_TARGET_${kind} planted)"));
    }
    );
  }

} // namespace

namespace
{
  TEST(
    BuildRules,
    ChangedUsesACompleteGeneration
  )
  {
    SCOPED_TRACE("docs/rules/a-check-runs-only-for-what-changed.md");
    const std::filesystem::path program = rules::RulesProgram();
    const auto base = rules::WorkFolder("rules-generation");
    std::filesystem::create_directories(base);
    const auto other = base / program.filename();
    std::filesystem::copy_file(program, other);
    std::ofstream(other, std::ios::binary | std::ios::app) << "changed binary";
    for (const bool workflow : {false, true}) {
      const auto work = base / (workflow ? "workflow" : "cpp");
      std::filesystem::create_directories(work);
      const auto result = rules::Prints(
        "\"-DWORK=" + work.generic_string() + "\" \"-DPROGRAM=" + rules::RulesProgram() +
        "\" \"-DOTHER_PROGRAM=" + other.generic_string() + "\" -DWORKFLOW=" + (workflow ? "ON" : "OFF") + " -P \"" +
        (rules::kSource / "tests/launch/findings-kept-between-checks.cmake").generic_string() + "\""
      );
      EXPECT_FALSE(result.contains("(it ended with a failure)")) << result;
      EXPECT_TRUE(result.contains("equal verdicts: interrupted")) << result;

      const auto inventory = rules::CaptureOutput(
        "git -C \"" + work.generic_string() + "\" ls-files -z --cached --others --exclude-standard", true
      );
      rules::CheckOptions options;
      options.program = program;
      const auto store = work / ".git/reuse";
      const auto run = [&](const char* day, bool cached) {
        options.store = cached ? store : std::filesystem::path{};
        std::ostringstream out;
        const auto status = rules::RunChecks(work, inventory, out, day, options);
        return std::pair{status, out.str()};
      };
      const std::string path = workflow ? ".github/workflows/Renamed.yml" : "tests/launch/Renamed.cpp";
      const auto source = work / path;
      const std::string breach =
        workflow ? "jobs: {windows: {steps: [{'run': 'Get-ChildItem tmp/logs/*.log'}]}}\n" : "#include <regex>\n";
      std::string clean = workflow ? "name: Fixture" : "// No include.";
      clean.resize(breach.size() - 1, ' ');
      std::ofstream(source) << clean << '\n';
      const auto written = std::filesystem::last_write_time(source);
      const auto before = run("2026-12-26", true);
      const auto size = std::filesystem::file_size(source);
      const auto indexEntry = [&] {
        return rules::CaptureOutput("git -C \"" + work.generic_string() + "\" ls-files --stage -- " + path, true);
      };
      const auto indexed = indexEntry();
      ASSERT_FALSE(indexed.empty());
      std::ofstream(source) << breach;
      std::filesystem::last_write_time(source, written);
      ASSERT_EQ(std::filesystem::file_size(source), size);
      ASSERT_EQ(std::filesystem::last_write_time(source), written);
      EXPECT_EQ(indexEntry(), indexed);
      const auto edited = run("2026-12-26", true);
      EXPECT_NE(edited, before);
      EXPECT_EQ(edited, run("2026-12-26", false));

      std::ofstream(work / "cmake/settings/exceptions.cmake")
        << "scfa_exception(" << (workflow ? "workflow-log-guard" : "check-regex")
        << " COUNT 1 BECAUSE \"the fixture covers expiry\" "
           "ENDS \"after the expiry case\" UNTIL 2026-12-26)\n";
      const auto today = run("2026-12-26", true);
      EXPECT_EQ(today, run("2026-12-26", false));
      const auto tomorrow = run("2026-12-27", true);
      EXPECT_NE(today, tomorrow);
      EXPECT_EQ(tomorrow, run("2026-12-27", false));
      EXPECT_TRUE(tomorrow.second.contains("its last day, 2026-12-26, is over")) << tomorrow.second;
    }
  }

  TEST(
    BuildRules,
    ConfigureChecksTargetEdges
  )
  {
    const auto folder = rules::WorkFolder("target-layer-edges");
    std::filesystem::create_directories(folder);
    const auto build = folder / "build";
    std::ofstream file(folder / "CMakeLists.txt");
    file << "include(\"" << (rules::kSource / "cmake/base/least.cmake").generic_string()
         << "\" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)\n"
         << "cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})\n"
         << "project(LayerEdges C)\ninclude(\""
         << (rules::kSource / "cmake/base/marks/target-layers.cmake").generic_string() << "\")\n"
         << R"cmake(
set(seed "${CMAKE_CURRENT_BINARY_DIR}/seed.c")
file(WRITE "${seed}" "int seed(void) { return 0; }\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/plan-wanted" "fixture\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/warnings.json" [[{"runs":[{"results":[]}]}]])
add_library(higher INTERFACE)
add_library(layer::alias ALIAS higher)
add_library(higher_objects OBJECT "${seed}")
add_library(higher_import INTERFACE IMPORTED)
set(SCFA_TARGET_OWNERS "higher|engine;higher_objects|engine;higher_import|engine")
foreach(use IN ITEMS alias variable link_only genex compile_only dependency product lowercase imported)
  add_library(lower_${use} INTERFACE)
  list(APPEND SCFA_TARGET_OWNERS "lower_${use}|base")
endforeach()
function(link_from_below higher libraries expression)
  target_link_libraries(lower_variable INTERFACE ${libraries})
  target_link_libraries(lower_link_only INTERFACE "$<LINK_ONLY:${higher}>")
  target_link_libraries(lower_genex INTERFACE "$<GENEX_EVAL:${expression}>")
endfunction()
link_from_below(higher higher "$<JOIN:hig;her,>")
target_link_libraries(lower_alias INTERFACE "$<$<BOOL:1>:layer::alias>")
target_link_libraries(lower_compile_only INTERFACE "$<COMPILE_ONLY:$<JOIN:hig;her,>>")
target_link_libraries(lower_imported INTERFACE "$<JOIN:higher_;import,>")
target_link_libraries(lower_lowercase INTERFACE "$<LOWER_CASE:M>")
target_link_libraries(higher INTERFACE lower_lowercase)
add_dependencies(lower_dependency higher)

scfa_step(maker DOES "Makes a test stamp" BECAUSE "a consumer waits for this file"
  IN "${CMAKE_CURRENT_LIST_FILE}" OUT "${CMAKE_CURRENT_BINARY_DIR}/stamp"
  COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_CURRENT_BINARY_DIR}/stamp")
set_property(TARGET lower_product PROPERTY INTERFACE_LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/stamp")

add_executable(higher_program EXCLUDE_FROM_ALL "${seed}")
add_custom_target(lower_command COMMAND "${CMAKE_COMMAND}" -E echo "$<TARGET_FILE:$<JOIN:higher_;program,>>")
add_custom_target(higher_raw COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_CURRENT_BINARY_DIR}/made.c"
  BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/made.c")
add_custom_target(lower_custom DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/made.c")
add_library(lower_sources STATIC "${seed}" "${CMAKE_CURRENT_BINARY_DIR}/made.c")
add_library(lower_objects STATIC "$<TARGET_OBJECTS:$<JOIN:higher_;objects,>>")
list(APPEND SCFA_TARGET_OWNERS maker|engine higher_raw|engine higher_program|engine
  lower_command|base lower_custom|base lower_sources|base lower_objects|base)

scfa_target_layer_findings(raw)
foreach(fault IN LISTS raw)
  message(STATUS "Before generation: ${fault}")
endforeach()
)cmake";
    file.close();
    const std::string configured = rules::Prints(
      "\"-DBUILD=" + rules::BuildFolder() + "\" \"-DPROJECT=" + folder.generic_string() +
      "\" \"-DMADE=" + build.generic_string() + "\" -P \"" +
      (rules::kSource / "tests/launch/configure-small-project.cmake").generic_string() + "\""
    );
    ASSERT_FALSE(configured.contains("(it ended with a failure)")) << configured;
    for (const char* const edge :
         {"lower_variable takes higher", "lower_dependency takes higher", "lower_product takes maker"}) {
      EXPECT_TRUE(configured.contains(edge)) << edge << "\n" << configured;
    }
    EXPECT_FALSE(configured.contains("lower_lowercase takes")) << configured;

    const std::string generated = rules::Prints(
      "-DNUMBER=fixture -DTARGET_LAYERS=ON \"-DRULES_PROGRAM=" + rules::RulesProgram() +
      "\" \"-DBUILD=" + build.generic_string() + "\" \"-DTOLD=" + (build / "warnings.json").generic_string() +
      "\" -P \"" + (rules::kSource / "cmake/base/plan/judge-plan.cmake").generic_string() + "\""
    );
    EXPECT_TRUE(generated.contains("target-upwards:") && generated.contains("(it ended with a failure)")) << generated;
    for (const char* const edge :
         {"lower_alias takes higher",
          "lower_variable takes higher",
          "lower_link_only takes higher",
          "lower_genex takes higher",
          "lower_compile_only takes higher",
          "lower_imported takes higher_import",
          "lower_command takes higher_program",
          "lower_custom takes higher_raw",
          "lower_sources takes higher_raw",
          "lower_objects takes higher_objects"}) {
      EXPECT_TRUE(generated.contains(edge)) << edge << "\n" << generated;
    }
    EXPECT_FALSE(generated.contains("lower_lowercase takes")) << generated;
  }

  TEST(
    BuildRules,
    TheRootOnlyOrdersTheLayers
  )
  {
    RefusedBy("form-kind", "CMakeLists.txt", 0, "does work in the root orchestrator", [](Tree& tree) {
      Add(tree, "CMakeLists.txt", "set(CMAKE_CXX_STANDARD 23)\n");
    });
  }
} // namespace
