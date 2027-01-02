// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * Only the build lets a source use the performance recorder, and never one of the simulation.
 *
 * The recorder's headers refuse a source without the grant of cmake/ScfaPerformanceRecordingSchema.cmake. A source that
 * defines the word itself would pass them, and a simulation that asks whether a recording runs computes another thing
 * on the computer of the player who records. So the words stand where they are asked and where they are given, and
 * nowhere else, and the sources that get the grant from outside the recorder are the ones that need it.
 */

#include "Rules.h"

#include <string_view>

using namespace rules;

namespace
{
  constexpr std::string_view kGrant = "SCFA_PERFORMANCE_RECORDER_";
  constexpr std::string_view kRecorder = "src/moho/telemetry/";
  constexpr const char* kBuild = "cmake/ScfaPerformanceRecordingSchema.cmake";
  constexpr const char* kPanel = "src/moho/render/PerformancePanel.cpp";

  /**
   * Each text that is compiled or that decides how it is compiled. Without this file, whose texts are examples.
   */
  const Texts& SourcesAndBuildFiles()
  {
    static const Texts texts = [] {
      Texts all = Checkout();
      for (const char* const part : {"src", "tests", "tools"}) {
        Read(all, part, std::regex(R"(.*\.(c|cc|cpp|cxx|h|hh|hpp|hxx|inc|inl|m|mm|cmake|in|json|txt))"));
      }
      all.erase("tests/launch/PerformanceRecorderGrantRules.cpp");
      return all;
    }();
    return texts;
  }

