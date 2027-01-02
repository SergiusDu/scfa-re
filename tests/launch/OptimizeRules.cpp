// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/610
//
// The options of the compiler and the linker: that they stand in cmake/settings alone and reach each build, that a
// preset names what it is for and decides nothing else, and that a direct virtual call cannot reach the wrong class.
// That the commands of a build really hold the options is looked at in each build, by
// cmake/options/check-settings.cmake.
#include "Rules.h"
#include "TextWords.h"
#include "tools/project-rules/adapters/ask-the-rules.h"

#include <array>

namespace
{
  using namespace rules;

  constexpr const char* kApply = "cmake/options/apply-settings.cmake";
  constexpr const char* kCheck = "cmake/options/check-settings.cmake";

  const std::vector<Need> kNeeds{
    {"CMakeLists.txt",
     "",
     "scfa_choose_mode",
     {},
     "each preset would be built without a mode, so without its switches"},
    {kApply,
     "",
     "scfa_every_target",
     {"COMPILE_OPTIONS", "${_scfa_options}"},
     "no option of cmake/settings would reach the compiler"},
    {kApply,
     "",
     "scfa_every_target",
     {"LINK_OPTIONS", "${_scfa_options}"},
     "no option of cmake/settings would reach the linker"},
    {kApply,
     "",
     "if",
     {"_scfa_operation", "STREQUAL", "fused"},
     "a processor's option could bring back an operation that rounds once, and its players would leave the others' "
     "game"},
    {kApply, "", "scfa_pgo_profile", {}, "nobody would learn that a stored profile no longer fits the engine"},
    {kApply,
     "",
     "set_property",
     {"CMAKE_CONFIGURE_DEPENDS", "${_scfa_stored}"},
     "a new profile would leave every object as it was"},
    {kApply,
     "",
     "scfa_every_target",
     {"COMPILE_DEFINITIONS", "SCFA_PGO_PROFILE_ID=*"},
     "a new profile would leave every object as it was"},
    {"cmake/options/codegen.cmake",
     "scfa_add_codegen",
     "target_compile_options",
     {"scfa_codegen", "${_scfa_options}"},
     "the engine's libraries would lose the options for equal results"},
    {"cmake/options/judge-settings.cmake",
     "scfa_check_settings",
     "add_dependencies",
     {"engine_check"},
     "a build with other options would go through unseen"},
    {"CMakeLists.txt",
     "",
     "scfa_add_profile_still_fits",
     {"scfa_main", "scfa_client", "headless", "server", "headless_live"},
     "a profile that no longer fits would be noticed on some ways to build and not on others"},
    {"cmake/engine/gates/profile-still-fits.cmake",
     "scfa_add_profile_still_fits",
     "add_dependencies",
     {"profile_still_fits"},
     "a profile that no longer fits would be noticed on some ways to build and not on others"},
    {"cmake/options/pgo-names.cmake",
     "scfa_pgo_profile",
     "scfa_stop_unless_profile_is_readable",
     {},
     "a profile that LLVM cannot read would stop the configure with the bare words of a tool"},
    {"cmake/options/stored-profile-is-readable.cmake",
     "scfa_stop_unless_profile_is_readable",
     "scfa_fault",
     {"program-end", "*cannot read*"},
     "a profile that LLVM cannot read would stop the configure with the bare words of a tool"},
    {"CMakeLists.txt", "", "scfa_check_settings", {}, "a build with other options would go through unseen"},
    {"CMakeLists.txt", "", "scfa_add_codegen", {}, "the compiler options would stay in a module nobody calls"},
  };

  // ---- Which presets have them ----

  /**
   * A preset that turns a switch by itself, against its mode: each one with its reason.
   */
  const std::map<std::string, std::set<std::string>> kOwnSwitches{
    {"clang-x64-release-server", {"SCFA_PROFILE", "SCFA_RELEASED"}}, // the profile is of the game without server mode
    {"clang-x86-release-server", {"SCFA_PROFILE", "SCFA_RELEASED"}},
    {"android-x64-release", {"SCFA_RELEASED"}},    // only emulators run it, so nobody gets it
    {"release-base", {"SCFA_WARNINGS_AS_ERRORS"}}, // no package without it, whatever the folder says
  };

  /**
   * Only a preset, or the line that starts CMake, can stop an option that no file reads. The other warnings of CMake
   * are errors by cmake/base/least.cmake (BuildRules.WhatCMakeWarnsOfEndsTheRun).
   */
  Breaches PresetsThatPassUnreadOptions(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    Breaches breaches;
    for (const auto& [name, preset] : presets.byName) {
      // A preset can take back what it inherits: the nearest one that says it decides, as for CMake.
      const std::vector<std::string> all = presets.MadeOf(name);
      const auto decides = std::ranges::find_if(all, [&](const std::string& one) {
        const auto* const errors = presets.byName.at(one).Get("errors");
        return errors != nullptr && errors->Get("unusedCli") != nullptr;
      });
      if (decides == all.end() || !presets.byName.at(*decides).Get("errors")->Bool("unusedCli")) {
        breaches.push_back(
          {kPresets,
           presets.LineOf(name),
           name + " passes over a misspelt -D option",
           "the build would be another one than somebody asked for, without a word "
           "(docs/rules/a-warning-stops-the-build.md)",
           "Inherit a preset with \"errors\", or give it \"errors\": { \"unusedCli\": true }"}
        );
      }
    }
    return breaches;
  }

  /**
   * Each preset <system>-release builds what people get, has a daily build made from it, and no preset decides alone.
   */
  Breaches PresetsThatDecideAlone(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    Breaches breaches;
    const auto wrong = [&](const std::string& name, const std::string& what, const char* why, const std::string& todo) {
      breaches.push_back({kPresets, presets.LineOf(name), name + what, why, todo});
    };
    std::set<std::string> switches{"CMAKE_BUILD_TYPE", "SCFA_PGO_PROFILE"};
    for (const auto& [name, variable] : presets.variables) {
      switches.insert(variable);
    }
    for (const auto& [name, preset] : presets.byName) {
      if (const auto* const own = preset.Get("cacheVariables")) {
        for (const auto& [variable, value] : own->members) {
          const auto allowed = kOwnSwitches.find(name);
          if (switches.contains(variable) && (allowed == kOwnSwitches.end() || !allowed->second.contains(variable))) {
            wrong(
              name,
              " sets " + variable,
              "the mode decides it, and the next preset of that mode would be another",
              "Give the preset another SCFA_MODE, or change the mode in " + std::string(kModes)
            );
          }
        }
      }
      if (name.ends_with("-release") && !presets.launch.contains(name)) {
        if (presets.Value(name, "SCFA_MODE") != "RELEASE") {
          wrong(
            name,
            " is not of the mode RELEASE",
            "games for people are built with these presets, and nobody sees that one is slower than it could be",
            "Set \"SCFA_MODE\": \"RELEASE\""
          );
        }
        const bool daily = std::ranges::any_of(presets.byName, [&](const auto& other) {
          return presets.Value(other.first, "SCFA_MODE") == "DEV" &&
            std::ranges::contains(presets.MadeOf(other.first), name);
        });
        if (!daily) {
          wrong(
            name,
            " has no daily build",
            "a change for this system would be tried in the slow released form alone, or in none",
            "Add a preset <system>-<architecture>-dev that inherits it, with \"SCFA_MODE\": \"DEV\""
          );
        }
      }
    }
    return breaches;
  }

  // ---- That the options stand in one place ----

  /**
   * Options of the compiler or the linker outside cmake/settings, by file, with why they cannot stand there.
   */
  struct Elsewhere
  {
    std::regex file;
    std::regex option;
    const char* why;
  };

  const std::vector<Elsewhere>& OptionsElsewhere()
  {
    static const std::vector<Elsewhere> all = [] {
      const std::vector<std::array<const char*, 3>> rows{
        {R"(cmake/base/toolchains/.*)",
         R"(.*)",
         "CMake asks for the system, its libraries and the linker before the first setting"},
        {R"(cmake/deps/.*|cmake/deps/dependencies\.cmake)",
         R"(.*)",
         "third-party code is compiled as its own project does"},
        {R"(cmake/(cache/link-cache\.cmake|cache/link-cached\.cmake|options/compile/compiler-cache\.cmake))",
         R"(.*)",
         "for the cache alone: they change no code"},
        {R"(cmake/options/known-options\.cmake)",
         R"(.*)",
         "asks the compiler which inner switches it has, and compiles nothing"},
        {R"(cmake/(options/pgo-names\.cmake|options/pgo-share\.cmake))",
         R"(.*)",
         "looks what the compiler writes, and builds nothing"},
        {R"(cmake/engine/precompiled-headers\.cmake)",
         R"(.*)",
         "for the precompiled header alone: they change no code"},
        {R"(cmake/(options/apply-settings\.cmake|options/check-settings\.cmake|options/settings\.cmake|options/try-settings\.cmake|options/try-warnings\.cmake))",
         R"(.*)",
         "reads, tries and compares the rows"},
        {R"(cmake/engine/start-order\.cmake)",
         R"(-Wl,-Map=.*)",
         "the linker's own list of what it did, which changes no code"},
        {R"(cmake/base/files/lock\.cmake)", R"(-w)", "a word of lockf, not of a compiler"},
        {R"(cmake/(engine/objects/simulation|deps/dxc/build|programs/client|tests/render)\.cmake)",
         R"((-Wl,|LINKER:)--(wrap|exclude-libs)[=,].*)",
         "names symbols of one program"},
        {R"(cmake/deps/((dxc|directxtex)/\w+|ffmpeg/configured)\.cmake)",
         R"(-w|-mmacosx-version-min=.*|-ffile-(prefix-map|compilation-dir)=.*)",
         "for the third-party code that is built there, by its own project"},
        {R"(cmake/programs/tools\.cmake)",
         R"(-fsanitize=address|-fno-omit-frame-pointer|-g)",
         "programs that try a library, which nobody plays"},
        {R"(tests/.*)", R"(.*)", "a test names what it looks for, and nobody plays it"},
      };
      std::vector<Elsewhere> made;
      for (const auto& [file, option, why] : rows) {
        made.push_back({std::regex(file), std::regex(option), why});
      }
      return made;
    }();
    return all;
  }

