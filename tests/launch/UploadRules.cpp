// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// What the checks on GitHub keep: each upload says whom it is for, and a job that builds or tests keeps what it knew
// when it fails (https://github.com/Draiget/scfa-re/issues/989). tests/launch/red-job.cmake tests what such a job
// writes.

#include "Rules.h"
#include <array>
#include <optional>
#include <string_view>

using namespace rules;

namespace
{
  /**
   * The files of `.github/` with steps, in their lines.
   */
  bool HasSteps(
    const std::string& file
  )
  {
    return file.starts_with(".github/") && file.ends_with(".yml");
  }

  /**
   * The text behind the spaces at the start of `line`.
   */
  std::string_view WithoutIndent(
    std::string_view line
  )
  {
    line.remove_prefix(std::min(line.find_first_not_of(' '), line.size()));
    return line;
  }

  /**
   * Whether `line` uses the action that uploads files, with or without a quote before its name.
   */
  bool UsesTheUpload(
    std::string_view line
  )
  {
    constexpr std::string_view kUses = "uses:";
    for (std::size_t at = line.find(kUses); at != std::string_view::npos; at = line.find(kUses, at + kUses.size())) {
      std::string_view action = WithoutIndent(line.substr(at + kUses.size()));
      if (action.starts_with('"') || action.starts_with('\'')) {
        action.remove_prefix(1);
      }
      if (action.starts_with("actions/upload-artifact@")) {
        return true;
      }
    }
    return false;
  }

  /**
   * Whether `line` ends the step before it: the next step begins, or a key of a job or of the whole file.
   */
  bool EndsAStep(
    std::string_view line
  )
  {
    const std::string_view text = WithoutIndent(line);
    const std::size_t indent = line.size() - text.size();
    return (indent > 0 && text.starts_with("- ")) || (indent <= 2 && !text.empty() && text[0] != '#');
  }

  /**
   * What `retention-days: 1 # a hand-over: <who takes it>` says.
   */
  struct UploadRetention
  {
    std::string_view days;
    std::string_view kind;
  };

  /**
   * Reads `line`, when it names the days, one of the four kinds, and a reader in ten characters or more.
   */
  std::optional<UploadRetention> ReadUploadRetention(
    std::string_view line
  )
  {
    constexpr std::string_view kKey = "retention-days: ";
    constexpr std::array<std::string_view, 4> kKinds{"a trace", "a hand-over", "a record", "for the checks"};
    std::string_view text = WithoutIndent(line);
    if (text.size() == line.size() || !text.starts_with(kKey)) {
      return std::nullopt;
    }
    text.remove_prefix(kKey.size());
    const std::string_view days = text.substr(0, text.find_first_not_of("0123456789"));
    text.remove_prefix(days.size());
    if (days.empty() || !text.starts_with(" # ")) {
      return std::nullopt;
    }
    text.remove_prefix(3);
    for (const std::string_view kind : kKinds) {
      if (text.starts_with(kind) && text.substr(kind.size()).starts_with(": ")) {
        const std::string_view reader = text.substr(kind.size() + 2);
        return reader.size() >= 10 ? std::optional(UploadRetention{days, kind}) : std::nullopt;
      }
    }
    return std::nullopt;
  }

