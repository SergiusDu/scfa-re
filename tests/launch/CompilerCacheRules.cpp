// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The compiler cache (cmake/options/compile/compiler-cache.cmake) never gives an object of other code. In the
// simulation such an object is a desync with every other player, and nothing in the build would tell.
#include "Rules.h"

#include <future>

namespace
{
  using namespace rules;

  constexpr const char* kCache = "cmake/options/compile/compiler-cache.cmake";
  constexpr const char* kCompile = "cmake/options/compile/compile.sh";
  constexpr const char* kPreprocess = "cmake/options/compile/preprocess.sh";
  constexpr const char* kPosix = "CMakeLists.txt"; ///< one part for Windows, one for the others
  constexpr const char* kWindows = "cmake/options/compile/compiler-cache-windows.cmake";

  // What decides which object is taken. One row for each setting, option and check, so that a failure says what it is
  // for. https://ccache.dev/manual/latest.html#_configuration_options
  const std::vector<Need> kNeeds{
    // ---- ccache's settings: the rows that it is started with. What is in them: SettingsThatAreOthers below ----
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-reads-all"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-knows-the-compiler"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-counts-all"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-time-macros"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-names"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-runs-the-compiler"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-own-files"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-folder"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-of-its-own"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "",
     "scfa_named_options",
     {"_scfa_ccache_settings", "<compared>", "${_scfa_compared_files}", "<source>", "${PROJECT_SOURCE_DIR}"},
     "the libraries of the compiler, the SDK and this file's own options would not count, or each checkout would "
     "compile "
     "everything for itself"},

    // ---- What counts as the compiler does ----
    {kCache,
     "",
     "set",
     {"_scfa_compared_files", "*/ScfaObjectRows.txt"},
     "ccache compares that -ffile-prefix-map is there and not what it says, so after a change of the row the old "
     "objects come back"},
    {kCache,
     "",
     "file",
     {"GLOB", "*/libLLVM*", "*/libclang-cpp*", "*_ignorelist.txt"},
     "a clang from a package of LLVM keeps its code in these libraries, so an update of them alone changes objects"},
    {kCache,
     "",
     "list",
     {"APPEND", "${files}", "${CMAKE_OSX_SYSROOT}/SDKSettings.json"},
     "another SDK has other headers, and every object holds its version"},
    {kCache,
     "",
     "set",
     {"_scfa_compared_files", "${CMAKE_CURRENT_LIST_FILE}", "${_scfa_compiler_files}"},
     "ccache compares that an option like -ffile-prefix-map is there, but not what it says, which is in this file"},

    // ---- The options that go with it. What is in the rows: OptionsThatAreMissing below ----
    {kCache,
     "",
     "scfa_every_target_takes",
     {"compile", "cache-text", "cache-debug-format", "object-command"},
     "the text that ccache compares would not be the one that the compiler gets, or an object would hold its command"},
    {kCache,
     "",
     "scfa_every_target_takes",
     {"compile",
      "object-folders",
      "object-time",
      "<source>",
      "${PROJECT_SOURCE_DIR}",
      "<checkout>",
      "${_scfa_checkout}",
      "<build>",
      "${PROJECT_BINARY_DIR}"},
     "an object would name the folder of the checkout that compiled it first, and the debugger, coverage and __FILE__ "
     "of every other one would show that checkout's files"},