  /**
   * Whether `text` is a check that runs as a script and only looks: it says so by its name and gives no target, folder
   * or project an option. It names options to find them in the finished commands or machine code. As a row there they
   * would be asked for by the very list that they have to test.
   */
  bool OnlyLooks(
    const std::string& file,
    const std::string& text
  )
  {
    static const std::set<std::string> checks{
      "cmake/engine/gates/check-nan-sign.cmake",
      "cmake/engine/gates/check-object-calls.cmake",
      "cmake/engine/gates/check-x87-commands.cmake",
      "cmake/engine/gates/check-x87-layers.cmake",
      "cmake/engine/gates/check-x87-shape.cmake",
      "cmake/launch/check-presets.cmake",
      "cmake/options/check-settings.cmake"
    };
    if (!checks.contains(file)) {
      return false;
    }
    const auto toFlags = [](std::string_view rest) {
      rest = WithoutBlanksAtStart(rest);
      if (!Take(rest, "(")) {
        return false;
      }
      rest = WithoutBlanksAtStart(rest);
      return Take(rest, "CMAKE_") && rest.substr(0, CountAtStart(rest, IsNameLetter)).contains("FLAGS");
    };
    const bool gives = HasWord(text, "set", toFlags) ||
      HasOneOfTheWords(text,
                       {"target_compile_options",
                        "target_compile_definitions",
                        "target_link_options",
                        "target_link_definitions",
                        "add_compile_options",
                        "add_compile_definitions",
                        "add_link_options",
                        "add_link_definitions",
                        "add_executable",
                        "add_library",
                        "add_definitions",
                        "COMPILE_OPTIONS",
                        "COMPILE_FLAGS",
                        "LINK_OPTIONS",
                        "LINK_FLAGS"});
    return !gives;
  }

