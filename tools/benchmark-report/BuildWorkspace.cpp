// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
#include "BuildWorkspace.h"
#include "BuildReadSources.h"
#include "DriverAnswers.h"
#include "FilesRead.h"
#include "ToolTextLine.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <format>
#include <print>
#include <sstream>
#include <stdexcept>
#include <set>

#ifdef __APPLE__
#include <sys/clonefile.h>
#endif

namespace benchmark_report
{
  namespace fs = std::filesystem;

  void RemoveBuildSnapshot(
    const fs::path& path,
    std::error_code& error
  )
  {
    fs::remove_all(path, error);
#if defined(_WIN32)
    if (error != std::errc::permission_denied) {
      return;
    }
    const auto makeFileWritable = [&](const fs::path& file, fs::file_status status) {
      if (fs::is_regular_file(status) && (status.permissions() & fs::perms::owner_write) == fs::perms::none) {
        fs::permissions(file, fs::perms::owner_write, fs::perm_options::add, error);
      }
    };
    const auto status = fs::symlink_status(path, error);
    if (fs::is_directory(status)) {
      for (fs::recursive_directory_iterator entry(path, error), end; !error && entry != end; entry.increment(error)) {
        const auto fileStatus = entry->symlink_status(error);
        if (!error) {
          makeFileWritable(entry->path(), fileStatus);
        }
      }
    } else if (!error) {
      makeFileWritable(path, status);
    }
    if (!error) {
      fs::remove_all(path, error);
    }
#endif
  }

  void RemoveBuildSnapshot(
    const fs::path& path
  )
  {
    std::error_code error;
    RemoveBuildSnapshot(path, error);
    if (error) {
      throw fs::filesystem_error("remove benchmark snapshot", path, error);
    }
  }