    // ---- The guard in the compiler's place ----
    {kCache,
     "",
     "foreach",
     {"_scfa_language", "C", "CXX", "OBJC", "OBJCXX"},
     "the sources of a language that is missing compile without the cache or without its guard"},
    {kCache,
     "",
     "set",
     {"CMAKE_${_scfa_language}_COMPILER_LAUNCHER",
      "*/compile.sh",
      "${PROJECT_BINARY_DIR}",
      "${_scfa_files}",
      "${SCFA_CCACHE}",
      "${_scfa_ccache_settings}"},
     "without cmake/options/compile/compile.sh a header that is saved during a compile leaves the object of its new "
     "text under the name "
     "of the old one. Without the settings the developer's own configuration decides"},
    {kCompile,
     "",
     "sh",
     {"prefix_command=${0##*/}", "path=${0%/*}"},
     "ccache would start the compiler itself, which reads the files once more, and one may have been saved meanwhile"},
    {kCompile,
     "",
     "sh",
     {"prefix_command_cpp=preprocess.sh"},
     "ccache would write the whole text of each source to the drive to compare it, more than 20 GB for one build"},
    {kCompile,
     "",
     "sh",
     {"SCFA_COMPILE_LLVM=$3", "SCFA_COMPILE_SDK=$4", "SCFA_COMPILE_CCACHE=$5"},
     "an object would name the folders of LLVM and the SDK on this computer, so no other one could take it from the "
     "cache, and cmake/options/compile/preprocess.sh would have no program for the digest"},
    {kCompile,
     "",
     "sh",
     {"tee", "/dev/fd/4", "*as_compiler", "--hash-file"},
     "the compiler has to get the same bytes as the digest, by one reading of the files"},
    {kCompile,
     "",
     "sh",
     {"read=0", "passed-on=0", "compiled=0", "$named;"},
     "ccache keeps the object unless this script fails. It has to when the text is not whole, or is not the one that "
     "names the object"},
    {kCompile,
     "",
     "sh",
     {"-ivfsoverlay", "$SCFA_COMPILE_FILES", "-main-file-name", "-"},
     "the compiler would open a file beside the text, one that #embed names, and the object would keep its old bytes"},
    {kCompile,
     "",
     "sh",
     {"*inc(bin|lude)*", "embeds=1"},
     "the assembler opens a file past the list of the compiler, and the object would keep its old bytes"},
    {kCompile,
     "",
     "sh",
     {"*$PWD/pgo/profile-*.profdata)"},
     "somebody may write to another profile while the compiler reads it, and its digest names the object"},
    {"cmake/options/pgo-names.cmake",
     "scfa_pgo_profile",
     "set",
     {"local", "${folder}/profile-${made}.profdata"},
     "a configure during a build would write to the profile that the compiler reads, and an object would be of the new "
     "one under the digest of the old one"},
    {"cmake/options/apply-settings.cmake",
     "",
     "scfa_pgo_profile",
     {"SCFA_PGO_PROFILE_USED"},
     "every object of the game would be compiled without the cache"},
    {kCache,
     "",
     "scfa_write_compile_files",
     {"${SCFA_PGO_PROFILE_USED}", "${PROJECT_BINARY_DIR}/${SCFA_PGO_NAMES_USED}"},
     "the compiler could not open the profile, and every object of the game would be compiled without the cache"},
    {"cmake/options/compile/compile-files.cmake",
     "scfa_write_compile_files",
     "set",
     {"ignored", "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/memory-ignored.txt"},
     "the compiler could not open the list, and every object of the memory tests would be compiled without the cache"},
    {kCompile,
     "",
     "sh",
     {"-fprofile-remapping-file=*)", "--ccache-skip"},
     "ccache refuses the option, and every object of the Android game would be compiled without the cache"},
    {"cmake/options/pgo-names.cmake",
     "scfa_pgo_profile",
     "string",
     {"MD5", "made", "${id} ${rules} ${CMAKE_CXX_COMPILER} ${CMAKE_CXX_COMPILER_VERSION} ${checkout}"},
     "with the folder of each checkout in the profile's name a second one would find nothing in the cache"},
    {kCompile,
     "",
     "sh",
     {"-fprofile-use=$PWD/pgo/profile-*)", "-fprofile-use=${1#-fprofile-use=$PWD/}"},
     "ccache counts the folder of the profile, and a second checkout would compile the whole game again"},
    {kCompile,
     "",
     "sh",
     {"-fcoverage-mapping", "object="},
     "clang counts the regions of a coverage report in the lines of the text, and the report would show other lines"},
    {kCache,
     "",
     "set",
     {"CMAKE_DISABLE_PRECOMPILE_HEADERS", "ON"},
     "nobody compares what is in a precompiled header, and it would be made for nothing: "
     "cmake/options/compile/compile.sh gives the "
     "compiler the whole text"},
    {kPreprocess,
     "",
     "sh",
     {"$SCFA_COMPILE_CCACHE", "--hash-file", "-"},
     "ccache compares only this digest of the source's text"},
    {kPreprocess,
     "",
     "sh",
     {"$digest", "$SCFA_COMPILE_TEXT"},
     "cmake/options/compile/compile.sh would not know which text names the object, and would keep none"},
    {kPreprocess,
     "",
     "sh",
     {"$status"},
     "when the compiler ends halfway, the digest is that of half a text, and other sources begin with the same half"},
    {kPreprocess,
     "",
     "sh",
     {"*0-9a-f*", "${#digest}"},
     "an empty answer, or a message in its place, would be the same digest for every source"},
    // ---- Windows: the program cmake/options/compile/compile.cpp, whose rules CompileProgramTests.cpp asks ----
    {kCache,
     "",
     "scfa_every_target_takes",
     {"compile", "object-folders", "object-time", "object-command", "<checkout>", "${prefix}"},
     "each object would hold its folder, its command or its time, so none could be compared with one that was made "
     "without the cache"},
    {kCache,
     "",
     "scfa_every_target_takes",
     {"compile", "object-toolchain", "<folder>", "${way}", "<name>", "${name}"},
     "each object would name the folders of LLVM, of Microsoft's library and of the SDK on this computer, so no other "
     "one could take it from the cache"},
    {kCache,
     "",
     "scfa_every_target_takes",
     {"link", "pdb-folder", "<source>", "${_scfa_checkout}"},
     "the linker would put the build folder before each name, so a debugger would find no source"},
    {kWindows,
     "",
     "set",
     {"SCFA_CHECKOUT_AS_COMPILED"},
     "the stored profile has the path of each source in its names. With another path than the compiler gets, functions "
     "are compiled as if nobody had measured them, and nothing tells"},
    {kCache,
     "",
     "set",
     {"CMAKE_${_scfa_language}_COMPILER_LAUNCHER", "${_scfa_program}", "${SCFA_CCACHE}", "${_scfa_ccache_settings}"},
     "without the program ccache refuses every source, and a header that is saved during a compile leaves the object "
     "of "
     "its new text under the name of the old one"},

