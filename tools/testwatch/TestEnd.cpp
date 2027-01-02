// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * Runs a GoogleTest program and fails when it ends before its last test, or skips one that it may not skip.
 *
 *     scfa_test_end <program> [<argument>...]
 *
 * ctest judges a program by its exit status alone. One that quits in the middle with 0 passed, and the tests behind
 * that point never ran. GoogleTest deletes the file that TEST_PREMATURE_EXIT_FILE names at its regular end, so this
 * program makes one, and a file that is still there afterwards says that the end was not reached.
 *
 * ctest also counts a program as passed whose tests were skipped. So this one has GoogleTest write down what each test
 * did, and looks up each skip in tests/may-skip.tsv (Skips.h). SCFA_MAY_SKIP names another list.
 *
 * ctest starts each GoogleTest program through it (cmake/programs/test-programs.cmake). A status that is not 0 stays as it is, and a
 * program that crashed ends this one in the same way, so that ctest names the reason as before.
 */

#include "Skips.h"
#include "platform/PlatformDefines.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#if SCFA_PLATFORM_WINDOWS
#include "StartRest.h"
#else
#include <csignal>

#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace
{
  constexpr const char* kVariable = "TEST_PREMATURE_EXIT_FILE";
  constexpr const char* kResults = "GTEST_OUTPUT";

#if SCFA_PLATFORM_WINDOWS
  std::string OwnNumber()
  {
    return std::to_string(GetCurrentProcessId());
  }

  /**
   * GoogleTest reads the path as bytes and can lose other letters, so a folder that has some goes by its short name.
   */
  std::filesystem::path Plain(
    const std::filesystem::path& folder
  )
  {
    wchar_t text[MAX_PATH] = {};
    const DWORD length = GetShortPathNameW(folder.c_str(), text, MAX_PATH);
    return length == 0 || length >= MAX_PATH ? folder : std::filesystem::path(text);
  }

  bool Tell(
    const char* const variable,
    const std::string& before,
    const std::filesystem::path& file
  )
  {
    for (const wchar_t letter : file.native()) {
      if (letter > 126) {
        return false;
      }
    }
    return SetEnvironmentVariableA(variable, (before + file.string()).c_str()) != 0;
  }

  int Run(
    char** /*command*/
  )
  {
    PROCESS_INFORMATION child{};
    if (!scfa::testwatch::StartRest(1, "scfa_test_end", child)) {
      return 127;
    }
    WaitForSingleObject(child.hProcess, INFINITE);
    DWORD status = 1;
    (void)GetExitCodeProcess(child.hProcess, &status);
    CloseHandle(child.hProcess);
    return static_cast<int>(status);
  }
#else
  std::string OwnNumber()
  {
    return std::to_string(getpid());
  }

  std::filesystem::path Plain(
    const std::filesystem::path& folder
  )
  {
    return folder;
  }

  bool Tell(
    const char* const variable,
    const std::string& before,
    const std::filesystem::path& file
  )
  {
    return setenv(variable, (before + file.string()).c_str(), 1) == 0;
  }

  int gSignal = 0; ///< what ended the program

  int Run(
    char** const command
  )
  {
    const pid_t child = fork(); // Android has no posix_spawn before its level 28
    if (child == 0) {
      (void)execvp(command[0], command);
    }
    if (child <= 0) {
      std::fprintf(stderr, "scfa_test_end: %s does not start: %s\n", command[0], std::strerror(errno));
      if (child == 0) {
        _exit(127);
      }
      return 127;
    }
    (void)std::signal(SIGINT, SIG_IGN); // Ctrl+C is for ctest, which ends its tests
    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
    if (WIFSIGNALED(status)) {
      gSignal = WTERMSIG(status);
      return 128 + gSignal;
    }
    return WEXITSTATUS(status);
  }

  /**
   * Ends as the program did, without a second core file.
   */
  void EndBySignal()
  {
    const rlimit none{};
    (void)setrlimit(RLIMIT_CORE, &none);
    (void)std::signal(gSignal, SIG_DFL);
    (void)kill(getpid(), gSignal);
  }
#endif

  /**
   * The words by which a row of tests/may-skip.tsv names this build, the plain name of the system last.
   */
  scfa::testwatch::SkipPlace Here()
  {
#if SCFA_PLATFORM_WINDOWS
    const std::string system = "windows";
#elif SCFA_PLATFORM_ANDROID // a phone lacks what a computer with Linux has
    const std::string system = "android";
#elif SCFA_PLATFORM_LINUX   // tests/may-skip.tsv names each system by itself
    const std::string system = "linux";
#elif SCFA_PLATFORM_MACOS   // the same
    const std::string system = "macos";
#endif
#if SCFA_ARCH_ARM64
    const std::string processor = "-arm64";
#elif SCFA_ARCH_64BIT
    const std::string processor = "-x64";
#else
    const std::string processor = "-x86";
#endif
    scfa::testwatch::SkipPlace place;
    place.systems = {"all", system + processor};
#if __has_feature(address_sanitizer)
    place.systems.emplace_back("memory");
#elif __has_feature(thread_sanitizer)
    place.systems.emplace_back("races");
#endif
    place.systems.push_back(system);
    place.github = std::getenv("GITHUB_ACTIONS") != nullptr;
    return place;
  }

  std::string ReadWhole(
    const std::filesystem::path& file
  )
  {
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
  }

  /**
   * What is wrong with the tests that the program skipped, by the results in `file`.
   */
  std::string WrongSkips(
    const std::filesystem::path& file
  )
  {
    const auto cases = scfa::testwatch::ReadTestCases(ReadWhole(file));
    if (!cases) {
      return "GoogleTest's results are missing or cut off, so nobody would see what was skipped\n";
    }
    const char* const other = std::getenv("SCFA_MAY_SKIP");
    const std::filesystem::path list = other != nullptr ? other : SCFA_MAY_SKIP_FILE;
    const std::string text = ReadWhole(list);
    if (text.empty()) {
      return "the list of tests that may be skipped is missing: " + list.string() + '\n';
    }
    std::string wrong;
    const auto rows = scfa::testwatch::ReadSkipRows(text, wrong);
    wrong += scfa::testwatch::JudgeSkips(*cases, rows, Here());
    if (wrong.empty() && !cases->empty() && std::ranges::all_of(*cases, &scfa::testwatch::TestCase::skipped)) {
      std::fflush(stdout);
      std::fprintf(stderr, "%s\n", SCFA_ALL_SKIPPED); // ctest still says "Passed"
    }
    return wrong;
  }
} // namespace