  /**
   * The name of the job that begins in `line`, `  build-and-test: # a comment`, else nothing.
   */
  std::string_view JobThatBegins(
    std::string_view line
  )
  {
    const std::string_view text = WithoutIndent(line);
    const std::string_view name = text.substr(0, text.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-"));
    if (line.size() - text.size() != 2 || name.empty() || !text.substr(name.size()).starts_with(':')) {
      return {};
    }
    const std::string_view behind = WithoutIndent(text.substr(name.size() + 1));
    return behind.empty() || behind[0] == '#' ? name : std::string_view{};
  }

  /**
   * Each upload without its days and its reader behind them: `retention-days: 1 # a hand-over: <who takes it>`.
   */
  Breaches UploadsWithoutAReader(
    const Texts& texts
  )
  {
    constexpr const char* kWhy = "80 GB of files were kept that nobody came back for";
    Breaches breaches;
    int uploads = 0;
    for (const auto& [file, text] : texts) {
      if (!HasSteps(file)) {
        continue;
      }
      const auto lines = Lines(text);
      for (std::size_t at = 0; at < lines.size(); ++at) {
        if (!UsesTheUpload(lines[at].second)) {
          continue;
        }
        ++uploads;
        std::optional<UploadRetention> said;
        for (std::size_t next = at + 1; next < lines.size() && !said && !EndsAStep(lines[next].second); ++next) {
          said = ReadUploadRetention(lines[next].second);
        }
        if (!said) {
          breaches.push_back(
            {file,
             lines[at].first,
             "an upload does not say what it is for",
             kWhy,
             "Write `retention-days: <days> # <kind>: <who reads it>` with one of the kinds: a trace (of what failed), "
             "a "
             "hand-over (to a later job of the run), a record, for the checks"}
          );
        } else if (said->kind == "a hand-over" && said->days != "1") {
          breaches.push_back(
            {file, lines[at].first, "a hand-over is kept for more than one day", kWhy, "Write retention-days: 1"}
          );
        }
      }
    }
    if (uploads < 20) {
      breaches.push_back({".github", 0, "this rule no longer sees the uploads", kWhy, "Mend this rule."});
    }
    return breaches;
  }

  /**
   * The jobs of these workflows whose last step is not the one that keeps what a red job knew.
   */
  Breaches JobsThatForget(
    const Texts& texts
  )
  {
    constexpr std::string_view kStep = "      - ";
    // It reads the names of the changed files, and builds nothing that could be kept.
    static const std::set<std::pair<std::string, std::string>> builds_nothing{
      {".github/workflows/linux-client.yml", "reached"}
    };
    Breaches breaches;
    for (const char* const file :
         {".github/workflows/linux-client.yml",
          ".github/workflows/android-sim.yml",
          ".github/workflows/android-client.yml"}) {
      std::string job;
      int line_of_job = 0;
      std::string last;
      bool jobs = false;
      const auto end = [&] {
        if (
          !job.empty() && !builds_nothing.contains({file, job}) &&
          !(last.starts_with("if: failure()\n") && last.contains("$/.github/actions/red-job\n"))
        ) {
          breaches.push_back(
            {file,
             line_of_job,
             "the job " + job + " keeps nothing when it fails",
             "its log is all there is, and whoever looks for the cause starts again at home",
             "End it with a step `if: failure()` that uses $/.github/actions/red-job"}
          );
        }
        last.clear();
      };
      for (const auto& [number, line] : Lines(texts.at(file))) {
        if (!line.starts_with(' ') && !line.empty()) {
          jobs = line.starts_with("jobs:");
        } else if (const std::string_view next = JobThatBegins(line); jobs && !next.empty()) {
          end();
          job = next;
          line_of_job = number;
        } else if (jobs && line.starts_with(kStep)) {
          last = line.substr(kStep.size()) + '\n';
        } else {
          last += line + '\n';
        }
      }
      end();
      if (job.empty()) {
        breaches.push_back({file, 0, "this rule no longer sees its jobs", "a red one could forget", "Mend this rule."});
      }
    }
    return breaches;
  }

  TEST(
    UploadRules,
    EachUploadSaysWhomItIsFor
  )
  {
    ExpectKept(UploadsWithoutAReader);
  }

  TEST(
    UploadRules,
    EachUploadSaysWhomItIsFor_FindsEachMistake
  )
  {
    const std::string file = ".github/workflows/android-sim.yml";
    const std::string days = "retention-days: 1 # a hand-over: test-arm64 of this run starts them";
    const auto expect = [&](const std::string& to, const std::string& what) {
      SCOPED_TRACE(to);
      ExpectFound(UploadsWithoutAReader, Planted(Checkout(), file, days, to), file, what);
    };
    expect("retention-days: 1", "does not say what it is for");
    expect("retention-days: 1 # a hand-over", "does not say what it is for");
    expect("retention-days: 1 # something: that somebody may want", "does not say what it is for");
    expect("if-no-files-found: error", "does not say what it is for");
    expect("retention-days: 7 # a hand-over: test-arm64 of this run starts them", "more than one day");
  }

  TEST(
    UploadRules,
    ARedJobKeepsWhatItKnew
  )
  {
    ExpectKept(JobsThatForget);
  }

  TEST(
    UploadRules,
    ARedJobKeepsWhatItKnew_FindsEachMistake
  )
  {
    const std::string file = ".github/workflows/linux-client.yml";
    const std::string first = "      - if: failure()\n        uses: $/.github/actions/red-job\n";
    const std::string what = "the job build-and-test keeps nothing";
    ExpectFound(
      JobsThatForget, Planted(Checkout(), file, first, "      - uses: $/.github/actions/red-job\n"), file, what
    );
    ExpectFound(
      JobsThatForget, Planted(Checkout(), file, first, "      - if: failure()\n        run: |\n"), file, what
    );
    ExpectFound(
      JobsThatForget,
      Planted(Checkout(), file, "\n  # Whether this change can", "\n      - run: true\n  # Whether this change can"),
      file,
      what
    );
  }
} // namespace
