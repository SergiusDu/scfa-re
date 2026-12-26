// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// What keeps `scfa` the one way to build, test and start the engine: its two files in the root, `scfa` for sh and
// `scfa.cmd` for cmd and PowerShell, are there and only hand on, nothing else does the same beside them, and no text
// names a place where they are not.
//
// GUARDED(behaviour): each rule here, and the lists, which only get shorter.
//   Why: a second way to build has other settings, and two players with two builds leave each other's game. A command
//   that
//     a guide names and nobody finds ends the first day of a contributor.
//   Guard: .github/scripts/pr-guards.js tells a maintainer about each change of this file.
//   To change it: docs/rules/one-command-does-each-task.md says where a new command, script or file goes.
#include "Rules.h"

#include <tuple>

namespace
{
  using namespace rules;

  constexpr const char* kRule = "docs/rules/one-command-does-each-task.md";
  constexpr const char* kSh = "scfa";
  constexpr const char* kCmd = "scfa.cmd";

  // ---- The root ----

  /** All that the root holds, and why it cannot be elsewhere. */
  const std::map<std::string, std::string> kRoot{
    {".clang-format", "clang-format looks for it from the source upwards"},
    {".clang-tidy", "clang-tidy looks for it from the source upwards"},
    {".clangd", "clangd reads it in the root of a project"},
    {".git-blame-ignore-revs", "GitHub reads it there"},
    {".gitattributes", "git"},
    {".gitignore", "git"},
    {".gitmodules", "git"},
    {".shellcheckrc", "shellcheck looks for it from the script upwards"},
    {"CMakeLists.txt", "CMake"},
    {"CMakePresets.json", "CMake and editors read it beside CMakeLists.txt"},
    {"CONTRIBUTING.md", "GitHub shows it to whoever opens a pull request"},
    {"LEGAL.md", "whoever takes the code sees it"},
    {"LICENSE", "GitHub reads it there"},
    {"README.md", "GitHub shows it"},
    {"README.ru.md", "README.md in Russian, which links to it beside itself"},
    {"build.ps1", "builds x86, the editor and FAF's folder, which no command does yet"},
    {"ruff.toml", "ruff looks for it from the script upwards"},
    {"run_tracy.bat", "gets the Tracy profiler, which is no part of the project"},
    {kSh, "the command, for sh, bash, zsh, fish and Git Bash"},
    {kCmd, "the command, for cmd and PowerShell"},
  };

  /** The names of all that git tracks, without a text: a file in the root may be of any kind. */
  const Texts& Tracked()
  {
    static const Texts names = [] {
      Texts all;
      std::istringstream lines(
        Output("git -c safe.directory=* -c core.quotePath=off -C \"" + kSource.generic_string() + "\" ls-files")
      );
      for (std::string line; std::getline(lines, line);) {
        all[line] = "";
      }
      return all;
    }();
    return names;
  }

