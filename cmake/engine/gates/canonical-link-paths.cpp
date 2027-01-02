// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
// Writes the paths that a linker is given in one spelling, so that a kept link is found again.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

#include "canonical-link-paths.h"

#include <filesystem>
#include <ios>
#include <iostream>
#include <string>

bool scfa::gates::WriteCanonicalLinkPaths()
{
  std::string input;
  while (std::getline(std::cin, input)) {
    const std::u8string bytes(input.begin(), input.end());
    const auto path = std::filesystem::weakly_canonical(std::filesystem::path(bytes)).generic_u8string();
    std::cout.write(reinterpret_cast<const char*>(path.data()), static_cast<std::streamsize>(path.size()));
    std::cout.put('\n');
  }
  return std::cin.eof() && !std::cin.bad() && static_cast<bool>(std::cout);
}
