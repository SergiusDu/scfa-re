// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
#include "BuildProcess.h"

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

namespace benchmark_report
{
  namespace fs = std::filesystem;
  namespace
  {
    using Clock = std::chrono::steady_clock;
    using Nanoseconds = std::chrono::nanoseconds;

  } // namespace

  std::optional<std::string> BuildEnvironmentValue(
    const char* name
  )
  {
    if (const auto* value = std::getenv(name)) {
      return std::string(value);
    }
    return std::nullopt;
  }

  bool BuildCommandsUseWindowsSyntax()
  {
    return false;
  }

  bool BuildHostUsesMachO()
  {
#ifdef __APPLE__
    return true;
#else
    return false;
#endif
  }

  BuildCommandResult RunBuildCommand(
    const fs::path& work,
    const fs::path& output,
    const std::vector<std::string>& command,
    const BuildCommandEnvironment environment,
    const BuildCommandAccounting accounting
  )
  {
    RequireBuildCommandEnvironment(environment, accounting);
    const bool observing = accounting == BuildCommandAccounting::Observation;
    std::vector<char*> arguments;
    for (const auto& word : command) {
      arguments.push_back(const_cast<char*>(word.c_str()));
    }
    arguments.push_back(nullptr);
    std::vector<char*> env;
    if (environment) {
      env.reserve(environment->size() + 1);
      for (const auto& variable : *environment) {
        env.push_back(const_cast<char*>(variable.c_str()));
      }
      env.push_back(nullptr);
    }
    const int log = open(output.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
    if (log < 0) {
      throw std::runtime_error("cannot open benchmark command log " + output.string());
    }
    const auto logStart = lseek(log, 0, SEEK_END);
    if (logStart < 0) {
      close(log);
      throw std::runtime_error("cannot locate the start of benchmark command output");
    }
    const auto before = observing ? Clock::now() : Clock::time_point{};
    const auto child = fork();
    if (child == 0) {
      const int input = open("/dev/null", O_RDONLY);
      if (input < 0 || dup2(input, STDIN_FILENO) < 0 || (input != STDIN_FILENO && close(input) != 0) ||
          chdir(work.c_str()) != 0 || dup2(log, STDOUT_FILENO) < 0 || dup2(log, STDERR_FILENO) < 0) {
        _exit(126);
      }
      if (environment) {
        execve(arguments.front(), arguments.data(), env.data());
      } else {
        execv(arguments.front(), arguments.data());
      }
      _exit(127);
    }
    close(log);
    int status = 0;
    pid_t waited = -1;
    if (child > 0) {
      do {
        waited = waitpid(child, &status, 0);
      } while (waited == -1 && errno == EINTR);
    }
    const auto after = observing ? Clock::now() : Clock::time_point{};
    if (waited == -1) {
      throw std::runtime_error("cannot start or wait for " + command.front());
    }
    std::ifstream stream(output, std::ios::binary);
    stream.seekg(logStart);
    BuildCommandResult answer;
    answer.output.assign(std::istreambuf_iterator<char>(stream), {});
    answer.status = static_cast<std::uint32_t>(WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status));
    if (observing) {
      answer.usage.elapsed =
        static_cast<std::uint64_t>(std::chrono::duration_cast<Nanoseconds>(after - before).count());
    }
    return answer;
  }
} // namespace benchmark_report
