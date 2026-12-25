// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The program of the rules: see rules.h beside it. It reads the names of the files from its input, one in a line, as
// `git ls-files` prints them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
//
//   git ls-files --cached --others --exclude-standard | rules <root of the checkout>
#include "rules.h"

#include <chrono>
#include <cstdio>
#include <exception>
#include <iostream>
#include <string>

namespace
{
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
} // namespace

int main(
  const int count,
  char** const words
)
{
  if (count != 2) {
    std::fputs("rules <root of the checkout>, with the names of its files as input\n", stderr);
    return 2;
  }
  try {
    const rules::Tree tree = rules::ReadTree(words[1], std::cin);
    const rules::Verdict verdict = rules::Judge(tree, Today());
    std::fputs(rules::Tell(verdict, tree.texts).c_str(), stdout);
    return verdict.faults.empty() ? 0 : 1;
  } catch (const std::exception& fault) {
    std::fprintf(stderr, "the rules of the build were not asked: %s\n", fault.what());
    return 2;
  }
}