  /**
   * A grant that a source or another build file gives by itself. A name that CMake puts together from variables is not
   * seen here.
   */
  Breaches GrantsBesideTheBuild(
    const Texts& texts
  )
  {
    static const std::regex asks(R"(#ifndef SCFA_PERFORMANCE_RECORDER_(INSIDE|CONSUMER))");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file == kBuild || !text.contains(kGrant)) {
        continue;
      }
      const bool header = file.starts_with(kRecorder) && !file.ends_with(".cpp");
      for (const auto& [number, line] : Lines(text)) {
        if (line.contains(kGrant) && !(header && std::regex_match(line, asks))) {
          breaches.push_back(
            {file,
             number,
             "it names a grant of the performance recorder",
             "a source that takes the grant by itself reaches the recorder, and the simulation could then follow it",
             std::string(
               "Use the values in src/moho/telemetry/core, or let moho/render/PerformancePanel.cpp ask. A new "
               "consumer outside the simulation is a row of _consumers in "
             ) +
               kBuild}
          );
        }
      }
    }
    return breaches;
  }

  /**
   * The words of the CMake list `name`, empty when there is none.
   */
  std::set<std::string> ListOf(
    const std::string& text,
    const std::string& name
  )
  {
    std::set<std::string> words;
    const std::string head = "set(" + name + ' ';
    if (const std::size_t at = text.find(head); at != std::string::npos) {
      std::istringstream list(text.substr(at + head.size(), text.find(')', at) - at - head.size()));
      for (std::string word; list >> word;) {
        words.insert(word);
      }
    }
    return words;
  }

  /**
   * Whether a file includes one of `headers`, which are paths below the recorder's folder.
   */
  bool Includes(
    const std::string& text,
    const std::set<std::string>& headers
  )
  {
    for (const std::string& header : headers) {
      const std::string name = header.substr(header.rfind('/') + 1);
      if (!text.contains(name)) {
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        const std::size_t sign = line.find_first_not_of(" \t");
        if (sign != std::string::npos && line[sign] == '#' && line.contains("include") && line.contains(name)) {
          return true;
        }
      }
    }
    return false;
  }

  /**
   * The list of consumers differs from the sources that need it. That none of them is a part of the simulation
   * is refused by the build (scfa_performance_recording_inside).
   */
  Breaches ConsumersThatDoNotFit(
    const Texts& texts
  )
  {
    const auto build = texts.find(kBuild);
    const std::string none;
    const std::string& text = build == texts.end() ? none : build->second;
    const std::set<std::string> consumers = ListOf(text, "_consumers");
    const std::set<std::string> headers = ListOf(text, "_for_consumers");
    if (consumers.empty() || headers.empty()) {
      return {
        {kBuild,
         1,
         "_consumers or _for_consumers is gone",
         "this rule reads nothing, and nobody sees who may start a recording",
         "Name the new lists in tests/launch/PerformanceRecorderGrantRules.cpp"}
      };
    }

    Breaches breaches;
    for (const auto& [file, content] : texts) {
      const bool source = file.starts_with("src/") && !file.starts_with(kRecorder);
      if (source && Includes(content, headers) && !consumers.contains(file.substr(4))) {
        breaches.push_back(
          {file,
           1,
           "it starts or asks the performance recorder and is no consumer",
           "it does not compile, and in a header every source that includes it would need the grant",
           std::string(
             "Let moho/render/PerformancePanel.cpp ask, or add a source outside the simulation to _consumers "
             "in "
           ) +
             kBuild}
        );
      }
    }
    for (const std::string& consumer : consumers) {
      const auto source = texts.find("src/" + consumer);
      if (source == texts.end() || !Includes(source->second, headers)) {
        breaches.push_back(
          {kBuild,
           1,
           consumer + " is a consumer and asks the recorder nothing",
           "a grant that nobody needs is open for the next change",
           "Take it out of _consumers"}
        );
      }
    }
    return breaches;
  }

  TEST(
    PerformanceRecorderGrantRules,
    OnlyTheBuildGivesTheGrant
  )
  {
    const Breaches breaches = GrantsBesideTheBuild(SourcesAndBuildFiles());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    PerformanceRecorderGrantRules,
    OnlyTheBuildGivesTheGrant_FindsEachMistake
  )
  {
    const Texts& texts = SourcesAndBuildFiles();
    const std::string what = "it names a grant of the performance recorder";
    const auto planted = [&](const std::string& file, const std::string& text) {
      ASSERT_TRUE(texts.contains(file)) << file;
      const Texts with{{file, text + texts.at(file)}}; // the rule looks at each file by itself
      ExpectFound(GrantsBesideTheBuild, with, file, what);
    };
    for (const std::string word : {"CONSUMER", "INSIDE", "ANYTHING"}) {
      const std::string grant = "SCFA_PERFORMANCE_RECORDER_" + word;
      const std::string define = "#define " + grant + "\n";
      planted("src/moho/sim/Sim.cpp", define + "#include \"moho/telemetry/adapters/session/RecordingSession.h\"\n");
      planted(kPanel, "#  define " + grant + " 1\n");
      planted("src/moho/render/PerformanceReading.h", define);
      // a header that the whole engine may include, and a source of the recorder, which the build grants
      planted("src/moho/telemetry/core/reading/PerformanceReadingValues.h", define);
      planted("src/moho/telemetry/adapters/session/RecordingSession.cpp", define);
      planted(
        "src/moho/telemetry/adapters/session/RecordingSession.h", "#ifndef " + grant + "\n" + define + "#endif\n"
      );
      planted("tests/render/PerformanceRecordingFileTests.cpp", define);
      planted("tools/performance/sources.cmake", "add_compile_definitions(" + grant + ")\n");
      for (const char* const build : {"src/CMakeLists.txt", "cmake/ScfaPosixClient.cmake", "CMakeLists.txt"}) {
        planted(build, "add_compile_options(-D" + grant + ")\n");
      }
      planted("CMakePresets.json", "\"CMAKE_CXX_FLAGS\": \"-D" + grant + "\"\n");
    }
  }

  TEST(
    PerformanceRecorderGrantRules,
    TheConsumersAreTheSourcesThatAskTheRecorder
  )
  {
    const Breaches breaches = ConsumersThatDoNotFit(SourcesAndBuildFiles());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    PerformanceRecorderGrantRules,
    TheConsumersAreTheSourcesThatAskTheRecorder_FindsEachMistake
  )
  {
    Texts texts; // the files that the mistakes are made in: the rest of the checkout would only be read again and again
    for (const std::string file :
         {kBuild,
          kPanel,
          "src/moho/render/PerformancePanel.h",
          "src/moho/render/PerformanceJson.cpp",
          "src/moho/sim/Sim.cpp"}) {
      ASSERT_TRUE(SourcesAndBuildFiles().contains(file)) << file;
      texts[file] = SourcesAndBuildFiles().at(file);
    }
    EXPECT_TRUE(ConsumersThatDoNotFit(texts).empty());
    const std::string row = "set(_consumers moho/render/PerformancePanel.cpp)";
    ASSERT_TRUE(texts.at(kBuild).contains(row));
    const auto with = [&](const std::string& file, const std::string& old, const std::string& now) {
      Texts planted = texts;
      std::string& text = planted.at(file);
      text.replace(text.find(old), old.size(), now);
      return planted;
    };
    const std::string asks = "it starts or asks the performance recorder and is no consumer";
    const std::string idle = " is a consumer and asks the recorder nothing";
    // the panel's own grant is taken away, for another source or for none
    ExpectFound(ConsumersThatDoNotFit, with(kBuild, row, "set(_consumers moho/render/Other.cpp)"), kPanel, asks);
    ExpectFound(
      ConsumersThatDoNotFit, with(kBuild, row, "set(_consumers moho/render/Other.cpp)"), kBuild, "Other.cpp" + idle
    );
    for (const char* const gone : {"", "set(_consumers)", "set(_users moho/render/PerformancePanel.cpp)"}) {
      ExpectFound(ConsumersThatDoNotFit, with(kBuild, row, gone), kBuild, "_consumers or _for_consumers is gone");
    }
    ExpectFound(
      ConsumersThatDoNotFit,
      with(kBuild, "set(_for_consumers ", "set(_open_ones "),
      kBuild,
      "_consumers or _for_consumers is gone"
    );
    ExpectFound(
      ConsumersThatDoNotFit,
      with(kBuild, row, "set(_consumers moho/render/PerformancePanel.cpp\n    moho/render/PerformanceJson.cpp)"),
      kBuild,
      "moho/render/PerformanceJson.cpp" + idle
    );
    ExpectFound(ConsumersThatDoNotFit, with(kPanel, "RecordingSession.h\"", "Nothing.h\""), kBuild, idle);
    for (const char* const line :
         {"#include \"moho/telemetry/adapters/session/RecordingSession.h\"\n",
          "  #  include <moho/telemetry/adapters/session/RecordingSession.h>\n",
          "#include \"../telemetry/adapters/session/RecordingSession.h\"\n"}) {
      for (const char* const file : {"src/moho/sim/Sim.cpp", "src/moho/render/PerformancePanel.h"}) {
        Texts planted = texts;
        planted.at(file).insert(0, line);
        ExpectFound(ConsumersThatDoNotFit, planted, file, asks);
      }
    }
  }
} // namespace
