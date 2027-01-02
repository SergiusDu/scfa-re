// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#machine-read-evidence
#pragma once

#include "DeclaredKinds.h"
#include "FilesRead.h"

#include <optional>

namespace benchmark_report
{
  struct BuildStudyResult;
  enum class BuildReadSource : std::uint8_t
  {
    Configure = 1,
    Compile = 2,
    Link = 4,
    Program = 8,
    Environment = 16
  };

  struct BuildReadEntry
  {
    FilesRead::File digest;
    std::optional<BuildDifferenceKind> kind;
    std::string scope;
    std::uint8_t sources = 0;
  };

  struct BuildActionReads
  {
    struct ArchiveMember
    {
      std::size_t position;
      std::string name;
      bool operator==(const ArchiveMember&) const = default;
    };

    std::string output;
    std::vector<std::size_t> files;
    bool ordered = false;
    std::vector<ArchiveMember> archiveMembers{};
  };

  struct BuildReadEvidence
  {
    std::vector<BuildReadEntry> entries;
    std::uint64_t fileBytes = 0;
    std::size_t filesHashed = 0;
    std::uint8_t complete = 0;
    std::vector<BuildActionReads> actions{};
  };

  /// The name of a file that a tool read. Windows takes any letter case and Microsoft's linker tells small letters, so there
  /// the spelling on the disk counts. A name that leads through a link stays as it was told.
  std::string NameOfReadFile(const std::filesystem::path& told, const std::filesystem::path& onDisk, bool windows);
  /// Which part of a build a file that it read belongs to; <path> has its folders shortened. Stops at a place that nobody knows.
  BuildDifferenceLabel FileReadKind(std::string_view path, BuildReadSource source);
  void AppendBuildEnvironmentReads(BuildReadEvidence& reads, std::span<const std::string> environment);
  void SortBuildReadEntries(BuildReadEvidence& reads);
  std::vector<BuildInputDifference>
  CompareBuildReads(const BuildReadEvidence& baseline, const BuildReadEvidence& candidate);
  void VerifyBuildProgramDigests(const BuildReadEvidence& reads, const SideFolders& folders);
  void WriteBuildMachineReadReceipt(
    const std::filesystem::path& output,
    const BuildStudyResult& result,
    const BuildReadEvidence& baseline,
    const BuildReadEvidence& candidate,
    const BuildReadEvidence& uncachedBaseline,
    const BuildReadEvidence& uncachedCandidate,
    const BuildDifferenceQuestion& question,
    std::span<const BuildInputDifference> differences
  );
  bool VerifyBuildMachineReadReceipt(std::string_view bytes);
  std::expected<BuildDifferenceJudgment, std::string>
  ReadBuildMachineAdmission(std::string_view bytes, const BuildStudyResult& result);
} // namespace benchmark_report
