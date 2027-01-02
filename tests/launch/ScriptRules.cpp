// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// What holds for every script of the launch commands and of the caches: it does the same with every CMake, uses the
// whole computer, and never gives up because of the time.
#include "Rules.h"
#include "TextWords.h"

#include "tools/project-rules/adapters/ask-the-rules.h"
#include "tools/project-rules/facts/comment-content.h"
#include "tools/project-rules/families/inputs/workflows/workflow-input.h"

#include <array>

namespace
{
  using namespace rules;

  constexpr const char* kSteps = "cmake/launch/steps.cmake";

  const std::string kOurScripts =
    R"((launch|cmake/launch)/.*|cmake/(cache/(?!once/|bring-tools|link-|lost-|submodule-)|deps/dependencies|base/(files/(lock|write-file)|long-lists|network)|)"
    R"(options/compile/)[a-z0-9-]*\.(cmake|sh))";

  const std::vector<Never> kNevers{
    {R"(cmake/launch/.*\.cmake)",
     "execute_process|scfa_run_shown|scfa_try",
     "-E (cmake_)?echo( |$)",
     "",
     "a text of more than 32,767 characters, as a long list is, would not be printed on Windows, without a word",
     "Print it with scfa_print",
     "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E echo \"${text}\")"},
    {kOurScripts.c_str(),
     ".*",
     R"((^| )(g?timeout|TIMEOUT|--(test-)?timeout|--stop-time|--max-time)( (?!(0|1000000000)( |$))|$))",
     "",
     "a slow computer, a cold cache or a sanitizer needs many times as long, and work that was nearly done is lost",
     "Leave the time out. Show progress instead, so that people see whether it still works",
     "execute_process(COMMAND x TIMEOUT 600)"},
    {R"((cmake|src|tests|tools)/.*|CMakeLists\.txt)",
     "set_tests_properties|set_property|scfa_test|gtest_discover_tests|add_test",
     "(^| )(TEST_)?TIMEOUT( |$)",
     "",
     "with a sanitizer a test needs a hundred times as long: one that found nothing wrong was ended and failed",
     "Leave the time out. scfa_test_watch names the test that stands",
     "set_tests_properties(x PROPERTIES TIMEOUT 60)"},
    // A server's silence is no work that takes long: nothing arrives. That one limit has one value, in one place.
    {kOurScripts.c_str(),
     ".*",
     R"((^| )INACTIVITY_TIMEOUT(?! \$\{SCFA_SILENCE\}( |$))|low_?speed|^SCFA_SILENCE )",
     R"(cmake/base/network\.cmake .*)",
     "a shorter silence than the one of cmake/base/network.cmake ends a download that only waits for a slow server",
     "Use SCFA_SILENCE and SCFA_GIT_SILENCE as they are",
     "file(DOWNLOAD x INACTIVITY_TIMEOUT 5)"},
    {kOurScripts.c_str(),
     ".*",
     "(^| )(--stop-on-failure|--fail-fast|--gtest_fail_fast|--failfast)( |$)",
     "",
     "a developer then sees one failure for each run instead of all of them",
     "Let all of it run",
     "scfa_run_shown(\"\" ctest --stop-on-failure)"},
    {kOurScripts.c_str(),
     ".*",
     R"((^| )((-j|--jobs|--parallel)[ =]*[0-9]+|-j)( |$))",
     "",
     "a fixed number leaves threads of a large computer idle and overloads a small one",
     "Take the number of scfa_jobs (cmake/launch/steps.cmake), which reads the machine",
     "scfa_run_shown(\"\" cmake --build x --parallel 8)"},
    {R"(cmake/launch/.*)",
     "cmake_host_system_information",
     "NUMBER_OF_(LOGICAL|PHYSICAL)_CORES",
     // The system's file corrects what CMake says of a container.
     R"(cmake/launch/(steps\.cmake \w+|systems/\w+\.cmake scfa_machine_limits))",
     "one function decides how many jobs run, from the threads and the memory. A second one forgets one of them",
     "Take the number of scfa_jobs (cmake/launch/steps.cmake)",
     "cmake_host_system_information(RESULT n QUERY NUMBER_OF_LOGICAL_CORES)"},
    {kOurScripts.c_str(),
     ".*",
     "(^| )(taskpolicy|cpulimit|nice|renice)( |$)",
     "",
     "a Mac runs such a program on its slow cores only",
     "Start the program as it is",
     "scfa_run_shown(\"\" nice cmake)"},
  };

