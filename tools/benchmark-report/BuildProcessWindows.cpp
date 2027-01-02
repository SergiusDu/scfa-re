// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
#include "BuildProcess.h"

#include "../../src/platform/CommandLineQuote.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstddef>
#include <format>
#include <fstream>
#include <iterator>
#include <memory>
#include <print>
#include <stdexcept>
#include <system_error>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace benchmark_report
{
  bool BuildHostUsesMachO()
  {
    return false;
  }
  namespace
  {
    using BuildClock = std::chrono::steady_clock;
    using BuildNanoseconds = std::chrono::nanoseconds;

    [[noreturn]] void RefuseWindowsBuildProcess(
      const char* operation
    )
    {
      throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), operation);
    }

    struct CloseBuildHandle
    {
      void operator()(
        HANDLE handle
      ) const noexcept
      {
        CloseHandle(handle);
      }
    };
    using BuildHandle = std::unique_ptr<void, CloseBuildHandle>;

    void WaitForBuildJobChildren(
      HANDLE job
    )
    {
      std::vector<ULONG_PTR> storage(8);
      for (;;) {
        auto& list = *reinterpret_cast<JOBOBJECT_BASIC_PROCESS_ID_LIST*>(storage.data());
        if (!QueryInformationJobObject(
              job, JobObjectBasicProcessIdList, &list, static_cast<DWORD>(storage.size() * sizeof(ULONG_PTR)), nullptr
            )) {
          if (GetLastError() != ERROR_MORE_DATA) {
            RefuseWindowsBuildProcess("list the remaining processes in the build job");
          }
          storage.resize(std::max(storage.size() * 2, std::size_t(list.NumberOfAssignedProcesses) + 2));
          continue;
        }
        if (list.NumberOfProcessIdsInList == 0) {
          return;
        }
        const auto* ids = reinterpret_cast<const ULONG_PTR*>(
          reinterpret_cast<const char*>(&list) + offsetof(JOBOBJECT_BASIC_PROCESS_ID_LIST, ProcessIdList)
        );
        for (DWORD index = 0; index < list.NumberOfProcessIdsInList; ++index) {
          const auto id = static_cast<DWORD>(ids[index]);
          const BuildHandle child(OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id));
          if (!child) {
            const auto error = GetLastError();
            if (error == ERROR_INVALID_PARAMETER) {
              continue;
            }
            throw std::system_error(
              static_cast<int>(error), std::system_category(), std::format("open remaining build process {}", id)
            );
          }
          BOOL member = FALSE;
          if (!IsProcessInJob(child.get(), job, &member)) {
            RefuseWindowsBuildProcess("verify the remaining process still belongs to the build job");
          }
          if (!member) {
            continue;
          }
          std::wstring image(32768, L'\0');
          DWORD length = static_cast<DWORD>(image.size());
          const bool named = QueryFullProcessImageNameW(child.get(), 0, image.data(), &length) != FALSE;
          image.resize(named ? length : 0);
          std::println(
            stderr,
            "Build command exited while job process {} remained ({})",
            id,
            named ? std::filesystem::path(image).filename().string() : "image unavailable"
          );
          if (WaitForSingleObject(child.get(), INFINITE) != WAIT_OBJECT_0) {
            RefuseWindowsBuildProcess("wait for the remaining process in the build job");
          }
        }
      }
    }

    std::wstring BuildCommandLine(
      const std::vector<std::string>& command
    )
    {
      std::wstring line;
      for (const auto& word : command) {
        if (!line.empty()) {
          line += L' ';
        }
        const auto wide = std::filesystem::path(word).wstring();
        platform::AppendQuotedArgument(std::wstring_view(wide), [&](const wchar_t letter) {
          line += letter;
        });
      }
      return line;
    }

    std::wstring BuildEnvironmentBlock(
      const std::span<const std::string> environment
    )
    {
      std::vector<std::wstring> sorted;
      sorted.reserve(environment.size());
      for (const auto& entry : environment) {
        sorted.push_back(std::filesystem::path(entry).wstring());
      }
      std::ranges::sort(sorted, [](const std::wstring& left, const std::wstring& right) {
        return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) == CSTR_LESS_THAN;
      });
      std::wstring block;
      for (const auto& entry : sorted) {
        block.append(entry);
        block += L'\0';
      }
      return block;
    }

    struct BuildHandleList
    {
      std::vector<std::byte> storage;
      LPPROC_THREAD_ATTRIBUTE_LIST attributes = nullptr;

      BuildHandleList(
        std::span<HANDLE> handles
      )
      {
        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
        if (size == 0) {
          RefuseWindowsBuildProcess("size the build command handle list");
        }
        storage.resize(size);
        attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        if (!InitializeProcThreadAttributeList(attributes, 1, 0, &size)) {
          RefuseWindowsBuildProcess("initialize the build command handle list");
        }
        if (!UpdateProcThreadAttribute(
              attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles.data(), handles.size_bytes(), nullptr, nullptr
            )) {
          const auto error = GetLastError();
          DeleteProcThreadAttributeList(attributes);
          SetLastError(error);
          RefuseWindowsBuildProcess("select the build command's inherited handles");
        }
      }

      BuildHandleList(const BuildHandleList&) = delete;
      BuildHandleList& operator=(const BuildHandleList&) = delete;

      ~BuildHandleList()
      {
        DeleteProcThreadAttributeList(attributes);
      }
    };
  } // namespace

  std::optional<std::string> BuildEnvironmentValue(
    const char* name
  )
  {
    SetLastError(ERROR_SUCCESS);
    const auto size = GetEnvironmentVariableA(name, nullptr, 0);
    if (size == 0) {
      if (GetLastError() == ERROR_ENVVAR_NOT_FOUND) {
        return std::nullopt;
      }
      if (GetLastError() == ERROR_SUCCESS) {
        return std::string{};
      }
      RefuseWindowsBuildProcess("size a build environment variable");
    }
    std::string value(size, '\0');
    SetLastError(ERROR_SUCCESS);
    const auto copied = GetEnvironmentVariableA(name, value.data(), size);
    if (copied >= size) {
      throw std::runtime_error("a build environment variable changed while it was read");
    }
    if (copied == 0 && GetLastError() != ERROR_SUCCESS) {
      RefuseWindowsBuildProcess("read a build environment variable");
    }
    value.resize(copied);
    return value;
  }

  bool BuildCommandsUseWindowsSyntax()
  {
    return true;
  }

  BuildCommandResult RunBuildCommand(
    const std::filesystem::path& work,
    const std::filesystem::path& output,
    const std::vector<std::string>& command,
    const BuildCommandEnvironment environment,
    const BuildCommandAccounting accounting
  )
  {
    RequireBuildCommandEnvironment(environment, accounting);
    const bool measured = accounting == BuildCommandAccounting::Observation;
    if (command.empty() || !std::filesystem::path(command.front()).is_absolute()) {
      throw std::runtime_error("the Windows build process needs an absolute executable path");
    }
    auto line = BuildCommandLine(command);
    auto variables = environment ? BuildEnvironmentBlock(*environment) : std::wstring{};
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    const HANDLE logFile = CreateFileW(
      output.c_str(),
      FILE_APPEND_DATA | FILE_READ_ATTRIBUTES,
      FILE_SHARE_READ,
      &inherit,
      OPEN_ALWAYS,
      FILE_ATTRIBUTE_NORMAL,
      nullptr
    );
    if (logFile == INVALID_HANDLE_VALUE) {
      RefuseWindowsBuildProcess("open the build command log");
    }
    BuildHandle log(logFile);
    const HANDLE nullFile = CreateFileW(
      L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr
    );
    if (nullFile == INVALID_HANDLE_VALUE) {
      RefuseWindowsBuildProcess("open the build command's empty standard input");
    }
    BuildHandle input(nullFile);
    LARGE_INTEGER start{};
    if (!GetFileSizeEx(log.get(), &start)) {
      RefuseWindowsBuildProcess("read the start of the build command log");
    }

    const BuildHandle job(CreateJobObjectW(nullptr, nullptr));
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
      RefuseWindowsBuildProcess("create an owned job for the build command");
    }
    std::array inherited{log.get(), input.get()};
    const BuildHandleList handles(inherited);
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = input.get();
    startup.StartupInfo.hStdOutput = log.get();
    startup.StartupInfo.hStdError = log.get();
    startup.lpAttributeList = handles.attributes;
    const auto executable = std::filesystem::path(command.front());
    PROCESS_INFORMATION child{};
    const auto before = measured ? BuildClock::now() : BuildClock::time_point{};
    if (!CreateProcessW(
          executable.c_str(),
          line.data(),
          nullptr,
          nullptr,
          TRUE,
          CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW,
          environment ? variables.data() : nullptr,
          work.c_str(),
          &startup.StartupInfo,
          &child
        )) {
      RefuseWindowsBuildProcess("start the build command suspended");
    }
    const BuildHandle process(child.hProcess);
    const BuildHandle thread(child.hThread);
    if (!AssignProcessToJobObject(job.get(), process.get())) {
      const auto error = GetLastError();
      if (TerminateProcess(process.get(), 1)) {
        WaitForSingleObject(process.get(), INFINITE);
      }
      SetLastError(error);
      RefuseWindowsBuildProcess("assign the build command to its owned job");
    }
    if (ResumeThread(thread.get()) == DWORD(-1) || WaitForSingleObject(process.get(), INFINITE) != WAIT_OBJECT_0) {
      RefuseWindowsBuildProcess("run and wait for the build command");
    }
    WaitForBuildJobChildren(job.get());
    const auto after = measured ? BuildClock::now() : BuildClock::time_point{};
    DWORD status = 0;
    if (!GetExitCodeProcess(process.get(), &status)) {
      RefuseWindowsBuildProcess("read the build command exit status");
    }
    log.reset();
    std::ifstream stream(output, std::ios::binary);
    if (!stream.seekg(start.QuadPart)) {
      throw std::runtime_error("cannot read the build command log: " + output.string());
    }
    BuildCommandResult answer;
    answer.output.assign(std::istreambuf_iterator<char>(stream), {});
    answer.status = status;
    if (measured) {
      answer.usage.elapsed =
        static_cast<std::uint64_t>(std::chrono::duration_cast<BuildNanoseconds>(after - before).count());
    }
    return answer;
  }
} // namespace benchmark_report
