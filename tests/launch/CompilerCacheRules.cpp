// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The compiler cache (cmake/options/compile/compiler-cache.cmake) never gives an object of other code. In the
// simulation such an object is a desync with every other player, and nothing in the build would tell. What ccache then
// does with these settings: tests/launch/compiler-cache.cmake.
#include "Rules.h"

namespace
{
  using namespace rules;

  constexpr const char* kCache = "cmake/options/compile/compiler-cache.cmake";
  constexpr const char* kRoot = "CMakeLists.txt"; ///< one part for Windows, one for the others

  /**
   * What decides which object is taken. One row for each setting, option and check, so that a failure says what it is
   * for. https://ccache.dev/manual/latest.html#_configuration_options
   */
  const std::vector<Need> kNeeds{
    // ---- ccache's settings: the rows that it is started with. What is in them: SettingsThatAreOthers below ----
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-reads-all"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-knows-the-compiler"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-counts-all"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-time-macros"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-account"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-names"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-runs-the-compiler"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-own-files"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "cache", "cache-of-its-own"},
     "its settings stand in cmake/settings/compiler-cache.cmake, and only this call gives them to ccache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_place", "cache", "cache-of-its-kind"},
     "the objects of one kind of build would lie in the one folder of all kinds, and a build of another kind "
     "would push them out"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_place", "<folder>", "${_scfa_folder}", "<limit>", "${_scfa_limit}"},
     "the folder and the limit of this kind would not be the ones that "
     "cmake/cache/compiled-objects-by-kind.cmake gives it"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_folder_of_compiled_objects",
     {"_scfa_folder", "_scfa_limit", "${_scfa_ccache}"},
     "no kind of build would get a folder of its own, with its share of the limit of them all"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_find_ccache",
     {"_scfa_ccache", "_scfa_no_ccache"},
     "ccache would not be there to ask for the folder and the limit of this kind"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_find_ccache",
     {"_scfa_ccache",
      "_scfa_no_ccache",
      "${CMAKE_CXX_COMPILER}",
      "${PROJECT_BINARY_DIR}/CMakeFiles",
      "${_scfa_ccache_place}",
      "${_scfa_ccache_settings}"},
     "the empty compile would not show whether ccache takes the folder of this kind with its settings"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_named_options",
     {"_scfa_ccache_settings", "<compared>", "${_scfa_compared}", "<source>", "${PROJECT_SOURCE_DIR}"},
     "the libraries of the compiler, the SDK and this file's own options would not count, or each checkout would "
     "compile everything for itself"},

    // ---- What counts as the compiler does ----
    {kCache,
     "scfa_prepare_compiler_cache",
     "set",
     {"_scfa_rows", "*/ScfaObjectRows.txt"},
     "ccache compares that -ffile-prefix-map is there and not what it says, so after a change of the row the old "
     "objects come back"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "_scfa_files_that_ccache_counts",
     {"_scfa_compared", "${_scfa_rows}", "${_scfa_compiler_files}"},
     "the rows, the folders that this file gives them and the libraries of the compiler would not count"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_write_rows",
     {"${_scfa_rows}", "WITH", "${_scfa_meaning}"},
     "a map from another folder would not count: ccache compares only that -ffile-prefix-map is there"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "_scfa_meaning_of_folders",
     {"_scfa_meaning", "${_scfa_folders}"},
     "what counts would be other folders than those that the compiler gets"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_files_beside_the_compiler",
     {"_scfa_beside", "${_scfa_driver}", "${_scfa_sdk}"},
     "the libraries of a C compiler from another folder would not count"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "set",
     {"_scfa_sdk", "${CMAKE_OSX_SYSROOT}"},
     "another SDK of macOS would not count, and its version is in every object"},
    {kCache,
     "scfa_files_beside_the_compiler",
     "foreach",
     {"library", "libLLVM", "libclang-cpp"},
     "a clang from a package of LLVM keeps its code in these libraries, so an update of them alone changes objects"},
    {kCache,
     "scfa_files_beside_the_compiler",
     "file",
     {"GLOB", "of_library", "*/lib/${library}*.dylib", "*/lib/${library}*.so*", "*/bin/${library}*.dll"},
     "a clang from a package of LLVM keeps its code in these libraries, so an update of them alone changes objects"},
    {kCache,
     "scfa_files_beside_the_compiler",
     "list",
     {"APPEND", "found", "${of_library}"},
     "a clang from a package of LLVM keeps its code in these libraries, so an update of them alone changes objects"},
    {kCache,
     "scfa_files_beside_the_compiler",
     "file",
     {"GLOB", "found", "*_ignorelist.txt"},
     "what the sanitizers leave out is in these lists, and in no command"},
    {kCache,
     "scfa_files_beside_the_compiler",
     "list",
     {"APPEND", "found", "${sdk}/SDKSettings.json"},
     "another SDK has other headers, and every object holds its version"},

    // ---- The options that go with it. What is in the rows: OptionsThatAreMissing below ----
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_every_target_takes",
     {"compile", "cache-text"},
     "the text that ccache compares would not hold every definition, space and comment"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "set",
     {"_scfa_folders",
      "<source>",
      "${PROJECT_SOURCE_DIR}",
      "<checkout>",
      "${_scfa_checkout}",
      "<build>",
      "${PROJECT_BINARY_DIR}"},
     "an object would name the folder of the checkout that compiled it first"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_every_target_takes",
     {"compile", "object-folders", "object-time", "object-command", "WITH", "${_scfa_folders}"},
     "an object would name the folder of the checkout that compiled it first, by itself or by its command, and the "
     "debugger, coverage and __FILE__ of every other one would show that checkout's files"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "scfa_every_target_takes",
     {"link", "pdb-folder", "<source>", "${_scfa_checkout}"},
     "the linker would put the build folder before each name, so a debugger would find no source"},

    // ---- ccache in the compiler's place ----
    {kCache,
     "scfa_prepare_compiler_cache",
     "foreach",
     {"_scfa_language", "C", "CXX", "OBJC", "OBJCXX"},
     "the sources of a language that is missing compile without the cache"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "set",
     {"CMAKE_${_scfa_language}_COMPILER_LAUNCHER",
      "${SCFA_CCACHE}",
      "${_scfa_ccache_place}",
      "${_scfa_ccache_settings}"},
     "without the settings the developer's own configuration decides which object is taken"},
    {kCache,
     "scfa_prepare_compiler_cache",
     "set",
     {"CMAKE_DISABLE_PRECOMPILE_HEADERS", "ON"},
     "a precompiled header names the folder of its checkout, so another one would find no object that was made with "
     "it"},

    // ---- The profile and the resources, which ccache does not look at by itself ----
    {"cmake/options/pgo-names.cmake",
     "scfa_pgo_profile",
     "set",
     {"local", "${folder}/${name}"},
     "a configure during a build would write to the profile that the compiler reads, and an object would be of the "
     "new "
     "one under the digest of the old one"},
    {"cmake/options/pgo-names.cmake",
     "scfa_name_of_pgo_profile",
     "string",
     {"MD5", "made", "${id} ${rules} ${CMAKE_CXX_COMPILER_VERSION} ${target}"},
     "the name must follow the profile, compiler and target while allowing two checkouts to share it"},
    {"cmake/options/pgo-names.cmake",
     "scfa_pgo_profile",
     "if",
     {"NOT", "asked", "STREQUAL", "${name} ${CMAKE_CXX_COMPILER}"},
     "another compiler of the same release would never be asked whether it finds the counts of the profile"},
    {"cmake/options/apply-settings.cmake",
     "",
     "scfa_pgo_profile",
     {"SCFA_PGO_PROFILE_USED"},
     "the game would be compiled with the stored profile itself, whose names do not fit this checkout"},
    {"cmake/base/toolchains/windows-clang-common.cmake",
     "scfa_windows_toolchain",
     "set",
     {"CMAKE_DEPFILE_FLAGS_RC", "--use-temp-file *", "*=<DEP_TARGET> *"},
     "on a Windows host Ninja finds no list of what a resource reads, and an icon that changes stays the old one"},

    // ---- Which ccache ----
    {"cmake/cache/find-ccache.cmake",
     "scfa_find_ccache",
     "if",
     {"_version", "VERSION_LESS", "SCFA_CCACHE_OLDEST"},
     "an older ccache ignores a setting that it does not know, and says nothing"},
    {"cmake/cache/find-ccache.cmake",
     "scfa_find_ccache",
     "_scfa_ask_ccache",
     {"${_settings}", "prefix_command=", "prefix_command_cpp=", "recache=true", "${_probe}"},
     "only a compile through ccache shows whether its cache can be written. Without it every compile would fail"},
    {"cmake/cache/find-ccache.cmake",
     "scfa_find_ccache",
     "_scfa_ask_ccache",
     {"${_settings}", "stats_log=${_source}.log", "${_probe}"},
     "ccache lets every compile go past it when it cannot read a file that counts, and tells nobody"},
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

  /**
   * A setting of ccache, and what breaks when it has another value or stands there twice: ccache takes the last one.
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
    {"prefix_command=",
     "",
     "another program would stand before the compiler in the real compiles only, not in the probe which clears it: "
     "an object could come from the cache of a compile without that program"},
    {"prefix_command_cpp=", "", "the same for the C++ compiler: another program before it in the real compiles only"},
    {"sloppiness=time_macros",
     "",
     "ccache leaves out every source with a precompiled header without it, nearly all of the engine's. Any further "
     "sloppiness lets something change that would not count, and this one is safe only because the time macros do not "
     "compile here"},
    {"stats_log=<record>", "", "the record of a build would not say what became of each source"},
    {"base_dir=<source>", "", "each checkout would compile everything for itself"},
    {"hash_dir=false",
     "",
     "the folder of the build would count, although no object names it: each checkout would compile everything for "
     "itself"},
    {"absolute_paths_in_stderr=true", "", "a message would name another checkout's files"},
    {"compiler=", "", "the developer's own configuration could name another compiler than the build has"},
    {"compiler_type=auto", "", "the developer's own configuration could name another compiler than the build has"},
    {"hard_link=false",
     "",
     "the object in the build folder would be the one in the cache, and a tool that changes it there changes it for "
     "every checkout"},
    {"namespace=scfa-re",
     "",
     "`scfa clean cache` empties this namespace. Without it the objects of other projects go, or none"},
    {"cache_dir=<folder>",
     "",
     "the objects of every kind of build would lie in the one folder that ccache has by itself, and one kind "
     "would push out the objects of another"},
    {"max_size=<limit>Ki",
     "",
     "a folder of one kind would have no limit of its own, so one kind alone could take the whole limit of "
     "them all"},
  };

  /**
   * What ccache is started with on some system, and is not exactly the list above. A word more is one too:
   * prefix_command, prefix_command_cpp and path would put another program before the compiler or in its place.
   */
  Breaches SettingsThatAreOthers(
    const Texts& texts
  )
  {
    Breaches breaches;
    std::set<std::string> asked;
    for (const Command& command : CommandsOf(texts, kCache)) {
      const bool place = command.At(0) == "_scfa_ccache_place";
      // `set(_scfa_ccache_place "")` only says ccache's own settings name the folder, until the row fills it.
      const bool emptyPlace = command.name == "set" && place && command.At(1).empty();
      if ((command.At(0) == "_scfa_ccache_settings" || place) && command.name == "scfa_named_options") {
        for (const Word& word : command.words) {
          asked.insert(word.text);
        }
      } else if (
        !emptyPlace &&
        (command.At(0) == "_scfa_ccache_settings" || command.At(1) == "_scfa_ccache_settings" || place ||
         command.At(1) == "_scfa_ccache_place")
      ) {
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
           "ccache takes the last value, so one that keeps a wrong object out may count no more, or another program "
           "runs in the place of the compiler",
           "Leave it out, or give it a row of its own and its line in the list in tests/launch"}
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
    plant(kCache, "", "\nlist(APPEND _scfa_ccache_place cache_dir=/elsewhere)\n", "beside the rows");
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

  /**
   * An option in a row of cmake/settings/named.cmake that decides what is in an object, or which one is taken.
   */
  struct ObjectOption
  {
    const char* row;
    std::vector<std::string> systems;
    const char* word;
    const char* why;
  };

  const std::vector<std::string> kSystems{"WINDOWS", "LINUX", "MACOS", "ANDROID"};
  constexpr const char* kFolders = "an object would name the folder of the checkout that compiled it first";

  const std::vector<ObjectOption> kObjectOptions{
    {"cache-text",
     kSystems,
     "-frewrite-includes",
     "code that has only moved would get the object with its old lines and columns, and a debugger shows the wrong "
     "ones"},
    {"cache-text",
     kSystems,
     "-fpch-preprocess",
     "the definitions on the command line are not in the text that ccache compares: without this another one finds "
     "the "
     "old object"},
    {"object-folders", kSystems, "-ffile-prefix-map=<source>/=", kFolders},
    {"object-folders", kSystems, "-ffile-prefix-map=<checkout>/=", kFolders},
    {"object-folders", kSystems, "-ffile-prefix-map=<build>/=", kFolders},
    {"object-folders", kSystems, "-ffile-compilation-dir=.", kFolders},
    {"coverage",
     kSystems,
     "-fcoverage-compilation-dir=.",
     "ccache counts the folder of the build into the key of a coverage object, and no other checkout finds it"},
    {"object-time",
     kSystems,
     "-U__DATE__",
     "with sloppiness=time_macros a source that uses it gets the time of another build. Without it none compiles"},
    {"object-time",
     kSystems,
     "-U__TIME__",
     "with sloppiness=time_macros a source that uses it gets the time of another build. Without it none compiles"},
    {"object-time",
     kSystems,
     "-U__TIMESTAMP__",
     "with sloppiness=time_macros a source that uses it gets the time of another build. Without it none compiles"},
    {"object-command", {"WINDOWS"}, "-gno-codeview-command-line", "each object would hold its command"},
    {"pdb-folder",
     {"WINDOWS"},
     "-Wl,-Xlink=/pdbsourcepath:<source>",
     "the linker would put the build folder before each name, so a debugger would find no source"},
  };

  constexpr const char* kNamed = "cmake/settings/named.cmake";

  Breaches OptionsThatAreMissing(
    const Texts& texts
  )
  {
    std::map<std::string, std::string> has; // "<row> <system> <word>" -> the file of its row
    for (const Command& row : CommandsOf(texts, R"(cmake/settings/(named|diagnose)\.cmake)")) {
      for (const auto& [system, word] : AnswersOf(row)) {
        has[row.At(0) + " " + system + " " + word] = row.file;
      }
    }
    Breaches breaches;
    for (const ObjectOption& option : kObjectOptions) {
      for (const std::string& system : option.systems) {
        const std::string key = std::string(option.row) + " " + system + " " + option.word;
        if (!has.contains(key)) {
          std::string file = kNamed;
          for (const auto& [known, known_file] : has) {
            if (known.starts_with(std::string(option.row) + " ")) {
              file = known_file;
              break;
            }
          }
          breaches.push_back(
            {file,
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
    const std::string& named_text = Checkout().at(kNamed);
    const std::string& diagnose_text = Checkout().at("cmake/settings/diagnose.cmake");
    for (const ObjectOption& option : kObjectOptions) {
      const std::string& text =
        named_text.contains(std::string("scfa_setting(") + option.row + " ") ? named_text : diagnose_text;
      const char* file = &text == &named_text ? kNamed : "cmake/settings/diagnose.cmake";
      for (const std::string& system : option.systems) {
        const std::size_t row = text.find(std::string("scfa_setting(") + option.row + " ");
        const std::size_t line = text.find("\n  " + system + " ", row);
        const std::size_t word = text.find(option.word, line);
        ASSERT_NE(row, std::string::npos) << option.row;
        ASSERT_LT(word, text.find('\n', line + 1)) << option.row << " " << system << " " << option.word;
        const std::string whole = text.substr(row, word - row) + option.word;
        const std::string without = text.substr(row, word - row) + "x";
        ExpectFound(OptionsThatAreMissing, Planted(Checkout(), file, whole, without), file, option.word);
      }
    }
  }

  /**
   * Each row whose options this file gives to the compiler is in the file that ccache compares.
   */
  Breaches RowsThatDoNotCount(
    const Texts& texts
  )
  {
    std::set<std::string> counted;
    std::vector<std::pair<std::string, int>> given;
    for (const Command& command : CommandsOf(texts, kCache)) {
      const bool writes = command.name == "scfa_write_rows" && command.At(0) == "${_scfa_rows}";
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
      const std::string call = "scfa_write_rows(\"${_scfa_rows}\" ";
      const std::string& text = Checkout().at(kCache);
      const std::size_t at = text.find(call);
      ASSERT_NE(at, std::string::npos);
      const std::string whole = text.substr(at, text.find(')', at) - at);
      std::string without = whole;
      without.replace(without.find(row), row.size(), "x");
      ExpectFound(RowsThatDoNotCount, Planted(Checkout(), kCache, whole, without), kCache, "the row " + row);
    }
  }

  const std::vector<Never> kNevers{
    {R"((cmake|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)",
     "set|list|set_property|set_target_properties|target_.*",
     "_COMPILER_LAUNCHER|RULE_LAUNCH_COMPILE",
     R"(cmake/options/compile/compiler-cache\.cmake .*)",
     "a launcher takes the place of ccache with its settings, and with them goes all that keeps a wrong object out",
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
    ExpectEachIsFound({kNevers[0], kNevers[1]}, kRoot);
    ExpectEachIsFound({kNevers[2]}, "cmake/settings/tools.cmake");
  }

  /**
   * The cache is on before the first target: a target takes the launchers that are there when it is made.
   */
  Breaches TargetsBeforeTheCache(
    const Texts& texts
  )
  {
    struct Branch
    {
      bool incoming;
      bool earlierArms = true;
      bool hasElse = false;
    };
    std::vector<Branch> branches;
    const std::string todo = "Keep scfa_prepare_compiler_cache() of cmake/options/compile/compiler-cache.cmake above "
                             "the first target of the file";
    int parts = 0; // which have it on
    bool on = false;
    const auto root = texts.find(kRoot);
    const Commands commands = root == texts.end() ? Commands{} : ReadCMake(root->first, root->second);
    for (const Command& command : commands) {
      if (command.name == "if") {
        branches.push_back({on});
      } else if ((command.name == "else" || command.name == "elseif") && !branches.empty()) {
        Branch& branch = branches.back();
        branch.earlierArms = branch.earlierArms && on;
        branch.hasElse = command.name == "else";
        on = branch.incoming;
      } else if (command.name == "endif" && !branches.empty()) {
        const Branch branch = branches.back();
        branches.pop_back();
        on = on && branch.earlierArms && (branch.hasElse || branch.incoming);
      } else if (command.name == "scfa_prepare_compiler_cache") {
        on = true;
        ++parts;
      }
      const auto& name = command.name;
      if (
        !on &&
        (name == "add_library" || name == "add_executable" || name == "add_subdirectory" || name == "scfa_build_once" ||
         name.starts_with("scfa_add_") || name == "scfa_target" || name == "scfa_shipped_program" ||
         name == "scfa_test")
      ) {
        return {
          {kRoot,
           command.line,
           command.name + "(" + command.At(0) + " ...) before the compiler cache",
           "a target takes the launchers that are set when it is made, so this one never uses the cache",
           todo}
        };
      }
    }
    if (parts == 2 && on) {
      return {};
    }
    return {{kRoot, 1, "no call of scfa_prepare_compiler_cache()", "nothing is compiled through the cache", todo}};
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
    std::string& text = planted[kRoot];
    text = "add_library(scfa_early INTERFACE)\n" + text;
    ExpectFound(TargetsBeforeTheCache, planted, kRoot, "scfa_early");
    const std::string call = "scfa_prepare_compiler_cache()";
    const std::string root = Checkout().at(kRoot);
    const auto first = root.find(call);
    const auto second = root.find(call, first + call.size());
    ASSERT_NE(first, std::string::npos);
    ASSERT_NE(second, std::string::npos);
    for (const auto at : {first, second}) {
      text = root;
      text.replace(at, call.size(), "if(FALSE)\n  " + call + "\nendif()");
      ExpectFound(TargetsBeforeTheCache, planted, kRoot, "before the compiler cache");
    }
    text.clear();
    ExpectFound(TargetsBeforeTheCache, planted, kRoot, "no call");
  }

  // ---- Which builds use it ----

  /**
   * On in every preset of the launch commands, off in every other: those make the builds that others get.
   */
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

  /**
   * No workflow, and no script that makes a release, uses the cache or a preset that has it.
   */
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

  /**
   * Off unless a preset asks for it.
   */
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

  /**
   * A launcher of one's own that is not ccache alone stops the configure, instead of compiling without the settings.
   */
  Breaches OwnLauncherRefused(
    const Texts& texts
  )
  {
    for (const Command& command : CommandsOf(texts, kCache)) {
      if (
        command.name == "scfa_fault" && command.function == "scfa_prepare_compiler_cache" &&
        std::ranges::any_of(command.words, [](const Word& word) {
        return word.text.contains("is not ccache alone");
      })
      ) {
        return {};
      }
    }
    return {
      {kCache,
       1,
       "a launcher that is not ccache alone, with SCFA_COMPILER_CACHE on, is not refused",
       "the compiles would go through it without the settings that keep a wrong object out, and the probe of the "
       "configure would not show it",
       "Refuse it in scfa_prepare_compiler_cache, or take ccache alone and give it the settings"}
    };
  }

  TEST(
    CompilerCacheRules,
    OwnLauncherIsRefused
  )
  {
    ExpectKept(OwnLauncherRefused);
  }

  TEST(
    CompilerCacheRules,
    OwnLauncherIsRefused_FindsItGone
  )
  {
    ExpectFound(
      OwnLauncherRefused,
      Planted(Checkout(), kCache, "is not ccache alone", "is something else"),
      kCache,
      "is not refused"
    );
  }

  // ---- The sources ----

  /**
   * Whether <word> of a CMake file stands for a folder of the checkout or of its build, or for a file in one.
   */
  bool HoldsAFolder(
    const std::string& word
  )
  {
    constexpr std::string_view kEnd = "_DIR}";
    for (std::size_t end = word.find(kEnd); end != std::string::npos; end = word.find(kEnd, end + 1)) {
      const std::size_t begin = word.rfind("${", end);
      const std::string name = begin == std::string::npos ? "" : word.substr(begin + 2, end - begin - 2);
      if (name.ends_with("SOURCE") || name.ends_with("BINARY") || name.ends_with("LIST") || name.starts_with("SCFA_")) {
        return true;
      }
    }
    return word.contains("$<TARGET_FILE");
  }

  /**
   * Every recipe that can give a source its definitions, wherever in the checkout it stands.
   */
  const Texts& Recipes()
  {
    static const Texts recipes = [] {
      Texts all = Checkout();
      for (const char* const part : {"src", "tests"}) {
        ReadWhere(all, part, [](const std::string& file) {
          return file.ends_with(".cmake") || file.ends_with("CMakeLists.txt");
        });
      }
      return all;
    }();
    return recipes;
  }

  /**
   * A definition that holds a folder of the checkout makes another object of every source that gets it.
   */
  Breaches DefinitionsWithAFolder(
    const Texts& texts
  )
  {
    static const std::set<std::string> definitions{
      "target_compile_definitions", "add_compile_definitions", "add_definitions"
    };
    static const std::set<std::string> others{
      "target_compile_options",
      "add_compile_options",
      "set_property",
      "set_source_files_properties",
      "set_target_properties",
      "set_directory_properties"
    };
    Breaches breaches;
    for (const Command& command :
         CommandsOf(texts, R"((cmake|src|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      // Of a property count the words behind its name: the ones before it say which files get it.
      const auto from = definitions.contains(command.name) ? command.words.begin()
        : others.contains(command.name) ? std::ranges::find(command.words, "COMPILE_DEFINITIONS", &Word::text)
                                        : command.words.end();
      const auto isOption = [&](const Word& word) {
        return others.contains(command.name) && word.text.starts_with("-D") && HoldsAFolder(word.text);
      };
      if (
        std::any_of(
          from,
          command.words.end(),
          [](const Word& word) {
        return HoldsAFolder(word.text);
      }
        ) ||
        std::ranges::any_of(command.words, isOption)
      ) {
        breaches.push_back(
          {command.file,
           command.line,
           command.name + "(" + command.At(0) + " ...) defines a folder of this checkout",
           "the cache takes a definition as it stands, so no other checkout finds an object that was compiled with it",
           "Give the path when the program runs: scfa_path_for_tests(<word> <path>) and "
           "scfa::tests::PathFromBuild(\"<word>\") "
           "for a test, an argument for any other program"}
        );
      }
    }
    return breaches;
  }

  /**
   * The configure of another project writes its words into what it builds, the folder to install to among them.
   */
  Breaches PrefixesWithAFolder(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const Command& command :
         CommandsOf(texts, R"((cmake|src|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      for (const Word& word : command.words) {
        if (word.text.starts_with("--prefix=") && word.text.find_first_of("$<") != std::string::npos) {
          breaches.push_back(
            {command.file,
             command.line,
             command.name + "(" + command.At(0) + " ...) configures with " + word.text,
             "the library then names a folder of this computer, and no other checkout finds its objects in the cache",
             "Write --prefix=/ and give the folder to the install: DESTDIR=<INSTALL_DIR>"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    NoFolderOfTheCheckoutIsDefined
  )
  {
    Breaches breaches = DefinitionsWithAFolder(Recipes());
    std::ranges::move(PrefixesWithAFolder(Recipes()), std::back_inserter(breaches));
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    CompilerCacheRules,
    NoFolderOfTheCheckoutIsDefined_FindsEachWay
  )
  {
    const char* const file = "cmake/programs/server.cmake";
    for (const std::string planted : {
           "target_compile_definitions(scfa_sim PRIVATE \"A=\\\"${PROJECT_SOURCE_DIR}/a\\\"\")",
           "target_compile_definitions(one_small_program PRIVATE A=\"${PROJECT_BINARY_DIR}/a\")",
           "target_compile_options(scfa_sim PRIVATE \"-DA=\\\"${CMAKE_CURRENT_LIST_DIR}\\\"\")",
           "add_compile_definitions(\"A=${CMAKE_SOURCE_DIR}\")",
           "set_property(SOURCE one.cpp APPEND PROPERTY COMPILE_DEFINITIONS \"A=${PROJECT_SOURCE_DIR}\")",
           "set_source_files_properties(one.cpp PROPERTIES COMPILE_DEFINITIONS \"A=$<TARGET_FILE:scfa_sim>\")",
         }) {
      SCOPED_TRACE(planted);
      ExpectFound(
        DefinitionsWithAFolder, Planted(Checkout(), file, "", "\n" + planted + "\n"), file, "defines a folder"
      );
    }
    for (const char* const other :
         {"CMakeLists.txt", "src/sources.cmake", "src/editor/CMakeLists.txt", "tests/x87_soft/targets.cmake"}) {
      SCOPED_TRACE(other);
      EXPECT_TRUE(Recipes().contains(other)) << "the rule was not given this recipe to look at";
      const std::string planted = "target_compile_definitions(scfa_sim PRIVATE \"A=${PROJECT_SOURCE_DIR}/a\")";
      ExpectFound(
        DefinitionsWithAFolder, Planted(Recipes(), other, "", "\n" + planted + "\n"), other, "defines a folder"
      );
    }
    for (const std::string folder : {"<INSTALL_DIR>", "${prefix}", "${PROJECT_BINARY_DIR}/deps/one"}) {
      SCOPED_TRACE(folder);
      const std::string planted = "ExternalProject_Add(one CONFIGURE_COMMAND src/configure --prefix=" + folder + ")";
      ExpectFound(PrefixesWithAFolder, Planted(Checkout(), file, "", "\n" + planted + "\n"), file, "configures with");
    }
    const std::string named = "set_property(SOURCE \"${PROJECT_SOURCE_DIR}/one.cpp\" PROPERTY COMPILE_DEFINITIONS A=1)";
    EXPECT_EQ(Tell(DefinitionsWithAFolder(Planted(Checkout(), file, "", "\n" + named + "\n"))), "");
  }

  /**
   * CMake cuts an option behind SHELL: at each space that no quote holds together, those in the name of a folder too.
   */
  Breaches FoldersThatAShellOptionCuts(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const Command& command :
         CommandsOf(texts, R"((cmake|src|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      for (const Word& word : command.words) {
        const std::size_t shell = word.text.find("SHELL:");
        if (shell == std::string::npos) {
          continue;
        }
        bool isQuoted = false;
        for (std::size_t at = shell; at < word.text.size(); ++at) {
          if (word.text[at] == '"') {
            isQuoted = !isQuoted;
          } else if (
            !isQuoted && word.text[at] == '$' && HoldsAFolder(word.text.substr(at, word.text.find('}', at) + 1 - at))
          ) {
            breaches.push_back(
              {command.file,
               command.line,
               command.name + "(" + command.At(0) + " ...) gives a folder behind SHELL: without quotes",
               "in a checkout whose path has a space the compiler gets each part of the path as a file of its own",
               R"(Write the quotes: "SHELL:-include \"${PROJECT_SOURCE_DIR}/src/one.h\"")"}
            );
            break;
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    AFolderBehindShellStandsInQuotes
  )
  {
    const Breaches breaches = FoldersThatAShellOptionCuts(Recipes());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    CompilerCacheRules,
    AFolderBehindShellStandsInQuotes_FindsEachWay
  )
  {
    const char* const file = "cmake/deps/directxtex/portable.cmake";
    for (const std::string planted : {
           R"(target_compile_options(a PRIVATE "SHELL:-include ${PROJECT_SOURCE_DIR}/a.h"))",
           R"(target_link_options(a PRIVATE -w "SHELL:-x \"b\" -y ${CMAKE_CURRENT_LIST_DIR}/a"))",
         }) {
      SCOPED_TRACE(planted);
      ExpectFound(
        FoldersThatAShellOptionCuts, Planted(Recipes(), file, "", "\n" + planted + "\n"), file, "without quotes"
      );
    }
    for (const std::string right : {
           R"(target_compile_options(a PRIVATE "SHELL:-include \"${PROJECT_SOURCE_DIR}/a.h\""))",
           R"(target_compile_options(a PRIVATE "SHELL:-include platform/PlatformDefines.h"))",
           R"(target_include_directories(a PRIVATE "${PROJECT_SOURCE_DIR}/src"))",
         }) {
      EXPECT_EQ(Tell(FoldersThatAShellOptionCuts({{file, right}})), "");
    }
  }

  /**
   * The words of <command>, a value of compile_commands.json as it stands there: quoted for the shell, then for JSON.
   */
  std::vector<std::string> WordsOfACommand(
    const std::string_view command
  )
  {
    std::string shell;
    for (std::size_t at = 0; at < command.size(); ++at) {
      at += command[at] == '\\' && at + 1 < command.size();
      shell += command[at];
    }
    std::vector<std::string> words;
    bool open = false;
    bool quoted = false;
    for (std::size_t at = 0; at < shell.size(); ++at) {
      const char letter = shell[at];
      if (letter == ' ' && !quoted) {
        open = false;
        continue;
      }
      if (!open) {
        words.emplace_back();
        open = true;
      }
      if (letter == '"') {
        quoted = !quoted;
      } else if (letter == '\\' && at + 1 < shell.size() && std::strchr("\" \\", shell[at + 1]) != nullptr) {
        words.back() += shell[++at];
      } else {
        words.back() += letter;
      }
    }
    return words;
  }

  /**
   * <path> as every system may write it: the same letters for one file.
   */
  std::string OneSpelling(
    std::string path
  )
  {
#if SCFA_PLATFORM_WINDOWS
    std::ranges::replace(path, '\\', '/');
    std::ranges::transform(path, path.begin(), [](const unsigned char letter) {
      return std::tolower(letter);
    });
#endif
    return path;
  }

  /**
   * Whether <folder> or a path in it stands in <word>.
   */
  bool Names(
    const std::string& word,
    const std::string& folder
  )
  {
    for (std::size_t at = word.find(folder); at != std::string::npos; at = word.find(folder, at + 1)) {
      const std::size_t end = at + folder.size();
      if (end == word.size() || std::strchr("/\\\"'=,;:", word[end]) != nullptr) {
        return true;
      }
    }
    return false;
  }

  /**
   * The words of <commands>, a compile_commands.json, that hold one of <folders> (a checkout and its build folder) in a
   * form that ccache takes as it stands. The forms that are in order are those for which
   * tests/launch/compiler-cache.cmake shows that another checkout gets the object. Every other one is refused, also one
   * that nobody has thought of.
   */
  Breaches PathsInTheKey(
    std::istream& commands,
    const std::vector<std::string>& folders
  )
  {
    // ccache makes the path relative (base_dir).
    static const std::set<std::string> before{"-I", "-isystem", "-idirafter", "-include", "-c"};
    static const std::vector<std::string> attached{"-I", "-isystem", "-idirafter", "-fprofile-use="};
    static const std::string kCommand = "\"command\": \"";
    std::map<std::string, std::pair<std::string, int>> found; // the word, the first source that has it, and how many
    int commands_read = 0; // the compile commands that were read: none read is a check that checked nothing
    for (std::string line; std::getline(commands, line);) {
      const std::size_t begin = line.find(kCommand);
      if (begin == std::string::npos) {
        continue;
      }
      ++commands_read;
      const std::size_t text = begin + kCommand.size();
      const std::vector<std::string> words =
        WordsOfACommand(std::string_view(line).substr(text, line.rfind('"') - text));
      const auto source = std::ranges::find(words, "-c");
      const std::string file = source == words.end() || source + 1 == words.end() ? words.back() : *(source + 1);
      if (file.ends_with(".rc")) {
        continue; // no launcher stands before the compiler of resources
      }
      for (std::size_t at = 1; at < words.size(); ++at) {
        const std::string word = OneSpelling(words[at]);
        const auto names = [&](const std::string& folder) {
          return Names(word, folder);
        };
        // Only the path behind an option is spelled the same on every system, not the option itself: on Windows
        // -I/b/job must stay -I, or it is no longer the option it stands for.
        const auto relative = [&](const std::string& folder) {
          return (word.starts_with(folder) && before.contains(words[at - 1])) ||
            std::ranges::any_of(
                   attached,
                   [&](const std::string& option) {
            return words[at].starts_with(option) && OneSpelling(words[at].substr(option.size())).starts_with(folder);
          }
            ) ||
            word == "-ffile-prefix-map=" + folder + "/="; // counted by its value in ScfaObjectRows.txt
        };
        // A build folder can lie in the checkout: its paths then name both, and one that is in order is so for both.
        if (std::ranges::any_of(folders, names) && std::ranges::none_of(folders, relative)) {
          auto& [first, count] = found[words[at]];
          first = count == 0 ? file : first;
          ++count;
        }
      }
    }
    Breaches breaches;
    if (commands_read == 0) {
      breaches.push_back(
        {"compile_commands.json",
         1,
         "no compile commands were read (0)",
         "a database without commands, or with none in this spelling, would pass a check that checked nothing",
         "Export the compile commands of this build (CMAKE_EXPORT_COMPILE_COMMANDS) and keep the spelling of "
         "\"command\" that PathsInTheKey reads"}
      );
    }
    for (const auto& [word, where] : found) {
      breaches.push_back(
        {where.first,
         1,
         word + " in " + std::to_string(where.second) + " compile commands",
         "ccache takes this option as it stands, so no other checkout finds the object",
         "Give a path to the program when it runs: scfa_path_for_tests(<word> <path>) and "
         "scfa::tests::PathFromBuild(\"<word>\") for a test, an argument for any other program. Give an option that "
         "needs "
         "one a path from the build folder on"}
      );
    }
    return breaches;
  }

  // Each checkout and each job of the workflows has folders of its own. With their paths in definitions, 108 files were
  // compiled again in each of them, whatever lay in the cache.
  TEST(
    CompilerCacheRules,
    NoCompileCommandNamesTheCheckoutForTheCache
  )
  {
    std::ifstream commands(rules::BuildFolder() + "/compile_commands.json");
    ASSERT_TRUE(commands);
    const Breaches breaches =
      PathsInTheKey(commands, {OneSpelling(scfa::tests::PathFromBuild("checkout")), OneSpelling(rules::BuildFolder())});
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    CompilerCacheRules,
    NoCompileCommandNamesTheCheckoutForTheCache_FindsEachForm
  )
  {
    const Rule rule = [](const Texts& texts) {
      std::istringstream commands(texts.at("commands"));
      return PathsInTheKey(commands, {"/a/check out", "/b/job", "/a/check out/build/in"});
    };
    const auto with = [](const std::string& options) {
      return Texts{
        {"commands",
         "[\n{\n  \"directory\": \"/b/job\",\n  \"command\": \"/b/job/clang++ -DNDEBUG " + options +
           " -o one.o -c \\\"/a/check out/x.cpp\\\"\",\n  \"file\": \"/a/check out/x.cpp\"\n}\n]\n"}
      };
    };
    for (const std::string wrong : {
           R"(-DWHERE=\\\"/b/job/x\\\")",
           R"(\"-DWHERE=\\\"/a/check out/x\\\"\")",
           R"(-DWHERE=/a/check\\ out)",
           "-UNDEBUG -DWHERE=/b/job",
           "-D WHERE=/b/job/x",
           "-fsome-option=/b/job/x",
           "-Xclang /b/job/x",
           "-ffile-prefix-map=/b/job/=other",
           "-fmacro-prefix-map=/b/job/=",
           R"(\"-fmacro-prefix-map=/a/check out/build/in/=\")",
           R"(\"-ffile-prefix-map=/a/check out/build/in/=other\")",
         }) {
      SCOPED_TRACE(wrong);
      ExpectFound(rule, with(wrong), "/a/check out/x.cpp", "in 1 compile commands");
    }
    for (const std::string right : {
           "-DWHERE=/b/jobs/x",
           "-DWHERE=x",
           R"(-I/b/job/x \"-I/a/check out\" -I /b/job)",
           R"(-isystem \"/a/check out/x\" -idirafter/b/job -include /b/job/x.h)",
           R"(-ffile-prefix-map=/b/job/= \"-ffile-prefix-map=/a/check out/=\" -ffile-prefix-map=../../=)",
           "-fprofile-use=/b/job/pgo/one.profdata",
           R"(\"-ffile-prefix-map=/a/check out/build/in/=\" \"-I/a/check out/build/in\")",
         }) {
      EXPECT_EQ(Tell(rule(with(right))), "") << right;
    }
#if SCFA_PLATFORM_WINDOWS
    // The path's letters may differ, the option's may not: -I/B/JOB is the include option with a path in it.
    for (const std::string right : {R"(-I/B/JOB/x -I /B/JOB)"}) {
      EXPECT_EQ(Tell(rule(with(right))), "") << right;
    }
    ExpectFound(rule, with(R"(-DWHERE=/B/JOB/X)"), "/a/check out/x.cpp", "in 1 compile commands");
#endif
    const Rule nothing = [](const Texts& texts) {
      std::istringstream commands(texts.at("commands"));
      return PathsInTheKey(commands, {"/a/check out", "/b/job"});
    };
    ExpectFound(nothing, Texts{{"commands", "[]\n"}}, "compile_commands.json", "no compile commands were read");
  }

  // ---- A file that the compiler or the assembler reads by itself ----

  /**
   * A text in small letters without comments, its divided lines and its neighbouring strings made one.
   */
  std::string Joined(
    const std::string& text
  )
  {
    std::string joined;
    std::string ends; // of the lines that became one: behind it, so that the others keep their numbers
    for (std::size_t at = 0; at < text.size(); ++at) {
      const std::string_view rest = std::string_view(text).substr(at);
      const bool block = rest.starts_with("/*");
      const bool comment = block || rest.starts_with("//");
      const std::size_t end = comment ? rest.find(block ? "*/" : "\n", 2) : std::string::npos;
      const std::size_t last = text[at] == '"' ? joined.find_last_not_of(" \n") : std::string::npos;
      if (end != std::string::npos && !rest.substr(0, end).contains('"')) { // else maybe in a string
        ends.append(static_cast<std::size_t>(std::ranges::count(rest.substr(0, end), '\n')), '\n');
        joined += ' ';
        at += block ? end + 1 : end - 1;
      } else if (rest.starts_with("\\\n")) {
        ends += '\n';
        ++at;
      } else if (last != std::string::npos && joined[last] == '"' && (last == 0 || joined[last - 1] != '\\')) {
        ends.append(static_cast<std::size_t>(std::ranges::count(joined.substr(last), '\n')), '\n');
        joined.resize(last);
      } else if (rest.starts_with("\\n") || rest.starts_with("\\t")) { // in a string for the assembler
        joined += text[++at] == 'n' ? ';' : ' ';
      } else {
        joined += text[at] == '\t' ? ' ' : static_cast<char>(std::tolower(static_cast<unsigned char>(text[at])));
        if (text[at] == '\n') {
          joined += std::exchange(ends, "");
        }
      }
    }
    return joined;
  }

  /**
   * Whether the word between the two texts has a file read: it begins a directive, and the name of a file follows.
   */
  bool ReadsAFile(
    std::string_view before,
    const std::string_view word,
    std::string_view behind,
    const bool assembler
  )
  {
    const auto inAWord = [](const char letter) {
      return std::isalnum(static_cast<unsigned char>(letter)) != 0 || letter == '_';
    };
    const auto withoutBlanks = [](const std::string_view text) {
      return text.substr(0, text.find_last_not_of(' ') + 1);
    };
    before = withoutBlanks(before);
    if (word == "embed") {
      const std::size_t sign = before.ends_with('#') ? 1 : before.ends_with("%:") ? 2 : 0;
      before = withoutBlanks(before.substr(0, before.size() - sign));
      return sign != 0 && (before.empty() || before.ends_with('\n')) && (behind.empty() || !inAWord(behind[0]));
    }
    if (!before.empty() && (inAWord(before.back()) || before.ends_with('*') || before.ends_with("//"))) {
      return false; // a member, or a comment with a quote in it
    }
    const bool apart = behind.starts_with(' ');
    behind.remove_prefix(std::min(behind.find_first_not_of(' '), behind.size()));
    if (!behind.starts_with('"')) {
      return behind.starts_with("\\\"") || (assembler && apart);
    }
    // The name, or the end of the string: then a macro with the name follows, else the word is only spoken of.
    const bool macro = before.substr(before.rfind('\n') + 1).contains("#define");
    const std::size_t next = behind.find_first_not_of(macro ? " " : " \n", 1);
    return next != std::string_view::npos &&
      (inAWord(behind[next]) || std::string_view("#./\\").contains(behind[next]));
  }

  /**
   * Lines that have a file read which the preprocessor does not read. ccache looks for `.incbin` as one word, and of
   * `#embed` it compares the name alone.
   * https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
   */
  Breaches FilesReadPastTheCache(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, source] : texts) {
      const std::string text = Joined(source);
      const std::string_view all = text;
      for (const std::string word : {"embed", ".incbin", ".include"}) {
        for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
          const bool assembler = file.ends_with(".s") || file.ends_with(".S");
          if (ReadsAFile(all.substr(0, at), word, all.substr(at + word.size()), assembler)) {
            const auto number = static_cast<std::size_t>(std::ranges::count(all.substr(0, at), '\n'));
            const auto [line, what] = Lines(source)[number];
            breaches.push_back(
              {file,
               line,
               what,
               "a change of the file that it reads goes unnoticed, and the build keeps the object with the old bytes",
               "Let CMake write the file into a header and include that, as cmake/engine/x87.cmake does with "
               "x87-hard-cases.inc"}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    CompilerCacheRules,
    NoSourceReadsAFilePastTheCache
  )
  {
    Texts texts;
    for (const char* const part : {"src", "tools", "tests"}) {
      ReadWhere(texts, part, [](const std::string& name) {
        static const std::set<std::string> endings{
          ".h", ".hpp", ".hxx", ".inl", ".inc", ".c", ".cc", ".cpp", ".cxx", ".m", ".mm", ".s", ".S"
        };
        return endings.contains(std::filesystem::path(name).extension().string());
      });
    }
    EXPECT_EQ(texts.erase("tests/launch/CompilerCacheRules.cpp"), 1U); // the plants below
    EXPECT_TRUE(texts.contains("src/legacy/math/X87Math64.S"));
    EXPECT_TRUE(texts.contains("src/platform/posix/GlibcHypot.cpp"));
    const Breaches breaches = FilesReadPastTheCache(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    CompilerCacheRules,
    NoSourceReadsAFilePastTheCache_FindsEachForm
  )
  {
    const auto with = [](const std::string& line, const std::string& file) {
      return Texts{{file, "#define A /* of\n two */ \"a\"\n" + line + "\nint b;\n"}};
    };
    const char* const source = "src/Planted.cpp";
    const char* const assembly = "src/Planted.S";
    for (const auto& [line, file] : std::vector<std::pair<std::string, std::string>>{
           {R"(#embed "a.bin")", source},
           {R"(  # /* the */ embed <a.bin> limit(4))", source},
           {"/* data */ #em\\\nbed FILE", source},
           {R"(%: embed "a.bin")", source},
           {R"(__asm__(".incbin \"a.bin\"");)", source},
           {R"(asm(".data\n\t.INCBIN\t\"a.bin\"\n");)", source},
           {R"(asm(".in" "cbin \"a.bin\"");)", source},
           {"asm(\".\"\n  \"inc\" // why\n  \"bin \\\"a.bin\\\"\");", source},
           {"#define DATA(name) asm(\".in\" \\\n  \"cbin \" #name)", source},
           {R"(asm("nop; .incbin " FILE);)", source},
           {"asm(\".incbin \"\n  FILE);", source},
           {R"(asm("1: .include" /* the */ " \"a.inc\"");)", source},
           {R"(asm(".inc" "lude \"a.inc\"");)", source},
           {R"x(asm(R"(.include "a.inc")");)x", source},
           {R"(.include "a.inc")", assembly},
           {R"(/* the */ .include FILE)", "tools/Planted.s"},
           {R"(data: .incbin "a.bin")", assembly},
         }) {
      ExpectFound(FilesReadPastTheCache, with(line, file), file, line.substr(0, line.find('\n')));
    }
    for (const auto& [line, file] : std::vector<std::pair<std::string, std::string>>{
           {R"(if (use.include && use.target == "a") {)", source},
           {"const Use use{\n  .include = \"a.h\"};", source},
           {R"(const bool reads = word == ".include" || word == ".incbin";)", source},
           {R"(const std::set<std::string> words{".incbin", ".include"};)", source},
           {R"(if (line.starts_with(".incbin ")) {)", source},
           {"#define WORD \".include\"\nint c;", source},
           {R"(// .incbin "a.bin" reads a file)", source},
           {"/**\n * .include \"a.inc\" reads a file, and so does\n * #embed \"a.bin\"\n */", source},
           {R"(say("the member use.include \"a\"");)", source},
           {R"(say("#embed \"a.bin\"");)", source},
           {R"(#include "embed.h" // embed)", source},
           {"#embedded", source},
           {R"(asm(".section .in" "it_array\n.balign 8");)", source},
           {"// .include is not for this file", assembly},
           {R"(#include "a.inc")", assembly},
         }) {
      EXPECT_EQ(Tell(FilesReadPastTheCache(with(line, file))), "") << line;
    }
  }
} // namespace