  /**
   * The words of a script stand in one line here, so each program is asked for right before its options.
   */
  const std::vector<Never> kGivesUp{
    {R"(.*\.(sh|ya?ml|psm?1))",
     "sh",
     // A call with an option, an address, a variable or a line's end after it; else `curl` is the name of a package.
     // One of this computer's own servers has nothing to do with a network.
     R"((^| |/)curl(\.exe)? (?!--retry [1-9][0-9]* --retry-all-errors --speed-limit 1 --speed-time 300 )(?!.{0,80}//127\.0\.0\.1)(-|\\|"?(https?:|\$))\S*)",
     "",
     "one answer of an overloaded server, as GitHub's 504, stops a build that has nothing wrong, and a server that "
     "goes silent holds it for hours",
     "Write `curl --retry 5 --retry-all-errors --speed-limit 1 --speed-time 300` and the other options after it: 300 "
     "seconds of silence end a call. There is no limit on the time",
     "curl -fsSL -o x https://a.b/c"},
    {R"(.*\.(ya?ml|psm?1))",
     "sh",
     R"((^| )([Ii]nvoke-([Ww]eb[Rr]equest|[Rr]est[Mm]ethod)|iwr|irm) \S+)",
     "",
     "it does not ask again when the connection breaks, and one break stops a build that has nothing wrong",
     "Write `curl.exe --retry 5 --retry-all-errors --speed-limit 1 --speed-time 300 -fsSL -o <file> <url>` and look at "
     "$LASTEXITCODE",
     "Invoke-WebRequest https://a.b/c -OutFile x"},
  };

  Texts ScriptsOutsideWorkflows()
  {
    Texts scripts = Checkout();
    std::erase_if(scripts, [](const auto& source) {
      return ClassifyWorkflow(source.first).has_value();
    });
    return scripts;
  }

  TEST(
    ScriptRules,
    ARefusedDownloadIsAskedForAgain
  )
  {
    ExpectKept([](const Texts&) {
      return Found(ScriptsOutsideWorkflows(), kGivesUp);
    });
  }

  TEST(
    ScriptRules,
    ARefusedDownloadIsAskedForAgain_FindsEachThatGivesUp
  )
  {
    ExpectFound(
      [](const Texts& texts) {
      return Found(texts, kGivesUp);
    },
      Planted(ScriptsOutsideWorkflows(), "tools/linux/toolchain.sh", " --retry 5 --retry-all-errors", ""),
      "tools/linux/toolchain.sh",
      "curl"
    );
    ExpectFound(
      [](const Texts& texts) {
      return Found(texts, kGivesUp);
    },
      Planted(
        ScriptsOutsideWorkflows(), ".github/actions/windows-build/get-llvm.ps1", " --retry 5 --retry-all-errors", ""
      ),
      ".github/actions/windows-build/get-llvm.ps1",
      "curl"
    );
  }

  TEST(
    ScriptRules,
    NoTimeLimitAndNoFixedNumberOfJobs
  )
  {
    ExpectKept([](const Texts& texts) {
      return Found(texts, kNevers);
    });
  }

  TEST(
    ScriptRules,
    NoTimeLimitAndNoFixedNumberOfJobs_FindsEach
  )
  {
    ExpectEachIsFound(kNevers, "cmake/launch/change.cmake");
  }

  const std::vector<Never> kPastTheArchive{
    {R"((tests|tools|cmake/(programs|tests))/.*|CMakeLists\.txt)",
     "set|target_link_libraries|scfa_engine_for_tests",
     "(^| )scfa_engine( |$)",
     R"(cmake/programs/windows-client\.cmake scfa_add_windows_client)", // the game itself
     "scfa_engine_whole also loads Direct3D 9 late. Without it a program under AddressSanitizer or for coverage asks "
     "for a "
     "DLL that Windows does not have, and ends without a word",
     "Link scfa_engine_whole, as the other tests do",
     "target_link_libraries(x PRIVATE scfa_engine)"},
  };

  TEST(
    ScriptRules,
    ATestTakesTheEngineAsOneArchive
  )
  {
    const Breaches breaches = Found(Checkout(), kPastTheArchive);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    ScriptRules,
    ATestTakesTheEngineAsOneArchive_FindsTheOther
  )
  {
    ExpectEachIsFound(kPastTheArchive, "cmake/programs/tools.cmake");
  }

  // A path for a system's own program, where the script runs on every system.
  const std::vector<Never> kEscapedPaths{
    {R"((cmake|src|tests|tools)/.*|CMakeLists\.txt)",
     "file",
     "^TO_NATIVE_PATH ",
     // Only Windows runs these, and there nothing is escaped.
     R"(cmake/launch/(systems/windows|wsl)\.cmake .*|cmake/launch/scfa\.cmake .*|)"
     R"(tests/launch/on-(windows|each-system)\.cmake .*)",
     "on Linux and macOS it puts a \\ before each space, for a shell. No shell reads a word of execute_process or an "
     "entry of PATH, so in a folder whose name has a space the program does not find the file",
     "Use cmake_path(NATIVE_PATH <path-var> <out-var>)",
     "file(TO_NATIVE_PATH \"${folder}/Probe.cpp\" source)"},
  };

  TEST(
    ScriptRules,
    APathForAProgramIsNotEscaped
  )
  {
    const Breaches breaches = Found(Checkout(), kEscapedPaths);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    ScriptRules,
    APathForAProgramIsNotEscaped_FindsTheOther
  )
  {
    ExpectEachIsFound(kEscapedPaths, "cmake/options/pgo-names.cmake");
  }

  const std::vector<Need> kNeeds{
    {kSteps,
     "",
     "cmake_host_system_information",
     {"NUMBER_OF_LOGICAL_CORES"},
     "a build runs one job for each hardware thread, and one core can have two"},
    {kSteps, "", "scfa_jobs", {"build"}, "the build would get another number of jobs than the memory allows"},
    {kSteps, "", "scfa_jobs", {"test"}, "the tests would run one after the other"},
    {kSteps, "", "set", {"tests", "ctest", "--parallel", "${jobs}"}, "the tests would run one after the other"},
    {"cmake/launch/commands/test/coverage.cmake",
     "",
     "scfa_test_command",
     {"tests", "coverage"},
     "the tests would run one after the other"},
  };

  TEST(
    ScriptRules,
    TheMachineDecidesTheNumberOfJobs
  )
  {
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kNeeds);
    });
  }

  TEST(
    ScriptRules,
    TheMachineDecidesTheNumberOfJobs_FindsEachWord
  )
  {
    ExpectEveryWordCounts(kNeeds);
  }

  /**
   * The presets of the commands: no fixed number of jobs, no end after a time or after the first failure.
   */
  Breaches PresetsThatGiveUp(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    static const std::regex ours(kOurPresets);
    Breaches breaches;
    for (const char* const kind : {"buildPresets", "testPresets"}) {
      const auto* const all = presets.json.Get(kind);
      for (const auto& preset : all == nullptr ? decltype(presets.json.items){} : all->items) {
        const std::string name = preset.String("name");
        if (!std::regex_match(name, ours)) {
          continue;
        }
        const auto breach = [&](const std::string& what, const std::string& why, const std::string& todo) {
          breaches.push_back({kPresets, presets.LineOf(name), name + ": " + what, why, todo});
        };
        const auto* const execution = preset.Get("execution");
        if (preset.Get("jobs") != nullptr || (execution != nullptr && execution->Get("jobs") != nullptr)) {
          breach(
            "a fixed number of jobs",
            "it leaves threads of a large computer idle and overloads a small one",
            "Leave it out: scfa_jobs (cmake/launch/steps.cmake) reads the machine"
          );
        }
        if (execution != nullptr && execution->Get("stopOnFailure") != nullptr) {
          breach(
            "stopOnFailure", "a developer then sees one failure for each run instead of all of them", "Leave it out"
          );
        }
        // Without a value of its own a test ends after 1500 s: ctest has no way to say "never".
        const auto* const limit = execution == nullptr ? nullptr : execution->Get("timeout");
        if (
          std::string(kind) == "testPresets" && preset.Get("inherits") == nullptr &&
          (limit == nullptr || std::strtod(limit->text.c_str(), nullptr) < 1e9)
        ) {
          breach(
            "no timeout of 1000000000 s",
            "ctest ends a test after 1500 s unless the preset says otherwise, and a "
            "test with a sanitizer on a slow computer takes longer",
            "Keep \"timeout\": 1000000000 in \"execution\""
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoPresetGivesUp
  )
  {
    ExpectKept(PresetsThatGiveUp);
  }

  TEST(
    ScriptRules,
    NoPresetGivesUp_FindsEachWay
  )
  {
    const std::string kept = "\"timeout\": 1000000000";
    const std::vector<std::pair<std::string, std::string>> plants{
      {"\"timeout\": 600", "timeout"},
      {kept + ", \"jobs\": 8", "jobs"},
      {kept + ", \"stopOnFailure\": true", "stopOnFailure"}
    };
    for (const auto& [to, part] : plants) {
      ExpectFound(PresetsThatGiveUp, Planted(Checkout(), kPresets, kept, to), kPresets, part);
    }
  }

  /**
   * Does a pattern of .gitattributes match <file>? One star stands for a part of one name, two for any depth.
   */
  bool MatchesPattern(
    std::string_view pattern,
    std::string_view file
  )
  {
    const std::size_t star = pattern.find('*');
    if (star == std::string_view::npos) {
      return file == pattern;
    }
    if (!file.starts_with(pattern.substr(0, star))) {
      return false;
    }
    file.remove_prefix(star);
    pattern.remove_prefix(star);
    const bool anyDepth = pattern.starts_with("**");
    pattern.remove_prefix(anyDepth ? 2 : 1);
    const std::size_t most = anyDepth ? file.size() : std::min(file.find('/'), file.size());
    for (std::size_t taken = 0; taken <= most; ++taken) {
      if (MatchesPattern(pattern, file.substr(taken))) {
        return true;
      }
    }
    return false;
  }

  using Attributes = std::vector<std::pair<std::string, std::string>>;

  /**
   * The rows of .gitattributes: the pattern of the files and what it says of them.
   */
  Attributes ReadAttributes(
    const Texts& texts
  )
  {
    Attributes rows;
    if (const auto attributes = texts.find(".gitattributes"); attributes != texts.end()) {
      std::istringstream lines(attributes->second);
      for (std::string line; std::getline(lines, line);) {
        const std::size_t space = line.find(' ');
        if (!line.starts_with('#') && space != std::string::npos) {
          rows.emplace_back(line.substr(0, space), line.substr(space));
        }
      }
    }
    return rows;
  }

  /**
   * What .gitattributes says of <file>: the last row counts.
   */
  std::string AttributesOf(
    const Attributes& rows,
    const std::string_view file
  )
  {
    std::string last;
    for (const auto& [pattern, attributes] : rows) {
      // A pattern with a slash holds from the root, where one at its start says nothing else; the others in every
      // folder.
      const bool fromRoot = pattern.contains('/');
      const std::string_view judged = fromRoot ? file : file.substr(file.rfind('/') + 1);
      if (MatchesPattern(std::string_view(pattern).substr(pattern.starts_with('/') ? 1 : 0), judged)) {
        last = attributes;
      }
    }
    return last;
  }


   * The presets that CMake configures a build with, but that have no name to build it by.
   */
  Breaches PresetsWithoutABuild(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    std::set<std::string> built;
    if (const auto* const all = presets.json.Get("buildPresets")) {
      for (const auto& preset : all->items) {
        built.insert(preset.String("configurePreset"));
      }
    }
    Breaches breaches;
    const auto* const all = presets.json.Get("configurePresets");
    for (const auto& preset : all == nullptr ? decltype(presets.json.items){} : all->items) {
      const std::string name = preset.String("name");
      if (preset.Get("hidden") == nullptr && !built.contains(name)) {
        breaches.push_back(
          {kPresets,
           presets.LineOf(name),
           name + " has no build preset",
           "the workflows build by the preset's name, so the build of this one ends at once",
           "Add one with \"configurePreset\": \"" + name + "\" to buildPresets"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    EachPresetCanBeBuilt
  )
  {
    ExpectKept(PresetsWithoutABuild);
  }

  TEST(
    ScriptRules,
    EachPresetCanBeBuilt_FindsTheMissingOne
  )
  {
    constexpr const char* kName = "\"configurePreset\": \"clang-x64-release\"";
    ExpectFound(
      PresetsWithoutABuild,
      Planted(Checkout(), kPresets, kName, "\"configurePreset\": \"clang-x86-release\""),
      kPresets,
      "clang-x64-release has no build preset"
    );
  }


  /**
   * Each file that a shell reads has Unix line ends in every checkout.
   */
  Breaches ShellFilesWithWindowsLineEnds(
    const Texts& texts
  )
  {
    const auto patterns = ReadAttributes(texts);
    static const std::regex shell(R"(^#!\s*/\S*(/env +|/)(ba|da|z)?sh\b)");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".sh") && !std::regex_search(text.substr(0, text.find('\n')), shell)) {
        continue;
      }
      if (!AttributesOf(patterns, file).contains(" eol=lf")) {
        breaches.push_back(
          {file,
           1,
           "gets Windows line ends in a checkout made on Windows",
           "in WSL a shell takes the carriage returns for a part of its commands",
           "End its name with .sh, or add `" + file +
             " text eol=lf` to .gitattributes, with a / in front of a name in the root"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    AShellCanReadItsFilesInEveryCheckout
  )
  {
    ExpectKept(ShellFilesWithWindowsLineEnds);
  }

  TEST(
    ScriptRules,
    AShellCanReadItsFilesInEveryCheckout_FindsEachMistake
  )
  {
    ExpectFound(
      ShellFilesWithWindowsLineEnds,
      Planted(Checkout(), ".gitattributes", "*.sh text eol=lf", "*.sh text"),
      "tools/perf/perf.sh",
      "Windows line ends"
    );
    ExpectFound(
      ShellFilesWithWindowsLineEnds,
      Planted(Checkout(), ".gitattributes", "/scfa text eol=lf\n", ""),
      "scfa",
      "Windows line ends"
    );
  }

  /**
   * Each file whose SHA-256 is compared with a stored one, or is in the name of an entry that the build shares, has the
   * same bytes in every checkout: what lies in cmake/, and the one source that is made with the C++ library.
   */
  Breaches DigestedFilesWithOtherBytesOnWindows(
    const Texts& texts
  )
  {
    // Checkout() reads no sources of the game, so the one source stands here by its name.
    std::vector<std::string_view> digested{"src/platform/windows/start/InitializersInLinkOrder.c"};
    for (const auto& [file, text] : texts) {
      if (file.starts_with("cmake/")) {
        digested.push_back(file);
      }
    }
    const auto patterns = ReadAttributes(texts);
    Breaches breaches;
    for (const std::string_view file : digested) {
      const std::string said = AttributesOf(patterns, file);
      if (!said.contains(" eol=lf") && !said.contains(" -text") && !said.contains(" binary")) {
        breaches.push_back(
          {std::string(file),
           1,
           "gets Windows line ends in a checkout made on Windows",
           "its SHA-256 is another one there, so the configure stops or makes again what is there already",
           "Keep the row of `cmake/**` in .gitattributes, or add `" + std::string(file) + " text eol=lf`"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    AFileWithADigestHasTheSameBytesInEveryCheckout
  )
  {
    ExpectKept(DigestedFilesWithOtherBytesOnWindows);
  }

  TEST(
    ScriptRules,
    AFileWithADigestHasTheSameBytesInEveryCheckout_FindsEachMistake
  )
  {
    for (const std::string file :
         {"cmake/deps/ffmpeg/Options.cmake", "src/platform/windows/start/InitializersInLinkOrder.c"}) {
      const std::string row = file.starts_with("cmake/") ? "cmake/** text=auto eol=lf\n" : file + " text eol=lf\n";
      ExpectFound(
        DigestedFilesWithOtherBytesOnWindows, Planted(Checkout(), ".gitattributes", row, ""), file, "Windows line ends"
      );
    }
  }

  /**
   * What is wrong with the line ends of <file>, whose first line is <line> and to which .gitattributes gives <given>.
   */
  std::string WrongLineEnds(
    const std::string& file,
    const std::string& line,
    const std::string& given
  )
  {
    if (line.starts_with("#!") && !given.contains(" eol=lf")) {
      return file + " starts with #!, and Linux finds no program whose name ends with a carriage return";
    }
    if ((file.ends_with(".cmd") || file.ends_with(".bat")) && !given.contains(" eol=crlf")) {
      return file + " is read by cmd, which finds the labels of a script reliably only with Windows line ends";
    }
    return "";
  }

  /**
   * What git says about this checkout. It belongs to another user where a container has it from outside.
   */
  std::string Git(
    const std::string& arguments
  )
  {
    return Output("git -c safe.directory=* -c core.quotePath=off -C \"" + kSource.generic_string() + "\" " + arguments);
  }

  TEST(
    ScriptRules,
    EachProgramHasItsLineEndsInEveryCheckout
  )
  {
    std::istringstream files(Git("ls-files --eol"));
    std::size_t programs = 0;
    for (std::string line; std::getline(files, line);) { // i/lf    w/lf    attr/text eol=lf<tab><file>
      const std::size_t tab = line.find('\t');
      if (!line.starts_with("i/") || tab == std::string::npos) {
        GTEST_SKIP() << "git does not know this checkout: " << line;
      }
      const std::string file = line.substr(tab + 1);
      const std::string given = line.substr(0, tab) + " ";
      std::string first(2, ' ');
      std::ifstream(kSource / file, std::ios::binary).read(first.data(), 2);
      programs += first == "#!";
      EXPECT_EQ(WrongLineEnds(file, first, given), "") << "Add its kind to .gitattributes, as in `*.py text eol=lf`";
    }
    EXPECT_GT(programs, 0U);
  }

  TEST(
    ScriptRules,
    EachProgramHasItsLineEndsInEveryCheckout_FindsEachMistake
  )
  {
    EXPECT_NE(WrongLineEnds("tools/a", "#!", "i/lf w/lf attr/text "), "");
    EXPECT_NE(WrongLineEnds("tools/a", "#!", "i/lf w/lf attr/text eol=crlf "), "");
    EXPECT_NE(WrongLineEnds("a.bat", "@e", "i/lf w/lf attr/ "), "");
    EXPECT_EQ(WrongLineEnds("a.cmd", "@e", "i/lf w/crlf attr/text eol=crlf "), "");
    EXPECT_EQ(WrongLineEnds("a.py", "#!", "i/lf w/lf attr/text eol=lf "), "");
  }

  TEST(
    ScriptRules,
    NoFileOfTheProjectIsIgnored
  )
  {
    // git goes on with a file that it knows, but whoever makes it anew, or another of its kind, gets it into no commit.
    EXPECT_EQ(Git("ls-files --cached --ignored --exclude-per-directory=.gitignore"), "")
      << "Take these files out of what .gitignore names";
  }

  /**
   * Regular expressions of string(REGEX) that match a text without a character. CMake calls that an error before 4.
   */
  Breaches EmptyMatches(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".cmake")) {
        continue;
      }
      for (const Command& command : ReadCommands(file, text)) {
        if (command.name != "string" || command.At(0) != "REGEX" || command.At(2).contains("${")) {
          continue;
        }
        const std::string pattern = std::regex_replace(command.At(2), std::regex(R"(\\(.))"), "$1");
        bool empty = false;
        try {
          empty = std::regex_search(std::string(), std::regex(pattern));
        } catch (const std::regex_error&) { // of a form that only CMake knows
          continue;
        }
        if (empty) {
          breaches.push_back(
            {file,
             command.line,
             "string(REGEX " + command.At(1) + " \"" + command.At(2) + "\") can match no character at all",
             "a CMake before 4 stops there with an error: GitHub's machines have one, and so do many developers",
             "Write `+` in place of `*`: without a match the result is empty as well"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    AnOlderCMakeCanRunEachRegularExpression
  )
  {
    ExpectKept(EmptyMatches);
  }

  TEST(
    ScriptRules,
    AnOlderCMakeCanRunEachRegularExpression_FindsOneThatMatchesNothing
  )
  {
    ExpectFound(
      EmptyMatches,
      Planted(Checkout(), "cmake/launch/disk.cmake", "REGEX MATCH \"^[^ ]+\" number", "REGEX MATCH \"^[^ ]*\" number"),
      "cmake/launch/disk.cmake",
      "no character"
    );
  }

  /**
   * Conditions that read what a MATCHES of theirs found: CMake puts the variables in before it compares anything.
   */
  Breaches MatchesReadTooEarly(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".cmake") && !file.ends_with("CMakeLists.txt")) {
        continue;
      }
      for (const Command& command : ReadCommands(file, text)) {
        if (command.name != "if" && command.name != "elseif" && command.name != "while") {
          continue;
        }
        for (std::size_t word = 0, matched = 0; word < command.words.size(); ++word) {
          if (matched != 0 && word > matched + 1 && command.At(word).contains("${CMAKE_MATCH_")) {
            breaches.push_back(
              {file,
               command.line,
               command.name + "(... MATCHES ... " + command.At(word) + ")",
               "the variable still holds what an earlier command found, so the condition decides about another text",
               "Write a second if() inside the first one"}
            );
            break;
          }
          if (matched == 0 && command.At(word) == "MATCHES") {
            matched = word;
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoConditionReadsAMatchTooEarly
  )
  {
    ExpectKept(MatchesReadTooEarly);
  }

  TEST(
    ScriptRules,
    NoConditionReadsAMatchTooEarly_FindsOne
  )
  {
    ExpectFound(
      MatchesReadTooEarly,
      {{"cmake/planted.cmake", "if(entry MATCHES \"^a (.+)$\" AND NOT EXISTS \"${CMAKE_MATCH_1}\")\nendif()\n"}},
      "cmake/planted.cmake",
      "MATCHES"
    );
    // The expression itself may come from an earlier match, and a name without ${} is read when its turn comes.
    for (const std::string line :
         {"if(file MATCHES \"^${CMAKE_MATCH_1}$\")",
          "if(entry MATCHES \"^a (.+)$\" AND CMAKE_MATCH_1 STREQUAL from)"}) {
      EXPECT_TRUE(MatchesReadTooEarly({{"cmake/planted.cmake", line + "\nendif()\n"}}).empty()) << line;
    }
  }

  /**
   * What Windows would still read from its starters after `update` has replaced them.
   */
  Breaches LinesReadAfterAnUpdate(
    const Texts& texts
  )
  {
    // Each ends with the line that starts the next one, or CMake. That line leaves the file for good, except for the
    // one of CMake, which therefore says itself what comes next.
    const std::pair<const char*, std::regex> ends[] = {
      {"scfa.cmd",
       std::regex(
         R"(\n:update\n(rem [^\n]*\n)?set scfa_words=%\*\nsetlocal EnableDelayedExpansion\n"!scfa_cmake!" [^\n]* & [^\n]* & exit /b !scfa_status!\n$)"
       )},
      {"launch/double-click.cmd", std::regex(R"(\n"%~dp0\.\.\\scfa\.cmd" %\*\n$)")},
    };
    Breaches breaches;
    // Options may stand before the command's name. As many words are looked at as cmd can name.
    const std::string start = R"(for %%W in ("%~1" "%~2" "%~3" "%~4" "%~5" "%~6" "%~7" "%~8" "%~9") do )"
                              R"(if /i "%%~W"=="update" goto update)";
    if (!texts.at("scfa.cmd").contains(start)) {
      breaches.push_back(
        {"scfa.cmd",
         1,
         "does not look for `update` in all nine words",
         "with a few options before it, `update` would run from a line that has more lines after it",
         "Keep %~1 to %~9 in that line"}
      );
    }
    for (const auto& [file, end] : ends) {
      const std::string& text = texts.at(file);
      if (!std::regex_search(text, end)) {
        breaches.push_back(
          {file,
           LineAt(text, text.size() - 1),
           "does not end with the one line that runs `update`",
           "`update` replaces this file, and cmd goes on at the same byte of the new one: it would run a piece of a "
           "line",
           "Put what comes after `update` into the line that starts it, behind &"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    AnUpdateCanReplaceTheStartersOfWindows
  )
  {
    ExpectKept(LinesReadAfterAnUpdate);
  }

  TEST(
    ScriptRules,
    AnUpdateCanReplaceTheStartersOfWindows_FindsALineAfterIt
  )
  {
    ExpectFound(LinesReadAfterAnUpdate, Planted(Checkout(), "scfa.cmd", " \"%~4\"", ""), "scfa.cmd", "nine words");
    ExpectFound(
      LinesReadAfterAnUpdate,
      Planted(Checkout(), "scfa.cmd", " & exit /b !scfa_status!\n", "\nexit /b !scfa_status!\n"),
      "scfa.cmd",
      "does not end"
    );
    ExpectFound(
      LinesReadAfterAnUpdate,
      Planted(
        Checkout(), "launch/double-click.cmd", "\"%~dp0..\\scfa.cmd\" %*\n", "call \"%~dp0..\\scfa.cmd\" %*\npause\n"
      ),
      "launch/double-click.cmd",
      "does not end"
    );
  }

  /**
   * Lists of files whose folder goes into the pattern as it is: one with a bracket in its path finds nothing.
   */
  Breaches GlobsOfUnknownFolders(
    const Texts& texts
  )
  {
    const std::regex variable(R"(^\$\{(\w+)\})");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with("cmake/") && file != "CMakeLists.txt") {
        continue;
      }
      std::set<std::string> patterns;
      for (const Command& command : ReadCommands(file, text)) {
        if (command.name == "scfa_glob_pattern") {
          patterns.insert(command.At(0));
        }
        if (command.name != "file" || !command.At(0).starts_with("GLOB")) {
          continue;
        }
        for (std::size_t word = 2; word < command.words.size(); ++word) {
          std::smatch found;
          const std::string path = command.At(word);
          if (
            command.At(word - 1) != "RELATIVE" && std::regex_search(path, found, variable) &&
            !patterns.contains(found[1])
          ) {
            breaches.push_back(
              {file,
               command.line,
               "file(" + command.At(0) + ") takes " + path + " as it is",
               "in a folder with [, ? or * in its path it finds nothing and says nothing",
               "scfa_glob_pattern(pattern \"${" + found[1].str() + "}\") before it, and ${pattern} in it"}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    EachGlobKnowsItsFolder
  )
  {
    ExpectKept(GlobsOfUnknownFolders);
  }

  TEST(
    ScriptRules,
    EachGlobKnowsItsFolder_FindsOneThatDoesNot
  )
  {
    const char* const file = "cmake/launch/commands/check.cmake";
    ExpectFound(
      GlobsOfUnknownFolders,
      Planted(Checkout(), file, "\"${pattern}/*.cmake\"", "\"${SCFA_CHECKS}/*.cmake\""),
      file,
      "as it is"
    );
  }

  /**
   * Starts of ctest that are green when there is no test. A preset says it for all that use it.
   */
  Breaches TestsThatMayBeNone(
    const Texts& texts
  )
  {
    const std::regex start(R"((^|[ (])ctest (?=-))");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with(".github/") && !file.starts_with("cmake/launch/checks/")) {
        continue;
      }
      std::string all = std::regex_replace(text, std::regex(R"(\n  +--)"), " --"); // the next line of the same call
      std::istringstream lines(all);
      for (std::string line; std::getline(lines, line);) {
        if (
          std::regex_search(line, start) && !line.contains("--no-tests=error") && !line.contains("--preset") &&
          line.find_first_not_of(' ') != line.find('#')
        ) {
          breaches.push_back(
            {file,
             LineAt(text, text.find("ctest --")),
             "ctest without --no-tests=error",
             "when a mistake leaves out all tests, it says that all of them passed",
             "Add --no-tests=error"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoTestIsNoSuccess
  )
  {
    ExpectKept(TestsThatMayBeNone);
  }

  TEST(
    ScriptRules,
    NoTestIsNoSuccess_FindsOneWithout
  )
  {
    const char* const file = "cmake/launch/checks/linux-client.cmake";
    ExpectFound(TestsThatMayBeNone, Planted(Checkout(), file, " --no-tests=error", ""), file, "no-tests");
  }

  /**
   * Warnings of our own in the build files. CMake cannot make an error of one, so the build goes on.
   */
  Breaches WarningsThatOnlyScrollBy(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".cmake") && !file.ends_with("CMakeLists.txt")) {
        continue;
      }
      for (const Command& command : ReadCommands(file, text)) {
        if (
          (command.name == "message" || command.name == "set") &&
          std::ranges::contains(command.words, std::string_view("WARNING"), &Word::text)
        ) {
          breaches.push_back(
            {file,
             command.line,
             "a warning that stops nothing",
             "it scrolls by among hundreds of lines, and the build goes on as if it were right",
             "Stop with FATAL_ERROR. When the build is right without it, say what was chosen: message(NOTICE \"NOTE: "
             "...\"), "
             "which the commands repeat at the end"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoWarningOfOursStopsNothing
  )
  {
    ExpectKept(WarningsThatOnlyScrollBy);
  }

  TEST(
    ScriptRules,
    NoWarningOfOursStopsNothing_FindsEach
  )
  {
    ExpectFound(
      WarningsThatOnlyScrollBy,
      Planted(
        Checkout(),
        "cmake/base/xcode.cmake",
        "message(NOTICE \"NOTE: This build uses",
        "message(WARNING \"This build uses"
      ),
      "cmake/base/xcode.cmake",
      "stops nothing"
    );
    ExpectFound(
      WarningsThatOnlyScrollBy,
      Planted(
        Checkout(),
        "cmake/options/compare-apple-processors.cmake",
        "message(NOTICE \"NOTE: The compiler",
        "message(WARNING \"The compiler"
      ),
      "cmake/options/compare-apple-processors.cmake",
      "stops nothing"
    );
  }

  /**
   * `line` of a script without what is said and not done, and without the one script that only fetches a program that
   * is no part of the project. Large and small letters are the same there.
   */
  std::string WithoutTheHarmless(
    std::string line
  )
  {
    std::string low = line;
    std::ranges::transform(low, low.begin(), [](const char letter) {
      return IsHighLetter(letter) ? static_cast<char>(letter - 'A' + 'a') : letter;
    });
    std::string_view start = low;
    start.remove_prefix(std::min(start.find_first_not_of(' '), start.size()));
    if (start.starts_with("rem ") || start.starts_with("echo ")) {
      return {};
    }
    const auto any = [](std::string_view) {
      return true;
    };
    for (const std::string_view harmless :
         {std::string_view("where cmake"), std::string_view(R"(cmake -p cmake\programs\tracy-profiler.cmake)")}) {
      for (std::size_t at = 0; (at = FindWord(low, harmless, any)) != std::string::npos;) {
        low.erase(at, harmless.size());
        line.erase(at, harmless.size());
      }
    }
    return line;
  }

  /**
   * Files in the root that build or start the game: a second way beside launch/.
   */
  Breaches StartFilesInTheRoot(
    const Texts& texts
  )
  {
    const std::regex starts(
      R"(build\.ps1|\b(cmake|ninja|msbuild|scfa|scfa-launch|scfa_client|ForgedAlliance)\b|\bmain(_x64|_x86)?\.exe)",
      std::regex::icase
    );
    const std::regex root(R"([^/]+\.(bat|cmd|command|ps1|sh))");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file == "build.ps1" || file == "scfa.cmd" || !std::regex_match(file, root)) {
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        std::smatch found;
        const std::string code = WithoutTheHarmless(line);
        if (!std::regex_search(code, found, starts)) {
          continue;
        }
        breaches.push_back(
          {file,
           number,
           "a file in the root that starts a build or the game: " + found.str(),
           "it is a second way beside `scfa`, whose settings nobody keeps the same",
           "Make it a command in cmake/launch/commands, or an option of build.ps1: docs/development/COMMANDS.md says "
           "which may stay"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NothingInTheRootStartsABuildOrTheGame
  )
  {
    ExpectKept(StartFilesInTheRoot);
  }

  TEST(
    ScriptRules,
    NothingInTheRootStartsABuildOrTheGame_FindsEachWay
  )
  {
    for (const std::string text :
         {"powershell -File \"%~dp0build.ps1\" -Profile",
          "cmake --build --preset windows-x64-play",
          "start main_x64.exe"}) {
      Texts texts = Checkout();
      texts["play.bat"] = "@echo off\n" + text + "\n";
      ExpectFound(StartFilesInTheRoot, texts, "play.bat", "in the root");
    }
    EXPECT_TRUE(Checkout().contains("run_tracy.bat")) << "the rule looks at no file of the root";
  }

  /**
   * Builds of the tests in which the linker optimizes the engine again for each test program. `test shipped` is made of
   * what people download, so it does, and the linker's cache keeps what the programs have in common.
   */
  Breaches TestsOptimizedAtTheLink(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    Breaches breaches;
    const auto* const builds = presets.json.Get("buildPresets");
    if (builds == nullptr) {
      return breaches;
    }
    for (const auto& build : builds->items) {
      const std::string configure = build.String("configurePreset");
      const auto* const targets = build.Get("targets");
      const bool tests = targets != nullptr && std::ranges::any_of(targets->items, [](const auto& target) {
        return target.text == "scfa_tests";
      });
      const bool shipped = presets.On(configure, "RELEASED") && presets.On(configure, "LINKER_CACHE");
      if (!tests || !presets.launch.contains(configure) || !presets.On(configure, "THINLTO") || shipped) {
        continue;
      }
      breaches.push_back(
        {kPresets,
         presets.LineOf(configure),
         configure + " builds the tests with ThinLTO",
         "the linker would optimize the engine again in each of the many test programs, which takes hours",
         "Give the tests a preset with \"SCFA_MODE\": \"DEV\""}
      );
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoTestProgramIsOptimizedAtItsLink
  )
  {
    ExpectKept(TestsOptimizedAtTheLink);
  }

  TEST(
    ScriptRules,
    NoTestProgramIsOptimizedAtItsLink_FindsThePresetThatDoes
  )
  {
    ExpectFound(
      TestsOptimizedAtTheLink,
      Planted(
        Checkout(),
        kPresets,
        "\"macos-arm64-dev-tests\", \"configurePreset\": \"macos-arm64-dev\"",
        "\"macos-arm64-dev-tests\", \"configurePreset\": \"macos-arm64-play\""
      ),
      kPresets,
      "ThinLTO"
    );
    for (const char* const without : {R"("SCFA_MODE": "RELEASE")", R"("SCFA_MODE": "PLAY")"}) {
      ExpectFound(
        TestsOptimizedAtTheLink,
        Planted(Checkout(), kPresets, R"("SCFA_MODE": "SHIPPED")", without),
        kPresets,
        "-shipped builds the tests with ThinLTO"
      );
    }
  }

  constexpr auto kShortLists = "kShortLists";

  /**
   * Lists that grow with what is on the disk, and go to a program on one command line.
   */
  Breaches LongCommandLines(
    const Texts& texts
  )
  {
    const auto& allowances = LaunchAllowances(kShortLists);
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".cmake")) {
        continue;
      }
      std::map<std::string, std::set<std::string>> growing; // of each function
      int loops = 0;
      for (const Command& command : ReadCommands(file, text)) {
        auto& here = growing[command.function];
        loops += command.name == "foreach" || command.name == "while";
        loops -= command.name == "endforeach" || command.name == "endwhile";
        if (command.name == "file" && command.At(0).starts_with("GLOB")) {
          here.insert(command.At(1));
        } else if (command.name == "list" && command.At(0) == "APPEND" && loops > 0) {
          here.insert(command.At(1));
        } else if (command.name == "string" && command.At(0) == "REGEX" && command.At(1) == "MATCHALL") {
          here.insert(command.At(3));
        } else if (command.name == "string" && command.At(0) == "REGEX" && command.At(3).ends_with(';')) {
          here.insert(command.At(4));
        } else if (command.name == "_scfa_cache_list" || command.name == "get_property") {
          here.insert(command.At(0));
        } else if (command.name == "scfa_take_part") {
          here.erase(command.At(0));
        } else if (
          command.name == "execute_process" || command.name.starts_with("scfa_run") ||
          command.name.starts_with("scfa_try") || command.name.starts_with("scfa_ask") ||
          command.name.starts_with("scfa_git")
        ) {
          for (const Word& word : command.words) {
            if (word.quoted || !word.text.starts_with("${") || !word.text.ends_with('}')) {
              continue;
            }
            const auto name = word.text.substr(2, word.text.size() - 3);
            if (
              name.empty() || !std::ranges::all_of(name, IdentifierPart) || (name != "ARGN" && !here.contains(name)) ||
              std::ranges::any_of(allowances, [&](const LaunchAllowance& row) {
              if (row.file != file || row.operands.at(0) != command.function) {
                return false;
              }
              const auto names = std::span(row.operands).subspan(1);
              return std::ranges::find(names, name) != names.end();
            })
            ) {
              continue;
            }
            breaches.push_back(
              {file,
               command.line,
               command.function + " gives a program all of " + word.text + " at once",
               "Windows starts no program with more than 32,767 characters on its command line, and says so only in "
               "the "
               "RESULT_VARIABLE",
               "Give it in parts, with scfa_take_part, or add the list to kShortLists with what keeps it short"}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoListOutgrowsACommandLine
  )
  {
    ExpectKept(LongCommandLines);
  }

  TEST(
    ScriptRules,
    NoListOutgrowsACommandLine_FindsEachThatDoes
  )
  {
    const std::string part = "    scfa_take_part(part rest)\n";
    for (const char* const file : {"cmake/cache/cache.cmake", "cmake/launch/disk.cmake"}) {
      ExpectFound(LongCommandLines, Planted(Checkout(), file, part, "    file(GLOB part *)\n"), file, "${part}");
    }
    ExpectFound(
      LongCommandLines,
      Planted(Checkout(), "cmake/launch/disk.cmake", "\"${du}\" -sk ${part}", "\"${du}\" -sk ${ARGN}"),
      "cmake/launch/disk.cmake",
      "${ARGN}"
    );
    ExpectFound(
      LongCommandLines,
      Planted(Checkout(), "cmake/launch/rules.cmake", "\"${root}\" ${options}", "\"${root}\" ${ARGN}"),
      "cmake/launch/rules.cmake",
      "${ARGN}"
    );
  }

  /**
   * Starts of the compiler by our own scripts that may read a file of options on this computer. CMake's commands are
   * looked at in the build itself (cmake/options/check-settings.cmake).
   */
  Breaches StartsThatReadOptions(
    const Texts& texts
  )
  {
    // Behind COMMAND, or a list that `set` puts together for it, which holds ${flags}. Elsewhere it is a name.
    static const std::regex start(
      R"rx( (COMMAND )?\$\{(?:CMAKE_(?:\$\{\w+\}|C|CXX|OBJC)_)?COMPILER\} (\S+)(?: (\S+))?)rx"
    );
    static const std::regex asks("-{1,2}(print-.*|version)"); // no compile
    static const std::regex shell(R"rx(/clang(?:\+\+|-cl)?"? +([^\s|;)]+))rx");
    Breaches breaches;
    const auto tell = [&breaches](const std::string& file, const int line, const char* const what) {
      breaches.push_back(
        {file,
         line,
         "starts the compiler so that it may read a file of options",
         "clang adds what stands in such a file on one computer, and no command shows it",
         what}
      );
    };
    for (const auto& [file, text] : texts) {
      if (file.ends_with(".sh")) {
        for (const auto& [number, line] : Lines(text)) {
          for (std::sregex_iterator one(line.begin(), line.end(), shell), end; one != end; ++one) {
            const std::string first = (*one)[1];
            if (!line.starts_with("#") && first != "--no-default-config" && !std::regex_match(first, asks)) {
              tell(file, number, "Put --no-default-config right behind the compiler");
            }
          }
        }
        continue;
      }
      if (
        !file.ends_with(".cmake") || file.starts_with("cmake/base/toolchains/") ||
        file == "tests/launch/compiler-option.cmake" // shows first what happens without it
      ) {
        continue;
      }
      for (const Command& command : ReadCMake(file, text)) {
        const std::string line = " " + Line(command) + " ";
        for (std::sregex_iterator one(line.begin(), line.end(), start), end; one != end; ++one) {
          const std::string first = (*one)[2];
          const std::string second = (*one)[3];
          if (
            (!(*one)[1].matched && !line.contains(" ${flags} ")) || first == "${SCFA_COMPILER_OPTION}" ||
            first == "--no-default-config" || std::regex_match(first, asks) || std::regex_match(second, asks)
          ) {
            continue;
          }
          tell(
            file,
            command.line,
            "Put ${SCFA_COMPILER_OPTION} right behind the compiler (cmake/base/toolchains/compiler-without-option-files.cmake)"
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NoStartOfTheCompilerReadsAFileOfOptions
  )
  {
    ExpectKept(StartsThatReadOptions);
  }

  TEST(
    ScriptRules,
    NoStartOfTheCompilerReadsAFileOfOptions_FindsEach
  )
  {
    const std::string what = "may read a file of options";
    for (const char* const file :
         {"cmake/options/apply-settings.cmake", "cmake/options/pgo-names.cmake", "cmake/options/try-settings.cmake"}) {
      ExpectFound(StartsThatReadOptions, Planted(Checkout(), file, " ${SCFA_COMPILER_OPTION}", ""), file, what);
    }
    for (const char* const file : {"cmake/engine/gates/check-x87-shape.cmake", "tools/release/linux/package.sh"}) {
      ExpectFound(StartsThatReadOptions, Planted(Checkout(), file, " --no-default-config", ""), file, what);
    }
  }

  /**
   * Calls to a server that would wait for good when it says nothing more.
   */
  Breaches EndlessWaitsForAServer(
    const Texts& texts
  )
  {
    static const std::regex git(" (fetch|ls-remote|clone|pull|submodule .*update) ");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!std::regex_match(file, std::regex(kOurScripts)) || !file.ends_with(".cmake")) {
        continue;
      }
      for (const Command& command : ReadCommands(file, text)) {
        const std::string line = " " + Line(command) + " ";
        const bool download = command.name == "file" && command.At(0) == "DOWNLOAD";
        const bool asks = (command.name == "execute_process" || command.name == "set") &&
          line.contains("${SCFA_GIT}") && std::regex_search(line, git);
        if (
          (download && !line.contains(" INACTIVITY_TIMEOUT ${SCFA_SILENCE} ")) ||
          (asks && !line.contains(" ${SCFA_GIT_SILENCE} "))
        ) {
          breaches.push_back(
            {file,
             command.line,
             "waits for good for a server that says nothing",
             "the lock of the cache entry is held meanwhile, and other checkouts wait for it",
             download ? "Add INACTIVITY_TIMEOUT ${SCFA_SILENCE}" : "Add ${SCFA_GIT_SILENCE} right after git"}
          );
        }
      }
    }
    return breaches;
  }

  const std::vector<Need> kSilenceNeeds{
    {"cmake/base/network.cmake",
     "scfa_silence",
     "set",
     {"300"},
     "a server may need minutes before the first byte; less would end downloads that work"},
    {"cmake/launch/change.cmake",
     "scfa_ask_git",
     "execute_process",
     {"${SCFA_GIT_SILENCE}"},
     "`update` and `with` would wait for good for a server that says nothing"},
  };

  TEST(
    ScriptRules,
    NoCallWaitsForASilentServer
  )
  {
    ExpectKept(EndlessWaitsForAServer);
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kSilenceNeeds);
    });
  }

  TEST(
    ScriptRules,
    NoCallWaitsForASilentServer_FindsEach
  )
  {
    ExpectEveryWordCounts(kSilenceNeeds);
    for (const auto& [file, there] : {
           std::pair{"cmake/cache/downloads.cmake", " INACTIVITY_TIMEOUT ${SCFA_SILENCE}"},
           std::pair{"cmake/cache/downloads.cmake", " ${SCFA_GIT_SILENCE}"},
           std::pair{"cmake/deps/dependencies.cmake", " ${SCFA_GIT_SILENCE}"},
         }) {
      ExpectFound(EndlessWaitsForAServer, Planted(Checkout(), file, there, ""), file, "waits for good");
    }
    // The silence has a limit, and a limit on the duration beside it is still found.
    ExpectFound(
      [](const Texts& texts) {
      return Found(texts, kNevers);
    },
      Planted(Checkout(), "cmake/cache/downloads.cmake", "INACTIVITY_TIMEOUT", "TIMEOUT 900 INACTIVITY_TIMEOUT"),
      "cmake/cache/downloads.cmake",
      " TIMEOUT "
    );
  }

  /**
   * The guides, the files that explain a rule, and the tests of launch/.
   */
  const Texts& GuidesAndTests()
  {
    static const Texts texts = [] {
      Texts all;
      for (const char* part : {"docs", "CONTRIBUTING.md"}) {
        ReadWhere(all, part, [](const std::string& file) {
          return file.ends_with(".md");
        });
      }
      ReadWhere(all, "cmake", [](const std::string& file) {
        return file.ends_with(".cmake");
      });
      ReadWhere(all, "tests/launch", [](const std::string& file) {
        return file.ends_with(".cpp");
      });
      return all;
    }();
    return texts;
  }

  void VisitRuleNames(
    std::string_view text,
    const auto& visit
  )
  {
    const auto word = [&](std::size_t& at) {
      const auto start = at;
      while (at < text.size() && IdentifierPart(text[at])) {
        ++at;
      }
      return text.substr(start, at - start);
    };
    for (std::size_t at = 0; at < text.size();) {
      const auto start = at;
      const auto first = word(at);
      if (first.empty()) {
        ++at;
        continue;
      }
      const auto second = at < text.size() && text[at] == '.' ? word(++at) : std::string_view{};
      visit(first, second, start);
    }
  }

  /**
   * Rules that no guide names, and names in a guide that lead to no rule.
   */
  Breaches RulesWithoutAGuide(
    const Texts& texts
  )
  {
    std::map<std::string, std::pair<std::string, int>> rules;
    std::set<std::string, std::less<>> suites;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".cpp")) {
        continue;
      }
      const CppFile cpp = ReadCpp(file, text, CppDetail::Tokens);
      for (std::size_t at = 0; at + 5 < cpp.tokens.size(); ++at) {
        if (
          cpp.tokens[at].text != "TEST" || cpp.tokens[at + 1].text != "(" || cpp.tokens[at + 3].text != "," ||
          cpp.tokens[at + 5].text != ")"
        ) {
          continue;
        }
        const auto suite = cpp.tokens[at + 2].text;
        const auto name = cpp.tokens[at + 4].text;
        suites.emplace(suite);
        rules[std::string(suite) + "." + std::string(name)] = {file, cpp.tokens[at].line};
      }
    }
    Breaches breaches;
    std::set<std::string_view> unnamed;
    for (const auto& [rule, place] : rules) {
      const auto own = std::string_view(rule).substr(rule.find('.') + 1);
      if (!own.contains("Finds")) {
        unnamed.insert(own);
      }
    }
    const auto visit =
      [&](const std::string& file, const std::string_view first, const std::string_view second, const auto& line) {
      unnamed.erase(first);
      unnamed.erase(second);
      if (second.size() > 3 && suites.contains(first)) { // .cpp is a file
        const std::string whole = std::string(first) + "." + std::string(second);
        if (!rules.contains(whole)) {
          breaches.push_back(
            {file,
             line(),
             "a rule that is not there: " + whole,
             "whoever looks for the reason of a decision finds nothing that guards it",
             "Name the rule that took its place, or take the line out"}
          );
        }
      }
    };
    constexpr std::array<std::string_view, 6> launchGuides{
      "docs/development/COMMANDS.md",
      "docs/development/BUILDING.md",
      "docs/development/TOOLCHAINS.md",
      "docs/development/WORKFLOWS.md",
      "docs/reference/SWITCHES.md",
      "CONTRIBUTING.md"
    };
    const auto ids = RuleIds();
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".md")) {
        continue;
      }
      if (file.starts_with("docs/rules/") || std::ranges::contains(launchGuides, std::string_view(file))) {
        VisitRuleNames(text, [&](std::string_view first, std::string_view second, std::size_t at) {
          visit(file, first, second, [&] {
            return LineAt(text, at);
          });
        });
      }
      constexpr std::string_view prefix = "the rule `";
      for (std::size_t at = text.find(prefix); at != std::string::npos; at = text.find(prefix, at + prefix.size())) {
        if (at != 0 && IdentifierPart(text[at - 1])) {
          continue;
        }
        const auto start = at + prefix.size();
        const auto end = text.find_first_of("`\n", start);
        if (end == std::string::npos || text[end] != '`') {
          continue;
        }
        const auto id = std::string_view(text).substr(start, end - start);
        if (!std::ranges::contains(ids, id)) {
          breaches.push_back(
            {file,
             LineAt(text, start),
             "a rule that is not there: " + std::string(id),
             "whoever looks for the reason of a decision finds nothing that guards it",
             "Name a registered rule of the architecture checker"}
          );
        }
      }
    }
    for (const auto& [file, text] : texts) {
      const auto mentions = [&](const std::string_view word) {
        return text.contains(word);
      };
      if (
        !file.ends_with(".cmake") || (std::ranges::none_of(unnamed, mentions) && std::ranges::none_of(suites, mentions))
      ) {
        continue;
      }
      const auto read = [&](const std::string_view wordsIn, const auto& line) {
        VisitRuleNames(wordsIn, [&](std::string_view first, std::string_view second, std::size_t) {
          visit(file, first, second, line);
        });
      };
      std::vector<CMakeComment> comments;
      const auto calls = ReadCMake(file, text, &comments);
      for (const auto& comment : comments) {
        read(comment.text, [&] {
          return comment.line;
        });
      }
      for (const auto& call : calls) {
        read(call.name, [&] {
          return call.line;
        });
        for (const auto& argument : call.words) {
          read(argument.text, [&] {
            return LineAt(text, argument.begin);
          });
        }
      }
    }
    for (const auto& [rule, place] : rules) {
      if (unnamed.contains(std::string_view(rule).substr(rule.find('.') + 1))) {
        breaches.push_back(
          {place.first,
           place.second,
           "a rule that no guide names: " + rule,
           "whoever meets it, or wants to change what it guards, does not learn why it is there",
           "Add its row to docs/development/COMMANDS.md, or a rule of the tools to docs/development/TOOLCHAINS.md: "
           "what is decided, why, and "
           "what a change needs"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    TheGuidesNameEachRule
  )
  {
    const Breaches breaches = RulesWithoutAGuide(GuidesAndTests());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    ScriptRules,
    TheGuidesNameEachRule_FindsBoth
  )
  {
    const char* const guide = "docs/development/COMMANDS.md";
    const char* const tests = "tests/launch/ScriptRules.cpp";
    ExpectFound(
      RulesWithoutAGuide,
      Planted(GuidesAndTests(), guide, "`ScriptRules.NoTestIsNoSuccess`", "`ScriptRules.NoTestIsASuccess`"),
      guide,
      "NoTestIsASuccess"
    );
    ExpectFound(
      RulesWithoutAGuide,
      Planted(GuidesAndTests(), guide, "`ScriptRules.NoTestIsNoSuccess`", ""),
      tests,
      "NoTestIsNoSuccess"
    );
    ExpectFound(
      RulesWithoutAGuide,
      Planted(
        GuidesAndTests(),
        "cmake/settings/rules.cmake",
        "BuildRules.ConfigureChecksTargetEdges",
        "BuildRules.ConfigureIgnoresTargetEdges"
      ),
      "cmake/settings/rules.cmake",
      "ConfigureIgnoresTargetEdges"
    );
  }

  TEST(
    ScriptRules,
    TheGuidesNameEachRule_FindsUnknownTypedIds
  )
  {
    for (const char* guide : {"docs/development/COMMANDS.md", "docs/development/WORKFLOWS.md"}) {
      Texts texts = GuidesAndTests();
      texts[guide] += "\nSee the rule `not-a-registered-rule`.\n";
      ExpectFound(RulesWithoutAGuide, texts, guide, "a rule that is not there: not-a-registered-rule");
    }
  }

  const std::vector<Never> kLauncherNevers{
    {R"(tools/release/windows/scfa-launch\.cmake)",
     "file",
     R"(^GLOB(_RECURSE)? \w+ (RELATIVE \S+ )?\$\{data\})",
     "",
     "a [ or a * in the name of FAF's data folder would find other files, or none",
     "Look with ${pattern}, in which each of them stands for itself",
     "file(GLOB packages \"${data}/gamedata/*.nx2\")"},
    {R"(tools/release/windows/scfa-launch\.cmake)",
     "list",
     R"(^APPEND option)",
     "",
     "a list loses an empty option and splits one at each ;",
     "Keep each option in a variable of its own, option_<number>",
     "list(APPEND options \"${argument}\")"},
  };

  TEST(
    ScriptRules,
    TheLauncherOfWindowsFindsFilesInAnyFolder
  )
  {
    ExpectKept([](const Texts& texts) {
      return Found(texts, kLauncherNevers);
    });
    ExpectEachIsFound(kLauncherNevers, "tools/release/windows/scfa-launch.cmake");
  }

  /**
   * Scripts that start git with the variables of the git that started them.
   */
  Breaches GitOfAnotherRepository(
    const Texts& texts
  )
  {
    static const std::regex git(R"((^| )(git|\$\{(SCFA_GIT|_?git)\})( |$))");
    const auto clears = [](const Command& command) {
      return command.name == "include" && command.At(0).ends_with("/git-variables.cmake");
    };
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with("cmake/") || !file.ends_with(".cmake")) {
        continue;
      }
      const bool first = file == "cmake/launch/scfa.cmake"; // the others of its folder run in it
      if (file.starts_with("cmake/launch/") && !first && file != "cmake/launch/check-files.cmake") {
        continue;
      }
      const std::vector<Command> commands = ReadCommands(file, text);
      const auto starts = std::find_if(commands.begin(), commands.end(), [&](const Command& command) {
        return first ? command.name == "include" && command.At(0).ends_with("/steps.cmake")
                     : command.name == "execute_process" && std::regex_search(Line(command), git);
      });
      if (starts != commands.end() && std::find_if(commands.begin(), starts, clears) == starts) {
        breaches.push_back(
          {file,
           starts->line,
           "starts git with the variables of the git that started this",
           "in a hook or `git rebase --exec` git then changes the person's repository, not the one of the folder",
           "Include cmake/base/git-variables.cmake before it"}
        );
      }
    }
    return breaches;
  }

  const std::vector<Need> kGitVariableNeeds{
    {"cmake/base/git-variables.cmake",
     "",
     "foreach",
     {"GIT_ALTERNATE_OBJECT_DIRECTORIES",
      "GIT_COMMON_DIR",
      "GIT_DIR",
      "GIT_GRAFT_FILE",
      "GIT_IMPLICIT_WORK_TREE",
      "GIT_INDEX_FILE",
      "GIT_NO_REPLACE_OBJECTS",
      "GIT_OBJECT_DIRECTORY",
      "GIT_PREFIX",
      "GIT_REPLACE_REF_BASE",
      "GIT_SHALLOW_FILE",
      "GIT_WORK_TREE"},
     "git would take this from the repository that started the script"},
    {"cmake/base/git-variables.cmake",
     "",
     "unset",
     {"ENV{${name}}"},
     "git would take the variables from the repository that started the script"},
  };

  TEST(
    ScriptRules,
    GitWorksOnTheRepositoryOfTheFolder
  )
  {
    ExpectKept(GitOfAnotherRepository);
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kGitVariableNeeds);
    });
  }

  TEST(
    ScriptRules,
    GitWorksOnTheRepositoryOfTheFolder_FindsEach
  )
  {
    ExpectEveryWordCounts(kGitVariableNeeds);
    for (const char* const file :
         {"cmake/launch/scfa.cmake",
          "cmake/launch/check-files.cmake",
          "cmake/deps/dependencies.cmake",
          "cmake/cache/downloads.cmake",
          "cmake/cache/submodule-state.cmake",
          "cmake/engine/build-info.cmake"}) {
      ExpectFound(
        GitOfAnotherRepository,
        Planted(Checkout(), file, "/git-variables.cmake\")", "/platform.cmake\")"),
        file,
        "starts git"
      );
    }
  }

  // ---- What is left "for now" ----

  constexpr auto kStillThere = "kStillThere";

  const Texts& EveryScript()
  {
    static const Texts texts = [] {
      Texts all = Checkout();
      for (const char* const part : {".github", "android", "cmake", "scripts", "tools"}) {
        ReadWhere(all, part, [](const std::string& name) {
          return name.ends_with("CMakeLists.txt") || name.ends_with(".cmake") ||
            name.ends_with(".gradle") || name.ends_with(".js") || name.ends_with(".kts") ||
            name.ends_with(".ps1") || name.ends_with(".py") || name.ends_with(".sh") ||
            name.ends_with(".toml") || name.ends_with(".yml") || name.ends_with(".yaml");
        });
      }
      return all;
    }();
    return texts;
  }

  /**
   * How many letters the sign has with which `rest` begins a comment in a script, a text of Gradle or a list; 0 if it
   * begins none.
   */
  std::size_t SizeOfSign(
    std::string_view rest
  )
  {
    const std::string_view sign = TakeOneOf(rest, {"#", "//", "::", "*", "REM"});
    if (sign == "REM") {
      return !rest.empty() && IsBlank(rest.front()) ? sign.size() + 1 : 0;
    }
    return sign.size();
  }

  /**
   * Comments that call something a workaround or unfinished, and link no issue in the same comment.
   */
  Breaches LeftForNow(
    const Texts& texts
  )
  {
    const auto& allowances = LaunchAllowances(kStillThere);
    Breaches breaches;
    std::set<std::string> old;
    for (const auto& [file, text] : texts) {
      if (ClassifyWorkflow(file) || file.ends_with(".md") || file.ends_with(".json")) {
        continue; // the guides have rules of their own, and JSON has no comments
      }
      std::vector<CMakeComment> comments;
      if (file.ends_with(".cmake") || file.ends_with("CMakeLists.txt")) {
        ReadCMake(file, text, &comments);
      } else {
        int line = 0;
        for (std::size_t at = 0; at < text.size();) {
          const auto end = std::min(text.find('\n', at), text.size());
          const auto raw = std::string_view(text).substr(at, end - at);
          ++line;
          if (
            !raw.contains('#') && !raw.contains('*') && !raw.contains("//") && !raw.contains("::") &&
            !raw.contains("REM")
          ) {
            at = end + 1;
            continue;
          }
          const std::string_view begin = WithoutBlanksAtStart(raw);
          const bool whole = begin.starts_with("/*") || SizeOfSign(begin) > 0;
          if (const std::size_t sign = FindSign(raw, SizeOfSign); sign != std::string_view::npos) {
            comments.push_back({raw.substr(sign + SizeOfSign(raw.substr(sign))), line, whole});
          } else if (whole) {
            comments.push_back({raw, line, true});
          }
          at = end + 1;
        }
      }
      for (std::size_t at = 0; at < comments.size(); ++at) {
        const auto& said = comments[at];
        if (!NamesUnfinishedWork(said.text)) {
          continue;
        }
        if (CommentNamesNearbyIssue(comments, at)) {
          continue;
        }
        const auto known = std::ranges::find_if(allowances, [&](const LaunchAllowance& row) {
          return row.file == file && said.text.contains(row.operands.at(0));
        });
        if (known != allowances.end()) {
          old.insert(known->operands.at(0));
          continue;
        }
        breaches.push_back(
          {file,
           said.line,
           "something is left for later and no issue is named:" + std::string(said.text),
           "nobody looks for it again, and the next change builds on it "
           "(docs/rules/the-best-design-comes-before-a-trade.md)",
           "Cure it, or write the link of its issue into the comment"}
        );
      }
    }
    for (const auto& allowance : allowances) {
      const auto& words_of_it = allowance.operands.at(0);
      if (!old.contains(words_of_it)) {
        breaches.push_back(
          {allowance.file,
           1,
           "it is cured: " + words_of_it,
           "the list of old ones only gets shorter",
           "Take it out of kStillThere"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    NothingIsLeftForNowWithoutItsIssue
  )
  {
    EXPECT_LE(LaunchAllowances(kStillThere).size(), 1U)
      << "the list only gets shorter: docs/rules/the-best-design-comes-before-a-trade.md";
    ExpectKept([](const Texts&) {
      return LeftForNow(EveryScript());
    });
  }

  TEST(
    ScriptRules,
    NothingIsLeftForNowWithoutItsIssue_FindsEach
  )
  {
    const auto with = [&](const std::string& file, const std::string& line) {
      Texts texts;
      for (const auto& allowance : LaunchAllowances(kStillThere)) {
        texts.emplace(allowance.file, EveryScript().at(allowance.file));
      }
      const auto found = EveryScript().find(file); // none for a made-up file
      texts.insert_or_assign(file, (found == EveryScript().end() ? "" : found->second) + "\n" + line + "\n");
      return texts;
    };
    const std::string script = "cmake/cache/cache.cmake";
    for (const char* const said :
         {"# A workaround for the linker",
          "set(a b) # off for now",
          "# TODO: the other systems",
          "# Works around a fault of Ninja",
          "# Temporary: until the next release",
          "# A quick fix",
          "# FIXME",
          "#[[ A workaround in a bracket comment ]]",
          "# temporarily switched off"}) {
      ExpectFound(LeftForNow, with(script, said), script, "no issue is named");
    }
    ExpectFound(LeftForNow, with("scripts/made-up.py", "x = 1  # for now"), "scripts/made-up.py", "no issue is named");
    for (const char* const said :
         {"# A workaround for https://github.com/llvm/llvm-project/issues/1",
          "# the folder of temporary files",
          "# Off for now.\n# https://github.com/Draiget/scfa-re/issues/1",
          "#[[ Off for now.\nhttps://github.com/Draiget/scfa-re/issues/1\n]]",
          "set(text \"x # FIXME\")",
          "set(todo \"for now\")"}) {
      EXPECT_TRUE(LeftForNow(with(script, said)).empty()) << said;
    }
    for (const auto& allowance : LaunchAllowances(kStillThere)) {
      const auto& file = allowance.file;
      ExpectFound(
        LeftForNow, Planted(with(file, ""), file, allowance.operands.at(0), "The cause was cured."), file, "it is cured"
      );
    }
  }

  /**
   * Lines that move something to the system's trash. The game does that for what a player deletes, in src.
   */
  Breaches FillsATrash(
    const Texts& texts
  )
  {
    static const std::regex calls(
      R"(SHFileOperation|IFileOperation|SendToRecycleBin|shell:RecycleBinFolder|\$Recycle\.Bin|Namespace\((10|0xa)\))"
      R"(|trashItem|recycleURLs|\.Trash\b|share/Trash|/Trash/files|gio"?\s+"?trash|gvfs-trash|trash-put|trash:/)"
      R"(|send2trash|\bFinder\b.*\bdelete\b)"
      R"(|(^|[;&|]|\bCOMMAND|\bsudo|\bthen|\bdo)\s*"?([\w./-]*/)?trash"?(\s|$))",
      std::regex::icase
    );
    static const std::regex comment(R"(\s*(#|//|/?\*|::\s|REM\s).*)", std::regex::icase);
    static constexpr std::array kParts{"trash", "recycle", "fileoperation", "namespace(", "finder"};
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file.ends_with(".md") || file.ends_with(".json")) {
        continue;
      }
      std::istringstream in(text);
      int at = 0;
      for (std::string line; std::getline(in, line);) {
        ++at;
        std::string small = line;
        std::ranges::transform(small, small.begin(), [](const unsigned char c) {
          return static_cast<char>(std::tolower(c));
        });
        if (
          std::ranges::none_of(
            kParts,
            [&](const char* const part) {
          return small.contains(part);
        }
          ) ||
          std::regex_match(line, comment) || !std::regex_search(line, calls)
        ) {
          continue;
        }
        breaches.push_back(
          {file,
           at,
           "it uses the system's trash: " + line,
           "the disk stays full, and the user's trash fills with files that nobody wants back "
           "(docs/rules/a-command-deletes-for-good.md)",
           "Delete with scfa_delete_made (cmake/base/files/delete.cmake)"}
        );
      }
    }
    return breaches;
  }

  TEST(
    ScriptRules,
    ACommandDeletesForGood
  )
  {
    ExpectKept([](const Texts&) {
      Texts all = EveryScript();
      ReadWhere(all, "tools", [](const std::string& name) {
        return name.ends_with(".bat") || name.ends_with(".cmd") || name.ends_with(".cpp") ||
          name.ends_with(".h") || name.ends_with(".m") || name.ends_with(".mm");
      });
      return FillsATrash(all);
    });
  }

  TEST(
    ScriptRules,
    ACommandDeletesForGood_FindsEach
  )
  {
    const auto with = [](const std::string& file, const std::string& line) {
      return Texts{{file, EveryScript().at(file) + "\n" + line + "\n"}};
    };
    const std::string script = "cmake/base/files/delete.cmake";
    for (const char* const line :
         {"execute_process(COMMAND trash \"${path}\")",
          "execute_process(COMMAND gio trash \"${path}\")",
          "execute_process(COMMAND \"gio\" \"trash\" \"${path}\")",
          "file(RENAME \"${path}\" \"$ENV{HOME}/.Trash/${name}\")",
          "file(RENAME \"${path}\" \"$ENV{HOME}/.local/share/Trash/files/${name}\")",
          "[Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory($p, 'OnlyErrorDialogs', 'SendToRecycleBin')",
          "(New-Object -ComObject Shell.Application).Namespace(10).MoveHere($p)",
          "osascript -e 'tell application \"Finder\" to delete POSIX file \"/x\"'",
          "trash-put \"$folder\"",
          "execute_process(COMMAND /usr/bin/trash \"${path}\")",
          "gvfs-trash \"$folder\"",
          "gio move \"$folder\" trash:///",
          "mv \"$folder\" \"$XDG_DATA_HOME/Trash/files/$name\"",
          "osascript -l JavaScript -e 'Application(\"Finder\").delete(Path(\"/x\"))'",
          "rm -f a; trash b",
          "from send2trash import send2trash"}) {
      ExpectFound(FillsATrash, with(script, line), script, "the system's trash");
    }
    ExpectFound(FillsATrash, with("tools/docs/build.py", "os.system('gio trash x')"), "tools/docs/build.py", "trash");
    for (const char* const line :
         {"# Never call gio trash",
          "set(trash \"${dir}\")",
          "scfa_delete_made(kept \"${dir}\" \"${path}\")",
          "file(REMOVE_RECURSE \"${path}\")",
          "set(sim_RecyclePose 1)"}) {
      EXPECT_TRUE(FillsATrash(with(script, line)).empty()) << line;
    }
  }
} // namespace
