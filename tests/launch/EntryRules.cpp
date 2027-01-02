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
#include "TextWords.h"
#include "tools/project-rules/families/inputs/workflows/workflow-input.h"

#include <tuple>

namespace
{
  using namespace rules;

  constexpr const char* kRule = "docs/rules/one-command-does-each-task.md";
  constexpr const char* kSh = "scfa";
  constexpr const char* kCmd = "scfa.cmd";

  // ---- The root ----

  /**
   * All that the root holds, and why it cannot be elsewhere.
   */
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

  /**
   * Read each indexed or local file name once, including names with more than one index stage in a merge.
   */
  Texts GitFiles(
    std::string_view options
  )
  {
    Texts names;
    std::istringstream lines(Output(
      "git -c safe.directory=* -c core.quotePath=off -C \"" + kSource.generic_string() + "\" ls-files " +
      std::string(options)
    ));
    for (std::string line; std::getline(lines, line);) {
      names.try_emplace(std::move(line));
    }
    return names;
  }

  const Texts& Tracked()
  {
    static const Texts names = GitFiles("--cached");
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

  /**
   * Lines of the two files that do more than to find CMake and to hand on what was typed.
   */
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

  constexpr auto kBuildThemselves = "kBuildThemselves";

  const Texts& Everything()
  {
    static const Texts texts = [] {
      Texts all;
      for (const auto& [file, none] : GitFiles("--cached --others --exclude-standard")) {
        // The index also lists files deleted in the working tree.
        if (
          !file.starts_with("data/") && !file.starts_with("dependencies/") && !file.starts_with("src/") &&
          // Workflow rule headers carry the planted checkout texts that the rules themselves judge.
          !(file.starts_with("tools/project-rules/families/workflows/") && file.ends_with(".h")) &&
          std::filesystem::is_regular_file(kSource / file)
        ) {
          ReadWhere(all, file, [](const std::string& name) {
            if (name == ".gitattributes") {
              return true;
            }
            if (
              EndsWithOneOf(
                name,
                {".bat",
                 ".cmd",
                 ".cmake",
                 ".command",
                 ".cpp",
                 ".gradle",
                 ".h",
                 ".js",
                 ".json",
                 ".kts",
                 ".md",
                 ".ps1",
                 ".py",
                 ".sh",
                 ".tmpl",
                 ".toml",
                 ".txt",
                 ".yml",
                 ".yaml"}
              )
            ) {
              return true;
            }
            std::string_view base(name);
            if (const std::size_t slash = base.rfind('/'); slash != std::string_view::npos) {
              base = base.substr(slash + 1);
            }
            return (!base.empty() && base.find_first_of("./") == std::string_view::npos) ||
              base.starts_with("Dockerfile");
          });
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
    const auto& allowances = LaunchAllowances(kBuildThemselves);
    static const std::regex builds(R"((^|[^-\w])(cmake +--build|ctest +-|ninja +-C|msbuild\b))");
    static const std::regex comment(R"(\s*(#|//|rem\b|::).*)", std::regex::icase);
    Breaches breaches;
    std::set<std::string> still;
    for (const auto& [file, text] : texts) {
      const bool script =
        EndsWithOneOf(file, {".bat", ".cmd", ".command", ".js", ".ps1", ".py", ".sh", ".yml", ".yaml"});
      if (ClassifyWorkflow(file) || !script || file.starts_with("tests/")) {
        continue;
      }
      std::istringstream lines(text);
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        if (
          !line.contains("cmake") && !line.contains("ctest") && !line.contains("ninja") && !line.contains("msbuild")
        ) {
          continue;
        }
        if (std::regex_match(line, comment) || !std::regex_search(line, builds)) {
          continue;
        }
        still.insert(file);
        if (std::ranges::find(allowances, file, &LaunchAllowance::file) == allowances.end()) {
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
    for (const auto& allowance : allowances) {
      if (!still.contains(allowance.file)) {
        breaches.push_back(
          {allowance.file, 1, "it builds no more", "the list only gets shorter", "Take it out of kBuildThemselves"}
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
    EXPECT_LE(LaunchAllowances(kBuildThemselves).size(), 2U) << "the list only gets shorter: " << kRule;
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
         }) {
      Texts texts = Everything();
      texts[file] = text;
      ExpectFound(SecondWays, texts, file, "by itself");
    }
    Texts texts = Everything();
    texts.erase("tools/test-lua-arena.sh");
    ExpectFound(SecondWays, texts, "tools/test-lua-arena.sh", "it builds no more");
  }

  // ---- The scripts that are left ----

  constexpr const char* kScripts = "docs/development/SCRIPTS.md";

  /**
   * Its ending says it, or a first line that names the program to start it with.
   */
  bool IsAScript(
    const std::string& file,
    const std::string& text
  )
  {
    static const std::set<std::string> endings{".bat", ".cmd", ".command", ".ps1", ".py", ".sh"};
    const std::string ending = std::filesystem::path(file).extension().string();
    // .cmake is the command itself, and .js is not listed.
    return endings.contains(ending) || (text.starts_with("#!") && ending != ".cmake" && ending != ".js");
  }

  /**
   * Scripts that no row of the page names, and paths of the page without a script.
   */
  Breaches ScriptsWithoutARow(
    const Texts& texts
  )
  {
    Breaches breaches;
    std::set<std::string> named;
    const auto page = texts.find(kScripts);
    for (const auto& [number, line] : Lines(page == texts.end() ? "" : page->second)) {
      if (!line.starts_with("| [`") || !line.ends_with(" |")) {
        continue; // no row of scripts
      }
      const std::string files = line.substr(2, line.find(" |") - 2); // the first cell
      std::string folder;
      for (std::size_t open = files.find('`'); open != std::string::npos;) {
        const std::size_t close = files.find('`', open + 1);
        if (close == std::string::npos) {
          break;
        }
        // A link, or the name of a file in the folder before it.
        const bool isLink = open > 0 && files[open - 1] == '[';
        const std::string place = (isLink ? "" : folder) + files.substr(open + 1, close - open - 1);
        const std::size_t next = files.find('`', close + 1);
        const bool nameFollows = next != std::string::npos && files[next - 1] != '[';
        open = next;
        bool any = false;
        if (isLink && place.ends_with('/')) {
          folder = place;
          any = place != "launch/" && nameFollows;
        }
        for (const auto& [file, text] : texts) {
          if ((file == place || (place == "launch/" && file.starts_with(place))) && IsAScript(file, text)) {
            named.insert(file);
            any = true;
          }
        }
        if (!any) {
          breaches.push_back(
            {kScripts,
             number,
             "no script is at " + place,
             "the page tells what is left, and whoever looks for this one finds nothing",
             "Take the path out of its row"}
          );
        }
      }
    }
    for (const auto& [file, text] : texts) {
      if (IsAScript(file, text) && !named.contains(file)) {
        breaches.push_back(
          {file,
           1,
           "a script without a row in " + std::string(kScripts),
           "it needs its language on each computer, and nobody knows later who still uses it",
           "Make it a command or a program in C++. One that cannot be either gets a row with the reason: " +
             std::string(kRule)}
        );
      }
    }
    return breaches;
  }

  TEST(
    EntryRules,
    EachScriptHasItsRow
  )
  {
    ExpectKept([](const Texts&) {
      return ScriptsWithoutARow(Everything());
    });
  }

  TEST(
    EntryRules,
    EachScriptHasItsRow_FindsEach
  )
  {
    // Two lie in a folder that the page names, and the last has no ending.
    for (const char* const file :
         {"scripts/new.py", "tools/new/run.ps1", "tools/netbench/new.py", "tools/netbench/run.sh", "tools/new/start"}) {
      Texts texts = Everything();
      texts[file] = "#!/bin/sh\n";
      ExpectFound(ScriptsWithoutARow, texts, file, "without a row");
    }
    for (const char* const file : {"tools/test-lua-arena.sh", "tools/netbench/report.py"}) {
      Texts texts = Everything();
      texts.erase(file);
      ExpectFound(ScriptsWithoutARow, texts, kScripts, std::string("no script is at ") + file);
    }
    ExpectFound(
      ScriptsWithoutARow,
      Planted(Everything(), kScripts, "`capture.ps1` `analyze.ps1` `diffimage.ps1`", ""),
      kScripts,
      "no script is at tools/scenarios/ring-gpu/"
    );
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

  /**
   * Texts that name the command where it is not, or a file to double-click that is not there.
   */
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
        ClassifyWorkflow(file) || file.starts_with("tests/launch/") || file == ".github/scripts/pr-guards.js" ||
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

  /**
   * The path without its `.` and `<folder>/..`.
   */
  std::string Normal(
    const std::string& path
  )
  {
    return std::filesystem::path(path).lexically_normal().generic_string();
  }

  /**
   * Where the name begins that goes on to `end`: a path, with variables as sh, PowerShell, cmd and GitHub write them.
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
   * How many letters the variable has that stands at the start of `text`, as sh, PowerShell, cmd and GitHub write one;
   * 0 if none does.
   */
  std::size_t SizeOfVariable(
    const std::string_view text
  )
  {
    constexpr std::string_view folderOfCmd = "%~dp0";
    if (text.starts_with(folderOfCmd)) {
      return folderOfCmd.size();
    }
    if (text.starts_with("${{")) {
      if (const std::size_t end = text.find('}'); end != std::string_view::npos && text.substr(end).starts_with("}}")) {
        return end + 2;
      }
    }
    if (text.starts_with("${")) {
      const std::size_t size = 2 + CountAtStart(text.substr(2), [](const char letter) {
        return letter != '}' && !IsBlank(letter);
      });
      return text.substr(size).starts_with('}') ? size + 1 : 0;
    }
    if (!text.starts_with('$')) {
      return 0;
    }
    const std::size_t name = CountAtStart(text.substr(1), IsNameLetter);
    const std::string_view behind = text.substr(1 + name);
    const std::size_t part = behind.starts_with(':') ? CountAtStart(behind.substr(1), IsNameLetter) : 0; // $env:TEMP
    return name == 0 ? 0 : 1 + name + (part == 0 ? 0 : 1 + part);
  }

  struct FixedParts
  {
    std::string text;           ///< without the variables
    std::size_t behindLast = 0; ///< where the part behind the last variable begins; 0 without a variable
  };

  FixedParts FixedPartsOf(
    const std::string_view name
  )
  {
    FixedParts parts;
    for (std::size_t at = 0; at < name.size();) {
      if (const std::size_t size = SizeOfVariable(name.substr(at)); size > 0) {
        at += size;
        parts.behindLast = at;
      } else {
        parts.text += name[at++];
      }
    }
    return parts;
  }

  /**
   * `line` of a script without the comment at its end.
   */
  std::string WithoutComment(
    const std::string& line
  )
  {
    const std::size_t sign = FindSign(line, [](const std::string_view rest) {
      const auto is = [&](const std::size_t at, const char small) {
        return rest[at] == small || rest[at] == static_cast<char>(small - 'a' + 'A');
      };
      return rest.starts_with('#') || rest.starts_with("::") ||
        (rest.size() > 3 && is(0, 'r') && is(1, 'e') && is(2, 'm') && IsBlank(rest[3]));
    });
    return sign == std::string::npos ? line : line.substr(0, sign == 0 ? 0 : sign - 1);
  }

  /**
   * Whether a shell, PowerShell, cmd, Docker or GitHub runs `file`.
   */
  bool IsRunByItself(
    const std::string& file
  )
  {
    return file == "scfa" || file.starts_with(".githooks/") ||
      file.substr(file.rfind('/') + 1).starts_with("Dockerfile") ||
      EndsWithOneOf(file, {".sh", ".command", ".cmd", ".ps1", ".yml"});
  }

  /**
   * Scripts and workflows that name a script which is not there. A name is often put together, `$here/toolchain.sh` or
   * `${tools%/settings/tools.cmake}/launch/job-tools.cmake`, or stands alone and is looked for beside the file: a
   * search for the path of a file that moves finds neither.
   */
  Breaches FilesThatAScriptMisses(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (ClassifyWorkflow(file)) {
        continue;
      }
      if (!IsRunByItself(file) || file.starts_with("dependencies/")) {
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
        line = help ? "" : WithoutComment(line);
        for (std::size_t dot = line.find('.'); dot != std::string::npos; dot = line.find('.', dot + 1)) {
          std::string_view rest = std::string_view(line).substr(dot);
          const std::string_view ending = TakeOneOf(rest, {".cmake", ".sh", ".ps1"});
          if (
            ending.empty() ||
            (!rest.empty() && (IsNameLetter(rest.front()) || rest.front() == '.' || rest.front() == '-'))
          ) {
            continue; // another ending, or a name that goes on
          }
          const std::size_t begin = NameBefore(line, dot);
          const std::string said = line.substr(begin, dot - begin) + std::string(ending);
          std::string name = said;
          if (name.starts_with("//") || rest.starts_with('}')) {
            continue; // an address of the web, and what `${variable%...}` takes off
          }
          std::ranges::replace(name, '\\', '/');
          const FixedParts parts = FixedPartsOf(name);
          if (parts.text.contains('*') || name.starts_with("tmp/") || name.starts_with("build/")) {
            continue; // a pattern, and what a run makes
          }
          std::string_view besideIt = name;
          const bool ofTheScript = !TakeOneOf(
                                      besideIt,
                                      {"${0%/*}",
                                       "${file%/*}",
                                       "$here",
                                       "$PSScriptRoot",
                                       "$GITHUB_ACTION_PATH",
                                       "$env:GITHUB_ACTION_PATH",
                                       "%~dp0"}
          )
                                      .empty();
          bool there = false;
          if (ofTheScript) {
            Take(besideIt, "/");
            there = texts.contains(Normal(folder + std::string(besideIt)));
          } else if (parts.behindLast > 0 || name.starts_with('/')) {
            // Nobody knows the folder: some file of ours has to end so, or be the end of an absolute path.
            name.erase(0, parts.behindLast);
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
      {"launch/linux/double-click.sh", ""},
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
           {"launch/linux/a.sh", "prefix=double-click.sh x", "prefix=double-it.sh x"},
           {"launch/b.sh", "$here/double-click.sh", "$here/../double-click.sh"},
           {"tools/a.sh", "sh linux/toolchain.sh", "sh toolchain.sh"},
           {"launch/macos/play.sh", "${file%/*}/../double-click.sh", "${file%/*}/double-click.sh"},
           {"scfa.cmd", "-P \"%~dp0cmake\\launch\\job-tools.cmake\"", "-P \"%~dp0cmake\\job-tools.cmake\""},
           {"tools/linux/Dockerfile", "RUN /tmp/scfa/tools/linux/toolchain.sh", "RUN /tmp/scfa/tools/toolchain.sh"},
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

  /**
   * Scripts, workflows and guides that call the command by its path with a word that it does not know.
   */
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
      if (ClassifyWorkflow(file) || file.starts_with("tests/launch/")) {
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

} // namespace