  /**
   * Each option that a file of the build names is a row of cmake/settings, or stands in the list above.
   */
  Breaches OptionsInOtherPlaces(
    const Texts& texts
  )
  {
    static const std::regex options(
      R"((^|[ (";:>=])((?:(?:/clang:|-Xclang[ =;]|-Xlinker[ =;]|-Xlink=))?(-(f(no-)?[a-z][a-z0-9-]+|m[a-z][a-z0-9.-]+|O[0-3sz]|W[a-z][a-z0-9-]+|Wl,[^ ";)>]+|w|-(icf|gc-sections|no-gc-sections))(=[^ ";)>]*)?|/(O[a-z0-9]+|G[a-zA-Z]|W[0-4X]|fp:[a-z]+|arch:[A-Z0-9]+|EH[a-z]+|OPT:[A-Z]+|opt:[a-z=0-9]+|FI[^ ";)>]+|DEBUG|permissive-?|Zc:[^ ";)>]+|volatile:[a-z]+|std:[^ ";)>]+|WHOLEARCHIVE:[^ ";)>]+|INCREMENTAL(:NO)?)))(?=$|[ ";)>]))"
    );
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (
        file.starts_with("cmake/settings/") ||
        (file != "CMakeLists.txt" && !file.ends_with("/CMakeLists.txt") && file != kPresets &&
         !(file.starts_with("cmake/") && file.ends_with(".cmake"))) ||
        file.starts_with("cmake/launch/") || OnlyLooks(file, text)
      ) {
        continue;
      }
      std::istringstream lines(text);
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        const std::size_t first = line.find_first_not_of(' ');
        if (first == std::string::npos || line[first] == '#') {
          continue;
        }
        line = line.substr(0, line.find(" # "));
        for (std::sregex_iterator each(line.begin(), line.end(), options), end; each != end; ++each) {
          const std::string option = (*each)[2].str();
          const bool known = std::ranges::any_of(OptionsElsewhere(), [&](const Elsewhere& place) {
            return std::regex_match(file, place.file) && std::regex_match(option, place.option);
          });
          if (!known) {
            breaches.push_back(
              {file,
               number,
               option + " stands outside cmake/settings",
               "the other systems do not get it, and no check knows that it has to be there",
               "Make it a row in cmake/settings, with an answer for each system: "
               "docs/rules/every-build-setting-stands-in-cmake-settings.md"}
            );
          }
        }
      }
    }
    return breaches;
  }

  // Others build a release tag of this repository for their players with
  //   cmake --preset clang-x64-release -DSCFA_EXPECT_VERSION=<tag>
  //   cmake --build --preset clang-x64-release --target scfa_main
  // on a clean Windows with LLVM, MinGW-w64, ninja, pillow and numpy. They learn of a new name only
  // when their release fails, and of a setting that moved out of the preset never.
  const std::vector<Need> kCallOfOthers{
    {"cmake/engine/build-info.cmake",
     "",
     "if",
     {"SCFA_EXPECT_VERSION", "NOT"},
     "a build of a tag could not say which one it has to be"},
    {"cmake/programs/windows-client.cmake",
     "scfa_add_windows_client",
     "scfa_shipped_program",
     {"scfa_main"},
     "whoever builds the Windows game by this name gets none"},
  };

  Breaches CallsOfOthersThatFail(
    const Texts& texts
  )
  {
    Breaches breaches = Missing(texts, kCallOfOthers);
    const Presets presets(texts);
    const std::string name = "clang-x64-release";
    const auto* const builds = presets.json.Get("buildPresets");
    const bool built = builds != nullptr && std::ranges::any_of(builds->items, [&](const auto& build) {
      return build.String("name") == name && build.String("configurePreset") == name;
    });
    if (!built || !presets.byName.contains(name)) {
      breaches.push_back(
        {kPresets,
         1,
         "no preset " + name + " to configure and to build",
         "others build a release for their players with it, and theirs fails",
         "Keep the name; a new one can inherit from it"}
      );
    }
    return breaches;
  }

  // ---- Direct virtual calls ----

  /**
   * Interfaces of Windows' and DirectX's libraries that a class of ours implements. The linker takes none of ours for
   * the only one: IUnknown and IMMNotificationClient carry __declspec(uuid), which says so, and nobody but the engine
   * implements ID3DXEffectStateManager (d3dx9effect.h gives it no uuid): D3DX only calls the one that it is given.
   */
  const std::set<std::string> kSeenAsShared{"IUnknown", "ID3DXEffectStateManager", "IMMNotificationClient"};

  Texts EngineSources()
  {
    Texts all;
    ReadWhere(all, "src", [](const std::string& name) {
      return name.ends_with(".h") || name.ends_with(".hpp") || name.ends_with(".hxx") ||
        name.ends_with(".inl") || name.ends_with(".cc") || name.ends_with(".cpp") || name.ends_with(".cxx");
    });
    return all;
  }

  /**
   * Lines of a source that let the compiler fuse, reorder or round otherwise, in spite of the options. ARM64 has the
   * fused operation on every processor, x64 only on newer ones: a game for Windows would show nothing.
   */
  Breaches PragmasThatChangeNumbers(
    const Texts& texts
  )
  {
    const std::string begin = R"re((#\s*pragma\s+|_Pragma\(\s*"\s*|__pragma\(\s*))re";
    const std::regex numbers(begin + R"((STDC|clang\s+fp|fp_contract|float_control|fenv_access)\b)", std::regex::icase);
    const std::regex off(
      begin + R"re((clang\s+fp\s+contract\(off\)|fp_contract\s*\(off\)|STDC\s+FP_CONTRACT\s+OFF)\s*("?\s*\)|//|$))re",
      std::regex::icase
    );
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!text.contains("ragma")) { // most files: the expressions are slow
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        if (line.contains("ragma") && std::regex_search(line, numbers) && !std::regex_search(line, off)) {
          breaches.push_back(
            {file,
             number,
             line,
             "it overrules -ffp-contract=off and -ffp-model=precise here, and players on ARM64 leave the others' game",
             "Take it out. Only `contract(off)` may stand in a source"}
          );
        }
      }
    }
    return breaches;
  }

  /**
   * x87 instructions that a source writes past `SCFA_X87`, and what that macro has to name. The control word may be
   * read and set by hand (`fnstcw`, `fldcw`): that computes nothing. Assembly without x87, as the call bridges in
   * src/lua/LuaObjectClasses.inl, is none of this rule's business.
   */
  Breaches X87PastTheMacro(
    const Texts& texts
  )
  {
    const std::string macro = "src/legacy/math/X87Block.h";
    static const std::regex statement(R"re(\b(__asm__|__asm|_asm|asm)\b)re");
    static const std::regex x87(
      R"re(\bf(?!n?stcw|ldcw)(i?(add|sub|mul|div)|ild|ist|ld(1|[slt]|pi|l2[et]|l[gn]2|z)?|stp?|sqrt|sin|cos|p?tan|patan|yl2x|2xm1|scale|)re"
      R"re(rndint|prem|xtract|xch|chs|abs|u?com|cmov|bld|bstp)[a-z0-9]*\b)re"
    );
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file == macro || !text.contains("asm")) { // most files: the expressions are slow
        continue;
      }
      for (std::sregex_iterator each(text.begin(), text.end(), statement), end; each != end; ++each) {
        // The statement: from the word to the end of its brackets, or of its line.
        const std::size_t begin = static_cast<std::size_t>(each->position());
        std::size_t at = text.find_first_not_of(" \t\n", begin + static_cast<std::size_t>(each->length()));
        for (const std::string_view word : {"__volatile__", "volatile", "goto", "inline"}) {
          if (at != std::string::npos && std::string_view(text).substr(at).starts_with(word)) {
            at = text.find_first_not_of(" \t\n", at + word.size());
          }
        }
        const bool brackets = at != std::string::npos && (text[at] == '(' || text[at] == '{');
        if (!brackets && (each->str() == "asm" || each->str() == "__asm__")) {
          continue; // only MSVC's word takes an instruction without them
        }
        std::size_t stop = text.find('\n', begin);
        if (brackets) {
          int depth = 0;
          for (stop = at; stop < text.size(); ++stop) {
            depth += text[stop] == '(' || text[stop] == '{' ? 1 : text[stop] == ')' || text[stop] == '}' ? -1 : 0;
            if (depth == 0) {
              break;
            }
          }
        }
        const std::string code = text.substr(begin, stop == std::string::npos ? stop : stop - begin);
        if (std::smatch found; std::regex_search(code, found, x87)) {
          breaches.push_back(
            {file,
             1 + static_cast<int>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(begin), '\n')),
             found.str(),
             "ThinLTO inlines this block, a value of the caller stays in an SSE register over it, and Rosetta computes "
             "with a wrong one: the 32-bit game on a Mac leaves the others' simulation",
             "Write it with SCFA_X87 (src/legacy/math/X87Block.h), which tells the compiler to keep nothing there"}
          );
        }
      }
    }
    if (const auto block = texts.find(macro); block != texts.end()) {
      const std::size_t code = block->second.find("#define SCFA_X87(");
      for (const std::string name : {"xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "memory"}) {
        if (code == std::string::npos || block->second.find('"' + name + '"', code) == std::string::npos) {
          breaches.push_back(
            {macro,
             0,
             name,
             "SCFA_X87 does not name it as overwritten, so the compiler may keep a value of the caller there",
             "Put it back into the last list of SCFA_X87"}
          );
        }
      }
    }
    return breaches;
  }

  /**
   * Classes of ours with a base I<Name> that the engine does not declare: it is a library's interface.
   */
  Breaches SharedInterfaces(
    const Texts& texts
  )
  {
    const auto isName = [](const char c) {
      return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
    };
    const auto nameAt = [&](const std::string& text, std::size_t at) {
      const std::size_t from = at;
      while (at < text.size() && isName(text[at])) {
        ++at;
      }
      return text.substr(from, at - from);
    };
    std::set<std::string> ours;
    for (const auto& [file, text] : texts) {
      for (const std::string word : {"class ", "struct "}) {
        for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
          std::size_t name = at + word.size();
          if (text.compare(name, 2, "[[") == 0) { // an attribute, such as clang::lto_visibility_public
            name = std::min(text.find("]] ", name), text.size() - 3) + 3;
          }
          ours.insert(nameAt(text, name));
        }
      }
    }
    Breaches breaches;
    const auto ofLibrary = [&](std::string base) {
      base.erase(base.find_last_not_of(" \n\r\t") + 1);
      std::size_t name = base.size();
      while (name > 0 && isName(base[name - 1])) {
        --name;
      }
      base.erase(0, name);
      const bool isInterface =
        base.size() > 2 && base[0] == 'I' && std::isupper(static_cast<unsigned char>(base[1])) != 0;
      return isInterface && !ours.contains(base) && !kSeenAsShared.contains(base) ? base : std::string();
    };
    // Reads the head of a class from behind its first word: attributes, the name, then the bases behind a colon.
    const auto look = [&](const std::string& file, const std::string& text, const std::size_t from) {
      int depth = 0;
      std::size_t base = 0; // where the one being read begins, once the colon is there
      for (std::size_t at = from; at < text.size(); ++at) {
        const char c = text[at];
        if (c == '(' || c == '[' || c == '<') {
          ++depth;
        } else if (c == ')' || c == ']' || c == '>') {
          if (--depth < 0) { // it was a parameter of a template or of a function
            return;
          }
        } else if (c == ';' || c == '}') {
          return;
        } else if (depth > 0) {
          continue;
        } else if (text.compare(at, 2, "::") == 0) {
          ++at;
        } else if (c == ':' && base == 0) {
          base = at + 1;
        } else if (c == '{' || c == ',') {
          if (base == 0) {
            return;
          }
          if (const std::string name = ofLibrary(text.substr(base, at - base)); !name.empty()) {
            breaches.push_back(
              {file,
               LineAt(text, from),
               "a class of the engine implements " + name + ", which a library declares",
               "with ThinLTO the linker may take it for the only one, and a call to an object of the library runs it",
               "When the interface has __declspec(uuid), add it to kSeenAsShared. Else declare it "
               "[[clang::lto_visibility_public]]"}
            );
          }
          if (c == '{') {
            return;
          }
          base = at + 1;
        }
      }
    };
    for (const auto& [file, text] : texts) {
      for (const std::string word : {"class ", "struct "}) {
        for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
          look(file, text, at + word.size());
        }
      }
    }
    return breaches;
  }

  /**
   * The brace that opens the class or function around `from`; npos when there is none.
   */
  std::size_t BraceAround(
    const std::string& text,
    std::size_t from
  )
  {
    for (int depth = 0; from != 0 && depth != 1;) {
      from = text.find_last_of("{}", from - 1);
      if (from == std::string::npos) {
        break;
      }
      depth += text[from] == '{' ? 1 : -1;
    }
    return from;
  }

  /**
   * Every name behind the colon of a class: what some class of the engine implements or extends.
   */
  std::set<std::string> Implemented(
    const Texts& texts
  )
  {
    std::set<std::string> names;
    for (const auto& [file, text] : texts) {
      for (const std::string word : {"class ", "struct "}) {
        for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
          std::size_t colon = text.find_first_of(":;{}", at);
          while (colon != std::string::npos && text.compare(colon, 2, "::") == 0) {
            colon = text.find_first_of(":;{}", colon + 2);
          }
          if (colon == std::string::npos || text[colon] != ':') {
            continue;
          }
          std::string name;
          for (std::size_t c = colon + 1; c < text.size() && !std::string_view(";{}").contains(text[c]); ++c) {
            if (std::isalnum(static_cast<unsigned char>(text[c])) != 0 || text[c] == '_') {
              name += text[c];
            } else if (!name.empty()) {
              names.insert(std::exchange(name, {}));
            }
          }
          names.insert(name);
        }
      }
    }
    // `using A = B<int>;`: who implements A implements B.
    static const std::regex alias(R"(\busing\s+(\w+)\s*=\s*([\w:]+))");
    for (const auto& [file, text] : texts) {
      for (std::size_t at = text.find("using "); at != std::string::npos; at = text.find("using ", at + 1)) {
        const std::string line = text.substr(at, text.find(';', at) - at);
        std::smatch match;
        if (std::regex_search(line, match, alias) && names.contains(match[1].str())) {
          const std::string of = match[2].str();
          names.insert(of.substr(of.rfind(':') + 1));
        }
      }
    }
    return names;
  }

  /**
   * An interface that no class of the engine implements: when it has objects, they come from outside, such as Steam's.
   * The first class of ours that implements it, a wrapper for example, would get the calls for the library's object. An
   * interface that comes together with its wrapper is not seen here; the rule below sees one of the system.
   */
  Breaches OutsideInterfacesNotMarked(
    const Texts& texts
  )
  {
    // A made-up class of CAiReconDBImplTypeInfo.cpp, through which an object of the engine is deleted.
    static const std::set<std::string> kNotOfALibrary{"DeleteWithFlagSlot0"};
    const std::set<std::string> implemented = Implemented(texts);
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      std::set<std::size_t> seen;
      for (std::size_t at = text.find("= 0;"); at != std::string::npos; at = text.find("= 0;", at + 1)) {
        const std::size_t from = text.find_last_of(";{}", at) + 1;
        if (!text.substr(from, at - from).contains("virtual ")) {
          continue;
        }
        const std::size_t body = BraceAround(text, from);
        if (body == std::string::npos || !seen.insert(body).second) {
          continue;
        }
        const std::size_t head = text.find_last_of(";{}", body - 1) + 1;
        const std::string before = text.substr(head, body - head); // a comment above the class too
        const std::size_t begin = std::max(before.rfind("class ") + 1, before.rfind("struct ") + 1);
        if (begin == 0) {
          continue;
        }
        const std::string all = before.substr(begin - 1);
        if (all.contains("lto_visibility_public") || all.contains("__declspec(uuid")) {
          continue;
        }
        // The last word before the bases: attributes and macros stand in front of the name, and `final` behind it.
        std::size_t end = all.find(':');
        while (end != std::string::npos && all.compare(end, 2, "::") == 0) {
          end = all.find(':', end + 2);
        }
        std::string name;
        std::istringstream words(all.substr(0, end));
        for (std::string word; words >> word;) {
          if (word != "final") {
            name = word.substr(word.rfind(':') + 1);
          }
        }
        if (implemented.contains(name) || kNotOfALibrary.contains(name)) {
          continue;
        }
        breaches.push_back(
          {file,
           LineAt(text, body),
           "no class of the engine implements " + name + ", so an object of it comes from outside",
           "with ThinLTO the first class of ours that implements it gets the calls for the library's object",
           "Declare it [[clang::lto_visibility_public]] (docs/reference/SWITCHES.md, \"What a released game is built "
           "with\"), or "
           "delete it when nothing uses it"}
        );
      }
    }
    return breaches;
  }

  /**
   * An interface that the engine declares itself, and that a system library implements: its functions have the calling
   * convention of the system. The linker sees the engine's classes alone, and sends a call for the library's object to
   * them.
   */
  Breaches LibrariesInterfacesNotMarked(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      std::set<std::size_t> seen;
      for (const std::string convention : {"__stdcall", "STDMETHODCALLTYPE", "WINAPI"}) {
        for (std::size_t at = text.find(convention); at != std::string::npos; at = text.find(convention, at + 1)) {
          const std::size_t from = text.find_last_of(";{}", at) + 1;
          const std::string function = text.substr(from, text.find(';', at) - from);
          if (!function.contains("virtual ") || !function.contains("= 0")) {
            continue;
          }
          const std::size_t body = BraceAround(text, from);
          if (body == std::string::npos || !seen.insert(body).second) {
            continue;
          }
          const std::size_t head = text.find_last_of(";{}", body - 1) + 1;
          std::string name = text.substr(head, body - head);
          name.erase(name.find_last_not_of(" \n") + 1);
          if (name.contains("lto_visibility_public") || name.contains("__declspec(uuid")) {
            continue;
          }
          breaches.push_back(
            {file,
             LineAt(text, head + name.rfind('\n') + 1),
             "an interface of a system library has no mark:" + name.substr(name.rfind('\n') + 1),
             "with ThinLTO a call to the library's object can run the function of an engine class that wraps it",
             "Declare it [[clang::lto_visibility_public]] (docs/reference/SWITCHES.md, \"What a released game is built "
             "with\")"}
          );
        }
      }
    }
    return breaches;
  }

  /**
   * A texture that is taken for another class than it has. A map's textures are RD3DTextureResource, those that the
   * engine draws are CD3DDynamicTextureSheet. Without direct calls the class table still found the right function.
   */
  Breaches TexturesTakenForAnotherClass(
    const Texts& texts
  )
  {
    static const std::regex cast(
      R"((static|reinterpret)(_pointer)?_cast<[^<>]*\b(CD3DDynamicTextureSheet|RD3DTextureResource)\b[^<>]*>)"
    );
    // The first two get it from the resource manager by its own type, whose factory makes no other class; the third is
    // for masks, which `Finalize` has replaced by dynamic ones.
    static const std::map<std::string, std::size_t> right{
      {"src/moho/render/d3d/CD3DDeviceResources.cpp", 1},
      {"src/moho/render/UnitReadAhead.cpp", 1},
      {"src/moho/terrain/CWldTerrainRes.cpp", 1}
    };
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!text.contains("CD3DDynamicTextureSheet") && !text.contains("RD3DTextureResource")) {
        continue; // most files: the expression is slow
      }
      const auto known = right.find(file);
      std::size_t left = known == right.end() ? 0 : known->second;
      for (std::sregex_iterator it(text.begin(), text.end(), cast), end; it != end; ++it) {
        if (left != 0) {
          --left;
          continue;
        }
        breaches.push_back(
          {file,
           LineAt(text, static_cast<std::size_t>(it->position())),
           "a texture is cast: " + it->str(),
           "when it has the other class, a direct call runs that class's function, and the game crashes as a map loads",
           "Take ID3DTextureSheet, which both are. If the texture always has this class, count the cast here"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    NothingThatMakesTheGameFastIsLeftOut
  )
  {
    ExpectKept([](const Texts& texts) {
      Breaches breaches = Missing(texts, kNeeds);
      for (auto& breach : breaches) {
        breach.todo += ". See docs/rules/the-fastest-right-way-is-taken.md";
      }
      return breaches;
    });
    ExpectEveryWordCounts(kNeeds);
  }

  /**
   * The reasons why a system goes without an optimization that are no fault: the tool or the system does not have it,
   * does it by itself, or somebody still has to record it. A new one is a decision of a reviewer.
   */
  const std::set<std::string> kNoFault{
    "a call there would load an address first",
    "a class is hidden there unless it is exported",
    "a function is hidden there unless it is exported",
    "Apple's linker does it by itself",
    "it computes on the x87 unit",
    "it has a profile of its own",
    "it is for ARM64 only",
    "it warns about LLVM's library that writes the counts, stripped like the C++ one, and a warning stops the link",
    "lld-link sees it in the objects",
    "only Android's programs for the checks have a static C library",
    "only emulators run it",
    "part of -O3",
    "the compiler does it for ELF programs only",
    "the profile is its own",
    "its header asks for no instruction",
    "its libc++ has the functions in std::__1, where Apple's has them",
    "the row before does it",
  };

  /**
   * An optimization that is left out for another reason than those, without the issue of the fault behind it.
   */
  Breaches FaultsWithoutAnIssue(
    const Texts& texts
  )
  {
    static const std::regex cell(R"re(([A-Z][A-Z0-9+]*)\s+"-- ([^"]*)")re");
    static const std::regex link(R"re( \([^()]*\)$)re");
    static const std::regex issue(R"re(https://github\.com/Draiget/scfa-re/issues/\d+)re");
    Breaches breaches;
    for (const std::string file :
         {"cmake/settings/fast.cmake", "cmake/settings/profile.cmake", "cmake/settings/released.cmake"}) {
      const auto found = texts.find(file);
      if (found == texts.end()) {
        breaches.push_back(
          {file, 1, "it is not there", "nobody would see what a game lacks", "Name the new file here"}
        );
        continue;
      }
      const std::string& text = found->second;
      for (std::sregex_iterator it(text.begin(), text.end(), cell), end; it != end; ++it) {
        const std::string reason = (*it)[2].str();
        if (std::regex_search(reason, issue) || kNoFault.contains(std::regex_replace(reason, link, ""))) {
          continue;
        }
        breaches.push_back(
          {file,
           LineAt(text, static_cast<std::size_t>(it->position())),
           (*it)[1].str() + " goes without an optimization because \"" + reason + "\", and no issue is named",
           "a fault that is only switched off stays in the code, and its players keep the slower game "
           "(docs/rules/every-gain-stays-and-the-cause-is-cured.md)",
           "Find the function and cure it there. Until then link the issue in the reason. If it is no fault, add it to "
           "kNoFault"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    AGainLeftOutForAFaultHasItsIssue
  )
  {
    ExpectKept(FaultsWithoutAnIssue);
  }

  TEST(
    OptimizeRules,
    AGainLeftOutForAFaultHasItsIssue_FindsOneWithout
  )
  {
    const std::string released = "cmake/settings/released.cmake";
    const std::string fast = "cmake/settings/fast.cmake";
    const auto finds = [](const std::string& file, const std::string& from, const std::string& to) {
      ExpectFound(FaultsWithoutAnIssue, Planted(Checkout(), file, from, to), file, "no issue is named");
    };
    const std::string unrecorded =
      "\"-- a profile for this architecture has yet to be recorded (https://github.com/Draiget/scfa-re/issues/1076)\"";
    finds(released, unrecorded, "\"-- recorded games go out of step\"");
    finds(released, unrecorded, "\"-- it crashes (docs/reference/SWITCHES.md)\"");
    finds(
      released,
      "THINLTO \"optimized across files\"\n",
      "THINLTO \"optimized across files\"\n  WINDOWS+X86 \"-- a fault\"\n"
    );
    finds(fast, "  WINDOWS -flto=thin\n", "  WINDOWS+X86 \"-- other results\"\n  WINDOWS -flto=thin\n");
    const Texts named = Planted(
      Checkout(), released, unrecorded, "\"-- its games go out of step (https://github.com/Draiget/scfa-re/issues/1)\""
    );
    EXPECT_TRUE(FaultsWithoutAnIssue(named).empty());
  }

  /**
   * Pairs of a system and a processor that people get, though nobody has played the recorded games with them.
   */
  Breaches PairsThatNobodyPlayed(
    const Texts& texts
  )
  {
    Breaches breaches;
    const std::string file = "cmake/settings/released.cmake";
    for (const Command& command : ReadCommands(file, texts.at(file))) {
      if (command.name != "scfa_played") {
        continue;
      }
      for (std::size_t word = 1; word + 1 < command.words.size(); word += 2) {
        if (command.At(word + 1).contains("GAP")) {
          breaches.push_back(
            {file,
             command.line,
             command.At(word) + " with " + command.At(0) + ": no three recorded games came out equal yet",
             "its players would leave the others' game. It builds, but no release publishes it",
             "Play the core replays of docs/development/PR_REPLAY_CHECK.md with this very game, first one with a "
             "changed order, "
             "which has to fail. Then name them in place of GAP, and never one that was not played"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    EachReleasedPairWasPlayed
  )
  {
    ExpectKept(PairsThatNobodyPlayed);
  }

  TEST(
    OptimizeRules,
    EachReleasedPairWasPlayed_FindsAGap
  )
  {
    const std::string file = "cmake/settings/released.cmake";
    const std::string games = "scfa_played(THINLTO\n  LINUX+X64 \"1 2 3 (https://example.org/x)\"\n  WINDOWS+X86 ";
    ExpectFound(PairsThatNobodyPlayed, {{file, games + "\"GAP (https://example.org/x)\")\n"}}, file, "WINDOWS+X86");
    EXPECT_TRUE(PairsThatNobodyPlayed({{file, games + "\"4 5 6 (https://example.org/x)\")\n"}}).empty());
  }

  /**
   * On Android SCFA_PLATFORM_LINUX is on as well: a condition says whether that system is meant too.
   */
  Breaches LinuxThatForgetsAndroid(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file == "cmake/base/platform.cmake" || (!file.ends_with(".cmake") && !file.ends_with("CMakeLists.txt"))) {
        continue;
      }
      for (std::size_t at = text.find("SCFA_PLATFORM_LINUX"); at != std::string::npos;
           at = text.find("SCFA_PLATFORM_LINUX", at + 1)) {
        const std::size_t from = text.rfind('\n', at) + 1;
        const std::string line = text.substr(from, text.find('\n', at) - from);
        const std::size_t first = line.find_first_not_of(' ');
        if (line[first] == '#' || !line.contains("if(") || line.contains("ANDROID") || line.contains("# Android too")) {
          continue;
        }
        breaches.push_back(
          {file,
           LineAt(text, at),
           "a condition on Linux does not say whether Android is meant",
           "SCFA_PLATFORM_LINUX is on there too, and what is of the host, as its libc++, ends up in the app",
           "Add AND NOT SCFA_PLATFORM_ANDROID, or `# Android too` behind it"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    LinuxSaysWhetherAndroidIsMeant
  )
  {
    ExpectKept(LinuxThatForgetsAndroid);
    const char* const file = "cmake/programs/client.cmake";
    ExpectFound(
      LinuxThatForgetsAndroid, Planted(Checkout(), file, "", "if(SCFA_PLATFORM_LINUX)\nendif()\n"), file, "Android"
    );
  }

  TEST(
    OptimizeRules,
    EachPresetStopsAtAnOptionThatNoFileReads
  )
  {
    ExpectKept(PresetsThatPassUnreadOptions);
    ExpectFound(
      PresetsThatPassUnreadOptions,
      Planted(Checkout(), kPresets, R"("errors": { "unusedCli": true })", R"("errors": { "unusedCli": false })"),
      kPresets,
      "misspelt -D option"
    );
    const std::string child = "\"name\": \"macos-arm64-dev\",";
    ExpectFound(
      PresetsThatPassUnreadOptions,
      Planted(Checkout(), kPresets, child, child + " \"errors\": { \"unusedCli\": false },"),
      kPresets,
      "macos-arm64-dev passes over a misspelt -D option"
    );
  }

  TEST(
    OptimizeRules,
    EachFormStopsAtAWarning
  )
  {
    const auto samples = rules::CheckRuleSamples();
    const auto clean = std::ranges::find_if(samples, [](const SampleResult& sample) {
      return sample.rule == "mode-warnings" && sample.expected.empty();
    });
    ASSERT_NE(clean, samples.end());
    for (const auto& fault : clean->found) {
      ADD_FAILURE() << fault.file << ':' << fault.line << ": " << fault.found
                    << " (docs/rules/every-stage-is-as-strict-as-it-can-be.md)";
    }
  }

  /**
   * Checks of pull requests that build another form than people work with or get: its objects serve nobody else.
   */
  Breaches ChecksOfAnotherForm(
    const Texts& texts
  )
  {
    const Presets presets(texts);
    Breaches breaches;
    int found = 0;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with("cmake/launch/checks/")) {
        continue;
      }
      for (const auto& command : ReadCMake(file, text)) {
        if (command.name != "scfa_check_configure") {
          continue;
        }
        ++found;
        const std::string preset = command.At(0);
        const std::string mode = presets.Value(preset, "SCFA_MODE");
        if (mode == "DEV" || mode == "RELEASE") {
          continue;
        }
        breaches.push_back(
          {file,
           command.line,
           preset + (mode.empty() ? " is no preset with a mode" : " is of the mode " + mode),
           "what is green in another form says little about the daily build and the game, and shares no object with "
           "them",
           "Take <system>-<architecture>-dev, or a preset -release when the check is about the game that people get"}
        );
      }
    }
    if (found == 0) {
      breaches.push_back(
        {"cmake/launch/checks", 1, "no configure was found", "this rule would find nothing", "Correct the pattern here"}
      );
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    ChecksBuildTheDailyOrTheReleasedForm
  )
  {
    ExpectKept(ChecksOfAnotherForm);
    const char* const check = "cmake/launch/checks/linux-client.cmake";
    const auto plant = [&](const char* preset, const char* part) {
      ExpectFound(
        ChecksOfAnotherForm,
        Planted(Checkout(), check, "scfa_check_configure(linux-x64-dev", std::string("scfa_check_configure(") + preset),
        check,
        part
      );
    };
    plant("linux-x64-play", "linux-x64-play is of the mode PLAY");
    plant("linux-clang-x64-release-plain", "is no preset with a mode");
    ExpectFound(
      ChecksOfAnotherForm,
      Planted(Checkout(), check, "scfa_check_configure(linux-x64-dev", "scfa_check_configure(\n  linux-x64-play"),
      check,
      "linux-x64-play is of the mode PLAY"
    );
  }

  TEST(
    OptimizeRules,
    ThePresetsNameAModeAndNoSwitch
  )
  {
    ExpectKept(PresetsThatDecideAlone);
    const auto plant = [](const std::string& from, const std::string& to, const char* part) {
      ExpectFound(PresetsThatDecideAlone, Planted(Checkout(), kPresets, from, to), kPresets, part);
    };
    plant("\"SCFA_MODE\": \"RELEASE\"", "\"SCFA_MODE\": \"DEV\"", "is not of the mode RELEASE");
    plant("\"SCFA_MODE\": \"RELEASE\"", "\"SCFA_MODE\": \"RELEASE\", \"SCFA_THINLTO\": \"OFF\"", "sets SCFA_THINLTO");
    plant(
      "\"SCFA_MODE\": \"RELEASE\"",
      "\"SCFA_MODE\": \"RELEASE\", \"CMAKE_BUILD_TYPE\": \"Debug\"",
      "sets CMAKE_BUILD_TYPE"
    );
    plant(
      "\"inherits\": [\"launch-base\", \"clang-x86-release\"]",
      "\"inherits\": [\"launch-base\", \"clang-x64-release\"]",
      "clang-x86-release has no daily build"
    );
  }

  TEST(
    OptimizeRules,
    TheOptionsStandInOnePlace
  )
  {
    Texts texts = Checkout();
    const Breaches breaches = OptionsInOtherPlaces(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const char* const engine = "cmake/engine/objects/whole-engine-on-windows.cmake";
    for (const std::string option :
         {"-O2",
          "/clang:-ffast-math",
          "/fp:fast",
          "-march=native",
          "-Wl,--icf=all",
          "/OPT:NOICF",
          "-Xclang;-ffast-math",
          "-Xlinker=--icf=all",
          "-Xlink=/OPT:NOICF",
          "/WHOLEARCHIVE:archive.lib"}) {
      Texts planted = texts;
      planted[engine] += "target_compile_options(scfa_engine PRIVATE " + option + ")\n";
      ExpectFound(OptionsInOtherPlaces, planted, engine, option);
    }
    // A check that looks for an option names it. One that gives an option is no such check, whatever its name.
    const char* const check = "cmake/engine/gates/check-x87-commands.cmake";
    ASSERT_TRUE(OnlyLooks(check, texts.at(check)));
    for (const char* const line :
         {"target_compile_options(scfa_sim PRIVATE -O2)\n",
          "scfa_every_target(LINK_OPTIONS -O2)\n",
          "set_property(SOURCE a.cpp PROPERTY COMPILE_OPTIONS -O2)\n",
          "set(CMAKE_CXX_FLAGS -O2)\n"}) {
      Texts planted = texts;
      planted[check] += line;
      ExpectFound(OptionsInOtherPlaces, planted, check, "-O2");
    }
  }

  /**
   * The script plants a missing answer, two that are as good as each other and an unknown value in each dimension.
   */
  TEST(
    OptimizeRules,
    TheRowsOfTheSettingsAnswerForEachSystem
  )
  {
    const std::string said = Prints("-P \"" + (kSource / kCheck).string() + "\"");
    EXPECT_NE(said.find("cmake/settings is right"), std::string::npos) << said;
  }

  /**
   * Each profile in cmake/options/pgo without the file that says what the compiler found in it when it was recorded.
   */
  Breaches ProfilesNobodyCanCompare(
    const Texts& texts
  )
  {
    static const std::regex source(R"((^|\n)[1-9][0-9]* src/\S+\.cpp\n)");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with(".profdata")) {
        continue;
      }
      const std::string beside = file.substr(0, file.rfind('.')) + ".matches";
      const auto matches = texts.find(beside);
      if (matches == texts.end() || !std::regex_search(matches->second, source)) {
        breaches.push_back(
          {file,
           1,
           "no source with its functions in " + beside,
           "nothing tells when a profile fits the code no longer, and no game can be released with this one",
           "Add the files that `scfa profile` and `profile --store` write together"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    EachStoredProfileCanBeCompared
  )
  {
    Texts texts;
    ReadWhere(texts, "cmake/options/pgo", [](const std::string&) { return true; });
    const Breaches breaches = ProfilesNobodyCanCompare(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const std::string profile = "cmake/options/pgo/headless-linux-x64.profdata";
    const std::string beside = "cmake/options/pgo/headless-linux-x64.matches";
    texts[beside] = "# Recorded\n";
    ExpectFound(ProfilesNobodyCanCompare, texts, profile, beside);
    texts.erase(beside);
    ExpectFound(ProfilesNobodyCanCompare, texts, profile, beside);
  }

  constexpr const char* kTools = "cmake/settings/tools.cmake";

  /**
   * The number that stands in <text> behind <words> and before a dot, or "".
   */
  std::string NumberBehind(
    const std::string& text,
    const std::string_view words
  )
  {
    const std::size_t at = text.find(words);
    if (at == std::string::npos) {
      return "";
    }
    const std::size_t from = at + words.size();
    const std::size_t end = text.find_first_not_of("0123456789", from);
    return end != std::string::npos && text[end] == '.' ? text.substr(from, end - from) : "";
  }

  /**
   * Each profile that a release takes and that another major version of LLVM recorded than the one that builds it.
   */
  Breaches ProfilesOfAnotherCompiler(
    const Texts& texts
  )
  {
    std::map<std::string, std::string, std::less<>> compilers;
    for (const Command& row : CMakeCommands(texts, kTools)) {
      if (row.name == "scfa_tool" && row.At(1) == "llvm" && row.At(2) == "RELEASE") {
        std::string system = "-" + row.At(0);
        std::ranges::transform(system, system.begin(), [](const unsigned char letter) {
          return static_cast<char>(std::tolower(letter));
        });
        compilers.emplace(system, row.At(3).substr(0, row.At(3).find('.')));
      }
    }
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      // one for another compiler has that one in its name (scfa_processor_profile_name)
      if (
        !file.starts_with("cmake/options/pgo/") || !file.ends_with(".matches") || !NumberBehind(file, "clang-").empty()
      ) {
        continue;
      }
      std::string wanted;
      for (const auto& [system, release] : compilers) {
        if (file.contains(system + "-") || file.contains(system + ".")) {
          wanted = release;
        }
      }
      if (wanted.empty() || NumberBehind(text, "LLVM version ") != wanted) {
        breaches.push_back(
          {file,
           1,
           wanted.empty() ? "for a system whose compiler " + std::string(kTools) + " does not name"
                          : "not recorded by LLVM " + wanted + ", which builds this system's game",
           "another major version splits and inlines functions otherwise, so part of the counts fits nothing and the "
           "game "
           "gets slower without a word",
           "Record it again with the new compiler, `scfa profile` and `profile --store --released`, in the pull "
           "request that "
           "raises it"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    EachStoredProfileIsOfTheCompilerThatBuildsTheGame
  )
  {
    Texts texts;
    ReadWhere(texts, "cmake/options/pgo", [](const std::string&) { return true; });
    ReadWhere(texts, "cmake/settings", [](const std::string&) { return true; });
    const Breaches breaches = ProfilesOfAnotherCompiler(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    // a raised compiler, for each system by itself
    for (const auto& [system, profile] : std::map<std::string, std::string>{
           {"WINDOWS", "cmake/options/pgo/headless-windows-x64.matches"},
           {"LINUX", "cmake/options/pgo/headless-linux-x64.matches"},
           {"MACOS", "cmake/options/pgo/headless-macos-arm64.matches"}
         }) {
      Texts planted = texts;
      std::string& tools = planted[kTools];
      const std::string start = "scfa_tool(" + system + " llvm RELEASE ";
      ASSERT_NE(tools.find(start), std::string::npos) << system;
      tools.insert(tools.find(start) + start.size(), "9");
      ExpectFound(ProfilesOfAnotherCompiler, planted, profile, "not recorded by LLVM 9");
      EXPECT_EQ(ProfilesOfAnotherCompiler(planted).size(), system == "WINDOWS" ? 2u : 1u) << system;
    }
    Texts planted = texts;
    planted["cmake/options/pgo/headless-linux-x64.matches"] = "1 src/a.cpp\n";
    ExpectFound(
      ProfilesOfAnotherCompiler, planted, "cmake/options/pgo/headless-linux-x64.matches", "not recorded by LLVM"
    );
    planted = texts;
    planted["cmake/options/pgo/headless-macos-apple-m4-appleclang-21.matches"] = "# LLVM version 21.0.0.\n";
    EXPECT_TRUE(ProfilesOfAnotherCompiler(planted).empty()) << "one that is only for another compiler";
    planted["cmake/options/pgo/headless-beos-x64.matches"] = "# LLVM version 23.1.7.\n";
    ExpectFound(ProfilesOfAnotherCompiler, planted, "cmake/options/pgo/headless-beos-x64.matches", "does not name");
  }

  constexpr const char* kKnownFaults = "cmake/settings/memory-ignored.txt";
  constexpr const char* kPassesOver = "-fsanitize-ignorelist=<source>/cmake/settings/memory-ignored.txt";

  bool IsName(
    const std::string_view text
  )
  {
    return !text.empty() && std::ranges::all_of(text, IsNameLetter);
  }

  /**
   * `global:<mangled name>=init`: one object for AddressSanitizer.
   */
  bool IsOneObject(
    std::string_view text
  )
  {
    if (!Take(text, "global:") || !text.ends_with("=init")) {
      return false;
    }
    return IsName(text.substr(0, text.size() - std::string_view("=init").size()));
  }

  /**
   * `[<kind>]`: one kind of undefined behaviour, not all that a sanitizer finds.
   */
  bool IsOneKind(
    std::string_view text
  )
  {
    if (!Take(text, "[") || !text.ends_with(']') || text == "address]" || text == "undefined]") {
      return false;
    }
    while (true) {
      const std::size_t word = CountAtStart(text, IsLowLetter);
      text.remove_prefix(word);
      if (word == 0 || text == "]") {
        return word > 0;
      }
      if (!Take(text, "-")) {
        return false;
      }
    }
  }

  /**
   * `fun:<name>` with at least five letters of it, or in braces its two names: for macOS and Linux, and for Windows.
   */
  bool IsOneFunction(
    std::string_view text
  )
  {
    if (!Take(text, "fun:")) {
      return false;
    }
    if (!Take(text, "{*")) {
      Take(text, "*");
      text.remove_suffix(text.ends_with('*') ? 1 : 0);
      return text.size() >= 5 && IsName(text) && !IsDigit(text.front());
    }
    const std::size_t comma = text.find("*,*");
    if (comma == std::string_view::npos || !text.ends_with("*}")) {
      return false;
    }
    std::string_view others = text.substr(0, comma);
    std::string_view windows = text.substr(comma);
    Take(windows, "*,*");
    if (others.empty() || !(IsHighLetter(others.front()) || IsDigit(others.front())) || windows.size() < 2 + 6) {
      return false;
    }
    windows.remove_suffix(2);
    const std::size_t start = CountAtStart(others, IsNameLetter);
    others.remove_prefix(start);
    TakeOneOf(others, {"[12]", "*"});
    return start >= 6 && std::ranges::all_of(others, IsNameLetter) &&
      std::ranges::all_of(windows, [](const char letter) {
      return IsNameLetter(letter) || letter == '@' || letter == '?' || letter == '$';
    });
  }

  /**
   * What the memory tests pass over without an issue that says why, or with a wider entry than one object for
   * AddressSanitizer and one file for one kind of undefined behaviour, and each other build that takes the list.
   */
  Breaches FaultsPassedOverUnsaid(
    const Texts& texts
  )
  {
    static const std::regex issue(R"(https://github\.com/Draiget/scfa-re/issues/[0-9]+$)");
    Breaches breaches;
    bool said = false;    // by the comment right above, for the functions of a kind up to the next empty line
    bool section = false; // whether a kind is named: what stands behind it is a function
    for (const auto& [line, text] : Lines(texts.at(kKnownFaults))) {
      if (text.starts_with('#')) {
        said = said || std::regex_search(text, issue);
        continue;
      }
      const bool begins = IsOneKind(text);
      section = section || begins;
      if (!text.empty() && (!said || !(begins || (section ? IsOneFunction(text) : IsOneObject(text))))) {
        breaches.push_back(
          {kKnownFaults,
           line,
           text +
             (said ? " is more than the start of one object, or one function for one kind" : " has no issue above it"),
           "a fault that nobody is told about stays, and `scfa test memory` says that all is well",
           "Name one object, `global:<its mangled name>=init`, or below `[<kind>]` one function, `fun:<its mangled "
           "name>`, and "
           "above it the open issue that cures it. A file, `src:`, does nothing: the cache hands the compiler a text "
           "without one"}
        );
      }
      said = said && section && !text.empty();
    }
    int rows = 0;
    for (const Command& command :
         CommandsOf(texts, R"((cmake|src|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      const std::string words = Line(command);
      const bool row = command.name == "scfa_setting" && words.contains(" FOR everything WHEN ASAN ");
      if (words.contains("-fsanitize-ignorelist") || words.contains("-fsanitize-blacklist")) {
        rows += row && words.contains(kPassesOver) ? 1 : 100;
      }
      if (command.name == "scfa_mode" && words.contains(" ASAN") && command.At(0) != "MEMORY") {
        breaches.push_back(
          {command.file,
           command.line,
           "the mode " + command.At(0) + " has ASAN",
           "with it comes the list of the faults that are passed over",
           "Leave ASAN to the mode MEMORY, in which only tests are built"}
        );
      }
    }
    if (rows != 1) {
      breaches.push_back(
        {"cmake/settings/diagnose.cmake",
         1,
         "not one row with -fsanitize-ignorelist, WHEN ASAN",
         "a released game could be built with it, or the memory tests with another list",
         "Keep the one row, and add a known fault to " + std::string(kKnownFaults)}
      );
    }
    const std::string& presets = texts.at(kPresets);
    for (const std::string name : {"linux-x64-memory", "linux-arm64-memory"}) {
      const std::size_t at = presets.rfind("\"configurePreset\": \"" + name + "\"");
      const std::string preset = at == std::string::npos ? "" : presets.substr(at, presets.find("\n    }", at) - at);
      if (!preset.contains("check_initialization_order=1")) {
        breaches.push_back(
          {kPresets,
           1,
           name + " has no check_initialization_order=1",
           "nobody would see an object that is used before its constructor has run",
           "Put it back into its ASAN_OPTIONS"}
        );
      }
    }
    return breaches;
  }

  constexpr const char* kFaultsOfMacOs = "tests/memory/KnownFaultsOfMacOs.cpp";

  /**
   * AddressSanitizer passes over a read in macOS itself by the name of the function that is wrong, and by no more.
   */
  Breaches MacOsPassedOverTooWide(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file != kFaultsOfMacOs && file.ends_with(".cpp") && text.contains("__asan_default_suppressions()")) {
        breaches.push_back(
          {file,
           1,
           "a second place of what AddressSanitizer passes over in macOS",
           "a program with both does not link",
           std::string("Add its line to ") + kFaultsOfMacOs}
        );
      }
    }
    const std::string& list = texts.at(kFaultsOfMacOs);
    const std::size_t begin = list.find("return \"");
    if (begin == std::string::npos || !list.contains("scfa-re/issues/")) {
      breaches.push_back(
        {kFaultsOfMacOs,
         1,
         "no list, or none with an issue",
         "nobody learns what is passed over",
         "Mend it or this rule"}
      );
      return breaches;
    }
    const auto is_word = [](const char letter) {
      return (letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') ||
        letter == '_';
    };
    // Each string of the list as the source writes it: its text before a closing quote, with a `\n` at its end allowed.
    std::string_view rest = std::string_view(list).substr(begin);
    while (!rest.empty()) {
      const std::size_t open = rest.find('"');
      if (open == std::string_view::npos) {
        break;
      }
      std::size_t at = open + 1;
      const std::size_t entry_begin = at;
      while (at < rest.size() && rest[at] != '"' && rest[at] != '\\') {
        ++at;
      }
      std::size_t after = at;
      if (at < rest.size() && rest[at] == '\\') {
        after = at + 1 < rest.size() && rest[at + 1] == 'n' ? at + 2 : rest.size();
      }
      if (after >= rest.size() || rest[after] != '"') {
        rest = rest.substr(open + 1);
        continue;
      }
      const std::string entry(rest.substr(entry_begin, at - entry_begin));
      rest = rest.substr(after + 1);
      constexpr std::string_view prefix = "interceptor_via_fun:";
      if (
        !entry.starts_with(prefix) || entry.size() == prefix.size() ||
        !std::ranges::all_of(entry.substr(prefix.size()), is_word)
      ) {
        breaches.push_back(
          {kFaultsOfMacOs,
           1,
           entry + " is more than one function",
           "a fault of ours that passes there stays, and `scfa test memory` says that all is well",
           "Name the one function of the system, `interceptor_via_fun:<its name>`, and its issue in the comment"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    TheMemoryTestsPassOverOneFunctionOfMacOs
  )
  {
    Texts texts = Checkout();
    ReadWhere(texts, "tests/memory", [](const std::string&) { return true; });
    const Breaches breaches = MacOsPassedOverTooWide(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const std::string known = "interceptor_via_fun:pdf_lexer_scan";
    for (const std::string wide :
         {"interceptor_name:strndup", "interceptor_via_lib:CoreGraphics", "interceptor_via_fun:*"}) {
      Texts planted = texts;
      std::string& list = planted[kFaultsOfMacOs];
      ASSERT_NE(list.find(known), std::string::npos);
      list.replace(list.find(known), known.size(), wide);
      ExpectFound(MacOsPassedOverTooWide, planted, kFaultsOfMacOs, wide + " is more than one function");
    }
    Texts planted = texts;
    planted["tests/core/Other.cpp"] = "const char* __asan_default_suppressions() { return 0; }";
    ExpectFound(MacOsPassedOverTooWide, planted, "tests/core/Other.cpp", "a second place");
  }

  /**
   * On macOS ThreadSanitizer looks at the order of locks and speaks of it only with both of these options.
   */
  constexpr std::array kLockOrderOptions = {"detect_deadlocks=1", "ignore_noninstrumented_modules=0"};

  Breaches LockOrderUnsaid(
    const Texts& texts
  )
  {
    const std::string& presets = texts.at(kPresets);
    const std::size_t races = presets.rfind("\"configurePreset\": \"macos-arm64-races\"");
    const std::string preset =
      races == std::string::npos ? "" : presets.substr(races, presets.find("\n    }", races) - races);
    std::smatch found;
    static const std::regex value(R"rx("TSAN_OPTIONS": "([^"]*)")rx");
    std::string options = ":" + (std::regex_search(preset, found, value) ? found[1].str() : "") + ":";
    std::ranges::replace_if(options, [](const char sign) {
      return sign == ' ' || sign == ',';
    }, ':'); // the runtime takes each
    Breaches breaches;
    for (const std::string option : kLockOrderOptions) {
      const std::size_t last = options.rfind(":" + option.substr(0, option.find('=') + 1)); // which decides
      if (last == std::string::npos || options.compare(last, option.size() + 2, ":" + option + ":") != 0) {
        breaches.push_back(
          {kPresets,
           1,
           "macos-arm64-races has no " + option,
           "two locks taken in both orders stop the game one day, and `scfa test races` stays silent about them on "
           "macOS",
           "Put it back into its TSAN_OPTIONS; tests/platform/LockOrderTests.cpp shows what it does"}
        );
      }
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    LocksInTheWrongOrderAreReportedOnMacOs
  )
  {
    const Texts texts = Checkout();
    const Breaches breaches = LockOrderUnsaid(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    for (const std::string option : kLockOrderOptions) {
      Texts planted = texts;
      std::string& presets = planted[kPresets];
      presets = std::regex_replace(presets, std::regex(option), "");
      ExpectFound(LockOrderUnsaid, planted, kPresets, "macos-arm64-races has no " + option);
      presets = std::regex_replace(texts.at(kPresets), std::regex(option), option + "0"); // =10, =00
      ExpectFound(LockOrderUnsaid, planted, kPresets, "macos-arm64-races has no " + option);
      const std::string name = option.substr(0, option.find('=') + 1);
      presets = std::regex_replace(texts.at(kPresets), std::regex(option), option + " " + name + "7"); // which decides
      ExpectFound(LockOrderUnsaid, planted, kPresets, "macos-arm64-races has no " + option);
    }
  }

  TEST(
    OptimizeRules,
    TheMemoryTestsPassOverNothingUnsaid
  )
  {
    const Texts texts = Checkout();
    const Breaches breaches = FaultsPassedOverUnsaid(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const auto plant = [&](const std::string& file, const std::string& text, const std::string& what) {
      Texts planted = texts;
      planted[file] += text;
      ExpectFound(FaultsPassedOverUnsaid, planted, file, what);
    };
    const std::string known = "\n# https://github.com/Draiget/scfa-re/issues/900\n";
    plant(kKnownFaults, "\nfun:*ReadsAll*\n", "has no issue above it");
    plant(kKnownFaults, "\n# Later.\n[null]\nfun:*ReadsAll*\n", "has no issue above it");
    for (const std::string wide :
         {"src:*",
          "src:*/src/*",
          "src:*/src/a.cpp",
          "fun:*",
          "fun:*main*",
          "fun:{*,*Reset@LuaObject@*}",
          "global:_ZN4moho1aE=init",
          "[*]",
          "[address]",
          "[undefined]",
          "[{null,enum}]"}) {
      plant(kKnownFaults, known + wide + "\n", "more than the start");
    }
    const std::string all = texts.at(kKnownFaults);
    const std::string objects = all.substr(0, all.find("\n[")); // up to the comment of the first kind
    for (const auto& [entry, what] : std::initializer_list<std::pair<std::string, std::string>>{
           {"\nglobal:_ZN4moho1aE=init\n", "has no issue above it"},
           {known + "global:*=init\n", "more than the start"},
           {known + "global:_ZN4moho1aE\n", "more than the start"},
           {known + "fun:*ReadsAll*\n", "more than the start"}
         }) {
      Texts planted = texts;
      planted[kKnownFaults] = objects + "\n" + entry;
      ExpectFound(FaultsPassedOverUnsaid, planted, kKnownFaults, what);
    }
    const std::string row =
      std::string("scfa_setting(more compile \"x\" FOR everything WHEN OPTIMIZED LINUX ") + kPassesOver + ")\n";
    plant("cmake/settings/diagnose.cmake", row, "not one row");
    plant("cmake/settings/modes.cmake", "scfa_mode(PEOPLE Release \"x\" RELEASED ASAN)\n", "the mode PEOPLE has ASAN");
    for (const std::string name : {"linux-x64-memory", "linux-arm64-memory"}) {
      Texts blind = texts;
      std::string& presets = blind[kPresets];
      const std::string look = "check_initialization_order=1";
      const std::size_t preset = presets.rfind("\"configurePreset\": \"" + name + "\"");
      presets.replace(presets.find(look, preset), look.size(), "check_initialization_order=0");
      ExpectFound(FaultsPassedOverUnsaid, blind, kPresets, name + " has no " + look);
    }
  }

  constexpr const char* kEngineBlocks = "-DSCFA_BLOCKS_FROM_MALLOC";

  /**
   * What would let `test memory` pass on Windows without a look at the engine's own blocks, or give another build the
   * allocator of that one.
   */
  Breaches EngineBlocksNobodyWatches(
    const Texts& texts
  )
  {
    int rows = 0;
    for (const Command& command :
         CommandsOf(texts, R"((cmake|src|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      const std::string words = Line(command);
      if (!words.contains("SCFA_BLOCKS_FROM_MALLOC")) {
        continue;
      }
      const bool row = command.name == "scfa_setting" && command.file == "cmake/settings/diagnose.cmake" &&
        words.contains(" FOR engine WHEN ASAN ") &&
        words.contains(" WINDOWS " + std::string(kEngineBlocks) + " LINUX ");
      rows += row ? 1 : 100;
    }
    Breaches breaches;
    if (rows != 1 || texts.at(kPresets).contains("SCFA_BLOCKS_FROM_MALLOC")) {
      breaches.push_back(
        {"cmake/settings/diagnose.cmake",
         1,
         "not one row with " + std::string(kEngineBlocks) + ", for the engine, WHEN ASAN, on Windows",
         "`scfa test memory` would pass there whatever the engine does with its blocks, or people would play "
         "with another allocator than the one that is tested",
         "Keep the one row engine-blocks"}
      );
    }
    return breaches;
  }

  constexpr const char* kReturnedOff = "-fsanitize-address-use-after-return=never";
  constexpr const char* kReturnedOn = "detect_stack_use_after_return=1";

  /**
   * What would let `test memory` report sound exceptions on Windows, or no longer look for a local that is used after
   * its function has returned where the compiler can.
   */
  Breaches ReturnedLocalsMisjudged(
    const Texts& texts
  )
  {
    int rows = 0;
    for (const Command& command :
         CommandsOf(texts, R"((cmake|src|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      const std::string words = Line(command);
      if (!words.contains("fsanitize-address-use-after-return")) {
        continue;
      }
      const bool row = command.name == "scfa_setting" && command.file == "cmake/settings/diagnose.cmake" &&
        words.contains(" FOR everything WHEN ASAN ") &&
        words.contains(" WINDOWS " + std::string(kReturnedOff) + " LINUX --");
      rows += row ? 1 : 100;
    }
    Breaches breaches;
    if (rows != 1) {
      breaches.push_back(
        {"cmake/settings/diagnose.cmake",
         1,
         "not one row with " + std::string(kReturnedOff) + ", WHEN ASAN, on Windows alone",
         "`scfa test memory` would report sound exceptions on Windows and crash at others, or no system would look for "
         "a local that is used after its function has returned",
         "Keep the one row address-returned until LLVM has solved what its comment names"}
      );
    }
    const std::string& presets = texts.at(kPresets);
    for (const auto& [name, looks] : std::initializer_list<std::pair<std::string, bool>>{
           {"windows-x64-memory", false},
           {"macos-arm64-memory", true},
           {"linux-x64-memory", true},
           {"linux-arm64-memory", true}
         }) {
      const std::size_t at = presets.rfind("\"configurePreset\": \"" + name + "\"");
      const std::string preset = at == std::string::npos ? "" : presets.substr(at, presets.find("\n    }", at) - at);
      if (preset.empty() || preset.contains(kReturnedOn) != looks) {
        breaches.push_back(
          {kPresets,
           1,
           name + (looks ? " has no " : " has ") + kReturnedOn,
           looks ? "nobody would see a local that is used after its function has returned"
                 : "the code for it is left out on Windows, so the preset would promise what is not looked for",
           looks ? "Put it back into its ASAN_OPTIONS" : "Take it out together with the row address-returned only"}
        );
      }
    }
    return breaches;
  }

  /**
   * Checks that the memory preset tests Clang's actual placement of the Windows runtime libraries.
   */
  Breaches RuntimeInTheWrongPlace(
    const Texts& texts
  )
  {
    const std::vector<Need> required{
      {"cmake/options/try-settings.cmake",
       "_scfa_try_settings",
       "scfa_check_windows_asan_link_order",
       {"${link}"},
       "a memory build would skip the check of Clang's actual link"},
      {"cmake/options/address-sanitizer.cmake",
       "scfa_check_windows_asan_link_order",
       "set",
       {"remaining", "${ARGN}", "-###"},
       "the check would run the linker instead of reading the driver command"},
      {"cmake/options/address-sanitizer.cmake",
       "scfa_check_windows_asan_link_order",
       "scfa_take_part",
       {"driver", "remaining"},
       "the invocation must fit on a Windows command line"},
      {"cmake/options/address-sanitizer.cmake",
       "scfa_check_windows_asan_link_order",
       "scfa_ask",
       {"COMMAND", "${driver}", "ERROR_VARIABLE", "trace"},
       "the check would lose the command which the Clang driver sends to LLD"},
      {"cmake/options/address-sanitizer.cmake",
       "scfa_check_windows_asan_link_order",
       "scfa_fault",
       {"option-effect", "the DLL before startup, the import library after C++ and the entire runtime thunk"},
       "an incorrect runtime initialization order would pass configure"},
    };
    return Missing(texts, required);
  }

  TEST(
    OptimizeRules,
    TheMemoryRuntimeHasItsPlaces
  )
  {
    const Texts texts = Checkout();
    const Breaches breaches = RuntimeInTheWrongPlace(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const char* const trial = "cmake/options/try-settings.cmake";
    const char* const runtime = "cmake/options/address-sanitizer.cmake";
    ExpectFound(
      RuntimeInTheWrongPlace,
      Planted(texts, trial, "scfa_check_windows_asan_link_order(${link})", ""),
      trial,
      "scfa_check_windows_asan_link_order"
    );
    ExpectFound(
      RuntimeInTheWrongPlace,
      Planted(texts, runtime, "COMMAND ${driver}", "COMMAND ${CMAKE_CXX_COMPILER}"),
      runtime,
      "${driver}"
    );
    ExpectFound(
      RuntimeInTheWrongPlace,
      Planted(texts, runtime, "set(remaining ${ARGN} \"-###\")", "set(remaining ${ARGN})"),
      runtime,
      "-###"
    );
    ExpectFound(
      RuntimeInTheWrongPlace, Planted(texts, runtime, "scfa_take_part(driver remaining)", ""), runtime, "scfa_take_part"
    );
    ExpectFound(
      RuntimeInTheWrongPlace,
      Planted(
        texts,
        runtime,
        "scfa_fault(option-effect FOUND \"the Windows AddressSanitizer link has this sequence",
        "scfa_note(option-effect FOUND \"the Windows AddressSanitizer link has this sequence"
      ),
      runtime,
      "scfa_fault"
    );
  }

  TEST(
    OptimizeRules,
    TheMemoryTestsWatchTheEnginesBlocks
  )
  {
    const Texts texts = Checkout();
    const Breaches breaches = EngineBlocksNobodyWatches(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const char* const rows = "cmake/settings/diagnose.cmake";
    const std::string on = std::string("WINDOWS ") + kEngineBlocks;
    ExpectFound(EngineBlocksNobodyWatches, Planted(texts, rows, on, "WINDOWS \"-- not now\""), rows, "not one row");
    ExpectFound(
      EngineBlocksNobodyWatches,
      Planted(texts, rows, "", "\nscfa_setting(x compile \"x\" FOR engine WHEN OPTIMIZED " + on + ")\n"),
      rows,
      "not one row"
    );
    ExpectFound(
      EngineBlocksNobodyWatches,
      Planted(texts, "src/CMakeLists.txt", "", "\nadd_compile_definitions(SCFA_BLOCKS_FROM_MALLOC)\n"),
      rows,
      "not one row"
    );
  }

  TEST(
    OptimizeRules,
    TheMemoryTestsLeaveExceptionsWhole
  )
  {
    const Texts texts = Checkout();
    const Breaches breaches = ReturnedLocalsMisjudged(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    const char* const rows = "cmake/settings/diagnose.cmake";
    const std::string on = std::string("WINDOWS ") + kReturnedOff;
    ExpectFound(ReturnedLocalsMisjudged, Planted(texts, rows, on, "WINDOWS \"-- not now\""), rows, "not one row");
    ExpectFound(
      ReturnedLocalsMisjudged,
      Planted(texts, rows, "LINUX \"-- exceptions work", std::string("LINUX ") + kReturnedOff + " # \""),
      rows,
      "not one row"
    );
    for (const std::string name :
         {"windows-x64-memory", "macos-arm64-memory", "linux-x64-memory", "linux-arm64-memory"}) {
      Texts turned = texts;
      std::string& presets = turned[kPresets];
      const std::size_t preset = presets.rfind("\"configurePreset\": \"" + name + "\"");
      const std::string strict = "strict_string_checks=1";
      const std::size_t said = presets.find(kReturnedOn, preset);
      if (name.starts_with("windows")) {
        presets.insert(presets.find(strict, preset) + strict.size(), std::string(":") + kReturnedOn);
      } else {
        presets.replace(said, std::string(kReturnedOn).size(), "detect_stack_use_after_return=0");
      }
      ExpectFound(ReturnedLocalsMisjudged, turned, kPresets, name.c_str());
    }
  }

  TEST(
    OptimizeRules,
    TheCallOfOthersStaysValid
  )
  {
    Texts texts = Checkout();
    const Breaches breaches = CallsOfOthersThatFail(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    ExpectFound(
      CallsOfOthersThatFail,
      Planted(texts, kPresets, "{ \"name\": \"clang-x64-release\",", "{ \"name\": \"windows-release\","),
      kPresets,
      "no preset clang-x64-release"
    );
    ExpectFound(
      CallsOfOthersThatFail,
      Planted(
        texts, "cmake/programs/windows-client.cmake", "scfa_shipped_program(scfa_main ", "scfa_shipped_program(game "
      ),
      "cmake/programs/windows-client.cmake",
      "scfa_main"
    );
  }

  TEST(
    OptimizeRules,
    NoSourceChangesHowNumbersAreRounded
  )
  {
    Texts texts;
    for (const char* const part : {"src", "tools", "tests"}) {
      ReadWhere(texts, part, [](const std::string& name) {
        return name.ends_with(".h") || name.ends_with(".hpp") || name.ends_with(".hxx") ||
          name.ends_with(".inl") || name.ends_with(".c") || name.ends_with(".cc") ||
          name.ends_with(".cpp") || name.ends_with(".cxx") || name.ends_with(".m") ||
          name.ends_with(".mm");
      });
    }
    std::erase_if(texts, [](const auto& each) {
      return each.first == "tests/launch/OptimizeRules.cpp"; // the plants below
    });
    EXPECT_TRUE(texts.contains("src/legacy/math/Libm.cpp"));
    const Breaches breaches = PragmasThatChangeNumbers(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    for (const std::string line :
         {"#pragma STDC FP_CONTRACT ON",
          "  #  pragma clang fp contract(fast)",
          "#pragma clang fp contract(off) reassociate(on)",
          "#pragma fp_contract (on)",
          "#pragma float_control(precise, off)",
          "#pragma STDC FENV_ACCESS ON",
          "_Pragma(\"STDC FP_CONTRACT ON\") float f();",
          "__pragma(fenv_access(on))"}) {
      ExpectFound(PragmasThatChangeNumbers, {{"src/Planted.cpp", "int a;\n" + line + "\n"}}, "src/Planted.cpp", line);
    }
    for (const std::string line :
         {"#pragma clang fp contract(off)", "#pragma fp_contract(off)", "#pragma STDC FP_CONTRACT OFF // everywhere"}) {
      EXPECT_TRUE(PragmasThatChangeNumbers({{"src/Planted.cpp", line + "\n"}}).empty()) << line;
    }
  }

  TEST(
    OptimizeRules,
    EachX87BlockNamesTheRegisters
  )
  {
    const Texts texts = EngineSources();
    EXPECT_TRUE(texts.contains("src/legacy/math/X87Math.cpp"));
    const Breaches breaches = X87PastTheMacro(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    for (const std::string block :
         {"__asm {\n  fld x\n  fsqrt\n  fstp x\n}",
          "__asm fsqrt\n",
          "_asm { fdiv y }",
          "__asm__ __volatile__(\"flds %0\\n\" \"fpatan\\n\" : \"=m\"(r));",
          "asm volatile(\"fldl2e\");",
          "__asm\n{\n  fidiv n\n}"}) {
      ExpectFound(X87PastTheMacro, {{"src/Planted.cpp", "void f()\n{\n" + block + "\n}\n"}}, "src/Planted.cpp", "");
    }
    for (const std::string block :
         {"__asm { fldcw word }",
          "__asm__ volatile(\"fnstcw %0\" : \"=m\"(x87));",
          "__asm\n{\n  mov eax, [esp+8]\n  call lua_call\n}",
          "SCFA_X87(\"fsqrt\\n\", ());",
          "// asm of the original: fsqrt\n"}) {
      EXPECT_TRUE(X87PastTheMacro({{"src/Planted.cpp", block}}).empty()) << block;
    }
    for (const std::string name : {"\"xmm0\"", "\"xmm5\"", "\"xmm7\"", "\"memory\""}) {
      ExpectFound(
        X87PastTheMacro, Planted(texts, "src/legacy/math/X87Block.h", name, "\"cc\""), "src/legacy/math/X87Block.h", ""
      );
    }
  }

  TEST(
    OptimizeRules,
    NoDirectCallReachesTheWrongClass
  )
  {
    Texts texts = EngineSources();
    const Breaches breaches = SharedInterfaces(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    for (const std::string head :
         {"class Include final : public ID3DXInclude\n",
          "struct Include : ID3DXInclude ",
          "class Include: public ::ID3DXInclude\n",
          "class Include\n  : public moho::Other,\n    private virtual ID3DXInclude\n",
          "class Device::Include : public ID3DXInclude\n",
          "class [[maybe_unused]] Include : public ID3DXInclude\n",
          "class [[deprecated(\"a: b\")]] Include : public Of<int, char>, public ID3DXInclude\n"}) {
      texts["src/Planted.cpp"] = head + "{};\n";
      ExpectFound(SharedInterfaces, texts, "src/Planted.cpp", "ID3DXInclude");
    }
    const Breaches unmarked = LibrariesInterfacesNotMarked(texts);
    EXPECT_TRUE(unmarked.empty()) << Tell(unmarked);
    // The sound cue of the engine wraps the one of XACT, both behind this interface.
    const char* const sound = "src/moho/audio/AudioEngine.h";
    ExpectFound(
      LibrariesInterfacesNotMarked,
      Planted(texts, sound, "class [[clang::lto_visibility_public]] IXACTCue", "class IXACTCue"),
      sound,
      "IXACTCue"
    );
    const Breaches outside = OutsideInterfacesNotMarked(texts);
    EXPECT_TRUE(outside.empty()) << Tell(outside);
    const char* const steam = "src/online/SteamInterfaces.h";
    ExpectFound(
      OutsideInterfacesNotMarked,
      Planted(texts, steam, "class [[clang::lto_visibility_public]] ISteamApps", "class ISteamApps"),
      steam,
      "ISteamApps"
    );
    for (const std::string head : {"class IDriver\n", "struct IDriver ", "class IDriver final\n"}) {
      Texts planted = texts;
      planted["src/Planted.cpp"] = head + "{\npublic:\n  virtual int Version() = 0;\n};\n";
      ExpectFound(OutsideInterfacesNotMarked, planted, "src/Planted.cpp", "IDriver");
      planted["src/Own.cpp"] = "class Driver final : public scfa::IDriver\n{\n  int Version() override;\n};\n";
      EXPECT_TRUE(OutsideInterfacesNotMarked(planted).empty()) << head;
    }
    const Breaches taken = TexturesTakenForAnotherClass(texts);
    EXPECT_TRUE(taken.empty()) << Tell(taken);
    for (const std::string cast :
         {"static_cast<CD3DDynamicTextureSheet*>(mask.get())",
          "reinterpret_cast<const moho::CD3DDynamicTextureSheet*>(mask)",
          "static_pointer_cast<moho::RD3DTextureResource>(mask)"}) {
      texts["src/Planted.cpp"] = "auto sheet = " + cast + ";\n";
      ExpectFound(TexturesTakenForAnotherClass, texts, "src/Planted.cpp", cast.substr(0, cast.find('(')));
    }
    const char* const terrain = "src/moho/terrain/CWldTerrainRes.cpp";
    ExpectFound(
      TexturesTakenForAnotherClass,
      Planted(texts, terrain, "    mask = sheet;", "    mask = std::static_pointer_cast<RD3DTextureResource>(sheet);"),
      terrain,
      "RD3DTextureResource"
    );
  }

  /**
   * The sources of these tests and the list of those that also run in a build that looks for wrong memory.
   */
  const Texts& LaunchTests()
  {
    static const Texts texts = [] {
      Texts all;
      ReadWhere(all, "tests/launch", [](const std::string& path) {
        return path.ends_with(".cpp") || path == "tests/launch/launch-sanitizer-cases.cmake";
      });
      return all;
    }();
    return texts;
  }

  /**
   * ctest counts the program as one test, so a case that lost its name there would be missed by nobody.
   */
  Breaches NativeCasesWithoutTheirNames(
    const Texts& tests
  )
  {
    constexpr const char* kList = "tests/launch/launch-sanitizer-cases.cmake";
    constexpr const char* kUnseen = "the memory job no longer runs it, and stays green";
    constexpr auto native = std::to_array<std::string_view>(
      {"GateTests.cpp",
       "ReleaseCheckTests.cpp",
       "ReleaseNotesTests.cpp",
       "SourceGateTests.cpp",
       "X87RegistersTests.cpp"}
    );
    static const std::regex test(R"(\bTEST(?:_F)?\(\s*(\w+),\s*(\w+)\s*\))");
    Breaches breaches;
    std::set<std::string> wanted{
      "OptimizeRules.EachPresetStopsAtAnOptionThatNoFileReads"
    }; // it reads CMakePresets.json
    std::set<std::string> all;
    std::set<std::string> listed;
    for (const auto& [file, text] : tests) {
      for (std::sregex_iterator it(text.begin(), text.end(), test), end; it != end; ++it) {
        const std::string one = (*it)[1].str() + "." + (*it)[2].str();
        all.insert(one);
        if (std::ranges::contains(native, std::filesystem::path(file).filename().string())) {
          wanted.insert(one);
        }
      }
    }
    if (const auto list = tests.find(kList); list != tests.end()) {
      for (const Command& command : ReadCommands(kList, list->second)) {
        if (command.name != "set" || command.At(0) != "_scfa_native") {
          continue;
        }
        for (std::size_t word = 1; word < command.words.size(); ++word) {
          listed.insert(command.At(word));
        }
      }
    }
    for (const std::string& one : wanted) {
      if (!listed.contains(one)) {
        breaches.push_back({kList, 0, "_scfa_native leaves out " + one, kUnseen, "Add it there."});
      }
    }
    for (const std::string& one : listed) {
      if (!all.contains(one)) {
        breaches.push_back(
          {kList, 0, "_scfa_native names " + one + ", which is no test", kUnseen, "Write its new name."}
        );
      }
    }
    if (wanted.size() < 10) {
      breaches.push_back({kList, 0, "this rule no longer sees the native cases", kUnseen, "Mend this rule."});
    }
    return breaches;
  }

  TEST(
    OptimizeRules,
    TheNativeCasesHaveTheirNames
  )
  {
    const Breaches now = NativeCasesWithoutTheirNames(LaunchTests());
    EXPECT_TRUE(now.empty()) << Tell(now);
    constexpr const char* kList = "tests/launch/launch-sanitizer-cases.cmake";
    const auto expect = [&](const char* file, const std::string& from, const std::string& to, const std::string& part) {
      ExpectFound(NativeCasesWithoutTheirNames, Planted(LaunchTests(), file, from, to), kList, part);
    };
    expect(kList, "    X87Registers.AreRightOnceWritten\n", "", "leaves out X87Registers.AreRightOnceWritten");
    expect("tests/launch/GateTests.cpp", "LooksAtNothingTwice", "LooksAtNothingOnce", "leaves out MathGate.LooksAt");
    expect(
      kList, "    OptimizeRules.EachPresetStopsAtAnOptionThatNoFileReads\n", "", "leaves out OptimizeRules.EachPreset"
    );
  }
} // namespace
