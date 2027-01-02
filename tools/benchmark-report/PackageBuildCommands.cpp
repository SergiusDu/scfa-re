// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
#include "PackageBuildCommands.h"

#include "BuildProcess.h"
#include "PackageBuildRecipe.h"

#include <cstdio>
#include <filesystem>
#include <print>
#include <stdexcept>
#include <vector>

namespace benchmark_report
{
  int SealPackageBuildRecipe(
    const std::span<const std::string_view> arguments
  )
  try {
    if (arguments.size() != 6) {
      throw std::runtime_error("a package build recipe needs a package folder, three revisions, a digest and an option");
    }
    const std::filesystem::path package(arguments[0]);
    WritePackageBuildRecipe(
      package / PackageBuildRecipeName,
      {std::string(arguments[1]), std::string(arguments[2]), std::string(arguments[3]),
       std::string(arguments[4]), std::string(arguments[5])}
    );
    return 0;
  } catch (const std::exception& error) {
    std::println(stderr, "{}", error.what());
    return 1;
  }

  int RebuildPackagedBuilds(
    const std::span<const std::string_view> arguments,
    const std::string_view reporter
  )
  try {
    if (arguments.size() != 9) {
      throw std::runtime_error("package rebuild needs CMake, worker, repository, package, scratch, host, target, jobs and machine");
    }
    const auto package = std::filesystem::absolute(arguments[3]);
    const auto scratch = std::filesystem::absolute(arguments[4]);
    const auto recipe = ReadPackageBuildRecipe(package / PackageBuildRecipeName);
    if (!recipe) {
      throw std::runtime_error("invalid or unsupported package build recipe: " + (package / PackageBuildRecipeName).string());
    }
    const std::vector<std::string> command{
      std::string(arguments[0]),
      "-DSCFA_ROOT=" + std::string(arguments[2]),
      "-DPACKAGE=" + package.string(),
      "-DSCRATCH=" + scratch.string(),
      "-DREPORT=" + std::filesystem::absolute(reporter).string(),
      "-DHOST=" + std::string(arguments[5]),
      "-DTARGET=" + std::string(arguments[6]),
      "-DJOBS=" + std::string(arguments[7]),
      "-DMACHINE=" + std::string(arguments[8]),
      "-DFROZEN=" + recipe->frozen,
      "-DBASELINE=" + recipe->baseline,
      "-DCANDIDATE=" + recipe->candidate,
      "-DPACKAGE_DIGEST=" + recipe->packageDigest,
      "-DOPTION=" + recipe->option,
      "-P",
      std::string(arguments[1])
    };
    const auto run = RunBuildCommand(
      std::filesystem::current_path(),
      scratch / "package-worker.log",
      command,
      std::nullopt,
      BuildCommandAccounting::None
    );
    return static_cast<int>(run.status);
  } catch (const std::exception& error) {
    std::println(stderr, "{}", error.what());
    return 1;
  }
} // namespace benchmark_report