  static std::string Contents(
    const fs::path& path
  )
  {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
      throw std::runtime_error("cannot read " + path.string());
    }
    return {std::istreambuf_iterator<char>(stream), {}};
  }

  std::string ReadBuildLog(
    const fs::path& file
  )
  {
    return fs::exists(file) ? Contents(file) : std::string{};
  }

  std::string NinjaLog(
    const fs::path& binary
  )
  {
    return ReadBuildLog(binary / ".ninja_log");
  }

  std::string ReadConfigureCache(
    const fs::path& binary
  )
  {
    std::istringstream cache(Contents(binary / "CMakeCache.txt"));
    std::string variables;
    for (std::string line; ReadToolTextLine(cache, line);) {
      if (!line.empty() && !line.starts_with('#') && !line.starts_with("//")) {
        variables += line + '\n';
      }
    }
    return variables;
  }

  std::string ConfigureFilesOutsideProduct(
    const BuildStudyPaths& paths
  )
  {
    std::map<fs::path, std::string> entries;
    for (auto file = fs::recursive_directory_iterator(paths.active); file != fs::recursive_directory_iterator();
         ++file) {
      if (file->path() == paths.binary) {
        file.disable_recursion_pending();
      } else if (file->is_symlink()) {
        entries.emplace(file->path(), fs::read_symlink(file->path()).string());
      } else if (file->is_regular_file()) {
        const auto digest = DigestBuildInput(file->path());
        if (!digest.there) {
          throw std::runtime_error("cannot inventory configure input " + file->path().string());
        }
        entries.emplace(
          file->path(),
          std::format(
            "{} {:x} {:x} {}", digest.size, digest.first, digest.second, file->last_write_time().time_since_epoch().count()
          )
        );
      }
    }
    std::string signature;
    for (const auto& [path, state] : entries) {
      std::format_to(std::back_inserter(signature), "{:?} {:?}\n", path.string(), state);
    }
    return signature;
  }

  static void CopyTree(
    const fs::path& from,
    const fs::path& to,
    const fs::path& omit = {}
  )
  {
    if (fs::exists(to)) {
      throw std::runtime_error("benchmark snapshot destination is occupied: " + to.string());
    }
#ifdef __APPLE__
    if (omit.empty() && clonefile(from.c_str(), to.c_str(), 0) == 0) {
      return;
    }
#endif
    fs::create_directory(to);
    for (auto file = fs::recursive_directory_iterator(from); file != fs::recursive_directory_iterator(); ++file) {
      const auto& entry = *file;
      if (entry.path() == omit) {
        file.disable_recursion_pending();
        continue;
      }
      const auto destination = to / entry.path().lexically_relative(from);
      if (entry.is_symlink()) {
        fs::copy_symlink(entry.path(), destination);
      } else if (entry.is_directory()) {
        fs::create_directory(destination);
      } else if (entry.is_regular_file()) {
        fs::copy_file(entry.path(), destination);
        fs::last_write_time(destination, fs::last_write_time(entry.path()));
      } else {
        throw std::runtime_error("unsupported file in a benchmark snapshot: " + entry.path().string());
      }
    }
  }

  std::uintmax_t TreeBytes(
    const fs::path& path
  )
  {
    std::uintmax_t bytes = 0;
    for (const auto& entry : fs::recursive_directory_iterator(path)) {
      if (!entry.is_symlink() && entry.is_regular_file()) {
        bytes += entry.file_size();
      }
    }
    return bytes;
  }

  static void RequireBuildPhaseSpace(
    const BuildStudyPaths& paths,
    const fs::path& tree,
    std::string_view phase,
    unsigned copies
  )
  {
    if (!HasBuildSnapshotSpace(fs::space(paths.root).available, TreeBytes(tree), copies)) {
      throw std::runtime_error(std::format("insufficient space before {} at {}", phase, paths.root.string()));
    }
  }

  std::vector<std::string> BuildEnvironment(
    const BuildStudyPaths& paths,
    bool noCache,
    bool preparation,
    bool windows
  )
  {
    std::vector<std::string> environment{
      "HOME=" + (paths.active / "home").string(),
      "TMPDIR=" + (paths.active / "tmp").string(),
      "TMP=" + (paths.active / "tmp").string(),
      "TEMP=" + (paths.active / "tmp").string(),
      "XDG_CACHE_HOME=" + (paths.active / "xdg-cache").string(),
      "CCACHE_DIR=" + (paths.active / "ccache").string(),
      "CCACHE_TEMPDIR=" + (paths.active / "tmp").string(),
      "CCACHE_STATSLOG=" + (paths.active / "ccache-observation.log").string(),
      "SCFA_CACHE_DIR=" + (paths.active / "scfa-cache").string(),
      "GIT_CEILING_DIRECTORIES=" + paths.active.string(),
      "CMAKE_BUILD_PARALLEL_LEVEL=" + paths.jobs,
      "LC_ALL=C",
      "TZ=UTC"
    };
    if (!preparation) {
      environment.insert(
        environment.end(),
        {"http_proxy=http://127.0.0.1:9", "https_proxy=http://127.0.0.1:9", "all_proxy=http://127.0.0.1:9",
         "no_proxy=", "GIT_ALLOW_PROTOCOL=file"}
      );
      if (!windows) {
        environment.insert(environment.end(), {"HTTP_PROXY=http://127.0.0.1:9", "HTTPS_PROXY=http://127.0.0.1:9",
                                               "ALL_PROXY=http://127.0.0.1:9", "NO_PROXY="});
      }
    }
    for (const auto* name : {"PATH", "DEVELOPER_DIR", "SDKROOT", "LLVM_ROOT", "SCFA_LLVM_ROOT"}) {
      if (const auto value = BuildEnvironmentValue(name)) {
        environment.emplace_back(std::string(name) + "=" + *value);
      }
    }
    if (windows) {
      environment.emplace_back("CCACHE_CONFIGPATH=NUL");
      environment.emplace_back("LOCALAPPDATA=" + (paths.active / "home").string());
      for (const auto* name :
         {"SystemRoot",
          "SystemDrive",
          "ProgramFiles",
          "ProgramFiles(x86)",
          "ProgramW6432",
          "ProgramData",
          "PROCESSOR_ARCHITECTURE",
          "PROCESSOR_ARCHITEW6432",
          "NUMBER_OF_PROCESSORS",
          "ComSpec",
          "PATHEXT",
          "INCLUDE",
          "LIB",
          "LIBPATH",
          "VCINSTALLDIR",
          "VCToolsInstallDir",
          "VCToolsVersion",
          "WindowsSdkDir",
          "WindowsSDKVersion",
          "UniversalCRTSdkDir",
          "UCRTVersion"}) {
        if (const auto value = BuildEnvironmentValue(name)) {
          environment.emplace_back(std::string(name) + "=" + *value);
        }
      }
    } else {
      environment.emplace_back("CCACHE_CONFIGPATH=/dev/null");
    }
    if (noCache) {
      environment.emplace_back("CCACHE_DISABLE=1");
    }
    return environment;
  }

  BuildCommandResult RequireBuildCommand(
    const BuildStudyPaths& paths,
    const std::vector<std::string>& command,
    bool preparation,
    bool noCache,
    const fs::path& directory,
    std::vector<std::string>* launchedEnvironment,
    const bool captureLinkReads
  )
  {
    auto environment = BuildEnvironment(paths, noCache, preparation);
    if (captureLinkReads) {
      environment.emplace_back("SCFA_BUILD_CAPTURE_LINK_READS=1");
      if (!paths.nativeLinkRecorder.empty()) {
        environment.emplace_back("SCFA_LINK_READ_RECORD_WRITER=" + paths.nativeLinkRecorder.string());
      }
    }
    auto result = RunBuildCommand(
      directory.empty() ? paths.source : directory,
      paths.root / "command.log",
      command,
      environment,
      BuildCommandAccounting::None
    );
    if (result.status != 0) {
      throw std::runtime_error(std::format("{} exited {}\n{}", command.front(), result.status, result.output));
    }
    if (launchedEnvironment != nullptr) {
      *launchedEnvironment = std::move(environment);
    }
    return result;
  }

  static void ReadPresetMetadata(
    const BuildStudyPaths& paths,
    std::vector<std::string> arguments,
    bool preparation = false
  )
  {
    arguments.insert(arguments.begin(), paths.cmake);
    arguments.insert(arguments.end(), {"-P", paths.recipe});
    const auto recipeHome = fs::path(paths.recipe).parent_path().parent_path().parent_path().parent_path();
    const auto read = RunBuildCommand(
      recipeHome,
      paths.root / "command.log",
      arguments,
      BuildEnvironment(paths, false, preparation),
      BuildCommandAccounting::None
    );
    if (read.status != 0) {
      throw std::runtime_error(std::format("benchmark metadata reader exited {}\n{}", read.status, read.output));
    }
  }

  std::uintmax_t FrozenBuildInputBytes(
    const BuildStudyPaths& paths,
    const FrozenBuild& side
  )
  {
    if (side.revisionToMaterialize.empty()) {
      return TreeBytes(side.input);
    }
    const auto receipt = paths.root / "revision-bytes";
    ReadPresetMetadata(
      paths,
      {"-DSNAPSHOT_SIZE_REVISION=" + side.revisionToMaterialize,
       "-DSCFA_ROOT=" + side.revisionRepository.string(),
       "-DOUTPUT=" + receipt.string()}
    );
    std::istringstream size(Contents(receipt));
    std::uintmax_t bytes = 0;
    if (!(size >> bytes)) {
      throw std::runtime_error("cannot read the frozen candidate size");
    }
    return bytes;
  }

  /** Whether the project below <source> names <variable> in a CMake file of its own. */
  static bool CMakeFilesName(
    const fs::path& source,
    const std::string_view variable
  )
  {
    if (Contents(source / "CMakeLists.txt").contains(variable)) {
      return true;
    }
    const auto folder = source / "cmake";
    if (!fs::is_directory(folder)) {
      return false;
    }
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
      if (entry.is_regular_file() && entry.path().extension() == ".cmake" && Contents(entry.path()).contains(variable)) {
        return true;
      }
    }
    return false;
  }

  std::vector<std::string> ConfigureWords(
    const BuildStudyPaths& paths,
    const FrozenBuild& side,
    bool noCache
  )
  {
    std::vector<std::string> words{
      paths.cmake, "--preset", side.plan.configurePreset, "-S", paths.source.string(), "-B", paths.binary.string()
    };
    if (!paths.packageTarget.empty()) {
      words = {
        paths.cmake, "--preset", paths.packageConfigurePreset, "-S", paths.source.string(), "-B", paths.binary.string()
      };
      std::istringstream options(Contents(paths.root / "package-configure-options"));
      for (std::string option; ReadToolTextLine(options, option);) {
        words.push_back(std::move(option));
      }
    } else {
      if (side.plan.leavesCommitOut) {
        words.emplace_back("-DSCFA_COMMIT_LEFT_OUT=ON");
      }
      if (noCache && side.plan.scfaProject) {
        words.emplace_back("-DSCFA_COMPILER_CACHE=OFF");
        words.emplace_back("-DSCFA_LINKER_CACHE=OFF");
      }
    }
    if ((side.plan.takesOptionOverride && !side.option.empty()) || !paths.packageTarget.empty()) {
      words.emplace_back("-DSCFA_OPTION_OVERRIDE=" + side.option);
    }
    if (paths.recordBuildReads) {
      const auto& configure = side.plan.configurePreset;
      const auto format = configure.starts_with("windows-") || configure.starts_with("release-windows-") ||
          BuildCommandsUseWindowsSyntax()
        ? "windows"
        : (BuildHostUsesMachO() ? "macho" : "native");
      if (std::string_view(format) != "native") {
        const auto script = fs::path(paths.recipe).parent_path() / "link-read-inputs.cmake";
        const auto launcher = std::format(
          "{};-DSCFA_STARTS_ELSEWHERE=product-link-paths;-DREAD_LINK_FORMAT={};-P;{};--",
          paths.cmake,
          format,
          script.generic_string()
        );
        for (const auto language : {"C", "CXX", "OBJC", "OBJCXX"}) {
          words.push_back(std::format("-DCMAKE_{}_LINKER_LAUNCHER={}", language, launcher));
        }
        if (std::string_view(format) == "windows") {
          words.emplace_back(
            "-DCMAKE_DEPFILE_FLAGS_RC=--preprocessor-arg=-MD --preprocessor-arg=-MF --preprocessor-arg=<DEP_FILE>"
          );
        }
      }
    }
    return words;
  }

  static void AskForCodemodel(
    const BuildStudyPaths& paths
  )
  {
    const auto query = paths.binary / ".cmake/api/v1/query";
    fs::create_directories(query);
    std::ofstream(query / "codemodel-v2");
    std::ofstream(query / "cmakeFiles-v1");
    std::ofstream(query / "toolchains-v1");
  }

  static void WriteBuildArtifactNames(
    const fs::path& list,
    const ProgramCommands& commands,
    const std::string& product
  )
  {
    std::ofstream output(list);
    output << product << '\n';
    std::set<std::string_view> inputs;
    for (const auto& command : commands.commands) {
      if (IsNinjaCompile(command)) {
        output << command.output << '\n';
        if (command.source.starts_with("<checkout>/")) {
          inputs.emplace(std::string_view(command.source).substr(11));
        }
      }
    }
    for (const auto input : inputs) {
      output << "source:" << input << '\n';
    }
    output.close();
    if (!output) {
      throw std::runtime_error("cannot write the package artifact list");
    }
  }

  static std::string DigestBuildProducts(
    const BuildStudyPaths& paths,
    const ProgramCommands& commands,
    const std::string& product
  )
  {
    const auto list = paths.root / "digest-files";
    const auto digests = paths.root / "artifact-digests";
    WriteBuildArtifactNames(list, commands, product);
    ReadPresetMetadata(
      paths,
      {"-DDIGEST_ARTIFACTS=" + list.string(),
       "-DBINARY=" + paths.binary.string(),
       "-DDIGEST_SOURCE=" + paths.source.string(),
       "-DOUTPUT=" + digests.string()}
    );
    return Contents(digests);
  }

  std::string ComparePackageBuildProducts(
    const BuildStudyPaths& paths,
    const FrozenBuild& side
  )
  {
    std::istringstream packaged(Contents(side.packageDigests));
    std::istringstream measured(DigestBuildProducts(paths, side.uncached.commands, side.uncached.products.at(0)));
    std::string expected, actual;
    if (!ReadToolTextLine(packaged, expected) || !ReadToolTextLine(measured, actual)) {
      throw std::runtime_error("the build or package lacks a program digest");
    }
    std::string differences;
    const auto note = [&](std::string_view name) {
      std::format_to(std::back_inserter(differences), "\n{} differs from the package: {}", side.name, name);
    };
    if (actual != expected) {
      note("executable");
    }
    while (ReadToolTextLine(packaged, expected)) {
      if (
        !ReadToolTextLine(measured, actual) ||
        actual.substr(0, actual.find('\t')) != expected.substr(0, expected.find('\t'))
      ) {
        throw std::runtime_error(side.name + " has different package artifact or source names");
      }
      if (actual != expected) {
        note(std::string_view(expected).substr(0, expected.find('\t')));
      }
    }
    if (ReadToolTextLine(measured, actual)) {
      throw std::runtime_error(side.name + " has additional build artifacts absent from the package");
    }
    return differences;
  }

  int WritePackageBuildArtifactNames(
    std::span<const std::string_view> args
  )
  {
    try {
      if (args.size() != 6) {
        throw std::runtime_error(
          "package-build-artifacts expects compdb, binary and source folders, program, list and system"
        );
      }
      const SideFolders folders{std::string(args[1]), std::string(args[2])};
      const bool windows = args[5] == "Windows";
      auto commands = ReadNinjaProductPlan(Contents(args[0]), {}, {}, folders, windows, true);
      if (!commands) {
        throw std::runtime_error(commands.error());
      }
      WriteBuildArtifactNames(args[4], *commands, std::string(args[3]));
      return 0;
    } catch (const std::exception& error) {
      std::println(stderr, "Cannot record package build artifacts: {}", error.what());
      return 1;
    }
  }

  static fs::path ResolveBuildExecutableUsingPath(
    std::string_view word,
    const fs::path& directory,
    bool preserveName,
    std::optional<std::string_view> path
  )
  {
    const fs::path executable(word);
    if (executable.has_parent_path()) {
      return preserveName ? directory / executable : fs::weakly_canonical(directory / executable);
    }
    if (!path) {
      return {};
    }
    const bool windows = BuildCommandsUseWindowsSyntax();
    auto search = *path;
    for (;;) {
      const auto split = search.find(windows ? ';' : ':');
      auto candidate = directory / search.substr(0, split) / executable;
      if (windows && !candidate.has_extension()) {
        candidate += ".exe";
      }
      std::error_code error;
      const auto status = fs::status(candidate, error);
      constexpr auto executableBySomeone = fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec;
      if (fs::is_regular_file(status) && (windows || (status.permissions() & executableBySomeone) != fs::perms::none)) {
        return preserveName ? candidate : fs::weakly_canonical(candidate);
      }
      if (split == std::string_view::npos) {
        return {};
      }
      search.remove_prefix(split + 1);
    }
  }

  fs::path ResolveBuildExecutable(
    std::string_view word,
    const fs::path& directory,
    bool preserveName
  )
  {
    const auto path = BuildEnvironmentValue("PATH");
    return ResolveBuildExecutableUsingPath(word, directory, preserveName, path);
  }

  static bool NamesExecutableSearchPath(
    std::string_view name,
    bool windows
  )
  {
    return name == "PATH" || (windows && std::ranges::equal(name, std::string_view("PATH"), [](char a, char b) {
      return a == b || a == b + ('a' - 'A');
    }));
  }

  static std::span<const std::string> ApplyBuildEnvironmentPrefix(
    std::span<const std::string> words,
    bool cmakeEnv,
    bool windows,
    std::optional<std::string>& path
  )
  {
    const auto original = path;
    while (!words.empty()) {
      const auto remaining = words;
      const auto word = std::string_view(words.front());
      if (word == "--") {
        return words.subspan(1);
      }
      words = words.subspan(1);
      if (word.starts_with("--unset=")) {
        if (NamesExecutableSearchPath(word.substr(8), windows)) {
          path.reset();
        }
      } else if (!cmakeEnv && (word == "-i" || word == "--ignore-environment")) {
        path.reset();
      } else if (!cmakeEnv && word == "-u" && !words.empty()) {
        if (NamesExecutableSearchPath(words.front(), windows)) {
          path.reset();
        }
        words = words.subspan(1);
      } else if (cmakeEnv && word == "--modify" && !words.empty()) {
        const auto change = std::string_view(words.front());
        words = words.subspan(1);
        const auto assignment = change.find('=');
        const auto delimiter = change.find(':', assignment);
        if (assignment == change.npos || delimiter == change.npos) {
          throw std::runtime_error("invalid CMake environment modification " + std::string(change));
        }
        if (!NamesExecutableSearchPath(change.substr(0, assignment), windows)) {
          continue;
        }
        const auto operation = change.substr(assignment + 1, delimiter - assignment - 1);
        const auto value = change.substr(delimiter + 1);
        if (operation == "set") {
          path = value;
        } else if (operation == "unset") {
          path.reset();
        } else if (operation == "reset") {
          path = original;
        } else {
          const auto separator = operation.starts_with("path_list_") ? (windows ? ";" : ":")
            : operation.starts_with("cmake_list_")                   ? ";"
                                                                     : "";
          if (
            (operation.starts_with("path_list_") || operation.starts_with("cmake_list_") ||
             operation.starts_with("string_")) &&
            (operation.ends_with("_append") || operation.ends_with("_prepend"))
          ) {
            const auto previous = path.value_or("");
            path = previous.empty()            ? std::string(value)
              : operation.ends_with("_append") ? std::format("{}{}{}", previous, separator, value)
                                               : std::format("{}{}{}", value, separator, previous);
          } else {
            throw std::runtime_error("unsupported executable search path operation " + std::string(operation));
          }
        }
      } else if (word.starts_with('-')) {
        throw std::runtime_error("cannot inventory environment prefix " + std::string(word));
      } else if (const auto assignment = word.find('='); assignment != word.npos) {
        if (NamesExecutableSearchPath(word.substr(0, assignment), windows)) {
          path = word.substr(assignment + 1);
        }
      } else {
        return remaining;
      }
    }
    return words;
  }

  static std::span<const std::string> InstrumentedBuildCommand(
    std::span<const std::string> words
  )
  {
    if (words.size() < 5 || words[1] != "--instrument" || words[2] != "--command-type") {
      return {};
    }
    const auto& type = words[3];
    auto at = std::size_t{4};
    const auto take = [&](std::string_view name, bool mayBeEmpty = false) {
      if (at == words.size() || words[at] != name) {
        return false;
      }
      ++at;
      if (at != words.size() && !words[at].starts_with("--")) {
        return !words[at++].empty() || mayBeEmpty;
      }
      return mayBeEmpty;
    };
    if (!take("--target-name", true) || !take("--config", true) || !take("--build-dir")) {
      return {};
    }
    const bool metadata = type == "compile" ? take("--output") && take("--source") && take("--language")
      : type == "link" ? take("--output") && take("--config", true) && take("--language")
                       : type == "custom" && take("--output-as-file-name", true) && take("--role", true);
    return metadata && at + 1 < words.size() && words[at] == "--" ? words.subspan(at + 1)
                                                                  : std::span<const std::string>{};
  }

  /** The commands of a script that CMake wrote for a long step, as one line, without what it does after a failure. */
  static std::string ReadStepScript(
    const fs::path& path
  )
  {
    std::ifstream script(path, std::ios::binary);
    std::string commands;
    for (std::string line; ReadToolTextLine(script, line) && line != "goto :EOF";) {
      line.resize(std::min(line.find(" || (set FAIL_LINE="), line.size()));
      if (!line.empty() && line != "@echo off" && line != "set -e") {
        commands += (commands.empty() ? "" : " && ") + line;
      }
    }
    if (commands.empty()) {
      throw std::runtime_error("cannot inventory the script of a build step " + path.string());
    }
    return commands;
  }

  static void RefusePlannedTestStarts(
    const BuildStudyPaths& paths,
    BuildPlan& plan,
    const std::vector<std::string>& artifacts,
    std::string_view completeCommands
  )
  {
    std::set<fs::path> programs;
    for (const auto& artifact : artifacts) {
      programs.emplace(fs::weakly_canonical(paths.binary / artifact));
    }
    const auto ctest = plan.ctest.empty() ? fs::path{} : fs::weakly_canonical(plan.ctest);
    const auto cmake = fs::weakly_canonical(paths.cmake);
    const auto env = ResolveBuildExecutable("env", paths.binary);
    const auto inheritedPath = BuildEnvironmentValue("PATH");
    std::set<fs::path> invoked;
    std::set<fs::path> responseFiles;
    const auto resolveWithPath = [&](const std::string& word, const fs::path& work, const auto& path) {
      const auto named = ResolveBuildExecutableUsingPath(word, work, true, path);
      if (!named.empty()) {
        invoked.insert(named);
        return fs::weakly_canonical(named);
      }
      return named;
    };
    const auto resolve = [&](const std::string& word, const fs::path& work) {
      return resolveWithPath(word, work, inheritedPath);
    };
    std::istringstream lines{std::string(completeCommands)};
    const bool windows = BuildCommandsUseWindowsSyntax();
    // What a shell of a step starts is a step too: its text waits here, with the folder that it runs in.
    std::vector<std::pair<std::string, fs::path>> open;
    for (std::string planned; !open.empty() || ReadToolTextLine(lines, planned);) {
      if (open.empty()) {
        open.emplace_back(std::move(planned), paths.binary);
      }
      const auto line = std::move(open.back().first);
      auto directory = std::move(open.back().second);
      open.pop_back();
      std::vector<std::size_t> boundaries;
      const auto inner = NinjaShellCommand(line, windows);
      if (inner.data() != line.data()) {
        const auto shell = SplitCommand(std::string_view(line).substr(0, line.find(" /C \"")), windows);
        if (resolve(shell.front(), directory).empty()) {
          throw std::runtime_error("cannot resolve build shell " + shell.front());
        }
      }
      const auto words = SplitCommand(inner, windows, &boundaries);
      const auto start = NinjaInstrumentationStart(words, windows);
      if (
        plan.commands.startsInstrumentation && !ctest.empty() && boundaries.empty() && inner.data() == line.data() &&
        !start.empty() && ResolveBuildExecutable(start.front(), directory) == ctest &&
        fs::path(start.back()) == paths.binary
      ) {
        invoked.insert(ctest);
        continue;
      }
      boundaries.push_back(words.size());
      std::size_t begin = 0;
      for (const auto end : boundaries) {
        auto step = std::span(words).subspan(begin, end - begin);
        begin = end;
        if (step.empty()) {
          continue;
        }
        if (step.size() == 1 && step.front() == ":") {
          continue;
        }
        if (step.front() == "cd" && (step.size() == 2 || (windows && step.size() == 3 && step[1] == "/D"))) {
          directory = fs::weakly_canonical(directory / step.back());
          continue;
        }
        for (const auto& word : step) {
          if (word.starts_with('@') && word.size() > 1) {
            responseFiles.insert(directory / word.substr(1));
          }
        }
        auto work = directory;
        auto program = resolve(step.front(), work);
        const auto* search = &inheritedPath;
        std::optional<std::string> modifiedPath;
        for (;;) {
          if (program == ctest && !ctest.empty()) {
            const auto inner = InstrumentedBuildCommand(step);
            if (inner.empty()) {
              break;
            }
            step = inner;
            program = resolveWithPath(step.front(), work, *search);
            continue;
          }
          if (program == cmake && step.size() > 3 && step[1] == "-E") {
            if (step[2] == "chdir" && step.size() > 4) {
              work /= step[3];
              step = step.subspan(4);
              program = resolveWithPath(step.front(), work, *search);
              continue;
            } else if (step[2] == "env") {
              modifiedPath = *search;
              search = &modifiedPath;
              step = ApplyBuildEnvironmentPrefix(step.subspan(3), true, windows, modifiedPath);
              if (step.empty()) {
                throw std::runtime_error("CMake env did not name a build command");
              }
              program = resolveWithPath(step.front(), work, *search);
              continue;
            } else if (step[2] == "vs_link_exe" || step[2] == "vs_link_dll") {
              const auto link = std::ranges::find(step, "--");
              if (link == step.end() || std::next(link) == step.end()) {
                throw std::runtime_error("CMake's Windows link wrapper did not name a linker");
              }
              for (auto word = step.begin() + 3; word != link; ++word) {
                if (word->starts_with("--rc=") || word->starts_with("--mt=")) {
                  const auto tool = word->substr(5);
                  if (!tool.empty() && !tool.ends_with("-NOTFOUND") && resolveWithPath(tool, work, *search).empty()) {
                    throw std::runtime_error("cannot resolve CMake's Windows link tool " + tool);
                  }
                }
              }
              step = step.subspan(static_cast<std::size_t>(link - step.begin()) + 1);
              program = resolveWithPath(step.front(), work, *search);
              continue;
            } else if (step[2] == "cmake_llvm_rc") {
              const auto resource = std::ranges::find(step, "++");
              if (
                step.size() < 6 || resource == step.end() || std::next(resource) == step.end() ||
                resolveWithPath(step[5], work, *search).empty() ||
                resolveWithPath(*std::next(resource), work, *search).empty()
              ) {
                throw std::runtime_error("cannot resolve the programs of CMake's resource compiler command: " + line);
              }
            }
          }
          if (program == env && !env.empty()) {
            modifiedPath = *search;
            search = &modifiedPath;
            step = ApplyBuildEnvironmentPrefix(step.subspan(1), false, windows, modifiedPath);
            if (step.empty()) {
              throw std::runtime_error("env did not name a build command");
            }
            program = resolveWithPath(step.front(), work, *search);
            continue;
          }
          break;
        }
        if (program.empty()) {
          throw std::runtime_error("cannot resolve build command " + step.front());
        }
        auto name = program.filename().string();
        if (windows) {
          std::ranges::transform(name, name.begin(), [](const char letter) {
            return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
          });
        }
        const bool windowsShell = windows && name == "cmd.exe";
        if (windowsShell && (step.size() < 3 || (step[1] != "/C" && step[1] != "/c"))) {
          throw std::runtime_error("cannot inventory commands started by cmd.exe: " + line);
        }
        const bool posixShell = name == "sh" || name == "bash" || name == "dash" || name == "zsh";
        const auto started = step.subspan(std::min<std::size_t>(windowsShell ? 2 : posixShell ? 1 : 0, step.size()));
        if (started.size() == 2 && NamesStepScript(started[0], started[1])) {
          open.emplace_back(ReadStepScript(work / started[0]), work);
          continue;
        }
        if (windowsShell) {
          if (started.size() != 1) {
            throw std::runtime_error("cannot inventory commands started by cmd.exe: " + line);
          }
          open.emplace_back(started[0], work);
          continue;
        }
        if (
          posixShell &&
          std::ranges::find(step, "-c") != step.end()
        ) {
          throw std::runtime_error("cannot inventory commands started by a shell -c: " + line);
        }
        if (program == ctest || programs.contains(program)) {
          const SideFolders folders{paths.binary.string(), paths.source.string()};
          std::string command;
          for (auto word : step) {
            Shorten(word, folders, BuildCommandsUseWindowsSyntax());
            command += " " + word;
          }
          throw std::runtime_error("build step starts a test or product:" + command);
        }
      }
    }
    plan.plannedPrograms.assign(invoked.begin(), invoked.end());
    plan.responseFiles.assign(responseFiles.begin(), responseFiles.end());
  }

  BuildPlan ReadPlan(
    const BuildStudyPaths& paths,
    const BuildPlan& recipe
  )
  {
    const auto metadata = (paths.root / "product-plan").string();
    ReadPresetMetadata(paths, {"-DREAD_PRODUCTS=ON", "-DBINARY=" + paths.binary.string(), "-DOUTPUT=" + metadata});
    BuildPlan plan;
    plan.binaryPrefix = paths.binary.generic_string() + "/";
    plan.configurePreset = recipe.configurePreset;
    plan.buildPreset = recipe.buildPreset;
    plan.targets = recipe.targets;
    plan.takesOptionOverride = recipe.takesOptionOverride;
    plan.leavesCommitOut = recipe.leavesCommitOut;
    std::istringstream lines(Contents(metadata));
    std::string project;
    if (
      !ReadToolTextLine(lines, plan.ninja) || !ReadToolTextLine(lines, plan.cache) || !ReadToolTextLine(lines, plan.compiler) ||
      !ReadToolTextLine(lines, plan.cCompiler) || !ReadToolTextLine(lines, project) || !ReadToolTextLine(lines, plan.ctest) ||
      !ReadToolTextLine(lines, plan.linker) || !ReadToolTextLine(lines, plan.sdk)
    ) {
      throw std::runtime_error("CMake did not describe its build tools");
    }
    plan.scfaProject = project == "scfa_engine";
    plan.cacheVariables = ReadConfigureCache(paths.binary);
    if (!plan.scfaProject || plan.cache.ends_with("-NOTFOUND")) {
      plan.cache.clear();
    }
    const SideFolders folders{paths.binary.string(), paths.source.string()};
    std::vector<std::string> words{plan.ninja, "-C", paths.binary.string(), "-t", "compdb-targets", "-x"};
    if (plan.targets.empty()) {
      words.emplace_back("all");
    } else {
      words.insert(words.end(), plan.targets.begin(), plan.targets.end());
    }
    const auto compdb = RequireBuildCommand(paths, words).output;
    words[4] = "graph";
    words.erase(words.begin() + 5);
    const auto graph = RequireBuildCommand(paths, words).output;
    auto commands = ReadNinjaProductPlan(compdb, graph, {}, folders, BuildCommandsUseWindowsSyntax(), true);
    if (!commands || commands->commands.empty()) {
      throw std::runtime_error(commands ? "empty Ninja command database" : commands.error());
    }
    plan.commands = std::move(*commands);
    if (!plan.scfaProject) {
      const auto cache = ResolveBuildExecutable("ccache", paths.binary);
      const auto ctest = plan.ctest.empty() ? fs::path{} : fs::weakly_canonical(plan.ctest);
      for (const auto& command : plan.commands.commands) {
        auto commandWords = std::span<const std::string>(plan.commands.lists.at(command.list));
        if (cache.empty() || !IsNinjaCompile(command) || commandWords.empty()) {
          continue;
        }
        auto program = ResolveBuildExecutable(commandWords.front(), paths.binary);
        if (!ctest.empty() && program == ctest) {
          commandWords = InstrumentedBuildCommand(commandWords);
          program = commandWords.empty() ? fs::path{} : ResolveBuildExecutable(commandWords.front(), paths.binary);
        }
        if (program == cache) {
          plan.cache = cache.string();
          break;
        }
      }
    }
    std::vector<std::string> artifacts;
    for (std::string line; ReadToolTextLine(lines, line);) {
      const auto sep = line.find('\t');
      const auto folder = line.find('\t', sep + 1);
      if (sep == std::string::npos || folder == std::string::npos) {
        throw std::runtime_error("CMake did not describe a product artifact");
      }
      const auto target = line.substr(0, sep);
      const auto path = line.substr(sep + 1, folder - sep - 1);
      const bool buildTool = line.substr(folder + 1) == "Tools";
      const bool requested = std::ranges::contains(plan.targets, target) || std::ranges::contains(plan.targets, path);
      if (!buildTool || requested) {
        artifacts.push_back(path);
      }
      if (
        (requested || (!buildTool && (plan.targets.empty() || std::ranges::contains(plan.targets, "all")))) &&
        std::ranges::binary_search(plan.commands.commands, path, {}, &ProgramCommands::Command::output)
      ) {
        plan.products.push_back(path);
      }
    }
    std::ranges::sort(plan.products);
    if (plan.products.empty()) {
      throw std::runtime_error("the selected build preset makes no executable product");
    }
    words[4] = "commands";
    RefusePlannedTestStarts(paths, plan, artifacts, RequireBuildCommand(paths, words).output);
    PutWhatTheConfigureWrote(plan.commands, folders, BuildCommandsUseWindowsSyntax());
    return plan;
  }

  void RestoreBuildSnapshot(
    const BuildStudyPaths& paths,
    const fs::path& snapshot,
    std::uintmax_t copyEstimate
  )
  {
    RemoveBuildSnapshot(paths.active);
    if (copyEstimate == 0) {
      copyEstimate = TreeBytes(snapshot);
    }
    if (!HasBuildSnapshotSpace(fs::space(paths.root).available, copyEstimate, 1)) {
      throw std::runtime_error("insufficient space before restoring " + snapshot.string());
    }
    CopyTree(snapshot, paths.active);
  }

  static void ClearCaches(
    const BuildStudyPaths& paths
  )
  {
    RemoveBuildSnapshot(paths.active / "ccache");
    const auto built = paths.active / "scfa-cache/built";
    if (fs::is_directory(built)) {
      for (const auto& entry : fs::directory_iterator(built)) {
        if (entry.path().filename().string().starts_with("thinlto-")) {
          RemoveBuildSnapshot(entry.path());
        }
      }
    }
  }

  std::vector<std::string> BuildWords(
    const BuildStudyPaths& paths,
    const BuildPlan& plan,
    bool keepResponseFiles
  )
  {
    std::vector<std::string> words{paths.cmake, "--build", paths.binary.string(), "--parallel", paths.jobs};
    if (!plan.targets.empty()) {
      words.emplace_back("--target");
      words.insert(words.end(), plan.targets.begin(), plan.targets.end());
    }
    if (keepResponseFiles) {
      words.insert(words.end(), {"--", "-d", "keeprsp"});
    }
    return words;
  }

  static void MaterializeFrozenBuild(
    const BuildStudyPaths& paths,
    FrozenBuild& side
  )
  {
    RemoveBuildSnapshot(paths.active);
    fs::create_directories(paths.active / "home");
    fs::create_directory(paths.active / "tmp");
    if (side.revisionToMaterialize.empty()) {
      CopyTree(side.input, paths.source);
    } else {
      ReadPresetMetadata(
        paths,
        {"-DSNAPSHOT_REVISION=" + side.revisionToMaterialize,
         "-DSCFA_ROOT=" + side.revisionRepository.string(),
         "-DSOURCE=" + paths.source.string()}
      );
    }
    fs::create_directory(side.saved);
  }

  void AdmitFrozenBuildPreset(
    const BuildStudyPaths& paths,
    FrozenBuild& side
  )
  {
    MaterializeFrozenBuild(paths, side);
    const auto metadata = (paths.root / "preset-plan").string();
    ReadPresetMetadata(
      paths,
      {"-DSOURCE=" + paths.source.string(),
       "-DFORM=" + paths.form,
       "-DHOST=" + paths.host,
       "-DSIDE=" + side.name,
       "-DOUTPUT=" + metadata}
    );
    auto& recipe = side.plan;
    std::istringstream lines(Contents(metadata));
    ReadToolTextLine(lines, recipe.configurePreset);
    ReadToolTextLine(lines, recipe.buildPreset);
    for (std::string target; ReadToolTextLine(lines, target);) {
      if (!target.empty()) {
        recipe.targets.push_back(target);
      }
    }
    recipe.takesOptionOverride = fs::exists(paths.source / "cmake/options/option-override.cmake");
    recipe.leavesCommitOut = CMakeFilesName(paths.source, "SCFA_COMMIT_LEFT_OUT");
    if (!recipe.takesOptionOverride && !side.option.empty()) {
      throw std::runtime_error(side.name + " does not support the option question");
    }
    fs::rename(paths.active, side.saved / "admitted");
  }

  void ConfigureFrozenBuild(
    const BuildStudyPaths& paths,
    FrozenBuild& side
  )
  {
    if (!paths.packageTarget.empty()) {
      MaterializeFrozenBuild(paths, side);
      BuildPlan recipe;
      recipe.configurePreset = paths.packageConfigurePreset;
      recipe.buildPreset = paths.packageTarget;
      recipe.targets = {paths.packageTarget};
      ReadPresetMetadata(
        paths, {"-DPACKAGE_CONFIGURE_OPTIONS=ON", "-DOUTPUT=" + (paths.root / "package-configure-options").string()}
      );
      AskForCodemodel(paths);
      RequireBuildPhaseSpace(paths, paths.active, "package configure", 1);
      RequireBuildCommand(paths, ConfigureWords(paths, side, true), true, true);
      side.uncached = ReadPlan(paths, recipe);
      IndexBuildPlan(side.uncached);
      side.observationReserve = TreeBytes(paths.active);
      fs::rename(paths.active, side.saved / "uncached");
      return;
    }
    RemoveBuildSnapshot(paths.active);
    fs::rename(side.saved / "admitted", paths.active);
    AskForCodemodel(paths);
    if (!side.revisionToMaterialize.empty()) {
      ReadPresetMetadata(paths, {"-DSNAPSHOT_DEPENDENCIES=ON", "-DSOURCE=" + paths.source.string()}, true);
    }
    RequireBuildPhaseSpace(paths, paths.active, "configure", 1);
    RequireBuildCommand(paths, ConfigureWords(paths, side, false), true);
    if (paths.keepConfigureSnapshot) {
      RequireBuildPhaseSpace(paths, paths.active, "offline configure snapshot", 1);
      CopyTree(paths.active, side.saved / "configure-ready", paths.binary);
    }
    side.plan = ReadPlan(paths, side.plan);
    IndexBuildPlan(side.plan);
  }

  static std::uintmax_t PrepareBuildObservation(
    const BuildStudyPaths& paths,
    BuildPlan& plan,
    bool noCache,
    BuildReadEvidence* reads
  )
  {
    RequireBuildPhaseSpace(paths, paths.active, "preparation build", 1);
    std::vector<std::string> buildEnvironment;
    RequireBuildCommand(
      paths,
      BuildWords(paths, plan, reads != nullptr),
      true,
      noCache,
      {},
      reads ? &buildEnvironment : nullptr,
      reads != nullptr
    );
    KeepPreparedCommandHashes(plan, ReadNinjaAppend({}, NinjaLog(paths.binary), BuildCommandsUseWindowsSyntax()));
    const SideFolders folders{paths.binary.string(), paths.source.string()};
    const auto dependencyOutput =
      RequireBuildCommand(paths, {plan.ninja, "-C", paths.binary.string(), "-t", "deps"}).output;
    const auto dependencies = ReadNinjaDependencies(dependencyOutput);
    if (!dependencies) {
      throw std::runtime_error(dependencies.error());
    }
    ReadBuildHeaderUsers(plan, *dependencies, folders, BuildCommandsUseWindowsSyntax());
    if (reads) {
      *reads = CollectBuildReads(paths, plan, *dependencies, buildEnvironment);
      VerifyBuildProgramDigests(*reads, folders);
      std::println(
        "{} build evidence: {} entries, {} unique files, {} bytes",
        noCache ? "uncached" : "configured",
        reads->entries.size(),
        reads->filesHashed,
        reads->fileBytes
      );
    }
    return TreeBytes(paths.active);
  }

  void PreparePackageBuildObservation(
    const BuildStudyPaths& paths,
    FrozenBuild& side
  )
  {
    const auto bytes = PrepareBuildObservation(paths, side.uncached, true, nullptr);
    side.observationReserve = std::max(side.observationReserve, bytes);
  }

  std::uintmax_t SaveBuildCaseSnapshots(
    const BuildStudyPaths& paths,
    FrozenBuild& side,
    const bool collectReads
  )
  {
    RestoreBuildSnapshot(paths, side.saved / "configured");
    const auto bytes = PrepareBuildObservation(paths, side.plan, false, collectReads ? &side.reads : nullptr);
    fs::rename(paths.active, side.saved / "finished");
    RestoreBuildSnapshot(paths, side.saved / "configured");
    RemoveBuildSnapshot(paths.binary);
    ClearCaches(paths);
    RequireBuildPhaseSpace(paths, paths.active, "uncached configure", 1);
    AskForCodemodel(paths);
    RequireBuildCommand(paths, ConfigureWords(paths, side, true), true, true);
    side.uncached = ReadPlan(paths, side.plan);
    IndexBuildPlan(side.uncached, &side.plan);
    if (side.uncached.products != side.plan.products) {
      throw std::runtime_error(side.name + " builds different products with its cache disabled");
    }
    fs::rename(paths.active, side.saved / "uncached");
    RestoreBuildSnapshot(paths, side.saved / "uncached");
    const auto uncachedBytes =
      PrepareBuildObservation(paths, side.uncached, true, collectReads ? &side.uncachedReads : nullptr);
    side.observationReserve = std::max({bytes, uncachedBytes, TreeBytes(side.saved / "configured")});
    RemoveBuildSnapshot(paths.active);
    return side.observationReserve;
  }

  std::string FindSharedIncrementalInput(
    const std::array<FrozenBuild, 2>& sides,
    bool header
  )
  {
    std::array<std::vector<std::string>, 2> inputs;
    for (std::size_t side = 0; side < sides.size(); ++side) {
      const auto& build = sides[side];
      if (header) {
        for (const auto& [file, users] : build.plan.headerUsers) {
          if (!users.empty()) {
            inputs[side].push_back(file);
          }
        }
      } else {
        for (const auto& command : build.plan.commands.commands) {
          if (
            command.source.starts_with("<checkout>/") &&
            (command.ninjaRule.starts_with("C_COMPILER_") || command.ninjaRule.starts_with("CXX_COMPILER_"))
          ) {
            inputs[side].push_back(command.source);
          }
        }
        std::ranges::sort(inputs[side]);
      }
    }
    const auto valid = [&](const std::string& input) {
      const auto relative = input.substr(std::string_view("<checkout>/").size());
      return std::ranges::all_of(sides, [&](const FrozenBuild& side) {
        const auto file = side.saved / "configured/checkout" / relative;
        return fs::is_regular_file(file) && !fs::is_symlink(file);
      });
    };
    std::string selected;
    std::size_t mostUsers = 0;
    for (const auto& file : inputs[0]) {
      if (std::ranges::binary_search(inputs[1], file) && valid(file)) {
        if (!header) {
          return file;
        }
        const auto users =
          std::min(sides[0].plan.headerUsers.at(file).size(), sides[1].plan.headerUsers.at(file).size());
        if (users > mostUsers) {
          mostUsers = users;
          selected = file;
        }
      }
    }
    return selected;
  }

  void RestoreBuildCaseState(
    const BuildStudyPaths& paths,
    const FrozenBuild& side,
    BuildCase kind,
    std::string_view change
  )
  {
    const auto snapshot = side.saved / BuildCaseConditions.at(static_cast<unsigned>(kind)).snapshot;
    RestoreBuildSnapshot(paths, snapshot, side.observationReserve);
    switch (kind) {
    case BuildCase::Configure:
      AskForCodemodel(paths);
      break;
    case BuildCase::Empty:
      ClearCaches(paths);
      break;
    case BuildCase::Full:
      RemoveBuildSnapshot(paths.binary);
      CopyTree(side.saved / "configured" / paths.binary.lexically_relative(paths.active), paths.binary);
      break;
    default:
      break;
    }
    if (kind == BuildCase::Source || kind == BuildCase::Header) {
      const auto file = paths.source / change.substr(std::string_view("<checkout>/").size());
      auto newestInput = fs::last_write_time(file);
      const auto header = side.plan.headerUsers.find(change);
      for (const auto& step : side.plan.commands.commands) {
        if (
          step.source == change ||
          (header != side.plan.headerUsers.end() &&
           std::ranges::find(header->second, step.output) != header->second.end())
        ) {
          newestInput = std::max(newestInput, fs::last_write_time(paths.binary / step.output));
        }
      }
      std::ofstream output(file, std::ios::app);
      output
        << (kind == BuildCase::Header
              ? "\nextern int scfa_benchmark_changed_declaration;\n"
              : "\nint scfa_benchmark_changed_source(void);\nint scfa_benchmark_changed_source(void) { return 0; }\n");
      output.close();
      if (!output) {
        throw std::runtime_error("cannot plant incremental build edit in " + file.string());
      }
      // A RAM disk with whole-second timestamps can otherwise hide an edit from Ninja.
      if (fs::last_write_time(file) <= newestInput) {
        fs::last_write_time(file, newestInput + std::chrono::seconds(1));
        if (fs::last_write_time(file) <= newestInput) {
          throw std::runtime_error("the build filesystem cannot represent the incremental edit to " + file.string());
        }
      }
    }
    if (kind == BuildCase::Link) {
      for (const auto& product : side.plan.products) {
        if (!fs::remove(paths.binary / product)) {
          throw std::runtime_error("missing product to remove: " + product);
        }
      }
    }
    if (!HasBuildSnapshotSpace(fs::space(paths.root).available, side.observationReserve, 1)) {
      throw std::runtime_error(
        "insufficient space before case " + std::string(BuildCaseConditions.at(static_cast<unsigned>(kind)).name)
      );
    }
  }

  std::string ShowPlan(
    const BuildStudyPaths& paths,
    const BuildPlan& plan
  )
  {
    if (IsMicrosoftCompilerDriver(plan.compiler) || IsMicrosoftCompilerDriver(plan.cCompiler)) {
      throw std::runtime_error(MicrosoftCompilerRefusal);
    }
    const auto tool = [&](const std::string& executable) {
      if (executable.empty()) {
        return std::string("none");
      }
      auto version = RequireBuildCommand(paths, {executable, "--version"}).output;
      return executable + " (" + version.substr(0, version.find('\n')) + ")";
    };
    std::string products;
    for (const auto& product : plan.products) {
      products += " " + product;
    }
    std::string targets;
    for (const auto& target : plan.targets) {
      targets += " " + target;
    }
    return std::format(
      "{} / {}; targets:{}; products:{}; CMake {}; Ninja {}; C++ {}; C {}; linker {}; SDK {}; ccache {}; jobs {}",
      plan.configurePreset,
      plan.buildPreset,
      targets.empty() ? " default" : targets,
      products,
      tool(paths.cmake),
      tool(plan.ninja),
      tool(plan.compiler),
      tool(plan.cCompiler),
      plan.linker.empty() ? "not reported" : plan.linker,
      plan.sdk.empty() ? "toolchain default" : plan.sdk,
      tool(plan.cache),
      paths.jobs
    );
  }

} // namespace benchmark_report
