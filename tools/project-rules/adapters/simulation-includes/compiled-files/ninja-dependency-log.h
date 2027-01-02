// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the log in which Ninja keeps what the compiler said that it read for each object.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace scfa::simulation_includes
{
  class IncompleteNinjaLog : public std::runtime_error
  {
  public:
    using std::runtime_error::runtime_error;
  };

  struct NinjaNode
  {
    std::string_view path;
    std::uint64_t mtime = 0;
    std::string_view dependencyIds{};
    bool hasDependencies = false;
  };

  inline constexpr std::uint32_t kNinjaDepsVersion = 4;
  inline constexpr std::size_t kNinjaWordSize = 4;

  [[nodiscard]] std::uint32_t ReadNinjaWord(std::string_view bytes, std::size_t offset) noexcept;

  /** @brief Validate a version-4 Ninja dependency snapshot and retain views into its storage. */
  [[nodiscard]] std::vector<NinjaNode> ReadNinjaLog(std::string_view bytes);
} // namespace scfa::simulation_includes
