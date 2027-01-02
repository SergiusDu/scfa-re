// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// benchmark_report <folder or file>: joins what `scfa benchmark` measured, a result.txt for each machine, and says for
// each part whether the candidate is faster, slower or as fast. Ends with 0 when it could judge, 1 when a file does not
// count or two do not belong together. benchmark_report sheet ...: what two builds are made with and in what they
// differ, before anything of them is started (SheetCommand.h).
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md
#include "BuildWorkspace.h"
#include "FrozenBuildPreflight.h"
#include "LinkReadInputs.h"
#include "PackageBuildCommands.h"
#include "PairedRatio.h"
#include "ResultFile.h"
#include "SheetCommand.h"

#include <cmath>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <print>
#include <set>

using namespace benchmark_report;

namespace
{

  const char* Words(
    const Verdict verdict
  )
  {
    switch (verdict) {
    case Verdict::Faster:
      return "FASTER";
    case Verdict::Slower:
      return "SLOWER";
    case Verdict::AsFast:
      return "as fast";
    case Verdict::NotDecided:
      break;
    }
    return "not decided";
  }

  // The results of all machines below <place>, or <place> itself when it is a file. Empty when a folder cannot be read
  // whole.
  std::vector<std::filesystem::path> ResultsIn(
    const std::filesystem::path& place
  )
  {
    std::error_code error;
    if (std::filesystem::is_regular_file(place, error)) {
      return {place};
    }
    std::vector<std::filesystem::path> results;
    for (std::filesystem::recursive_directory_iterator at(place, error), end; !error && at != end;
         at.increment(error)) {
      if (at->path().filename() == "result.txt" || at->path().filename() == BuildStudyReceiptName) {
        results.push_back(at->path());
      }
    }
    if (error) {
      return {};
    }
    std::ranges::sort(results);
    return results;
  }

} // namespace

