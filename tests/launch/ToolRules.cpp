// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A version of a tool stands in cmake/settings/tools.cmake, and an option of a build in the other files of
// cmake/settings. These rules find each second place. docs/development/TOOLCHAINS.md says why there is none and how a
// version is raised.
#include <ranges>

#include "Versions.h"
#include "tools/project-rules/families/inputs/workflows/workflow-input.h"

namespace
{
  using namespace rules;

  constexpr const char* kOneFile = ". See docs/rules/every-version-stands-in-one-file.md";
  constexpr const char* kTheirSource = ". See docs/rules/workflows-take-versions-and-settings-from-their-source.md";

  /**
   * What tools.cmake lets a workflow write itself, with the reason.
   */
  bool IsAllowed(
    const Texts& texts,
    const std::string& file,
    const std::string& line
  )
  {
    return std::ranges::any_of(CommandsOf(texts, R"(cmake/settings/(tools|workflow-writes)\.cmake)"), [&](const Command& row) {
      return row.name == "scfa_workflow_writes" &&
        (row.At(0) == "ANY" || file.ends_with("/" + row.At(0) + ".yml") ||
         file.ends_with("/" + row.At(0) + ".cmake")) &&
        row.At(2).size() > 15 && line.contains(row.At(1));
    });
  }

  using NumberedLines = std::vector<std::pair<int, std::string>>;

  /**
   * The lines that name a compiler's version, in any form: one that differs from tools.cmake is the one that does
   * harm.
   */
  constexpr auto CompilersNamed = [](const std::string& file, const std::string& text) {
    static const std::regex compilers(
      R"re((^|[^a-z])(((llvm(org)?|clang(-cl|\+\+)?|lld(-link)?|libc\+\+|ndk)([_ -]?version)?[^a-z0-9]{1,6}\d+\.\d)|)re"
      R"re(((clang|llvm|lld|libc\+\+|libunwind)[a-z0-9+]*(-[a-z]+)*-\d\d($|[^0-9.]))))re",
      std::regex::icase
    );
    // A guide may name neither a compiler's major version: it is raised without one of the forms above.
    static const std::regex majors(R"re((clang(-cl)?|LLVM|lld|libc\+\+) \d\d(?!\.?\d))re", std::regex::icase);
    NumberedLines found;
    for (const auto& numbered : Lines(text)) {
      const std::string& line = numbered.second;
      // A row of an option names the release that its proof was made with, which no raise changes.
      const bool proof = file.starts_with("cmake/settings/") && line.starts_with("  PROOF ");
      if (
        !proof && !line.contains("/blob/") && !line.contains("clang-format") &&
        (std::regex_search(line, compilers) || (file.ends_with(".md") && std::regex_search(line, majors)))
      ) {
        found.push_back(numbered);
      }
    }
    return found;
  };

  /**
   * The releases and digests of tools.cmake that also stand in another file.
   */
  Breaches SecondPlaces(
    const Texts& texts
  )
  {
    const Tools tools = ToolsOf(texts);
    std::map<std::string, std::string> values = ValuesOf(tools);
    std::erase_if(values, [&](const auto& value) {
      // Docker reads no other file, and VersionRules compares its copies. A submodule's folder may have its version.
      return ValueOf(tools, value.second).contains("@sha256:") ||
        ValueOf(tools, value.second, "SUBMODULE").ends_with("-" + value.first);
    });
    Breaches breaches;
    static const std::regex places(R"((\.github|cmake|launch|tools/linux|android)/.*|scfa(\.cmd)?|README\.md)");
    for (const auto& [file, text] : texts) {
      // The lock file of Python's packages has its own digests, and Dependabot raises it.
      if (ClassifyWorkflow(file)) {
        continue;
      }
      if (file == kTools || !std::regex_match(file, places) || file.ends_with("requirements.txt")) {
        continue;
      }
      const auto& versions = OfFile(file, text, [](const std::string& path, const std::string& content) {
        return LongVersionsOf(path, content);
      });
      const auto proofs = file.starts_with("cmake/settings/") ? Lines(text) : NumberedLines{};
      for (const auto& [number, version] : versions) {
        // A row of an option names the release that its proof was made with, which no raise changes.
        if (std::ranges::any_of(proofs, [&](const auto& line) {
          return line.first == number && line.second.starts_with("  PROOF ");
        })) {
          continue;
        }
        if (const auto value = values.find(version); value != values.end()) {
          breaches.push_back(
            {file,
             number,
             version + ", the version of " + value->second,
             "one of two places is forgotten when the version is raised, and then a check and the release, or two "
             "players' games, are built with different tools",
             std::string("Read it from ") + kTools + ", or name its row there" + kOneFile}
          );
        }
      }
    }
    static const std::regex scripts(
      R"((\.github|cmake|launch|tools|scripts|android)/.*|scfa(\.cmd)?|README\.md|CONTRIBUTING\.md)"
    );
    const std::string glibc = ValueOf(tools, "LINUX oldest-glibc");
    const std::regex oldest(
      "(^|[^0-9.])" + std::regex_replace(glibc, std::regex(R"(\.)"), "\\.") + "($|[^0-9.]|\\.($|[^0-9]))"
    );
    for (const auto& [file, text] : texts) {
      if (ClassifyWorkflow(file)) {
        continue;
      }
      if (file == kTools || !std::regex_match(file, scripts) || file.ends_with("requirements.txt")) {
        continue;
      }
      for (const auto& [number, line] : OfFile(file, text, CompilersNamed)) {
        breaches.push_back(
          {file,
           number,
           "a compiler's version: " + line.substr(0, 100),
           "it stays behind when the row in " + std::string(kTools) + " is raised",
           std::string("Read it from there, or name the row") + kOneFile}
        );
      }
      if (glibc.empty() || !text.contains(glibc)) {
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        // What a comment says of a version of glibc is a fact about that one.
        const std::string code =
          file.ends_with(".md") ? line : line.substr(0, line.starts_with("#") ? 0 : line.find(" #"));
        if (std::regex_search(code, oldest)) {
          breaches.push_back(
            {file,
             number,
             "the oldest glibc: " + line.substr(0, 100),
             "a check asks for another one than the game that players get",
             std::string("Leave it to tools/release/inspect-release.cmake, or name the row") + kOneFile}
          );
        }
      }
    }
    return breaches;
  }

