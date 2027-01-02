// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#machine-read-evidence
#pragma once

#include <filesystem>
#include <expected>
#include <span>
#include <string_view>
#include <vector>

namespace benchmark_report
{
  struct NativeLinkInput
  {
    std::filesystem::path file;
    std::string member;
  };

  std::vector<NativeLinkInput> ReadLinkInputList(
    const std::filesystem::path& output,
    const std::filesystem::path& workingDirectory,
    std::span<const std::string_view> nativeDependencies
  );
  void WriteNativeLinkReceipt(const std::filesystem::path& output, std::span<const NativeLinkInput> inputs);
  std::expected<std::vector<NativeLinkInput>, std::string>
  ReadNativeLinkReceipt(std::string_view bytes, const std::filesystem::path& output);
  int SealNativeLinkInputs(std::span<const std::string_view> arguments);
} // namespace benchmark_report