  Breaches FilesThatLitterTheRoot(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.contains('/') && !kRoot.contains(file)) {
        breaches.push_back(
          {file,
           1,
           "a file in the root that nobody listed",
           "the root is the first thing that people see, and what one can start there is taken for the way to start",
           "Put it where its kind is. A command goes into cmake/launch/commands: " + std::string(kRule)}
        );
      }
    }
    for (const auto& [file, why] : kRoot) {
      if (!texts.contains(file)) {
        breaches.push_back({file, 1, "it is gone from the root: " + why, "nobody finds it elsewhere", "Take it back"});
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    TheRootHoldsOnlyWhatIsListed
  )
  {
    if (Tracked().empty()) {
      GTEST_SKIP() << "git does not know this checkout";
    }
    const Breaches breaches = FilesThatLitterTheRoot(Tracked());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    EntryRules,
    TheRootHoldsOnlyWhatIsListed_FindsEach
  )
  {
    if (Tracked().empty()) {
      GTEST_SKIP() << "git does not know this checkout";
    }
    for (const char* const file : {"build.sh", "run.py", "notes.md", "play.cmd"}) {
      Texts texts = Tracked();
      texts[file] = "";
      ExpectFound(FilesThatLitterTheRoot, texts, file, "nobody listed");
    }
    for (const char* const file : {kSh, kCmd}) {
      Texts texts = Tracked();
      texts.erase(file);
      ExpectFound(FilesThatLitterTheRoot, texts, file, "it is gone");
    }
  }

  // ---- The two files ----

  /** Lines of the two files that do more than to find CMake and to hand on what was typed. */
  Breaches LogicInTheStarters(
    const Texts& texts
  )
  {
    static const std::regex comment(R"(\s*(#|rem\b|::).*)", std::regex::icase);
    static const std::regex command(R"(cmake/launch/commands/([a-z]+)(/.*)?\.cmake)");
    std::set<std::string> commands;
    for (const auto& [file, text] : texts) {
      std::smatch match;
      if (std::regex_match(file, match, command)) {
        commands.insert(match[1]);
      }
    }
    Breaches breaches;
    for (const char* const file : {kSh, kCmd}) {
      const auto found = texts.find(file);
      if (found == texts.end()) {
        breaches.push_back({file, 1, "it is gone", "`scfa` is the one way to start everything", "Take it back"});
        continue;
      }
      bool starts = false;
      std::istringstream lines(found->second);
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        if (std::regex_match(line, comment)) {
          continue;
        }
        starts = starts || line.contains("cmake/launch/scfa.cmake") || line.contains(R"(cmake\launch\scfa.cmake)");
        static const std::regex word("[A-Za-z][A-Za-z-]*");
        static const std::regex text_of_it(
          R"(echo.*|.*(install=|echo ).*|.*(\\build-tools\\|/build-tools/).*)", std::regex::icase
        );
        if (std::regex_match(line, text_of_it)) {
          continue; // words for people, and the folder of the tools
        }
        for (std::sregex_iterator it(line.begin(), line.end(), word), end; it != end; ++it) {
          const std::string name = it->str();
          // cmd reads a script while it runs, so the one of Windows has to know that `update` may replace it.
          if (!commands.contains(name) || (name == "update" && file == std::string(kCmd)) || name == "path") {
            continue;
          }
          breaches.push_back(
            {file,
             number,
             "it knows the command `" + name + "`",
             "what a command does would then differ between Windows and the others, and no test of the commands sees "
             "it",
             "Write it in cmake/launch/commands/" + name + ".cmake, which all systems read"}
          );
        }
      }
      if (!starts) {
        breaches.push_back(
          {file, 1, "it does not start cmake/launch/scfa.cmake", "the commands are there", "Hand on to that file"}
        );
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    TheTwoFilesOnlyHandOn
  )
  {
    ExpectKept(LogicInTheStarters);
  }

  TEST(
    EntryRules,
    TheTwoFilesOnlyHandOn_FindsEach
  )
  {
    for (const char* const file : {kSh, kCmd}) {
      Texts texts = Checkout();
      texts.at(file) += "\nif \"$1\" = play\n";
      ExpectFound(LogicInTheStarters, texts, file, "it knows the command `play`");
      texts = Checkout();
      texts.erase(file);
      ExpectFound(LogicInTheStarters, texts, file, "it is gone");
    }
    Texts texts = Checkout();
    texts.at(kSh) = "#!/bin/sh\n# cmake/launch/scfa.cmake\nexec cmake -P tools/run.cmake -- \"$@\"\n";
    ExpectFound(LogicInTheStarters, texts, kSh, "does not start");
  }

  // ---- No second way ----

  /**
   * What builds or tests with CMake by itself, older than the rule or for a reason that stands beside it. The list only
   * gets shorter.
   */
  const std::map<std::string, std::string> kBuildThemselves{
    {"tools/coverage/report.sh", "`scfa coverage` starts it"},
    {"tools/test-lua-arena.sh", "a program of a few files, without the engine"},
  };

  const Texts& Everything()
  {
    static const Texts texts = [] {
      const std::regex kind(
        R"(.*\.(bat|cmd|cmake|command|cpp|gradle|h|js|json|kts|md|ps1|py|sh|toml|txt|ya?ml)|.*(Dockerfile[^/]*|/scfa-launch)|scfa|\.gitattributes)"
      );
      Texts all;
      for (const auto& [file, none] : Tracked()) {
        if (!file.starts_with("data/") && !file.starts_with("dependencies/") && !file.starts_with("src/")) {
          Read(all, file, kind);
        }
      }
      return all;
    }();
    return texts;
  }

  Breaches SecondWays(
    const Texts& texts
  )
  {
    static const std::regex script(R"(.*\.(bat|cmd|command|js|ps1|py|sh|ya?ml))");
    static const std::regex builds(R"((^|[^-\w])(cmake +--build|ctest +-|ninja +-C|msbuild\b))");
    // A workflow says when, where and with which rights, never how: docs/development/WORKFLOWS.md.
    static const std::regex in_workflow(
      R"re((^|[\s"'(&|;`$])(cmake|ctest|ninja|clang(\+\+|-cl)?|cargo|go|msbuild|(\./)?gradlew)(\.exe)?"? +[-"$\w])re"
    );
    static const std::regex words(R"(\s*(- )?(name|description):.*|.*\b(install|grep) .*)");
    static const std::regex comment(R"(\s*(#|//|rem\b|::).*)", std::regex::icase);
    Breaches breaches;
    std::set<std::string> still;
    for (const auto& [file, text] : texts) {
      if (!std::regex_match(file, script) || file.starts_with("tests/")) {
        continue;
      }
      std::istringstream lines(text);
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        if (
          file.starts_with(".github/workflows/") && !std::regex_match(line, comment) &&
          !std::regex_match(line, words) && std::regex_search(line, in_workflow)
        ) {
          breaches.push_back(
            {file,
             number,
             "a workflow builds or tests by itself",
             "nobody can repeat it here, and its options, targets and order are a second copy",
             "Put the command into cmake/launch/checks/<workflow>.cmake and run `./scfa check <workflow> --job <job>`"}
          );
          break;
        }
        if (
          !line.contains("cmake") && !line.contains("ctest") && !line.contains("ninja") && !line.contains("msbuild")
        ) {
          continue;
        }
        if (std::regex_match(line, comment) || !std::regex_search(line, builds)) {
          continue;
        }
        still.insert(file);
        if (!kBuildThemselves.contains(file)) {
          breaches.push_back(
            {file,
             number,
             "it builds or tests by itself",
             "it is a second way beside `scfa`, whose settings nobody keeps the same",
             "Call `./scfa build release` or `./scfa test dev`, or make it a command: " + std::string(kRule)}
          );
          break;
        }
      }
    }
    for (const auto& [file, why] : kBuildThemselves) {
      if (!still.contains(file)) {
        breaches.push_back(
          {file, 1, "it builds no more", "the list only gets shorter", "Take it out of kBuildThemselves"}
        );
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    NothingBuildsBesideTheCommand
  )
  {
    EXPECT_LE(kBuildThemselves.size(), 2U) << "the list only gets shorter: " << kRule;
    ExpectKept([](const Texts&) {
      return SecondWays(Everything());
    });
  }

  TEST(
    EntryRules,
    NothingBuildsBesideTheCommand_FindsEach
  )
  {
    for (const auto& [file, text] : std::map<std::string, std::string>{
           {"scripts/build-all.sh", "cmake --build --preset linux-x64-play\n"},
           {"tools/run/quick.ps1", "ctest --test-dir build/x\n"},
           {"scripts/go.py", "os.system('ninja -C build')\n"},
           {".github/workflows/more.yml", "      - run: cmake --build --preset linux-x64-play\n"},
           {".github/workflows/a.yml", "      - run: cmake --preset linux-x64-play\n"},
           {".github/workflows/b.yml", "        run: |\n          cmake \"-DX=$Y\" -P cmake/x.cmake\n"},
           {".github/workflows/c.yml", "          x=$(ninja -t deps)\n"},
           {".github/workflows/d.yml", "        run: clang++ -O2 a.cpp\n"},
           {".github/workflows/e.yml", "        run: cargo test --locked\n"},
           {".github/workflows/f.yml", "        run: ./gradlew assembleRelease\n"},
           {".github/workflows/g.yml", "        run: cd tools && go test ./...\n"},
         }) {
      Texts texts = Everything();
      texts[file] = text;
      ExpectFound(SecondWays, texts, file, "by itself");
    }
    Texts texts = Everything();
    texts.erase("tools/test-lua-arena.sh");
    ExpectFound(SecondWays, texts, "tools/test-lua-arena.sh", "it builds no more");
  }

  // ---- Places ----

  /**
   * Whether <text> holds one of <parts>. An expression takes minutes for all texts on Windows, so a rule asks this
   * first, with parts of which each match of its expression has one.
   */
  bool HasOneOf(
    const std::string& text,
    const std::initializer_list<std::string_view> parts
  )
  {
    return std::ranges::any_of(parts, [&](const std::string_view part) {
      return text.contains(part);
    });
  }

  /** Texts that name the command where it is not, or a file to double-click that is not there. */
  Breaches PlacesThatAreNotThere(
    const Texts& texts
  )
  {
    // The command was launch/scfa-re and then scfa-re, which is the project's name and still stands for the project.
    static const std::regex old(
      R"((cmake(/|\\{1,2}))?\blaunch(/|\\{1,2})scfa(-re)?(\.cmake)?(?![\w-])|)"
      R"(\bscfa-re\.cm(d|ake)\b|)"
      R"(([`"'./\\]|\bsh )scfa-re +(build|check|clean|coverage|debug|format|health|help|path|perf|play|profile|release|test|update)\b)"
    );
    // The one name with a word of a command behind it that is none: the format of a player's profile file, which the
    // game writes and reads (data/scfa/modules/lua/ui/launcher/profilefile.lua). Another one would refuse old files.
    static const std::string format = "format = 'scfa-re profile'";
    static const std::regex starter(
      R"((^|[^/\w-])launch(/|\\{1,2})(linux|macos|windows)(/|\\{1,2})([\w-]+\.(cmd|command|sh)))"
    );
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (
        file.starts_with("tests/launch/") || file == ".github/scripts/pr-guards.js" ||
        file == "cmake/base/command-name.cmake"
      ) {
        continue; // they plant such mistakes, and the last one knows the earlier names
      }
      if (!HasOneOf(text, {"launch/", "launch\\", "scfa-re ", "scfa-re.cm"})) {
        continue;
      }
      for (std::sregex_iterator it(text.begin(), text.end(), old), end; it != end; ++it) {
        if ((*it)[1].matched && !(*it)[4].matched && (*it)[5].matched) {
          continue; // cmake/launch/scfa.cmake, which the two files start
        }
        const auto at = static_cast<std::size_t>(it->position()); // of the quote before the name
        const std::size_t before = format.find('\'');
        if (at >= before && text.compare(at - before, format.size(), format) == 0) {
          continue;
        }
        breaches.push_back(
          {file,
           LineAt(text, at),
           "it names " + it->str() + ", an earlier name or place of the command",
           "whoever follows it gets an error, and a workflow that runs only at a release breaks there",
           "Write `scfa`, and in a script or a workflow ./scfa: " + std::string(kRule)}
        );
      }
      for (std::sregex_iterator it(text.begin(), text.end(), starter), end; it != end; ++it) {
        const std::string path = "launch/" + (*it)[3].str() + "/" + (*it)[5].str();
        if (!texts.contains(path)) {
          breaches.push_back(
            {file,
             LineAt(text, static_cast<std::size_t>(it->position())),
             "it names " + path + ", which is not there",
             "whoever follows it finds nothing to start",
             "Write the file's right name"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    NoTextNamesAPlaceThatIsNotThere
  )
  {
    ExpectKept([](const Texts&) {
      return PlacesThatAreNotThere(Everything());
    });
  }

  TEST(
    EntryRules,
    NoTextNamesAPlaceThatIsNotThere_FindsEach
  )
  {
    for (const auto& [file, text] : std::map<std::string, std::string>{
           {".github/workflows/nightly-release.yml", "          sh launch/scfa-re release --list\n"},
           {"docs/development/BUILDING.md", "`launch\\scfa-re play`\n"},
           {"cmake/cache/cache.cmake", "# launch\\\\scfa.cmd clean\n"},
           {"docs/playing/MACOS.md", "`scfa-re play` starts it\n"},
           {"tools/perf/perf.sh", "./scfa-re build play\n"},
           {"tools/linux/toolchain.sh", "scfa-re.cmd\n"},
           {"README.md", "[play](launch/windows/start.cmd)\n"},
         }) {
      Texts texts{{file, text}};
      ExpectFound(PlacesThatAreNotThere, texts, file, "it names ");
    }
    EXPECT_TRUE(PlacesThatAreNotThere({{"a.md", "cmake/launch/scfa.cmake"},
                                       {"b.md", "a scfa-re release, `scfa-re` and scfa-re-setup"}})
                  .empty());
    // The format of a profile file is no command, and hides none beside it or in another place.
    const std::string file = "tests/lua/LuaLauncherProfileFileTests.cpp";
    const std::string format = "Read({format = 'scfa-re profile', version = 1})";
    EXPECT_TRUE(PlacesThatAreNotThere({{file, format}}).empty());
    EXPECT_EQ(PlacesThatAreNotThere({{file, format + " -- `scfa-re profile`\n" + format}}).size(), 1U);
    EXPECT_EQ(PlacesThatAreNotThere({{file, "run('scfa-re profile')"}}).size(), 1U);
  }

  // ---- Files that a script starts ----

  /** The path without its `.` and `<folder>/..`. */
  std::string Normal(
    const std::string& path
  )
  {
    return std::filesystem::path(path).lexically_normal().generic_string();
  }

  /** Where the name begins that goes on to `end`: a path, with variables as sh, PowerShell, cmd and GitHub write them.
   */
  std::size_t NameBefore(
    const std::string& line,
    const std::size_t end
  )
  {
    std::size_t at = end;
    while (at > 0) {
      const char last = line[at - 1];
      if (last == '}') {
        const std::size_t open = line.rfind("${", at);
        if (open == std::string::npos) {
          break;
        }
        at = open;
      } else if (std::isalnum(static_cast<unsigned char>(last)) != 0 || std::strchr("_./\\~*-$%", last) != nullptr) {
        --at;
      } else if (last == ':' && at > 4 && line.compare(at - 5, 5, "$env:") == 0) {
        at -= 5;
      } else {
        break;
      }
    }
    return at;
  }

  /**
   * Scripts and workflows that name a script which is not there. A name is often put together, `$here/compile.sh` or
   * `${tools%/settings/tools.cmake}/launch/job-tools.cmake`, or stands alone and is looked for beside the file: a
   * search for the path of a file that moves finds neither.
   */
  Breaches FilesThatAScriptMisses(
    const Texts& texts
  )
  {
    static const std::regex script(
      R"((.*\.(sh|command|cmd|ps1|yml)|scfa|(.*/)?Dockerfile[^/]*|\.githooks/.*))", std::regex::nosubs
    );
    static const std::regex comment(R"((^|\s)(#|::|[Rr][Ee][Mm]\s).*)", std::regex::nosubs);
    static const std::regex ending(R"(\.(cmake|sh|ps1)(?![\w.-]))", std::regex::nosubs);
    static const std::regex ofTheScript(
      R"(^(\$\{(0|file)%/\*\}|\$here|\$PSScriptRoot|\$GITHUB_ACTION_PATH|\$env:GITHUB_ACTION_PATH|%~dp0)/?)"
    );
    static const std::regex variable(R"(\$\{\{[^}]*\}\}|\$\{[^}\s]*\}|\$\w+(:\w+)?|%~dp0)");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!std::regex_match(file, script) || file.starts_with("dependencies/")) {
        continue;
      }
      const std::size_t slash = file.rfind('/');
      const std::string folder = slash == std::string::npos ? "" : file.substr(0, slash + 1);
      int number = 0;
      bool help = false; // <# ... #> of PowerShell
      std::istringstream lines(text);
      for (std::string line; std::getline(lines, line);) {
        ++number;
        help = (help || line.starts_with("<#")) && !line.contains("#>");
        line = help ? "" : std::regex_replace(line, comment, "");
        for (std::sregex_iterator it(line.begin(), line.end(), ending), end; it != end; ++it) {
          const auto dot = static_cast<std::size_t>(it->position());
          const std::string said = line.substr(NameBefore(line, dot), dot - NameBefore(line, dot)) + it->str();
          std::string name = said;
          const std::size_t behind = dot + it->str().size();
          if (name.starts_with("//") || (behind < line.size() && line[behind] == '}')) {
            continue; // an address of the web, and what `${variable%...}` takes off
          }
          std::ranges::replace(name, '\\', '/');
          if (
            std::regex_replace(name, variable, "").contains('*') || name.starts_with("tmp/") ||
            name.starts_with("build/")
          ) {
            continue; // a pattern, and what a run makes
          }
          std::smatch start;
          bool there = false;
          if (std::regex_search(name, start, ofTheScript)) {
            there = texts.contains(Normal(folder + start.suffix().str()));
          } else if (std::regex_search(name, start, variable) || name.starts_with('/')) {
            // Nobody knows the folder: some file of ours has to end so, or be the end of an absolute path.
            for (std::smatch more; std::regex_search(name, more, variable);) {
              name = more.suffix();
            }
            name.erase(0, name.find_first_not_of('/')); // `//launch` is a computer to a path of Windows
            name = "/" + Normal(name);
            there = std::ranges::any_of(
                      texts,
                      [&](const auto& entry) {
              return ("/" + entry.first).ends_with(name) || name.ends_with("/" + entry.first);
            }
                    ) ||
              texts.contains(Normal(folder + said)); // "$(dirname "$0")/../a.sh"
          } else {
            there = texts.contains(Normal(name)) || texts.contains(Normal(folder + name));
          }
          if (!there) {
            breaches.push_back(
              {file,
               number,
               "it names " + said + ", which is not there",
               "a script that is moved leaves this name behind, and what the line starts is left out or fails at its "
               "user",
               "Write the file's right name"}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    AScriptNamesFilesThatAreThere
  )
  {
    ExpectKept([](const Texts&) {
      return FilesThatAScriptMisses(Everything());
    });
  }

  TEST(
    EntryRules,
    AScriptNamesFilesThatAreThere_FindsEachThatIsNot
  )
  {
    const Texts there{
      {"cmake/launch/job-tools.cmake", ""},
      {"cmake/options/compile/preprocess.sh", ""},
      {"tools/linux/toolchain.sh", ""},
      {"launch/double-click.sh", ""}
    };
    const auto with = [&](const std::string& file, const std::string& line) {
      Texts texts = there;
      texts[file] = "first\n" + line + "\n";
      return texts;
    };
    // Both faults of the move into layers, as they were: a name behind a variable, and one that stands alone.
    for (const auto& [file, right, wrong] : std::vector<std::tuple<std::string, std::string, std::string>>{
           {"tools/linux/a.sh",
            "\"${tools%/tools.cmake}/launch/job-tools.cmake\"",
            "\"${tools%/tools.cmake}/ScfaJobTools.cmake\""},
           {"cmake/options/compile/compile.sh", "prefix=preprocess.sh x", "prefix=preprocess-it.sh x"},
           {"cmake/options/compile/b.sh", "$here/preprocess.sh", "$here/../preprocess.sh"},
           {"tools/a.sh", "sh linux/toolchain.sh", "sh toolchain.sh"},
           {"launch/linux/play.sh", "${file%/*}/../double-click.sh", "${file%/*}/double-click.sh"},
           {"scfa.cmd", "-P \"%~dp0cmake\\launch\\job-tools.cmake\"", "-P \"%~dp0cmake\\job-tools.cmake\""},
           {"tools/linux/Dockerfile", "RUN /tmp/scfa/tools/linux/toolchain.sh", "RUN /tmp/scfa/tools/toolchain.sh"},
           {".github/workflows/a.yml", "- run: bash tools/linux/toolchain.sh", "- run: bash tools/toolchain.sh"},
         }) {
      SCOPED_TRACE(file);
      EXPECT_TRUE(FilesThatAScriptMisses(with(file, right)).empty()) << right;
      ExpectFound(FilesThatAScriptMisses, with(file, wrong), file, "which is not there");
    }
    EXPECT_TRUE(
      FilesThatAScriptMisses(with("tools/a.sh", "# once toolchain-old.sh\ncat tmp/made.cmake **/*.cmake")).empty()
    );
    EXPECT_TRUE(FilesThatAScriptMisses(with("tools/a.ps1", "<#\n  .\\old.ps1\n#>")).empty());
    EXPECT_EQ(FilesThatAScriptMisses(with("tools/a.ps1", "<#\n#>\n.\\old.ps1")).size(), 1U);
  }

  // ---- Calls ----

  /** Scripts, workflows and guides that call the command by its path with a word that it does not know. */
  Breaches CallsOfNoCommand(
    const Texts& texts
  )
  {
    // `./scfa`, `"$repo/scfa"` or `..\scfa.cmd`, its own options, and up to three words of the call.
    static const std::regex call(
      R"re((?:\.[/\\]|\$\w+[/\\]|\}[/\\])scfa(?:\.cmd)?["']?(?: +--[a-z-]+)* +([a-z][a-z-]*)\b(?: +([^\s"'`|;&)]+))?(?: +([^\s"'`|;&)]+))?)re"
    );
    const std::string commands = "cmake/launch/commands/";
    // The words of the table that the commands read.
    const auto listed = [&](const std::string& row) {
      const std::string& table = texts.at("cmake/settings/parts.cmake");
      const std::regex entry("\n" + row + "\\(([a-z]+) ");
      std::set<std::string> words;
      for (std::sregex_iterator it(table.begin(), table.end(), entry), end; it != end; ++it) {
        words.insert((*it)[1]);
      }
      return words;
    };
    const std::set<std::string> hows = listed("scfa_how");
    const std::set<std::string> parts = listed("scfa_part");
    const std::set<std::string> one_way = listed("scfa_only");
    static const std::set<std::string> verbs{"build", "test", "play", "debug", "perf", "package"};
    // A variable, a place to fill in or `...` stands for a word that this rule cannot know.
    const auto open = [](const std::string& word) {
      return !word.empty() && std::string_view("$%<{[.\\").contains(word.front());
    };
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file.starts_with("tests/launch/")) {
        continue; // they plant such mistakes
      }
      if (!HasOneOf(text, {"/scfa", "\\scfa"}) || !HasOneOf(text, {"scfa ", "scfa.cmd", "scfa\"", "scfa'"})) {
        continue;
      }
      for (std::sregex_iterator it(text.begin(), text.end(), call), end; it != end; ++it) {
        const std::string command = (*it)[1];
        const std::string second = (*it)[2];
        const std::string third = (*it)[3];
        std::string wrong;
        if (command == "help") { // cmake/launch/help.cmake, which has no file among the commands
          continue;
        }
        if (!texts.contains(commands + command + ".cmake")) {
          wrong = "there is no command " + command;
        } else if (verbs.contains(command)) {
          const bool one = one_way.contains(command);
          const std::string& part = one ? second : third;
          if (!one && !hows.contains(second) && !open(second)) {
            wrong = command + " needs to know how";
          } else if (
            !part.empty() && !open(part) && !std::string_view("-/#").contains(part.front()) && !parts.contains(part) &&
            part != "all" && part != "changed"
          ) {
            wrong = "there is no part " + part;
          }
        }
        if (!wrong.empty()) {
          breaches.push_back(
            {file,
             LineAt(text, static_cast<std::size_t>(it->position())),
             "it calls " + it->str() + ": " + wrong,
             "it ends with an error, and what runs only at a release breaks there",
             "Write a call that `scfa help` lists"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    EachCallNamesACommand
  )
  {
    ExpectKept([](const Texts&) {
      return CallsOfNoCommand(Everything());
    });
  }

  TEST(
    EntryRules,
    EachCallNamesACommand_FindsEachThatDoesNot
  )
  {
    Texts there; // what says which commands and words there are
    for (const auto& [file, text] : Everything()) {
      if (file.starts_with("cmake/launch/commands/") || file == "cmake/settings/parts.cmake") {
        there[file] = text;
      }
    }
    for (const char* const wrong :
         {"if ! sh \"$repo/scfa\" release macos-arm64 ${settings[@]}; then\n",
          "sh ./scfa release --list\n",
          "./scfa.cmd release $env:PACKAGE\n",
          "./scfa --quiet play\n",
          "./scfa test -R lua\n",
          "./scfa build $(true)\n./scfa build -DX=1\n",
          "./scfa test replays release\n",
          "./scfa test dev moon\n",
          "./scfa perf release\n",
          "./scfa package macos-arm64\n"}) {
      Texts texts = there;
      texts["tools/x.sh"] = wrong;
      ExpectFound(CallsOfNoCommand, texts, "tools/x.sh", "it calls ");
    }
    Texts texts = there;
    texts["tools/x.sh"] =
      "sh \"$repo/scfa\" package game --target macos-arm64\n./scfa --quiet test dev -R lua\n./scfa test memory\n"
      "./scfa test dev -N\n./scfa test debug replays 28013263\n./scfa play $KIND\n./scfa <command>\n";
    EXPECT_TRUE(CallsOfNoCommand(texts).empty());
  }

  // ---- The workflows ----

  /** Workflows that miss a change of the command, and what the one that types it has lost. */
  Breaches WorkflowsThatMissTheCommand(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with(".github/workflows/")) {
        continue;
      }
      const std::size_t at = text.find("\"launch/");
      if (at == std::string::npos) {
        continue;
      }
      for (const char* const name : {kSh, kCmd}) {
        if (!text.contains("\"" + std::string(name) + "\"")) {
          breaches.push_back(
            {file,
             LineAt(text, at),
             "it starts for launch/ and not for " + std::string(name),
             "a change of the command itself would go in without it",
             "Add - \"" + std::string(name) + "\" to its paths"}
          );
        }
      }
    }
    const std::string kTyped = ".github/workflows/command.yml";
    const auto typed = texts.find(kTyped);
    const std::string text = typed == texts.end() ? "" : typed->second;
    for (const char* const part :
         {"\n  pull_request:\n", "ubuntu-", "macos-", "windows-", "scfa check command --job typed"}) {
      if (!text.contains(part)) {
        breaches.push_back(
          {kTyped,
           1,
           "it lost " + std::string(part[0] == '\n' ? "its start for each pull request" : part),
           "only it types `scfa` in the shells of macOS, Linux and Windows",
           "Take it back: " + std::string(kRule)}
        );
      }
    }
    if (const std::size_t at = text.find("\n    paths"); at != std::string::npos) {
      breaches.push_back(
        {kTyped,
         LineAt(text, at + 1),
         "it starts for some files only",
         "a change of a file that nobody thought of breaks the command, and the pull request stays green",
         "Leave the list out"}
      );
    }
    return breaches;
  }

  TEST(
    EntryRules,
    EachChangeOfTheCommandIsTyped
  )
  {
    ExpectKept(WorkflowsThatMissTheCommand);
  }

  TEST(
    EntryRules,
    EachChangeOfTheCommandIsTyped_FindsEach
  )
  {
    const std::string windows = ".github/workflows/windows-commands.yml";
    const std::string typed = ".github/workflows/command.yml";
    ExpectFound(
      WorkflowsThatMissTheCommand,
      Planted(Checkout(), windows, "      - \"scfa.cmd\"\n", ""),
      windows,
      "not for scfa.cmd"
    );
    ExpectFound(WorkflowsThatMissTheCommand, Planted(Checkout(), typed, "macos-26, ", ""), typed, "it lost macos-");
    ExpectFound(
      WorkflowsThatMissTheCommand,
      Planted(Checkout(), typed, "  pull_request:\n", "  pull_request:\n    paths: [src/**]\n"),
      typed,
      "for some files only"
    );
    Texts texts = Checkout();
    texts.erase(typed);
    ExpectFound(WorkflowsThatMissTheCommand, texts, typed, "it lost its start");
  }
} // namespace