  /**
   * What GitHub and CMake read before any file, so that others have a copy of it.
   */
  Breaches CopiesThatDiffer(
    const Texts& texts
  )
  {
    const Tools tools = ToolsOf(texts);
    std::set<std::string> runners;
    for (const auto& [name, tool] : tools) {
      if (name.contains(" runner")) {
        runners.insert(ValueOf(tools, name));
      }
    }
    struct Copy
    {
      std::regex pattern;
      std::set<std::string> right;
      std::string rows;
    };
    const std::vector<Copy> copies{
      {std::regex(R"(\b((ubuntu|windows|macos|xcode)-(latest|\d)[\w.-]*))"), runners, "the rows `runner`"},
      {std::regex(R"re((?:image|container|FROM):? +["']?((?:ubuntu|debian|redis|alpine):[^ "']+))re"),
       {ValueOf(tools, "LINUX image"), ValueOf(tools, "ALL redis")},
       "LINUX image or ALL redis"},
      {std::regex(R"re(["'](3[0-9]{3})["'])re"),
       {ValueOf(tools, "ALL faf-game"), ValueOf(tools, "ALL faf-game-of-call-hashes")},
       "ALL faf-game or ALL faf-game-of-call-hashes"},
    };
    Breaches breaches;
    const auto compare = [&](const std::string& file, const int number, const std::string& line) {
      for (const Copy& copy : copies) {
        for (std::sregex_iterator found(line.begin(), line.end(), copy.pattern), end; found != end; ++found) {
          if (!copy.right.contains((*found)[1])) {
            breaches.push_back(
              {file,
               number,
               (*found)[1].str() + " is not what " + kTools + " names",
               "the workflow checks another system or another game than the one of the release",
               "Write the value of " + copy.rows + ", or change it there and in every copy" + kTheirSource}
            );
          }
        }
      }
    };
    const std::string docker = "tools/linux/Dockerfile";
    for (const auto& [number, line] : Lines(texts.at(docker))) {
      compare(docker, number, line);
    }
    return breaches;
  }

  /**
   * A comparison that names a version and is no limit, with the reason.
   */
  struct NoLimit
  {
    std::string file;
    std::string part;
    std::string reason;
  };

  const std::vector<NoLimit>& NoLimits()
  {
    static const std::vector<NoLimit> all{
      {"cmake/engine/build-info.cmake", "SCFA_EXPECT_VERSION", "the version of the game that is being released"},
      {"cmake/base/tools/updates.cmake", "VERSION_GREATER", "finds the newest of a list"},
      {"cmake/base/tools/advisories.cmake", "fix VERSION_GREATER release", "finds the first release with a cure"},
      {"cmake/base/tools/versions.cmake",
       "early AND NOT number VERSION_GREATER release",
       "a release candidate comes before its release"},
      {"cmake/base/tools/versions.cmake",
       "number VERSION_GREATER release",
       "a line for `scfa health`; it stops nothing"},
      {"cmake/base/xcode.cmake",
       "has VERSION_EQUAL version OR (NOT exact",
       "with RELEASED, for a package that is released"},
      {"cmake/launch/commands/package.cmake", "option STREQUAL \"version\"", "the word of an option"},
      {"cmake/launch/commands/update.cmake", "version", "the version of a mod"},
      {"cmake/base/least.cmake", "VERSION_GREATER CMAKE_MINIMUM_REQUIRED_VERSION", "a newer CMake is stopped by less"},
      {"tools/release/inspect-release.cmake", "check STREQUAL \"version\"", "the name of a check"},
      {"tools/linux/toolchain.sh", "${VERSION_ID:?}", "which system it is; the others get packages too"},
      {"tools/release/macos/launcher.sh", "! $version =~", "the version of FAF's game, the same for all its players"},
    };
    return all;
  }

  /**
   * Whatever asks for one exact version, or has an upper end.
   */
  Breaches ExactVersions(
    const Texts& texts
  )
  {
    static const std::regex builds(R"((.*/)?CMakeLists\.txt|.*\.cmake)");
    static const std::regex exact(
      R"(\bVERSION_(EQUAL|LESS_EQUAL|GREATER)\b|\bEXACT\b)"
      R"(|(VERSION|[Vv]ersion|[Rr]evision|PINNED)[A-Za-z_]*[}"]* (STR)?EQUAL\b)"
      R"(|\b(STR)?EQUAL [^ ]*(VERSION|[Vv]ersion|[Rr]evision|PINNED))"
    );
    static const std::regex scripts(R"(.*\.(sh|ps1|command)|\.github/(workflows|actions)/.*\.yml)");
    static const std::regex exact_there(
      R"(\[ [^\]]*\$\{?(\w*(version|VERSION)|installed)[^\]]* !?=)"
      R"(|\$\w*([Vv]ersion|VERSION)\w* -(eq|ne|le|lt) )"
    );
    static const std::regex packages(R"((.*/)?(requirements[^/]*\.in|pyproject\.toml|package\.json))");
    static const std::regex limited(
      R"((python|node|npm|requires-python)["' ]*[:=] *["'](=|<|\d+(\.\d+)*["']|.*<)|^[\w-]+ *(==|<))"
    );
    Breaches breaches;
    std::set<std::string> used;
    for (const auto& [file, text] : texts) {
      if (ClassifyWorkflow(file)) {
        continue;
      }
      const bool build = std::regex_match(file, builds);
      const bool script = !build && std::regex_match(file, scripts);
      if (!build && !script && !std::regex_match(file, packages)) {
        continue;
      }
      const std::regex& wrong = build ? exact : script ? exact_there : limited;
      for (const auto& [number, line] : Lines(text)) {
        const std::string code = line.substr(0, line.find('#'));
        if (!std::regex_search(code, wrong)) {
          continue;
        }
        const auto known = std::ranges::find_if(NoLimits(), [&](const NoLimit& one) {
          return file == one.file && code.contains(one.part);
        });
        if (known != NoLimits().end()) {
          used.insert(known->file + known->part);
          continue;
        }
        breaches.push_back(
          {file,
           number,
           "asks for one exact version, or has an upper end: " + code.substr(code.find_first_not_of(' ')),
           "whoever has a newer one that works is refused",
           std::string("Call scfa_at_least for its row in ") + kTools + ". See docs/rules/a-version-is-a-minimum.md"}
        );
      }
    }
    for (const NoLimit& one : NoLimits()) {
      if (!used.contains(one.file + one.part)) {
        breaches.push_back(
          {one.file,
           1,
           "no longer has `" + one.part + "`",
           "the exception waits for a limit to hide",
           "Delete its line in NoLimits"}
        );
      }
    }
    return breaches;
  }

  /**
   * Rows that nobody can keep up to date, or whose download nobody can check.
   */
  Breaches RowsWithGaps(
    const Texts& texts
  )
  {
    Breaches breaches;
    const Tools tools = ToolsOf(texts);
    static const std::regex digests("[0-9a-f]{64}|(pypi-|zst-)?(windows|linux|macos)-(x64|arm64)(-[a-z0-9]+)?|any");
    for (const Command& row : CommandsOf(texts, R"(cmake/settings/tools\.cmake)")) {
      if (row.name != "scfa_tool" && row.name != "scfa_library" && row.name != "scfa_image") {
        continue;
      }
      const std::string name = row.name == "scfa_tool" ? row.At(0) + " " + row.At(1)
        : row.name == "scfa_library"                   ? "LIBRARY " + row.At(0)
                                                       : "IMAGE " + row.At(0);
      const std::string free = ValueOf(tools, name, "FREE");
      const std::string proof = ValueOf(tools, name, "PROOF");
      if (free.empty() == proof.empty() || (free + proof).size() < 12) {
        breaches.push_back(
          {kTools,
           row.line,
           name + " does not say how it may be raised",
           "nobody sees whether a raise can part the players of a game, or break what is read of the original one",
           "Add FREE \"<why it cannot>\", or PROOF \"<what a raise has to show before a merge>\". "
           "See docs/development/TOOLCHAINS.md"}
        );
      }
      static const std::regex told("^(github|tags|commit|pin|pypi|npm):.*");
      const std::string newest = ValueOf(tools, name, "NEWEST");
      if (
        !newest.empty() && !std::regex_match(newest, told) && !ValueOf(tools, name, "NOTES").starts_with("https://")
      ) {
        breaches.push_back(
          {kTools,
           row.line,
           name + " does not say where its maker tells what is new",
           "whoever raises it does not hear of what the new release can do",
           "Add NOTES <address>. See docs/rules/every-raise-brings-its-new-abilities.md"}
        );
      }
      if (row.name != "scfa_tool") { // the rest of theirs: VersionRules.cpp
        continue;
      }
      const auto& tool = tools.at(name);
      const auto wrong = [&](const std::string& what, const std::string& why, const std::string& todo) {
        breaches.push_back({kTools, row.line, name + " " + what, why, todo});
      };
      if (!tool.contains("NEWEST") && !tool.contains("HELD")) {
        wrong(
          "has neither NEWEST nor HELD",
          "tool-updates.yml cannot say that a newer one is out, and nobody can tell why it does not ask",
          "Add NEWEST <where to ask>, or HELD with the reason"
        );
      }
      const bool image = ValueOf(tools, name).contains("@sha256:");
      const bool proved = std::regex_match(ValueOf(tools, name, "SIGNED"), std::regex("[0-9A-F]{40}"));
      if (!image && !tool.contains("SHA256") && !proved && ValueOf(tools, name, "UNCHECKED").size() < 20) {
        wrong(
          "has neither a digest nor the reason why not",
          "whoever can change the file at its source runs a program of his in our builds",
          "Add SHA256, SIGNED <the 40 digits of the key's fingerprint>, or UNCHECKED with the reason"
        );
      }
      if (tool.contains("SHA256")) {
        for (const std::string& digest : tool.at("SHA256")) {
          if (!std::regex_match(digest, digests)) {
            wrong("has the digest " + digest, "nobody can check the download", "Write <system>-<processor> <SHA-256>");
          }
        }
      }
    }
    return breaches;
  }

  /**
   * The table "What a raise has to prove" and the rows with PROOF are the same rows.
   */
  Breaches ProofsWithoutAWord(
    const Texts& texts
  )
  {
    const std::string guide = "docs/development/TOOLCHAINS.md";
    const std::string& text = texts.at(guide);
    const std::size_t begin = text.find("## What a raise has to prove");
    const std::size_t end = text.find("**No row is held", begin);
    std::set<std::string> told;
    if (begin != std::string::npos && end != std::string::npos) {
      static const std::regex row("`((?:WINDOWS|LINUX|ANDROID|MACOS|ALL|LIBRARY|IMAGE) [\\w-]+)`");
      const std::string table = text.substr(begin, end - begin);
      for (std::sregex_iterator at(table.begin(), table.end(), row), none; at != none; ++at) {
        told.insert((*at)[1]);
      }
    }
    std::set<std::string> rows;
    const Tools tools = ToolsOf(texts);
    for (const auto& [name, tool] : tools) {
      if (!ValueOf(tools, name, "PROOF").empty()) {
        rows.insert(name);
      }
    }
    Breaches breaches;
    const auto differ = [&](const std::string& file, const std::string& name, const std::string& what) {
      breaches.push_back(
        {file,
         1,
         name + what,
         "nobody finds out what the game takes from it, and so what a raise can break",
         "Give it the word PROOF and its place in the table, or neither"}
      );
    };
    for (const std::string& name : rows) {
      if (!told.contains(name)) {
        differ(guide, name, " has PROOF and is not in the table");
      }
    }
    for (const std::string& name : told) {
      if (!rows.contains(name)) {
        differ(guide, name, " is in the table and has no PROOF");
      }
    }
    return breaches;
  }

  Breaches IncludesOfTheFile(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const Command& row : CommandsOf(texts, R"((CMakeLists\.txt|cmake/.*\.cmake))")) {
      if (row.name == "include" && row.At(0).ends_with("settings/tools.cmake")) {
        breaches.push_back(
          {row.file,
           row.line,
           std::string("includes ") + kTools,
           "Replay check and Nightly release take the file of the commit that they build. Included, it runs what the "
           "author of that commit wrote, beside the secrets of the workflow",
           "Read it with scfa_tool_of (cmake/base/tools/versions.cmake)"}
        );
      }
    }
    return breaches;
  }

  /**
   * The rule finds what is planted behind the last line of `file`.
   */
  void ExpectFoundAtTheEnd(
    const Rule& rule,
    const std::string& file,
    const std::string& line,
    const std::string& part
  )
  {
    ExpectFound(rule, Planted(Checkout(), file, "", "\n" + line + "\n"), file, part);
  }

  TEST(
    ToolRules,
    VersionsStandInOneFile
  )
  {
    ExpectKept(SecondPlaces);
  }

  TEST(
    ToolRules,
    VersionsStandInOneFile_FindsEach
  )
  {
    const std::string llvm = ValueOf(ToolsOf(Checkout()), "WINDOWS llvm");
    ExpectFoundAtTheEnd(SecondPlaces, "cmake/base/tools/versions.cmake", "set(V " + llvm + ")", llvm);
    ExpectFoundAtTheEnd(SecondPlaces, "README.md", "It needs LLVM " + llvm + ".", llvm);
    ExpectFoundAtTheEnd(SecondPlaces, "README.md", "It needs clang 77.1.", "a compiler's version");
    ExpectFoundAtTheEnd(SecondPlaces, "scfa", "# /usr/lib/llvm-77/bin", "a compiler's version");
    for (const char* const text : {"Linux builds use clang 77 there.", "It has libc++ 77, which", "Use clang-cl 77."}) {
      ExpectFoundAtTheEnd(SecondPlaces, "CONTRIBUTING.md", text, "a compiler's version");
    }
    const std::string glibc = ValueOf(ToolsOf(Checkout()), "LINUX oldest-glibc");
    ExpectFoundAtTheEnd(SecondPlaces, "tools/release/linux/package.sh", "glibc_max=" + glibc, "the oldest glibc");
    ExpectFoundAtTheEnd(SecondPlaces, "README.md", "It needs glibc " + glibc + ".", "the oldest glibc");
  }

  /**
   * The programs that a build may start by name, and what for. Its own compiler and CMake come from the toolchain.
   */
  const std::map<std::string, std::string> kPrograms{
    {"c++", "the build computer's C++ compiler, asked for its version for Android DXC's host table generators"},
    {"cc", "the build computer's C compiler, asked for its version for Android FFmpeg and DXC host tools"},
    {"ccache", "keeps the compiled code"},
    {"chmod", "the shared cache belongs to one user"},
    {"clang", "the compiler of the build computer"},
    {"clang++", "the compiler, asked for its version and its libraries"},
    {"clang-cl", "the compiler, asked for its version"},
    {"cmd", "Windows' own, which makes a junction when the game starts"},
    {"codesign", "macOS starts no changed program without a new signature"},
    {"configure", "FFmpeg's own first step"},
    {"curl", "the workflow that asks for known faults of the tools"},
    {"df", "the free disk space of a workflow that failed"},
    {"find", "files in the shared cache that another user can change"},
    {"gdb", "the threads of a program that crashed in a workflow"},
    {"getconf", "the version of glibc"},
    {"gh", "the workflows that raise the tools"},
    {"git", "the version of a build, the dependencies, their patches"},
    {"grep", "the check of the sign of NaN on Linux"},
    {"iconutil", "the icon of the Mac app"},
    {"id", "the shared cache belongs to one user"},
    {"ld", "Apple's linker, asked for its version"},
    {"llvm-ar", "libraries of ThinLTO objects"},
    {"llvm-cov", "the report of `scfa test coverage`"},
    {"llvm-objcopy", "a libc++ of the build's own on Linux"},
    {"llvm-objdump", "the check of the x87 code"},
    {"llvm-profdata", "the counts of recorded games"},
    {"llvm-ranlib", "libraries of ThinLTO objects"},
    {"llvm-symbolizer", "the check of the x87 code"},
    {"ln", "a folder without spaces for FFmpeg's make"},
    {"make", "FFmpeg's own build"},
    {"powershell", "the memory of a Windows computer"},
    {"python", "the server's rules for what a player may know"},
    {"python3", "the server's rules for what a player may know, and DXC's own build"},
    {"scfa-linux-toolchain-check", "the container of Linux builds"},
    {"sh", "writes the file lists of a new FFmpeg, by hand"},
    {"sips", "the icon of the Mac app"},
    {"sudo", "installs a tool in a workflow"},
    {"sysctl", "the memory of a Mac"},
    {"test", "whether a lock is ours"},
    {"xcrun", "finds Apple's tools"},
    {"zstd", "unpacks a tool that the build brings"},
  };

  /**
   * Programs of the build that kPrograms does not name.
   */
  Breaches ProgramsWithoutAReason(
    const Texts& texts
  )
  {
    Breaches breaches;
    const auto look = [&](const Command& command, std::string name) {
      if (name.starts_with('$')) {
        return; // what a variable has: the place that found it is looked at
      }
      name = name.substr(name.find_last_of('/') + 1);
      name = name.substr(0, name.find(".exe"));
      const bool isTarget = name == "sfd-inspect" ||
        (name.starts_with("scfa_") && std::ranges::all_of(name, [](const unsigned char letter) {
           return std::isalnum(letter) != 0 || letter == '_';
         }));
      if (name.empty() || isTarget || kPrograms.contains(name)) {
        return;
      }
      breaches.push_back(
        {command.file,
         command.line,
         "the build starts " + name,
         "whoever builds the game has to install it. A browser and two packages of Python were needed once, for "
         "pictures "
         "that the engine draws itself",
         "Do it with what is there, or add a row with the reason to kPrograms in tests/launch/ToolRules.cpp"}
      );
    };
    // `scfa` has its own list of what each command needs (cmake/launch/systems).
    static const char* const files =
      R"((cmake/(Scfa[^/]*|HeadlessImports|deps/.*|toolchains/.*)|src/.*|tests/.*|tools/.*)?(\.cmake|CMakeLists\.txt))";
    static const std::set<std::string> options{
      "NAMES",
      "NAMES_PER_DIR",
      "REQUIRED",
      "NO_CACHE",
      "NO_DEFAULT_PATH",
      "HINTS",
      "PATHS",
      "DOC",
      "VALIDATOR",
      "OPTIONAL"
    };
    static const std::set<std::string> starts{
      "execute_process", "add_custom_command", "add_custom_target", "add_test", "externalproject_add", "scfa_build_once"
    };
    for (const Command& command : CommandsOf(texts, files)) {
      if (command.file.starts_with("tests/launch/")) {
        continue; // stand-ins for programs
      }
      if (command.name == "find_program") {
        bool isName = true;
        for (const Word& word : command.words | std::views::drop(1)) {
          isName = options.contains(word.text) ? word.text.starts_with("NAMES") : isName;
          if (isName && !options.contains(word.text)) {
            look(command, word.text);
          }
        }
      } else if (command.name == "find_package" && command.At(0).starts_with("Python")) {
        look(command, "Python with its packages");
      } else if (starts.contains(command.name)) {
        for (std::size_t i = 0; i + 1 < command.words.size(); ++i) {
          const std::string& word = command.words[i].text;
          if (word == "COMMAND" || word == "ASK") {
            look(command, command.words[i + 1].text);
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    ToolRules,
    TheBuildStartsNoProgramWithoutAReason
  )
  {
    ExpectKept(ProgramsWithoutAReason);
  }

  TEST(
    ToolRules,
    TheBuildStartsNoProgramWithoutAReason_FindsEach
  )
  {
    const char* const file = "cmake/assets/ui-archive.cmake";
    for (const auto& [text, name] : std::vector<std::pair<std::string, std::string>>{
           {"find_program(CHROME NAMES google-chrome chromium REQUIRED)", "google-chrome"},
           {"find_program(CHROME NAMES google-chrome chromium REQUIRED)", "chromium"},
           {"find_program(CHROME chrome HINTS /opt)", "chrome"},
           {"find_package(Python3 COMPONENTS Interpreter)", "Python with its packages"},
           {"execute_process(COMMAND node pack.js)", "node"},
           {"add_custom_command(OUTPUT x COMMAND /usr/bin/magick a.svg)", "magick"},
         }) {
      ExpectFoundAtTheEnd(ProgramsWithoutAReason, file, text, "the build starts " + name);
    }
  }

  TEST(
    ToolRules,
    CopiesInDockerAreEqual
  )
  {
    ExpectKept(CopiesThatDiffer);
  }

  TEST(
    ToolRules,
    CopiesInDockerAreEqual_FindsEach
  )
  {
    const Tools tools = ToolsOf(Checkout());
    const auto plant = [](const std::string& file, const std::string& from, const std::string& to) {
      ExpectFound(CopiesThatDiffer, Planted(Checkout(), file, from, to), file, to);
    };
    plant("tools/linux/Dockerfile", ValueOf(tools, "LINUX image"), "ubuntu:30.04");
  }

  TEST(
    ToolRules,
    AVersionIsOnlyAMinimum
  )
  {
    ExpectKept(ExactVersions);
  }

  TEST(
    ToolRules,
    AVersionIsOnlyAMinimum_FindsEach
  )
  {
    const std::string part = "one exact version";
    const std::string least = "cmake/base/least.cmake";
    for (const std::string line :
         {"if(NOT found_version STREQUAL \"1.2\")",
          "if(clang VERSION_LESS_EQUAL 22)",
          "if(NOT \"${revision}\" STREQUAL SCFA_PINNED)",
          "if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER 23)",
          "find_package(Python3 3.12 EXACT)"}) {
      ExpectFoundAtTheEnd(ExactVersions, "cmake/programs/client.cmake", line, part);
    }
    ExpectFoundAtTheEnd(ExactVersions, "tools/linux/toolchain.sh", "if [ \"$installed\" != \"$ninja\" ]; then", part);
    ExpectFoundAtTheEnd(ExactVersions, "cmake/launch/linters/requirements.in", "ruff==0.9", part);
    ExpectFound(
      ExactVersions,
      Planted(Checkout(), least, "VERSION_GREATER CMAKE_MINIMUM_REQUIRED_VERSION", "GREATER CMAKE_MINIMUM_REQUIRED_VERSION"),
      least,
      "no longer has"
    );
  }

  TEST(
    ToolRules,
    EachProofIsExplained
  )
  {
    ExpectKept(ProofsWithoutAWord);
  }

  TEST(
    ToolRules,
    EachProofIsExplained_FindsEach
  )
  {
    const std::string guide = "docs/development/TOOLCHAINS.md";
    ExpectFound(
      ProofsWithoutAWord,
      Planted(Checkout(), guide, "`LIBRARY zstd`", "`LIBRARY SDL3`"),
      guide,
      "LIBRARY zstd has PROOF"
    );
    ExpectFound(
      ProofsWithoutAWord, Planted(Checkout(), guide, "`LIBRARY zstd`", "`LIBRARY SDL3`"), guide, "SDL3 is in the table"
    );
  }

  TEST(
    ToolRules,
    EachRowIsKeptUpToDate
  )
  {
    ExpectKept(RowsWithGaps);
  }

  TEST(
    ToolRules,
    EachRowIsKeptUpToDate_FindsEach
  )
  {
    const auto says = "does not say how it may be raised";
    ExpectFoundAtTheEnd(RowsWithGaps, kTools, "scfa_tool(ALL gcc RELEASE 20\n  HELD \"tried\")", says);
    ExpectFoundAtTheEnd(RowsWithGaps, kTools, "scfa_library(gcc RELEASE 20\n  FREE \"yes\")", says);
    ExpectFoundAtTheEnd(
      RowsWithGaps, kTools, "scfa_image(gcc RELEASE 20\n  FREE \"it only builds\"\n  PROOF \"recorded games\")", says
    );
    ExpectFoundAtTheEnd(
      RowsWithGaps, kTools, "scfa_tool(ALL gcc RELEASE 20\n  FREE \"it only builds\")", "neither NEWEST nor HELD"
    );
    ExpectFoundAtTheEnd(
      RowsWithGaps, kTools, "scfa_library(gcc RELEASE 20\n  FREE \"it only builds\"\n  NEWEST gnu)", "what is new"
    );
    ExpectFound(
      RowsWithGaps, Planted(Checkout(), kTools, "SHA256 linux-x64 ", "SHA256 linux-x64 0"), kTools, "has the digest"
    );
    const auto without = [](const std::string& from, const std::string& to) {
      ExpectFound(RowsWithGaps, Planted(Checkout(), kTools, from, to), kTools, "neither a digest nor");
    };
    ExpectFoundAtTheEnd(
      RowsWithGaps,
      kTools,
      "scfa_tool(ALL gcc RELEASE 20\n  FREE \"it only builds\"\n  HELD \"tried\"\n  SIGNED F3CF)",
      "neither a digest nor"
    );
    without(
      "UNCHECKED \"the SDK manager of Google fetches it and compares its own list of digests\"", "UNCHECKED \"later\""
    );
    without(ValueOf(ToolsOf(Checkout()), "ALL redis"), "redis:7");
  }

  TEST(
    ToolRules,
    NobodyRunsTheFile
  )
  {
    ExpectKept(IncludesOfTheFile);
  }

  TEST(
    ToolRules,
    NobodyRunsTheFile_FindsEach
  )
  {
    ExpectFoundAtTheEnd(
      IncludesOfTheFile,
      "cmake/base/tools/versions.cmake",
      "include(\"${CMAKE_CURRENT_LIST_DIR}/settings/tools.cmake\")",
      "includes"
    );
  }
  /**
   * The scripts of the launch tests, read once: Checkout() leaves them out.
   */
  const Texts& LaunchTestScripts()
  {
    static const Texts scripts = [] {
      Texts all;
      ReadWhere(all, "tests/launch", [](const std::string& file) { return file.ends_with(".cmake"); });
      return all;
    }();
    return scripts;
  }

  /**
   * Small projects of the launch tests that search the computer for a compiler. A machine with none, or with another one
   * than the build's, then fails or passes for a reason that is not the test's. The compiler of the build is also not
   * read from its cache by a script: a toolchain file sets it as a normal variable, so such a build has no cache entry.
   */
  Breaches SmallProjectsWithoutTheBuildsCompiler(
    const Texts& texts
  )
  {
    constexpr std::string_view begin = "project(";
    constexpr auto kNamed = std::to_array<std::string_view>({
      "scfa_parent_build_tools(", "scfa_parent_build_cxx_compiler(", "scfa_require_compiler_of_the_build(",
      "scfa_name_tools_of_the_build("
    });
    constexpr auto kCompilers =
      std::to_array<std::string_view>({"clang", "clang++", "clang-cl", "cc", "c++", "gcc", "g++", "cl"});
    Breaches breaches;
    const auto wrong = [&](const std::string& file, int line, const std::string& what) {
      breaches.push_back(
        {file,
         line,
         what,
         "a computer without a compiler of its own fails the test, and one with another compiler proves nothing",
         "Take the tools of the build that runs the test: tests/launch/parent-build-tools.cmake. See "
         "docs/rules/everything-is-built-with-the-pinned-tools-or-not-at-all.md"}
      );
    };
    for (const auto& [file, text] : texts) {
      const bool named = std::ranges::any_of(kNamed, [&](const std::string_view call) { return text.contains(call); });
      for (const auto& [number, line] : Lines(text)) {
        const std::size_t at = line.find(begin);
        if (named || at == std::string::npos || (at > 0 && (std::isalnum(static_cast<unsigned char>(line[at - 1])) || line[at - 1] == '_'))) {
          continue;
        }
        const std::size_t first = at + begin.size();
        const std::string words = " " + line.substr(first, line.find(')', first) - first) + " ";
        if (words != "  " && !words.contains(" NONE ")) {
          wrong(file, number, "configures a project with a language and names no compiler");
        }
      }
    }
    for (const Command& command : CommandsOf(texts, R"(tests/launch/[^/]+\.cmake)")) {
      if (command.name != "find_program") {
        continue;
      }
      for (const std::string_view compiler : kCompilers) {
        if (std::ranges::contains(command.words, compiler, &Word::text)) {
          wrong(command.file, command.line, "searches the computer for " + std::string(compiler));
        }
      }
    }
    for (const Command& command : CommandsOf(texts, R"(tests/launch/.*\.cmake)")) {
      const bool direct = command.name == "load_cache";
      const bool indirect = command.name == "cmake_language" &&
        std::ranges::contains(command.words, std::string_view {"load_cache"}, &Word::text);
      if ((!direct && !indirect) ||
          !std::ranges::contains(command.words, std::string_view {"CMAKE_CXX_COMPILER"}, &Word::text)) {
        continue;
      }
      // Only the two helpers of parent-build-tools.cmake may read it from the cache: they alone know whether the
      // build has a toolchain file, which leaves no such entry. A mention of a helper elsewhere excuses nothing.
      const bool sanctioned = direct && command.file == "tests/launch/parent-build-tools.cmake" &&
        (command.function == "scfa_parent_build_tools" || command.function == "scfa_parent_build_cxx_compiler");
      if (!sanctioned) {
        wrong(command.file, command.line,
          "gets CMAKE_CXX_COMPILER from the cache of a build with a toolchain file, which has no such entry");
      }
    }
    return breaches;
  }

  TEST(
    ToolRules,
    SmallProjectsTakeTheCompilerOfTheBuild
  )
  {
    EXPECT_TRUE(LaunchTestScripts().contains("tests/launch/compiler-cache.cmake")) << "the rule was given no script to look at";
    const Breaches breaches = SmallProjectsWithoutTheBuildsCompiler(LaunchTestScripts());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    ToolRules,
    SmallProjectsTakeTheCompilerOfTheBuild_FindsEach
  )
  {
    constexpr auto kFile = "tests/launch/made-up-project.cmake";
    const auto found = [&](const std::string& text, const std::string& part) {
      ExpectFound(SmallProjectsWithoutTheBuildsCompiler, Planted(LaunchTestScripts(), kFile, "", text), kFile, part);
    };
    found("project(tiny LANGUAGES CXX)\n", "names no compiler");
    found("project(tiny C)\n", "names no compiler");
    found("project(tiny)\n", "names no compiler");
    found("file(WRITE a \"project(tiny CXX)\")\n", "names no compiler");
    found("find_program(driver NAMES clang++ REQUIRED)\n", "searches the computer for clang++");
    found("load_cache(\"${BUILD}\" READ_WITH_PREFIX parent_ CMAKE_CXX_COMPILER)\n", "from the cache");
    found(
      "scfa_parent_build_tools(tools \"${BUILD}\")\n"
      "load_cache(\"${BUILD}\" READ_WITH_PREFIX parent_ CMAKE_CXX_COMPILER)\n",
      "from the cache"
    );
    found(
      "cmake_language(CALL load_cache \"${BUILD}\" READ_WITH_PREFIX parent_ CMAKE_CXX_COMPILER)\n",
      "from the cache"
    );
    ExpectFound(
      SmallProjectsWithoutTheBuildsCompiler,
      Planted(
        LaunchTestScripts(), "tests/launch/parent-build-tools.cmake", "",
        "load_cache(\"${BUILD}\" READ_WITH_PREFIX parent_ CMAKE_CXX_COMPILER)\n"
      ),
      "tests/launch/parent-build-tools.cmake",
      "from the cache"
    );
    ExpectFound(
      SmallProjectsWithoutTheBuildsCompiler,
      Planted(LaunchTestScripts(), "tests/launch/benchmark-package-product.cmake", "  scfa_require_compiler_of_the_build()\n", ""),
      "tests/launch/benchmark-package-product.cmake",
      "names no compiler"
    );
    for (const char* const right :
         {"project(tiny LANGUAGES NONE)\n",
          "load_cache(\"${BUILD}\" READ_WITH_PREFIX THE_ CMAKE_MAKE_PROGRAM)\n",
          "cmake_language(CALL load_cache \"${BUILD}\" READ_WITH_PREFIX THE_ CMAKE_MAKE_PROGRAM)\n",
          "scfa_parent_build_cxx_compiler(cxx \"${BUILD}\")\n",
          "scfa_parent_build_tools(tools \"${BUILD}\")\nproject(tiny CXX)\n",
          "scfa_require_compiler_of_the_build()\nproject(tiny CXX)\n",
          "_scfa_project(tiny CXX)\n",
          "find_program(CCACHE ccache REQUIRED)\n"}) {
      EXPECT_TRUE(SmallProjectsWithoutTheBuildsCompiler(Planted(LaunchTestScripts(), kFile, "", right)).empty()) << right;
    }
  }

} // namespace