int main(
  const int count,
  char** const words
)
{
  if (count > 1 && std::string_view(words[1]) == "sheet") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return WriteSheet(rest);
  }
  if (count > 1 && std::string_view(words[1]) == "read") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return WriteFilesRead(rest);
  }
  if (count > 1 && std::string_view(words[1]) == "build-study") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return RunBuildStudy(rest, 1, words[0]);
  }
  if (count > 1 && std::string_view(words[1]) == "preflight") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return RunFrozenBuildPreflight(rest);
  }
  if (count > 1 && std::string_view(words[1]) == "package-build-artifacts") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return WritePackageBuildArtifactNames(rest);
  }
  if (count > 1 && std::string_view(words[1]) == "write-package-build-recipe") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return SealPackageBuildRecipe(rest);
  }
  if (count > 1 && std::string_view(words[1]) == "rebuild-package") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return RebuildPackagedBuilds(rest, words[0]);
  }
  if (count > 1 && std::string_view(words[1]) == "seal-link-inputs") {
    const std::vector<std::string_view> rest(words + 2, words + count);
    return SealNativeLinkInputs(rest);
  }
  if (count == 3 && std::string_view(words[1]) == "verify-package-build-receipt") {
    std::ifstream input(words[2], std::ios::binary);
    BuildStudyResult result;
    return ReadBuildStudyResult(input, result) && result.packageBuild ? 0 : 1;
  }
  std::vector<ResultFile> files;
  std::set<std::string> machines;
  std::map<std::string, std::vector<double>> parts;
  const auto paths = count == 2 ? ResultsIn(words[1]) : std::vector<std::filesystem::path>{};
  if (paths.empty()) {
    std::println(stderr, "benchmark_report <folder or file>: no game, library or build benchmark receipt was found");
    return 1;
  }
  std::size_t buildReceipts = 0;
  for (const auto& path : paths) {
    if (path.filename() == BuildStudyReceiptName) {
      ++buildReceipts;
    }
  }
  if (buildReceipts == paths.size()) {
    return ReportBuildStudies(paths);
  }
  if (buildReceipts != 0) {
    std::println(stderr, "REFUSED: the folder mixes build receipts with game or library results");
    return 1;
  }
  std::vector<std::filesystem::path> admitted;
  std::set<std::string> receiptMachines;
  admitted.reserve(paths.size());
  for (const auto& path : paths) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
      std::println(stderr, "REFUSED: cannot open {}", path.string());
      return 1;
    }
    auto file = ReadResultFile(std::string(std::istreambuf_iterator<char>(stream), {}));
    if (!file.measuredOn.empty() && !receiptMachines.insert(file.measuredOn).second) {
      std::println(stderr, "REFUSED: {} repeats machine {}", path.string(), file.measuredOn);
      return 1;
    }
    if (!file.fault.empty()) {
      std::println(stderr, "REFUSED: {}: {}. Measure that machine again.", path.string(), file.fault);
      return 1;
    }
    if (!file.complete) {
      std::println(stderr, "Missing measurement from {}: receipt has no final record", path.string());
      return 1;
    }
    for (const auto& [name, part] : file.parts) {
      parts[name].push_back(part.logRatios / part.pairs);
    }
    machines.insert(file.machine);
    files.push_back(std::move(file));
    admitted.push_back(path);
  }
  if (files.empty()) {
    std::println(stderr, "REFUSED: no machine supplied a complete receipt");
    return 1;
  }
  if (const auto why = WhyNotTogether(files); !why.empty()) {
    std::println(stderr, "REFUSED: {}. Join the files of one start, one for each machine.", why);
    return 1;
  }
  std::println("Package build cost");
  std::map<std::string, std::size_t> missingBuilds;
  bool expectsBuildMeasurement = false;
  std::vector<std::filesystem::path> supplemental;
  for (std::size_t machine = 0; machine < admitted.size(); ++machine) {
    const auto receipt = admitted[machine].parent_path() / PackageBuildReceiptName;
    std::ifstream input(receipt, std::ios::binary);
    BuildStudyResult build;
    const auto& primary = files[machine];
    const bool windows = primary.machine.contains(", windows-");
    expectsBuildMeasurement |= !windows && std::ranges::any_of(primary.builds, [](const auto& fact) {
      return fact.starts_with("BUILD|package|digest|");
    });
    if (
      ReadBuildStudyResult(input, build) && build.packageBuild && build.machine == primary.measuredOn &&
      std::ranges::contains(primary.builds, "BUILD|package|digest|" + build.experiment) &&
      std::ranges::contains(primary.builds, "BUILD|baseline|commit|" + build.revisions[0]) &&
      std::ranges::contains(primary.builds, "BUILD|candidate|commit|" + build.revisions[1])
    ) {
      supplemental.push_back(receipt);
    } else {
      const auto log = admitted[machine].parent_path() / "build-command.log";
      const auto reason = windows      ? "Windows build measurement is unavailable"
        : std::filesystem::exists(log) ? "build rebuild failed before its receipt (see build-command.log)"
                                       : "package identity or build receipt is missing or invalid";
      ++missingBuilds[reason];
    }
  }
  if (supplemental.empty()) {
    std::println("Package build cost could not be measured on any machine.");
  }
  for (const auto& [reason, count] : missingBuilds) {
    std::println("  {} machine(s): no package build receipt ({})", count, reason);
  }
  const int packageStatus = supplemental.empty() ? int(expectsBuildMeasurement) : ReportBuildStudies(supplemental);
  std::println("Question: {}", files[0].question);
  std::println("Work: {}", files[0].work);
  for (const auto& line : files[0].builds) {
    std::println("  {}", line.substr(6));
  }
  std::println("Machines: {}", files.size());
  for (const auto& machine : machines) {
    std::println("  {}", machine);
  }
  if (files.size() < 2) {
    std::println("One machine says how that machine is, not how the change is, so nothing is decided.");
  }
  const auto directional = [](Verdict verdict) {
    return verdict == Verdict::Faster || verdict == Verdict::Slower;
  };
  std::vector<std::pair<std::string_view, PairedRatio>> answers;
  answers.reserve(parts.size());
  for (const auto& [name, ratios] : parts) {
    answers.emplace_back(name, JudgePart(ratios, unsigned(parts.size())));
  }
  if (OneProgramTwice(files[0])) {
    bool alarm = false;
    for (const auto& [name, answer] : answers) {
      if (directional(answer.verdict)) {
        std::println(stderr, "CONTROL ALARM: identical programs gave a directional result in {}", name);
        alarm = true;
      }
    }
    if (alarm) {
      return 1;
    }
  }
  // This part calls no library and nothing of the game.
  if (
    const auto alone = std::ranges::find_if(
      answers,
      [](const auto& answer) {
    return answer.first == "generator_alone";
  }
    );
    alone != answers.end()
  ) {
    const auto itself = alone->second.verdict;
    if (directional(itself)) {
      std::println(
        "generator_alone, which calls no library, is {} itself: the loop around each part has another place or other "
        "instructions in "
        "the candidate, and the other parts say both together.",
        Words(itself)
      );
    }
  }
  std::println("\n{:28} {:>9}   {:21}  {}", "Part", "Candidate", "95 % for all together", "Answer");
  for (const auto& [name, answer] : answers) {
    const auto percent = [](const double ratio) {
      return 100.0 * (ratio - 1.0);
    };
    std::println(
      "{:28} {:+8.1f} %   {}  {}",
      name,
      percent(answer.ratio),
      std::isfinite(answer.most) ? std::format("{:+8.1f} .. {:+8.1f}", percent(answer.least), percent(answer.most))
                                 : std::format("{:21}", "      not known"),
      Words(answer.verdict)
    );
  }
  return packageStatus;
}
