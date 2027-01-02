// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the identity, size and change times of one source file.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>

namespace architecture_check
{
  using SourceState = std::array<std::uint64_t, 8>;

  std::optional<SourceState> StateOfSource(const std::filesystem::path& file);

  struct SourceObservation
  {
    char kind;
    std::optional<SourceState> state;
  };

  SourceObservation ObserveSource(const std::filesystem::path& file, bool contents);

  class SourceObserver
  {
  public:
    explicit SourceObserver(const std::filesystem::path& root);
    SourceObservation Read(std::string_view name, bool contents);

  private:
    std::filesystem::path::string_type path_;
    std::size_t prefix_;
  };
} // namespace architecture_check
