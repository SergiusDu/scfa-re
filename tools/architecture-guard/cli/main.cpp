// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The program of the rules: see adapters/rules.h. It reads NUL-terminated names from `git ls-files -z`.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
//
//   git ls-files -z --cached --others --exclude-standard | architecture-guard <root of the checkout>
#include "../adapters/compare-exceptions-with-before.h"
#include "../adapters/rules.h"
#include "../adapters/rule-page.h"
#include "../adapters/target-reply.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
  int Usage()
  {
    std::fputs(
      "architecture-guard all|changed <checkout> [--store=PATH] [--target-owners] [--jobs=N], with its file names as "
      "input\n",
      stderr
    );
    std::fputs("architecture-guard --target-reply <build folder>\n", stderr);
    std::fputs(
      "architecture-guard page <checkout> | architecture-guard --compare-page <checkout> (merge-base page on stdin)\n"
      "architecture-guard exceptions <checkout> --change=<file of git diff>, with `git ls-files -z -t` as input\n",
      stderr
    );
    return 2;
  }

  std::string Today()
  {
    const std::chrono::year_month_day day{std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now())};
    char text[32];
    std::snprintf(
      text,
      sizeof text,
      "%04d-%02u-%02u",
      static_cast<int>(day.year()),
      static_cast<unsigned>(day.month()),
      static_cast<unsigned>(day.day())
    );
    return text;
  }

  std::string Inventory()
  {
#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) == -1) {
      throw std::runtime_error("the inventory stream cannot be set to binary mode");
    }
#endif
    std::string paths;
    std::array<char, 32 * 1024> block;
    while (const auto count = std::fread(block.data(), 1, block.size(), stdin)) {
      paths.append(block.data(), count);
    }
    if (std::ferror(stdin)) {
      throw std::runtime_error("the inventory cannot be read");
    }
    return paths;
  }
} // namespace

int main(
  const int count,
  char** const words
)
{
  if (count == 3 && std::string_view(words[1]) == "--target-reply") {
    return architecture_check::CheckTargetReply(words[2], std::cout);
  }
  if (count < 3) {
    return Usage();
  }
  const std::string_view mode = words[1];
  if (mode == "exceptions" && count == 4 && std::string_view(words[3]).starts_with("--change=")) {
    try {
      std::ifstream change(words[3] + std::string_view("--change=").size(), std::ios::binary);
      if (!change) {
        throw std::runtime_error("the change cannot be read");
      }
      const std::string diff(std::istreambuf_iterator<char>(change), {});
      return architecture_check::RefuseExceptionsForNewCode(words[2], Inventory(), diff, Today(), std::cout);
    } catch (const std::exception& fault) {
      std::fprintf(stderr, "the exceptions were not compared: %s\n", fault.what());
      return 2;
    }
  }
  if (mode != "all" && mode != "changed" && mode != "page" && mode != "--compare-page") {
    return Usage();
  }
  const std::filesystem::path root = words[2];
  architecture_check::CheckOptions options;
  options.jobs = std::max(1U, std::thread::hardware_concurrency());
  options.program = words[0];
  options.showPage = mode == "page";
  bool givenJobs = false;
  for (int at = 3; at < count; ++at) {
    const std::string_view option = words[at];
    if (option == "--target-owners" && !options.targetOwners) {
      options.targetOwners = true;
    } else if (mode == "changed" && option.starts_with("--store=") && option.size() > 8 && options.store.empty()) {
      options.store = option.substr(8);
    } else if (
      (mode == "all" || mode == "changed") && option.starts_with("--verify-page=") && option.size() > 14 &&
      options.verifyPage.empty()
    ) {
      options.verifyPage = option.substr(14);
    } else if (option.starts_with("--jobs=") && !givenJobs) {
      const auto number = option.substr(7);
      const auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), options.jobs);
      if (error != std::errc{} || end != number.data() + number.size() || options.jobs == 0) {
        return Usage();
      }
      givenJobs = true;
    } else {
      return Usage();
    }
  }
  if (mode == "changed" && options.store.empty()) {
    options.store = root / "build/architecture-guard/facts";
  }
  try {
    if (mode == "--compare-page") {
      return count == 3 ? architecture_check::CompareRulePages(root, std::cin, std::cout) : Usage();
    }
    return architecture_check::RunChecks(root, Inventory(), std::cout, Today(), options);
  } catch (const std::exception& fault) {
    std::fprintf(stderr, "the rules of the build were not asked: %s\n", fault.what());
    return 2;
  }
}