int main(
  const int count,
  char** const arguments
)
{
  if (count < 2) {
    std::fprintf(stderr, "scfa_test_end <program> [<argument>...]\n");
    return 2;
  }
  std::error_code error;
  const std::filesystem::path file =
    Plain(std::filesystem::temp_directory_path(error)) / ("scfa-test-end-" + OwnNumber());
  const std::filesystem::path results = file.string() + ".xml";
  if (
    error || !(std::ofstream(file) << "0").flush() || !Tell(kVariable, "", file) || !Tell(kResults, "xml:", results)
  ) {
    std::fprintf(
      stderr,
      "scfa_test_end: no file can be written to the folder for temporary files, so nobody would see "
      "whether the tests reach their end\n"
    );
    std::filesystem::remove(file, error);
    return 1;
  }
  int status = Run(arguments + 1);
  const bool early = std::filesystem::remove(file, error) || error;
  if (status == 0 && early) {
    std::fflush(stdout);
    std::fprintf(
      stderr,
      "scfa_test_end: %s ended with 0 before its last test, so the tests behind that point did not run\n",
      arguments[1]
    );
    status = 1;
  } else if (status == 0) {
    if (const std::string wrong = WrongSkips(results); !wrong.empty()) {
      std::fflush(stdout);
      std::fprintf(stderr, "scfa_test_end: %s", wrong.c_str());
      status = 1;
    }
  }
  std::filesystem::remove(results, error);
#if !SCFA_PLATFORM_WINDOWS
  if (gSignal != 0) {
    EndBySignal();
  }
#endif
  return status;
}