    // ---- Which ccache ----
    {"cmake/cache/find-ccache.cmake",
     "scfa_find_ccache",
     "if",
     {"_version", "VERSION_LESS", "SCFA_CCACHE_OLDEST"},
     "an older ccache ignores a setting that it does not know, and says nothing"},
    {"cmake/cache/find-ccache.cmake",
     "scfa_find_ccache",
     "_scfa_ask_ccache",
     {"${_settings}", "recache=true", "prefix_command=", "prefix_command_cpp=", "-c"},
     "only a compile through ccache shows whether its cache can be written. Without it every compile would fail"},
  };

  TEST(
    CompilerCacheRules,
    NothingThatDecidesAnObjectIsLeftOut
  )
  {
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kNeeds);
    });
  }

  TEST(
    CompilerCacheRules,
    NothingThatDecidesAnObjectIsLeftOut_FindsEachWord
  )
  {
    ExpectEveryWordCounts(kNeeds);
  }

  constexpr const char* kSettings = "cmake/settings/compiler-cache.cmake";

  /** A setting of ccache, and what breaks when it has another value or stands there twice: ccache takes the last one.
   */
  struct Setting
  {
    const char* word;
    const char* system; ///< the only one that has it, or "" for all
    const char* why;
  };

  const std::vector<Setting> kSettingsOfCcache{
    {"direct_mode=false",
     "",
     "in direct mode ccache asks only whether the headers of last time are the same. A new header that hides one of "
     "them is not seen, and the object of the old code comes back"},
    {"depend_mode=false",
     "",
     "this mode, too, looks only at the headers of last time and misses a new one that hides another"},
    {"compiler_check=content",
     "",
     "by size and time two compilers look the same: Homebrew gives every build of a package the same times"},
    {"extra_files_to_hash=<compared>",
     "",
     "the libraries of the compiler, the SDK and the options of the cache would not count, and after an update of one "
     "of them the old objects come back"},
    {"ignore_options=", "", "an option that the developer's own configuration names there would not count"},
    {"ignore_headers_in_manifest=", "", "a header that the developer's own configuration names there would not count"},
    {"sloppiness=time_macros",
     "",
     "ccache leaves out every source with a precompiled header without it, nearly all of the engine's. Any further "
     "sloppiness lets something change that would not count, and this one is safe only because the time macros do not "
     "compile here"},
    {"stats_log=<record>", "", "the record of a build would not say what became of each source"},
    {"base_dir=<source>", "", "each checkout would compile everything for itself"},
    {"absolute_paths_in_stderr=true", "", "a message would name another checkout's files"},
    {"compiler=", "", "the developer's own configuration could name another compiler than the build has"},
    {"compiler_type=auto", "", "the developer's own configuration could name another compiler than the build has"},
    {"hard_link=false",
     "",
     "the object in the build folder would be the one in the cache, and a tool that changes it there changes it for "
     "every checkout"},
    {"hash_dir=false", "WINDOWS", "the folder of the build would count, which no object of clang-cl names"},
    {"namespace=scfa-re",
     "",
     "`scfa clean cache` empties this namespace. Without it the objects of other projects go, or none"},
  };

  /**
   * What ccache is started with on some system, and is not exactly the list above. A word more is one too:
   * prefix_command, prefix_command_cpp and path would start the compiler past the scripts that keep a wrong object out.
   */
  Breaches SettingsThatAreOthers(
    const Texts& texts
  )
  {
    Breaches breaches;
    std::set<std::string> asked;
    for (const Command& command : CommandsOf(texts, kCache)) {
      if (command.At(0) == "_scfa_ccache_settings" && command.name == "scfa_named_options") {
        for (const Word& word : command.words) {
          asked.insert(word.text);
        }
      } else if (command.At(0) == "_scfa_ccache_settings" || command.At(1) == "_scfa_ccache_settings") {
        breaches.push_back(
          {command.file,
           command.line,
           command.name + "(...) changes the settings beside the rows",
           "ccache takes the last value, so the one of the row, which keeps a wrong object out, counts no more",
           std::string("Write it into its row in ") + kSettings}
        );
      }
    }
    const std::set<std::string> systems{"WINDOWS", "LINUX", "MACOS", "ANDROID"};
    for (const std::string& system : systems) {
      std::multiset<std::string> has;
      for (const Command& row : CommandsOf(texts, R"(cmake/settings/compiler-cache\.cmake)")) {
        if (row.name != "scfa_setting" || !asked.contains(row.At(0))) {
          continue;
        }
        for (const auto& [its, word] : AnswersOf(row)) {
          if (its == system) {
            has.insert(word);
          }
        }
      }
      for (const Setting& setting : kSettingsOfCcache) {
        if (*setting.system != 0 && setting.system != system) {
          continue;
        }
        if (const auto found = has.find(setting.word); found != has.end()) {
          has.erase(found);
        } else {
          breaches.push_back(
            {kSettings,
             1,
             system + " has no " + setting.word,
             setting.why,
             "Put it back into its row. If ccache does the same in another way now, change the list in tests/launch"}
          );
        }
      }
      for (const std::string& word : has) {
        breaches.push_back(
          {kSettings,
           1,
           system + " has " + word + " as well",
           "ccache takes the last value, so one that keeps a wrong object out may count no more, or the compiler "
           "starts "
           "past the scripts that do so",
           "Leave it out. What cmake/options/compile/compile.sh gives stays there"}
        );
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    NoSettingUndoesAnother
  )
  {
    ExpectKept(SettingsThatAreOthers);
  }

  TEST(
    CompilerCacheRules,
    NoSettingUndoesAnother_FindsIt
  )
  {
    const auto plant =
      [](const std::string& file, const std::string& from, const std::string& to, const std::string& part) {
      ExpectFound(SettingsThatAreOthers, Planted(Checkout(), file, from, to), file, part);
    };
    const std::string own = "LINUX namespace=scfa-re";
    plant(kSettings, own, own + " direct_mode=true", "LINUX has direct_mode=true as well");
    plant(kSettings, own, own + " prefix_command_cpp=", "LINUX has prefix_command_cpp= as well");
    plant(kSettings, own, own + " namespace=scfa-re", "LINUX has namespace=scfa-re as well");
    plant(kSettings, "sloppiness=time_macros", "\"sloppiness=time_macros,locale\"", "has no sloppiness=time_macros");
    plant(kCache, "", "\nlist(APPEND _scfa_ccache_settings depend_mode=true)\n", "beside the rows");
    // Each setting, on each system that has it.
    const std::string& rows = Checkout().at(kSettings);
    for (const Setting& setting : kSettingsOfCcache) {
      int places = 0;
      for (const std::string system : {"WINDOWS", "LINUX", "MACOS", "ANDROID"}) {
        std::istringstream lines(rows);
        for (std::string line; std::getline(lines, line);) {
          const std::string words = line.substr(0, line.find_last_not_of(')') + 1) + " ";
          const std::size_t at = words.find(std::string(" ") + setting.word + " ");
          if (!line.starts_with("  " + system + " ") || at == std::string::npos) {
            continue;
          }
          ++places;
          std::string without = line;
          without.erase(at + 1, std::string(setting.word).size());
          plant(kSettings, line, without, system + " has no " + setting.word);
        }
      }
      EXPECT_EQ(places, *setting.system == 0 ? 4 : 1) << setting.word;
    }
  }

  /** Every script that runs in a compile is one of the files that ccache compares. */
  Breaches ScriptsThatDoNotCount(
    const Texts& texts
  )
  {
    std::set<std::string> known;
    int line = 0;
    for (const Command& command : CommandsOf(texts, kCache)) {
      if (command.name == "foreach" && command.Has(std::regex("^compile\\.sh$"))) {
        line = command.line;
        for (const Word& word : command.words) {
          known.insert("cmake/options/compile/" + word.text);
        }
      }
    }
    Breaches breaches;
    std::vector<std::string> scripts{kCompile};
    for (std::size_t index = 0; index < scripts.size(); ++index) {
      const std::string script = scripts[index]; // the list grows
      if (!known.contains(script)) {
        breaches.push_back(
          {kCache,
           line,
           script + " runs in a compile and is not in extra_files_to_hash",
           "after a mistake in it is corrected, the objects that it let in still come back",
           "Add its name to the foreach that fills _scfa_compared_files"}
        );
      }
      const auto text = texts.find(script);
      if (text == texts.end()) {
        continue;
      }
      static const std::regex name(R"([a-z][a-z-]*\.(cmake|sh)$)");
      for (const Command& command : CommandsOf({*text}, ".*")) {
        for (const Word& word : command.words) {
          if (
            std::smatch match; std::regex_search(word.text, match, name) &&
            std::ranges::find(scripts, "cmake/options/compile/" + match.str()) == scripts.end()
          ) {
            scripts.push_back("cmake/options/compile/" + match.str());
          }
        }
      }
    }
    return breaches;
  }

  /** An option in a row of cmake/settings/named.cmake that decides what is in an object, or which one is taken. */
  struct ObjectOption
  {
    const char* row;
    std::vector<std::string> systems;
    const char* word;
    const char* why;
  };

  const std::vector<std::string> kUnixes{"LINUX", "MACOS", "ANDROID"};
  constexpr const char* kFolders = "an object would name the folder of the checkout that compiled it first";

  const std::vector<ObjectOption> kObjectOptions{
    {"cache-text",
     kUnixes,
     "-frewrite-includes",
     "code that has only moved would get the object with its old lines and columns, and a debugger shows the wrong "
     "ones"},
    {"cache-text",
     kUnixes,
     "-fpch-preprocess",
     "the definitions on the command line are not in the text that ccache compares: without this another one finds "
     "the "
     "old object"},
    {"cache-debug-format",
     kUnixes,
     "-fdebug-default-version=4",
     "the fifth version of the debug information has a digest of each header, which a text does not give: the object "
     "would not be the one that the compiler makes of the files"},
    {"object-folders", kUnixes, "-ffile-prefix-map=<source>/=", kFolders},
    {"object-folders", kUnixes, "-ffile-prefix-map=<checkout>/=", kFolders},
    {"object-folders", kUnixes, "-ffile-prefix-map=<build>/=", kFolders},
    {"object-folders", {"WINDOWS"}, "/clang:-ffile-prefix-map=<checkout>=", kFolders},
    {"object-folders", {"WINDOWS", "LINUX", "MACOS", "ANDROID"}, "-ffile-compilation-dir=.", kFolders},
    {"object-time",
     kUnixes,
     "-U__DATE__",
     "with sloppiness=time_macros a source that uses it gets the time of another build. Without it none compiles"},
    {"object-time",
     kUnixes,
     "-U__TIME__",
     "with sloppiness=time_macros a source that uses it gets the time of another build. Without it none compiles"},
    {"object-time",
     kUnixes,
     "-U__TIMESTAMP__",
     "with sloppiness=time_macros a source that uses it gets the time of another build. Without it none compiles"},
    {"object-time", {"WINDOWS"}, "/Brepro", "each object would hold the time at which it was made"},
    {"object-command", {"WINDOWS"}, "-gno-codeview-command-line", "each object would hold its command"},
    {"pdb-folder",
     {"WINDOWS"},
     "/PDBSOURCEPATH:<source>",
     "the linker would put the build folder before each name, so a debugger would find no source"},
  };

  constexpr const char* kNamed = "cmake/settings/named.cmake";

  Breaches OptionsThatAreMissing(
    const Texts& texts
  )
  {
    std::set<std::string> has; // "<row> <system> <word>"
    for (const Command& row : CommandsOf(texts, R"(cmake/settings/named\.cmake)")) {
      for (const auto& [system, word] : AnswersOf(row)) {
        has.insert(row.At(0) + " " + system + " " + word);
      }
    }
    Breaches breaches;
    for (const ObjectOption& option : kObjectOptions) {
      for (const std::string& system : option.systems) {
        if (!has.contains(std::string(option.row) + " " + system + " " + option.word)) {
          breaches.push_back(
            {kNamed,
             1,
             std::string("the row ") + option.row + " has no " + option.word + " for " + system,
             option.why,
             "Put it back. If the compiler does the same in another way now, change the list in tests/launch"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    EachOptionOfTheObjectsStaysInItsRow
  )
  {
    ExpectKept(OptionsThatAreMissing);
  }

  TEST(
    CompilerCacheRules,
    EachOptionOfTheObjectsStaysInItsRow_FindsEach
  )
  {
    const std::string& text = Checkout().at(kNamed);
    for (const ObjectOption& option : kObjectOptions) {
      for (const std::string& system : option.systems) {
        const std::size_t row = text.find(std::string("scfa_setting(") + option.row + " ");
        const std::size_t line = text.find("\n  " + system + " ", row);
        const std::size_t word = text.find(option.word, line);
        ASSERT_NE(row, std::string::npos) << option.row;
        ASSERT_LT(word, text.find('\n', line + 1)) << option.row << " " << system << " " << option.word;
        const std::string whole = text.substr(row, word - row) + option.word;
        const std::string without = text.substr(row, word - row) + "x";
        ExpectFound(OptionsThatAreMissing, Planted(Checkout(), kNamed, whole, without), kNamed, option.word);
      }
    }
  }

  /** Each row whose options this file gives to the compiler is in the file that ccache compares. */
  Breaches RowsThatDoNotCount(
    const Texts& texts
  )
  {
    std::set<std::string> counted;
    std::vector<std::pair<std::string, int>> given;
    for (const Command& command : CommandsOf(texts, kCache)) {
      const bool writes = command.name == "scfa_write_rows" && command.At(0).ends_with("/ScfaObjectRows.txt");
      if (writes || (command.name == "scfa_every_target_takes" && command.At(0) == "compile")) {
        for (const Word& word : command.words) {
          if (word.text == "WITH") {
            break;
          }
          if (writes) {
            counted.insert(word.text);
          } else if (word.text != "compile") {
            given.emplace_back(word.text, command.line);
          }
        }
      }
    }
    Breaches breaches;
    for (const auto& [row, line] : given) {
      if (!counted.contains(row)) {
        breaches.push_back(
          {kCache,
           line,
           "the row " + row + " does not count",
           "ccache does not compare what each option says, so after a change of the row the old objects come back, in "
           "the "
           "simulation too",
           "Name it in the call of scfa_write_rows"}
        );
      }
    }
    if (given.empty()) {
      breaches.push_back(
        {kCache, 1, "no row goes to the compiler", "this look sees nothing", "Correct RowsThatDoNotCount"}
      );
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    EveryRowOfTheObjectsCounts
  )
  {
    ExpectKept(RowsThatDoNotCount);
  }

  TEST(
    CompilerCacheRules,
    EveryRowOfTheObjectsCounts_FindsOneThatDoesNot
  )
  {
    for (const std::string row : {"object-folders", "object-time", "object-command", "cache-text"}) {
      const std::string call = "scfa_write_rows(\"${PROJECT_BINARY_DIR}/CMakeFiles/ScfaObjectRows.txt\" ";
      const std::string& text = Checkout().at(kCache);
      const std::size_t at = text.find(call);
      ASSERT_NE(at, std::string::npos);
      const std::string whole = text.substr(at, text.find(')', at) - at);
      std::string without = whole;
      without.replace(without.find(row), row.size(), "x");
      ExpectFound(RowsThatDoNotCount, Planted(Checkout(), kCache, whole, without), kCache, "the row " + row);
    }
  }

  TEST(
    CompilerCacheRules,
    EveryScriptOfACompileCounts
  )
  {
    ExpectKept(ScriptsThatDoNotCount);
  }

  TEST(
    CompilerCacheRules,
    EveryScriptOfACompileCounts_FindsANewOne
  )
  {
    const Texts planted = Planted(Checkout(), kCompile, "", "\n. \"${0%/*}/new.sh\"\n");
    ExpectFound(ScriptsThatDoNotCount, planted, kCache, "cmake/options/compile/new.sh");
  }

  const std::vector<Never> kNevers{
    {R"((cmake|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)",
     "set|list|set_property|set_target_properties|target_.*",
     "_COMPILER_LAUNCHER|RULE_LAUNCH_COMPILE",
     R"(cmake/options/compile/compiler-cache\.cmake .*)",
     "a launcher takes the place of cmake/options/compile/compile.sh, and with it goes all that keeps a wrong object "
     "out",
     "Set launchers only in cmake/options/compile/compiler-cache.cmake",
     "set_target_properties(scfa_sim PROPERTIES CXX_COMPILER_LAUNCHER ccache)"},
    {R"(cmake/.*|CMakeLists\.txt|launch/.*|scfa(\.cmd)?)",
     ".*",
     R"(CCACHE_(SLOPPINESS|DIRECT|DEPEND|NODIRECT|COMPILERCHECK|IGNOREOPTIONS|EXTRAFILES|PCH_EXTSUM|BASEDIR)\b)",
     "",
     "the settings of ccache stand on its command line, where each one is explained. From the environment they would "
     "hold in one terminal and not in the next",
     "Set it in its row in cmake/settings/compiler-cache.cmake",
     "set(ENV{CCACHE_SLOPPINESS} pch_defines)"},
    {R"(cmake/options/compile/preprocess\.sh)",
     "sh",
     R"((^| )(tee|mktemp|sed|grep|head|tail|tr|awk|cut)( |$))",
     "",
     "a program between the compiler and the digest can give two texts one digest, or write the text to the drive",
     "Let the compiler write into `ccache --hash-file -` and nothing else",
     "tee text"},
    {R"(cmake/settings/tools\.cmake)",
     "scfa_tool",
     R"(^ALL ccache RELEASE ([0-3]\.|4\.([0-9]|1[0-3])( |$)|ANY))",
     "",
     "ccache before 4.14 does not know every setting that keeps a wrong object out, and says nothing about it",
     "Leave it at 4.14 or newer",
     "scfa_tool(ALL ccache RELEASE 4.9 FREE \"builds\" NEWEST github:ccache/ccache)"},
  };

  TEST(
    CompilerCacheRules,
    NothingGoesAroundTheGuard
  )
  {
    ExpectKept([](const Texts& texts) {
      return Found(texts, kNevers);
    });
  }

  TEST(
    CompilerCacheRules,
    NothingGoesAroundTheGuard_FindsEachWay
  )
  {
    ExpectEachIsFound({kNevers[0], kNevers[1]}, kPosix);
    ExpectEachIsFound({kNevers[2]}, kPreprocess);
    ExpectEachIsFound({kNevers[3]}, "cmake/settings/tools.cmake");
  }

  /** The cache is on before the first target: a target takes the launchers that are there when it is made. */
  Breaches TargetsBeforeTheCache(
    const Texts& texts
  )
  {
    static const std::regex target(
      "add_library|add_executable|add_subdirectory|scfa_(build_once|add_\\w+|target|test)"
    );
    const std::string todo =
      "Keep include(cmake/options/compile/compiler-cache.cmake) above the first target of the file";
    static const std::regex opens("if|foreach|while|block|function|macro");
    static const std::regex closes("end(if|foreach|while|block|function|macro)");
    int depth = 0;
    int parts = 0; // which have it on
    bool on = false;
    for (const Command& command : CommandsOf(texts, "CMakeLists\\.txt")) {
      depth += std::regex_match(command.name, opens) ? 1 : std::regex_match(command.name, closes) ? -1 : 0;
      on = on && !(command.name == "else" && depth == 1);
      if (command.name == "include" && command.Has(std::regex(R"(/compiler-cache\.cmake)"))) {
        on = true;
        ++parts;
      }
      if (!on && std::regex_match(command.name, target)) {
        return {
          {kPosix,
           command.line,
           command.name + "(" + command.At(0) + " ...) before the compiler cache",
           "a target takes the launchers that are set when it is made, so this one never uses the cache",
           todo}
        };
      }
    }
    if (parts == 2) {
      return {};
    }
    return {
      {kPosix,
       1,
       "no include(cmake/options/compile/compiler-cache.cmake)",
       "nothing is compiled through the cache",
       todo}
    };
  }

  TEST(
    CompilerCacheRules,
    IsOnBeforeTheFirstTarget
  )
  {
    ExpectKept(TargetsBeforeTheCache);
  }

  TEST(
    CompilerCacheRules,
    IsOnBeforeTheFirstTarget_FindsAnEarlierOne
  )
  {
    Texts planted = Checkout();
    std::string& text = planted[kPosix];
    text = "add_library(scfa_early INTERFACE)\n" + text;
    ExpectFound(TargetsBeforeTheCache, planted, kPosix, "scfa_early");
    text.clear();
    ExpectFound(TargetsBeforeTheCache, planted, kPosix, "no include");
  }

  // ---- Which builds use it ----

  /** On in every preset of the launch commands, off in every other: those make the builds that others get. */
  Breaches PresetsWithTheWrongCache(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    Breaches breaches;
    if (presets.launch.size() < 2) {
      breaches.push_back(
        {kPresets,
         1,
         "no preset is made from launch-base",
         "the launch commands have no build settings",
         "Let the presets of scfa-re inherit launch-base"}
      );
    }
    for (const auto& [name, preset] : presets.byName) {
      const std::string value = presets.Value(name, "SCFA_COMPILER_CACHE");
      const bool cached = presets.launch.contains(name);
      if (cached && value != "ON") {
        breaches.push_back(
          {kPresets,
           presets.LineOf(name),
           name + " has the compiler cache off",
           "every checkout and every new build folder compiles the engine again",
           "Let it inherit launch-base, and set SCFA_COMPILER_CACHE nowhere else"}
        );
      } else if (!cached && !value.empty() && value != "OFF") {
        breaches.push_back(
          {kPresets,
           presets.LineOf(name),
           name + " has the compiler cache on",
           "this preset is no launch command's, so it may make a build for players, which is made of "
           "nothing but its sources",
           "Leave it off here. A build of your own takes the presets of scfa-re"}
        );
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    IsOnInThePresetsOfTheLaunchCommandsOnly
  )
  {
    ExpectKept(PresetsWithTheWrongCache);
  }

  TEST(
    CompilerCacheRules,
    IsOnInThePresetsOfTheLaunchCommandsOnly_FindsBothMistakes
  )
  {
    const auto plant = [](const std::string& from, const std::string& to, const std::string& part) {
      ExpectFound(PresetsWithTheWrongCache, Planted(Checkout(), kPresets, from, to), kPresets, part);
    };
    const std::string record = "\"SCFA_MODE\": \"RECORD\""; // the first one is not for the commands
    plant("\"SCFA_COMPILER_CACHE\": \"ON\"", "\"SCFA_COMPILER_CACHE\": \"OFF\"", "has the compiler cache off");
    plant(record, "\"SCFA_COMPILER_CACHE\": \"ON\", " + record, "has the compiler cache on");
  }

  /** No workflow, and no script that makes a release, uses the cache or a preset that has it. */
  Breaches ReleasesFromTheCache(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    std::string names = "SCFA_(COMPILER|LINKER)_CACHE(?!=OFF)";
    for (const std::string& preset : presets.launch) {
      names += "|" + preset + "(?![A-Za-z0-9-])";
    }
    const std::regex wrong(names);
    static const std::regex files(
      R"(\.github/workflows/(nightly|replay|parity)-.*|tools/(release|linux)/.*|cmake/base/toolchains/.*)"
    );
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!std::regex_match(file, files)) {
        continue;
      }
      std::istringstream lines(text);
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        const std::string code = line.substr(0, line.find('#'));
        if (std::smatch match; std::regex_search(code, match, wrong)) {
          breaches.push_back(
            {file,
             number,
             match.str() + " in a build that is not a developer's own",
             "what players get, and what a check compares with it, is compiled from its sources and "
             "nothing else",
             "Take a preset that is not made from launch-base"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    NoReleaseOrWorkflowUsesIt
  )
  {
    ExpectKept(ReleasesFromTheCache);
  }

  TEST(
    CompilerCacheRules,
    NoReleaseOrWorkflowUsesIt_FindsBothWays
  )
  {
    const std::string file = ".github/workflows/nightly-release.yml";
    for (const char* const step : {"cmake --preset macos-arm64-play", "cmake --preset x -DSCFA_COMPILER_CACHE=ON"}) {
      ExpectFound(
        ReleasesFromTheCache,
        Planted(Checkout(), file, "", std::string("\n      - run: ") + step + "\n"),
        file,
        "in a build that is not a developer's own"
      );
    }
  }

  /** Off unless a preset asks for it. */
  Breaches DefaultOfTheCache(
    const Texts& texts
  )
  {
    for (const Command& command : CommandsOf(texts, kCache)) {
      if (command.name == "option" && command.At(0) == "SCFA_COMPILER_CACHE" && command.At(2) == "OFF") {
        return {};
      }
    }
    return {
      {kCache,
       1,
       "SCFA_COMPILER_CACHE is not OFF by default",
       "a build for players would use the cache without anybody asking for it",
       "Keep option(SCFA_COMPILER_CACHE ... OFF). The presets of scfa-re turn it on"}
    };
  }

  TEST(
    CompilerCacheRules,
    IsOffByDefault
  )
  {
    ExpectKept(DefaultOfTheCache);
  }

  TEST(
    CompilerCacheRules,
    IsOffByDefault_FindsAnotherDefault
  )
  {
    ExpectFound(
      DefaultOfTheCache, Planted(Checkout(), kCache, "is installed\" OFF)", "is installed\" ON)"), kCache, "not OFF"
    );
  }

  // ---- The sources ----

  /** A definition that holds a folder of the checkout makes another object of every source that gets it. */
  Breaches DefinitionsWithAFolder(
    const Texts& texts
  )
  {
    static const std::regex wide("target_compile_definitions|add_compile_definitions|add_definitions");
    // The large targets, whose objects are worth it. A small one that somebody adds may do as it likes.
    static const std::regex large(R"(scfa_(sim|client|client_objs)|mbed\w*|\$\{.*)");
    static const std::regex folder(R"((PROJECT|CMAKE|CMAKE_CURRENT)_(SOURCE|BINARY|LIST)_DIR\}|SCFA_[A-Z_]*_DIR\})");
    Breaches breaches;
    for (const Command& command : CommandsOf(texts, R"(cmake/.*(\.cmake|CMakeLists\.txt)|tests/(setup|launch)/.*)")) {
      const bool all = command.name != "target_compile_definitions";
      if (
        std::regex_match(command.name, wide) && command.Has(folder) && (all || std::regex_match(command.At(0), large))
      ) {
        breaches.push_back(
          {command.file,
           command.line,
           command.name + "(" + command.At(0) + " ...) with a folder of this checkout",
           "every source of the target is compiled with it, so no other checkout finds any of its "
           "objects in the cache",
           "Give it to the source that reads it: set_property(SOURCE <file> APPEND PROPERTY "
           "COMPILE_DEFINITIONS ...)"}
        );
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    AFolderOfTheCheckoutIsDefinedOnlyForItsReader
  )
  {
    ExpectKept(DefinitionsWithAFolder);
  }

  TEST(
    CompilerCacheRules,
    AFolderOfTheCheckoutIsDefinedOnlyForItsReader_FindsAWholeTarget
  )
  {
    const std::string planted =
      "\ntarget_compile_definitions(scfa_sim PRIVATE \"A=\\\"${PROJECT_SOURCE_DIR}/a\\\"\")\n";
    const char* const file = "cmake/programs/server.cmake";
    ExpectFound(DefinitionsWithAFolder, Planted(Checkout(), file, "", planted), file, "scfa_sim");
  }

#if !SCFA_PLATFORM_WINDOWS // which compiles without cmake/options/compile/compile.sh
  // Whoever goes back to compiling the files themselves loses the first and the second case: the compiler must get the
  // text whose digest names the object, and see no other file.
  TEST(
    CompilerCacheRules,
    TheCompilerGetsTheTextThatNamesTheObject
  )
  {
    std::ifstream list(kSource / "cmake/options/compile/compile-files.json.in");
    std::string files;
    for (std::string line; std::getline(list, line);) {
      files += line;
    }
    EXPECT_TRUE(files.contains(R"("redirecting-with": "redirect-only")"))
      << "the compiler would open the files that the list leaves out, and an object would keep the old bytes of one";
    const std::string got = "the compiler sees only the text\nit reads: ";
    EXPECT_EQ(
      Output("sh \"" + (kSource / "tests/launch/compile.sh").generic_string() + "\""),
      "the same text:\n" + got + "int a;\nkept\n" +                  //
        "saved meanwhile:\n" + got + "int b;\nnot kept\n" +          //
        "half a text:\n" + got + "int a;\nnot kept\n" +              //
        "a mistake:\nnot kept\n" +                                   // the compiler of the files says what is wrong
        "a word like it:\n" + got + "// list.includesText\nkept\n" + //
        "an embedded file:\n" + got +
        "asm(\"."
        "incbin x\");\nnot kept\n" // in two parts, or this file is never kept
    ) << "In the simulation an object of other code than its name says is a desync with every other player "
         "(docs/reference/SWITCHES.md, \"A file that is saved during a compile\").";
  }

  /**
   * The definitions in <commands>, a compile_commands.json, that hold the path of <build> and stand in the commands of
   * more than two files of a target: a line "<target> <definition>" for each.
   */
  std::string SharedNamesOfTheBuildFolder(
    std::istream& commands,
    const std::string& build
  )
  {
    std::map<std::string, int> files;
    for (std::string line; std::getline(commands, line);) {
      const std::size_t folder = line.find("CMakeFiles/");
      const std::size_t end = line.find(".dir/", folder == std::string::npos ? 0 : folder);
      if (!line.contains("\"command\": ") || folder == std::string::npos || end == std::string::npos) {
        continue;
      }
      const std::string target = line.substr(folder + 11, end - folder - 11);
      for (std::size_t at = line.find(" -D"); at != std::string::npos; at = line.find(" -D", at + 3)) {
        const std::string one = line.substr(at + 3, line.find(" -", at + 3) - at - 3);
        if (one.contains("=") && one.contains(build)) {
          ++files[target + " " + one.substr(0, one.find('='))];
        }
      }
    }
    std::string shared;
    for (const auto& [name, count] : files) {
      if (count > 2) {
        shared += name + "\n";
      }
    }
    return shared;
  }

  // Each job of the workflows builds in a folder of its own. With its path in their commands, some 60 files of the
  // tests were compiled again in each run of the job for the quick tests, whatever lay in the cache.
  TEST(
    CompilerCacheRules,
    OnlyTheFileThatAsksNamesTheBuildFolder
  )
  {
    std::ifstream commands(std::string(SCFA_TEST_BUILD) + "/compile_commands.json");
    ASSERT_TRUE(commands);
    EXPECT_EQ(SharedNamesOfTheBuildFolder(commands, SCFA_TEST_BUILD), "")
      << "Give the definition to the file that uses it: scfa_test_file in cmake/base/marks/test.cmake, or "
         "set_property(SOURCE ...).";
  }

  TEST(
    CompilerCacheRules,
    OnlyTheFileThatAsksNamesTheBuildFolder_FindsAnother
  )
  {
    const auto said = [](const int files, const std::string& definition) {
      std::string all;
      for (int i = 0; i < files; ++i) {
        all += R"(  "command": "clang++ -DNDEBUG )" + definition + " -Isrc -o CMakeFiles/one_tests.dir/" +
          std::to_string(i) + ".cpp.o -c x.cpp\",\n";
      }
      std::istringstream commands(all);
      return SharedNamesOfTheBuildFolder(commands, "/b/job");
    };
    EXPECT_EQ(said(3, R"(-DWHERE=\\\"/b/job/x\\\")"), "one_tests WHERE\n");
    EXPECT_EQ(said(2, R"(-DWHERE=\\\"/b/job/x\\\")"), "");
    EXPECT_EQ(said(3, R"(-DWHERE=\\\"/b/other/x\\\")"), "");
    EXPECT_EQ(said(3, "-I/b/job/x"), "");
  }

  /** The command that compiles <source> in this build, from the compiler on, without the object and the source last. */
  std::string CompileCommand(
    const std::string& source
  )
  {
    std::ifstream commands(std::string(SCFA_TEST_BUILD) + "/compile_commands.json");
    std::string command;
    for (std::string line; std::getline(commands, line);) {
      if (line.contains("\"command\": ")) {
        command = line;
      } else if (line.contains("\"file\": ") && line.contains("/" + source + "\"")) {
        command = command.substr(command.find(": \"") + 3);
        command.resize(command.rfind('"'));
        command = std::regex_replace(command, std::regex(R"(\\(.))"), "$1");
        // What the cache's builds have not: a launcher before the compiler, and a precompiled header.
        if (const std::size_t launcher = command.find(" namespace=scfa-re "); launcher != std::string::npos) {
          command.erase(0, launcher + 19);
        }
        const std::size_t file = line.find(": \"") + 3;
        const std::string options = std::regex_replace(
          command,
          std::regex(
            R"( -Winvalid-pch| -Xclang -include(-pch)? -Xclang \S+| -include \S*cmake_pch\S*| -[oc] \S+| -M\S*( [^- ]\S*)?)"
          ),
          ""
        );
        return options + " %options% \"" + line.substr(file, line.rfind('"') - file) + "\"";
      }
    }
    return "";
  }

  // Whoever changes how the cache compiles sees here, on each system and in each way to build, whether an object of
  // the text is still the one of the files.
  TEST(
    CompilerCacheRules,
    TheObjectOfTheTextIsTheOneOfTheFiles
  )
  {
    struct Case
    {
      std::string source;
      std::string options;
      std::future<std::string> got;
    };
    const char* const small = "src/moho/math/Vector3f.cpp";
    std::vector<Case> cases;
    for (const char* const source :
         {"src/scfa/core/algorithms/Cluster.cpp",
          "src/legacy/math/Libm.cpp",
          "src/moho/task/CTaskThread.cpp",
          "src/moho/math/MathReflection.cpp",
          "dependencies/zlib/adler32.c"}) {
      cases.push_back({source, "", {}});
    }
    for (const char* const kind : {"-g", "-fsanitize=address -g", "-fsanitize=thread -g", "-fsanitize=undefined -g"}) {
      cases.push_back({small, kind, {}});
    }
    const std::string profile = SCFA_TEST_PROFILE; // the one of the list
    cases.push_back({small, "-fno-profile-instr-generate -w -fprofile-use=" + profile, {}});
    for (Case& one : cases) {
      std::string command = CompileCommand(one.source);
      ASSERT_FALSE(command.empty()) << one.source << " is not in " SCFA_TEST_BUILD "/compile_commands.json";
      // A build for coverage goes without the cache (cmake/options/compile/compile.sh), as its counters and regions
      // name the text. Here it stands for the build without them.
      const std::string counters =
        command.contains(" -fcoverage-mapping ") ? "-fno-coverage-mapping -fno-profile-instr-generate " : "";
      const std::string options = counters + "-frewrite-includes -fdebug-default-version=4 -gno-record-command-line " +
        (one.options.empty() ? "" : "-fno-sanitize=all " + one.options);
      command.replace(command.find("%options%"), 9, options);
      const std::string script = (kSource / "tests/launch/same-object.sh").generic_string();
      const std::string run = "cd \"" SCFA_TEST_BUILD "\" && SCFA_COMPILE_FILES=\"" SCFA_TEST_COMPILE_FILES
                              "\" SCFA_COMPILE_LLVM=\"" SCFA_TEST_LLVM "\" SCFA_COMPILE_SDK=\"" SCFA_TEST_SDK
                              "\" sh \"" +
        script + "\" " + command;
      one.got = std::async(std::launch::async, Output, run);
    }
    for (Case& one : cases) {
      EXPECT_EQ(one.got.get(), "the same object\n")
        << one.source << " " << one.options
        << "\nccache would hand out an object that the compiler does not make of the "
        << "files (docs/reference/SWITCHES.md, \"A file that is saved during a compile\"). A way to build for which "
           "that cannot "
        << "be helped goes without the cache, as the one for coverage does in cmake/options/compile/compile.sh.";
    }
  }
#endif
} // namespace
