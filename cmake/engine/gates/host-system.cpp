// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The gates' answers of the real system: files whole or not at all, commands run through the shell, work on all processors.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "host-system.h"

#include "file-free-of-scanners.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <mutex>
#include <system_error>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace scfa::gates
{
  std::optional<std::string> HostSystem::Load(
    const std::string& path
  )
  {
    std::ifstream file;
    WhenNoScannerReads([&] {
      file.clear();
      file.open(path, std::ios::binary | std::ios::ate);
      std::error_code error;
      return file || !std::filesystem::exists(path, error);
    });
    if (!file) {
      return std::nullopt;
    }
    const std::streamoff size = file.tellg();
    if (size < 0) {
      return std::nullopt;
    }
    std::string bytes(static_cast<std::size_t>(size), '\0');
    file.seekg(0);
    if (!file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) {
      return std::nullopt;
    }
    return bytes;
  }

  void HostSystem::Replace(
    const std::string& path,
    const std::string& bytes
  )
  {
    const std::string own = Beside(path);
    std::ofstream file(own, std::ios::binary);
    file << bytes;
    file.close();
    std::error_code error;
    if (file) {
      WhenNoScannerReads([&] {
        std::filesystem::rename(own, path, error);
        return error != std::errc::permission_denied;
      });
    }
    if (!file || error) {
      Remove(own);
      throw Failure(std::format("{} cannot be written", path));
    }
  }

  void HostSystem::Remove(
    const std::string& path
  )
  {
    std::error_code error;
    WhenNoScannerReads([&] {
      std::filesystem::remove(path, error);
      return error != std::errc::permission_denied;
    });
    if (error) {
      throw Failure(std::format("{} cannot be deleted: {}", path, error.message()));
    }
  }

  std::string HostSystem::StateOf(
    const std::string& path
  )
  {
    std::error_code error;
    // Where the links end: package managers give each version a folder of its own, but not a time of its own.
    const std::filesystem::path real = std::filesystem::canonical(path, error);
    if (error) {
      throw Failure(std::format("there is no {}", path));
    }
    const auto size = std::filesystem::file_size(real, error);
    if (error) {
      throw Failure(std::format("{} is no file", path));
    }
    const auto time = std::filesystem::last_write_time(real, error).time_since_epoch().count();
    if (error) {
      throw Failure(std::format("{} has no time", path));
    }
    return std::format("{} {} {} {}", path, real.string(), size, time);
  }

  std::string HostSystem::Run(
    const Words& command
  )
  {
    std::string line;
    for (const std::string& word : command) {
      line += Quoted(word) + ' ';
    }
#ifdef _WIN32
    std::FILE* const pipe = _popen(("\"" + line + "\"").c_str(), "rb"); // cmd takes the outer quotes away
#else
    std::FILE* const pipe = popen(line.c_str(), "r");
#endif
    if (pipe == nullptr) {
      throw Failure(std::format("{} did not start", command.front()));
    }
    std::string text;
    std::array<char, 1 << 16> part{};
    while (const std::size_t count = std::fread(part.data(), 1, part.size(), pipe)) {
      text.append(part.data(), count);
    }
    const bool torn = std::ferror(pipe) != 0;
#ifdef _WIN32
    const int status = _pclose(pipe);
#else
    int ended = pclose(pipe); // not const: the macros below take its address on macOS
    const int status = WIFEXITED(ended) ? WEXITSTATUS(ended) : 128;
#endif
    if (status != 0 || torn) {
      throw Failure(std::format("this command ended with {}: {}", status, line));
    }
    return text;
  }

  std::string HostSystem::Beside(
    const std::string& path
  )
  {
#ifdef _WIN32
    return std::format("{}.{}.tmp", path, _getpid());
#else
    return std::format("{}.{}.tmp", path, getpid());
#endif
  }

#ifdef _WIN32
  std::string HostSystem::Empty()
  {
    return "NUL";
  }
#endif

  void HostSystem::ForEach(
    std::size_t count,
    const std::function<void(std::size_t)>& work
  )
  {
    std::atomic<std::size_t> next = 0;
    std::mutex failed;
    std::exception_ptr failure;
    const auto take = [&] {
      for (std::size_t at = next++; at < count; at = next++) {
        try {
          work(at);
        } catch (...) {
          const std::scoped_lock lock(failed);
          if (!failure) {
            failure = std::current_exception();
          }
          next = count;
        }
      }
    };
    std::vector<std::thread> threads;
    const std::size_t most = std::min<std::size_t>(count, std::thread::hardware_concurrency());
    threads.reserve(most);
    for (std::size_t more = 1; more < most; ++more) {
      try {
        threads.emplace_back(take);
      } catch (const std::system_error&) {
        break; // the host gives no more: those that run do the work
      }
    }
    take();
    for (std::thread& thread : threads) {
      thread.join();
    }
    if (failure) {
      std::rethrow_exception(failure);
    }
  }

  std::string HostSystem::Quoted(
    const std::string& word
  )
  {
#ifdef _WIN32
    return "\"" + word + "\"";
#else
    std::string quoted = "'";
    for (const char letter : word) {
      quoted += letter == '\'' ? std::string("'\\''") : std::string(1, letter);
    }
    return quoted + "'";
#endif
  }
} // namespace scfa::gates
