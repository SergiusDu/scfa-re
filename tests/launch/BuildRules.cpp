// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Each rule of the build (cmake/settings/rules.cmake) lets the files as they are pass, and refuses each planted fault
// by its own name at the right place. cmake/base/tools/rules has the rules themselves, which its program calls as well.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
//
// The names of the rules below are read by the rule `rule-untested`: one without KeepsRule or RefusedBy stops the
// build.
#include "Rules.h"

#include "cmake/base/tools/rules/rules.h"

#if SCFA_PLATFORM_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h> // SetEnvironmentVariableA
#endif

namespace
{
  using rules::Fault;
  using rules::Tree;

  constexpr const char* kToday = "2026-12-25";
  constexpr const char* kModule = "cmake/base/planted.cmake";
  constexpr const char* kEntry = "tests/planted/CMakeLists.txt";
  constexpr const char* kExceptions = "cmake/settings/exceptions.cmake";
  constexpr const char* kOwners = "cmake/settings/owners.cmake";
  constexpr const char* kRules = "cmake/settings/rules.cmake";
  constexpr const char* kTools = "cmake/settings/tools.cmake";
  constexpr const char* kPresets = "CMakePresets.json";

  /** The files that git knows, and new ones. */
  const Tree& Real()
  {
    static const Tree tree = [] {
      std::istringstream names(
        rules::Output(
          "git -C \"" + rules::kSource.generic_string() +
          "\" -c core.quotePath=false ls-files --cached --others --exclude-standard"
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

  /** The faults of `rule` in the files as they are. */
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

  /** The files with a planted fault: `rule` alone refuses it, in `file` at `line`, in words that have `part`. */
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

  /** The files with something added that no rule refuses. */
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

  /** The number of the line in which `file` has `text`. */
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

  /** A module that keeps every rule, with one more function, whose first line is the 6th of the file. */
  std::string Module(
    const std::string& body
  )
  {
    return "include_guard(GLOBAL)\n" + kHead + "function(scfa_planted)\n" + body + "\nendfunction()\n";
  }

  std::string Entry(
    const std::string& body
  )
  {
    return kHead + body + "\n";
  }

  /** Many modules, each with one fault in its 6th line: `rule` alone refuses each, in words that have the second text.
   */
  void RefusedBy(
    const std::string& rule,
    const std::vector<std::pair<std::string, std::string>>& planted
  )
  {
    Tree tree = Real();
    std::map<std::string, std::string> parts;
    for (const auto& [text, part] : planted) {
      const std::string file = "cmake/base/planted-" + std::to_string(parts.size()) + ".cmake";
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
    KeepsRule("file-owner");
    RefusedBy("file-owner", "cmake/more.cmake", 1, "lies in no layer", [](Tree& tree) {
      Put(tree, "cmake/more.cmake", Module(""));
    });
    RefusedBy("file-owner", "cmake/notes.txt", 1, "lies in no layer", [](Tree& tree) {
      Put(tree, "cmake/notes.txt", "");
    });
    RefusedBy("file-owner", "cmake/helpers/more.cmake", 1, "lies in no layer", [](Tree& tree) {
      Put(tree, "cmake/helpers/more.cmake", Module(""));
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
          "stray.cpp",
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
    KeepsRule("form-name");
    for (const char* const file :
         {"cmake/base/ScfaMore.cmake", "cmake/base/more_of_it.cmake", "tests/launch/More.cmake"}) {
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
    RefusedBy("form-kind", kModule, 8, "message(...) at file level", [](Tree& tree) {
      Put(tree, kModule, Module("") + "message(\"loaded\")\n");
    });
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
    RefusedBy("form-length", kModule, 400, "are the most", [](Tree& tree) {
      Put(tree, kModule, Module(std::string(400, '\n')));
    });
    RefusedBy("form-length", "cmake/deps/dependencies.cmake", 400, "its row allows", [](Tree& tree) {
      Add(tree, "cmake/deps/dependencies.cmake", std::string(200, '\n'));
    });
  }

  // ---- Uses ----

  TEST(
    BuildRules,
    ALayerUsesThoseBelow
  )
  {
    KeepsRule("layer-upwards");
    for (const char* const line :
         {"include(\"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../launch/steps.cmake\")",
          "scfa_run(WHY \"runs it\" COMMAND x -P \"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../launch/scfa.cmake\")",
          "add_subdirectory(\"${PROJECT_SOURCE_DIR}/tests/launch\")"}) {
      RefusedBy("layer-upwards", kModule, 6, "of a layer above its own", [&](Tree& tree) {
        Put(tree, kModule, Module(line));
      });
    }
    RefusedBy(
      "layer-upwards", "cmake/base/more.sh", 5, "of a layer above its own", [](Tree& tree) { // a script of the shell
      Put(tree, "cmake/base/more.sh", "#!/bin/sh\n" + kHead + "cmake -P cmake/launch/scfa.cmake\n");
    }
    );

    KeepsRule("path-computed");
    for (const char* const line :
         {"include(\"${folder}/steps.cmake\")",
          "include(ScfaCache)",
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
           {"cmake_policy(VERSION 3.25)", "a second least CMake"},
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
    RefusedBy("way-path", {{Module("get_filename_component(a \"${b}\" DIRECTORY)"), "get_filename_component"}});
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
       {Module("target_link_libraries(a ${b})"), "without saying for whom"}}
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
       {Module("find_package(A QUIET)"), "what happens without it"},
       {Module("find_library(a b)"), "what happens without it"}}
    );
    RefusedBy("way-macro", kModule, 8, "macro(scfa_more", [](Tree& tree) {
      Put(tree, kModule, Module("") + "macro(scfa_more a)\nendmacro()\n");
    });
    RefusedBy(
      "way-option",
      {{Module("add_compile_options(-O1)"), "for a whole folder"},
       {Module("add_link_options(-s)"), "for a whole folder"},
       {Module("include_directories(a)"), "for a whole folder"},
       {Module("set(CMAKE_CXX_FLAGS -O1)"), "CMAKE_CXX_FLAGS"},
       {Module("string(APPEND CMAKE_C_FLAGS_RELEASE \" -O1\")"), "CMAKE_C_FLAGS_RELEASE"},
       {Module("list(APPEND CMAKE_EXE_LINKER_FLAGS -s)"), "CMAKE_EXE_LINKER_FLAGS"}}
    );
    RefusedBy("way-list", {{Module("file(GLOB a \"${b}/*.cpp\")"), "lists sources"}});
    RefusedBy("way-silence", {{Module("cmake_diagnostic(SET CMD_DEPRECATED IGNORE)"), "is made weaker"}});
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
          "find_program(a NAMES b OPTIONAL)\nfind_package(A REQUIRED)\ntarget_compile_options(a PRIVATE -O1)\n"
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
      {"execute_process(COMMAND a)", "names no end"},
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

  /** What is said about the case `name` of marks-of-tests.cmake. */
  std::string SaidOfTests(
    const std::string& name
  )
  {
    return rules::Prints(
      "\"-DCASE=" + name + "\" -P \"" + (rules::kSource / "tests/launch/marks-of-tests.cmake").generic_string() + "\""
    );
  }

  /** What the checks of the options say about the case `name` of option-rows.cmake. */
  std::string SaidOfOptions(
    const std::string& name
  )
  {
    return rules::Prints(
      "\"-DCASE=" + name + "\" -P \"" + (rules::kSource / "tests/launch/option-rows.cmake").generic_string() + "\""
    );
  }

  /** What a script said that keeps the rule `rule`. */
  void KeepsRule(
    const std::string& rule,
    const std::string& said
  )
  {
    EXPECT_TRUE(!said.contains(rule + ": ") && said.contains("it went on") && !said.contains("CMake Error")) << said;
  }

  /** What a script said that the rule `rule` stopped: it did not go on. */
  void RefusedBy(
    const std::string& rule,
    const std::string& said
  )
  {
    EXPECT_TRUE(
      // CMake begins a new line behind the name when a long path follows
      (said.contains("  " + rule + ": ") || said.contains("  " + rule + ":\n")) && said.contains("What to do: ") &&
      said.contains("docs/development/build/")
    ) << said;
    EXPECT_FALSE(said.contains("it went on")) << said;
  }

  // CMake looks for unset variables only below the folder in which it was started.
  TEST(
    BuildRules,
    AScriptStartsWhereItsVariablesAreSeen
  )
  {
    const std::string script = " -DCASE=right -P \"" + (rules::kSource / "tests/launch/marks.cmake").generic_string();
    const auto from = [&](const std::filesystem::path& folder) {
      return rules::Prints("-E chdir \"" + folder.generic_string() + "\" \"" SCFA_TEST_CMAKE "\"" + script + "\"");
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
    for (const char* const name :
         {"target without FOR",
          "step without BECAUSE",
          "step without IN",
          "step without OUT",
          "step without COMMAND",
          "step AFTER with IN",
          "test without BREAKS",
          "test with an engine",
          "test ONLY on a system without BECAUSE",
          "test ON a system without BECAUSE",
          "test ON nothing",
          "test ONLY with a part that nobody names",
          "test with a word that is none",
          "test again of no row",
          "test again without ARGUMENTS",
          "script of a test without BREAKS",
          "run without WHY",
          "ask without ENDS",
          "write without WHY",
          "delete without WHY",
          "instead without RIGHT_BECAUSE"}) {
      SCOPED_TRACE(name);
      RefusedBy("mark-missing", Said(name));
    }
    EXPECT_TRUE(Said("fault without NEXT").contains("mark-missing: scfa_fault(program-end ...) says no NEXT"));
    RefusedBy("mark-empty", Said("the name again"));
    RefusedBy("mark-empty", Said("one word"));
    RefusedBy("mark-private", Said("a home folder"));
    RefusedBy("folder-in-test", Said("test with the checkout in a define"));
    RefusedBy("folder-in-test", Said("test with the build folder in a define"));
    KeepsRule("folder-in-test", SaidOfTests("a file with the build folder in a define"));
    RefusedBy("folder-in-test", SaidOfTests("a file with the checkout in a define"));
    RefusedBy("folder-in-test", Said("test with a program in a define"));
  }

  /// One row of the tests makes on each system what it says of that one, and nothing of another.
  TEST(
    BuildRules,
    ATestIsWrittenOnceForAllSystems
  )
  {
    const auto expect = [](const std::string& system, const std::vector<std::string>& there, const std::string& gone) {
      SCOPED_TRACE(system);
      const std::string said = Said("rows on " + system);
      for (const std::string& part : there) {
        EXPECT_TRUE(said.contains(part)) << part << "\n" << said;
      }
      EXPECT_FALSE(std::regex_search(said, std::regex(gone))) << gone << "\n" << said;
    };
    const std::string tested = "add_test: NAME;walls;COMMAND;scfa_walls_tests;two words\n";
    const std::string doors = "add_test: NAME;doors_again;COMMAND;scfa_doors_tests;--gtest_filter=Doors.Again*;"
                              "--gtest_fail_if_no_test_selected\n"; // a filter whose test is gone fails
    const std::string none = "|wine|CELLAR";
    expect(
      "WINDOWS",
      {"/src/a.cpp;/src/w.cpp\n",
       "PRIVATE;one;two;scfa_checkout_for_tests;gtest\n",
       "ROOF=1",
       "WALLS=set:1",
       "LABELS;Sim",
       tested},
      "posix|doors" + none
    );
    expect(
      "LINUX",
      {"/src/a.cpp\n", "PRIVATE;options;posix;scfa_checkout_for_tests;gtest_main\n", "ROOF=1", tested, doors},
      "w\\.cpp" + none
    );
    expect(
      "MACOS",
      {"/src/a.cpp\n", "PRIVATE;options;posix;scfa_checkout_for_tests;gtest_main\n", "ROOF=1", tested, doors},
      "w\\.cpp" + none
    );
    expect(
      "ANDROID",
      {"/src/a.cpp\n", "PRIVATE;options;posix;scfa_checkout_for_tests;gtest_main\n", tested},
      "w\\.cpp|doors" + none
    );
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
           {"bare-command FILE cmake/base/least.cmake USES execute_process" + why, "with execute_process any more"},
           {"no-such-rule FILE cmake/base/least.cmake" + why, "is no rule"},
           {"rule-untested FILE cmake/settings/rules.cmake" + why, "is no rule that may be broken"},
           {"form-name FILE cmake/base/least.cmake ENDS \"with the next step\"", "does not say BECAUSE"},
           {"form-name FILE cmake/base/least.cmake BECAUSE \"the text says why\"", "does not say BECAUSE"},
           {"form-name" + why, "without a last day"},
           {"file-owner FILE cmake/base/least.cmake" + why, "no LAYER answers"},
           {"form-name" + why + " UNTIL 2026-12-24", "is over"},
           {"form-name" + why + " UNTIL soon", "is over"},
         }) {
      RefusedBy("exception-needless", kExceptions, 0, part, [&](Tree& tree) {
        Add(tree, kExceptions, "scfa_exception(" + row + ")\n");
      });
    }
    // One fault less than the row allows: it has to get shorter.
    const std::string file = "cmake/planted/x.cmake";
    RefusedBy("exception-needless", kExceptions, 0, "needs execute_process=1 and has 2", [&](Tree& tree) {
      Put(tree, kModule, Module("execute_process(COMMAND x COMMAND_ERROR_IS_FATAL ANY)"));
      Add(
        tree,
        kExceptions,
        std::string("scfa_exception(bare-command FILE ") + kModule + " USES execute_process=2" + why + ")\n"
      );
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
      Add(
        tree,
        kExceptions,
        std::string("scfa_exception(bare-command FILE ") + kModule + " USES execute_process=1" + why + ")\n"
      );
    });
  }

  TEST(
    BuildRules,
    ARuleThatIsOffIsToldAndComesBack
  )
  {
    Tree tree = Real();
    Put(tree, kModule, Module("execute_process(COMMAND x COMMAND_ERROR_IS_FATAL ANY)"));
    Add(
      tree,
      kExceptions,
      "scfa_exception(bare-command BECAUSE \"it stops the release\" ENDS \"with its cure\" UNTIL 2026-12-26)\n"
    );
    // The rows for single files find nothing to allow while the rule is off; they are no faults then.
    const auto off = rules::Judge(tree, "2026-12-26");
    EXPECT_TRUE(off.faults.empty()) << Told(off.faults);
    ASSERT_EQ(off.told.size(), 1U);
    EXPECT_TRUE(
      rules::Tell(off, tree.texts).contains("A rule is off: bare-command is off until 2026-12-26: it stops the release")
    );
    const auto later = rules::Judge(tree, "2026-12-27");
    EXPECT_TRUE(
      std::ranges::any_of(later.faults, [](const Fault& fault) {
      return fault.rule == "bare-command" && fault.file == kModule;
    })
    ) << Told(later.faults);
  }

  TEST(
    BuildRules,
    EachRuleHasItsTest
  )
  {
    KeepsRule("rule-untested");
    RefusedBy("rule-untested", kRules, 0, "has no test with a clean case", [](Tree& tree) {
      Add(tree, kRules, "scfa_rule(planted BORDER all HOME text PAGE \"README.md#layers\" REASON \"it is new\")\n");
    });
    RefusedBy("rule-untested", kRules, LineOf(kRules, "scfa_rule(form-name"), "REASON", [](Tree& tree) {
      Replace(tree, kRules, "REASON \"a name of another kind", "BORDER \"a name of another kind");
    });
    const std::string call = "KeepsRule";
    RefusedBy("rule-untested", "tests/launch/EntryRules.cpp", 0, "which is no rule", [&](Tree& tree) {
      Add(tree, "tests/launch/EntryRules.cpp", "// " + call + "(\"no-such-rule\")\n");
    });
    // A rule whose only planted fault is taken out of the tests.
    RefusedBy(
      "rule-untested", kRules, LineOf(kRules, "scfa_rule(form-length"), "no test with a planted fault", [](Tree& tree) {
      std::string& text = tree.texts.at("tests/launch/BuildRules.cpp");
      const std::string fault = "RefusedBy(\"form-length\"";
      for (std::size_t at = text.find(fault); at != std::string::npos; at = text.find(fault)) {
        text.replace(at, fault.size(), "Nothing(\"form-length\"");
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
    EXPECT_LT(asked, project.find("project(scfa_engine")) << "it asks them after it has begun to work";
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
  }

  TEST(
    BuildRules,
    AnAppThatNoPhoneCanStartIsRefused
  )
  {
    KeepsRule("app-whole", Said("app whole"));
    for (const char* const app : {"without a file", "for small pages", "without its start"}) {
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
        "\"-DCASE=" + work + "\" -P \"" + (rules::kSource / "tests/launch/said.cmake").generic_string() + "\""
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
    const std::string file = Said("file of this computer read");
    KeepsRule("options-of-this-computer", file);
    for (const char* const line :
         {"writes /build/try/of-this-computer/clang.cfg: @a-file-that-is-not-there\n",
          "writes /build/try/of-this-computer/clang++.cfg: @a-file-that-is-not-there\n",
          "writes /build/try/of-this-computer/clang-cl.cfg: @a-file-that-is-not-there\n",
          "tries Library.c;own.obj;no-configuration-file\n"}) {
      EXPECT_TRUE(file.contains(line)) << line << file;
    }
    RefusedBy("options-of-this-computer", Said("file of this computer"));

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

  TEST(
    BuildRules,
    WhatOneSystemAloneReadsIsReadOnEach
  )
  {
    for (const char* const read : {"linux", "ndk"}) {
      const std::string said = rules::Prints(
        "-E chdir \"" + rules::kSource.generic_string() + "\" \"" SCFA_TEST_CMAKE "\" -DCASE=" + read +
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
    KeepsRule("cache-used", Said("cache with known local_storage_write 6 recache 3"));
    for (const auto& [build, named] : std::initializer_list<std::pair<const char*, const char*>>{
           {"cache with past local_storage_write 4 recache 1 unsupported_compiler_option 2",
            "/src/moho/sim/Sim.cpp: unsupported_compiler_option"},
           {"cache with known local_storage_write 6 recache 3 a_reason_of_a_newer_ccache 1",
            "a_reason_of_a_newer_ccache: ccache counted 1, the records of the build folders have 0"},
           {"cache with known local_storage_write 6 recache 4", "recache: ccache counted 4"},
           {"cache with known local_storage_write 2 recache 3", "3 objects for its cache"}
         }) {
      SCOPED_TRACE(build);
      const std::string said = Said(build);
      RefusedBy("cache-used", said);
      EXPECT_TRUE(said.contains(named)) << said;
    }
    // What never came to ccache has no counter there. CMake's own measurement of each compile has it.
    EXPECT_TRUE(
      Said("compiles beside the calls ON").contains("missed: 1 not_handed /src/two.cpp;1 not_handed /src/three.c\n")
    );
    EXPECT_TRUE(Said("compiles beside the calls OFF").contains("missed: 4 cache_off /b\n"));
    RefusedBy("cache-used", Said("cache with unhanded local_storage_write 3"));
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
      "-E chdir \"" + rules::kSource.generic_string() + "\" \"" SCFA_TEST_CMAKE "\" -DCASE=environment" +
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
