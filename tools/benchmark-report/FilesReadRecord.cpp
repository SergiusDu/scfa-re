// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
#include "FilesRead.h"
#include "BuildReadEvidence.h"
#include "BuildStudy.h"
#include "LinkReadInputs.h"
#include "files-read-record_generated.h"

#include <algorithm>
#include <fstream>
#include <set>

namespace benchmark_report
{
  namespace
  {
    constexpr std::uint32_t ReadRecordVersion = 1;
    constexpr std::uint32_t MachineReceiptVersion = 2;
    constexpr char MachineReceiptIdentifier[] = "SBMR";
    constexpr char NativeLinkReceiptIdentifier[] = "SBLR";
    constexpr std::uint32_t NativeLinkReceiptVersion = 1;

    template <typename Table, typename Rows, typename WriteRow>
    auto WriteReadRows(
      flatbuffers::FlatBufferBuilder& buffer,
      const Rows& rows,
      const WriteRow& write
    )
    {
      std::vector<flatbuffers::Offset<Table>> offsets;
      offsets.reserve(rows.size());
      for (const auto& row : rows) {
        offsets.push_back(write(row));
      }
      return buffer.CreateVector(offsets);
    }
  } // namespace

  std::string WriteFilesReadRecord(
    const FilesRead& read
  )
  {
    flatbuffers::FlatBufferBuilder buffer;
    const auto files = WriteReadRows<record::ReadFile>(buffer, read.files, [&](const FilesRead::File& file) {
      const record::ReadFileDigest digest(file.size, file.first, file.second);
      return record::CreateReadFile(buffer, buffer.CreateString(file.path), file.there ? &digest : nullptr);
    });
    const auto commands =
      WriteReadRows<record::ReadingCommand>(buffer, read.commands, [&](const FilesRead::Command& command) {
      const auto output = buffer.CreateString(command.output);
      return record::CreateReadingCommand(buffer, output, buffer.CreateVector(command.files));
    });
    const auto edge = [&](const std::pair<std::string, std::string>& row) {
      const auto output = buffer.CreateString(row.first);
      return record::CreateBuildOutputEdge(buffer, output, buffer.CreateString(row.second));
    };
    const auto uses = WriteReadRows<record::BuildOutputEdge>(buffer, read.uses, edge);
    const auto otherOutputs = WriteReadRows<record::BuildOutputEdge>(buffer, read.others, edge);
    record::FinishSizePrefixedFilesReadRecordBuffer(
      buffer,
      record::CreateFilesReadRecord(
        buffer, ReadRecordVersion, read.begun, read.linkerTold, files, commands, uses, otherOutputs
      )
    );
    return {reinterpret_cast<const char*>(buffer.GetBufferPointer()), buffer.GetSize()};
  }

  void WriteNativeLinkReceipt(
    const std::filesystem::path& output,
    std::span<const NativeLinkInput> inputs
  )
  {
    flatbuffers::FlatBufferBuilder buffer;
    const auto rows = WriteReadRows<record::NativeLinkInput>(buffer, inputs, [&](const auto& input) {
      return record::CreateNativeLinkInput(
        buffer, buffer.CreateString(input.file.generic_string()), buffer.CreateString(input.member)
      );
    });
    buffer.FinishSizePrefixed(
      record::CreateNativeLinkReceipt(
        buffer, NativeLinkReceiptVersion, buffer.CreateString(output.lexically_normal().generic_string()), rows
      ),
      NativeLinkReceiptIdentifier
    );
    auto path = output;
    path += ".scfa-link-inputs.fb";
    auto temporary = path;
    temporary += ".pending";
    std::ofstream stream(temporary, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(buffer.GetBufferPointer()), std::streamsize(buffer.GetSize()));
    stream.close();
    if (!stream) {
      throw std::runtime_error("cannot write the completed linker input record " + path.string());
    }
    std::filesystem::rename(temporary, path);
  }

  std::expected<std::vector<NativeLinkInput>, std::string> ReadNativeLinkReceipt(
    std::string_view bytes,
    const std::filesystem::path& output
  )
  {
    const auto* data = reinterpret_cast<const std::uint8_t*>(bytes.data());
    if (
      bytes.size() < sizeof(flatbuffers::uoffset_t) || bytes.size() >= FLATBUFFERS_MAX_BUFFER_SIZE ||
      flatbuffers::GetPrefixedSize(data) != bytes.size() - sizeof(flatbuffers::uoffset_t)
    ) {
      return std::unexpected("incomplete native linker input record");
    }
    flatbuffers::Verifier verifier(data, bytes.size());
    if (!verifier.VerifySizePrefixedBuffer<record::NativeLinkReceipt>(NativeLinkReceiptIdentifier)) {
      return std::unexpected("invalid native linker input record");
    }
    const auto& record = *flatbuffers::GetSizePrefixedRoot<record::NativeLinkReceipt>(data);
    if (
      record.version() != NativeLinkReceiptVersion ||
      record.output()->string_view() != output.lexically_normal().generic_string() || record.inputs()->size() == 0
    ) {
      return std::unexpected("native linker input record names another output or is incomplete");
    }
    std::vector<NativeLinkInput> inputs;
    inputs.reserve(record.inputs()->size());
    for (const auto* input : *record.inputs()) {
      if (input->file()->size() == 0) {
        return std::unexpected("native linker input has no file name");
      }
      inputs.push_back({std::filesystem::path(input->file()->string_view()), input->archive_member()->str()});
    }
    return inputs;
  }

  std::expected<FilesRead, std::string> ReadFilesReadRecord(
    const std::string_view bytes
  )
  {
    const auto* data = reinterpret_cast<const std::uint8_t*>(bytes.data());
    if (
      bytes.size() < sizeof(flatbuffers::uoffset_t) || bytes.size() >= FLATBUFFERS_MAX_BUFFER_SIZE ||
      flatbuffers::GetPrefixedSize(data) != bytes.size() - sizeof(flatbuffers::uoffset_t)
    ) {
      return std::unexpected("the build read record has an incomplete or invalid size");
    }
    flatbuffers::Verifier verifier(data, bytes.size());
    if (!record::VerifySizePrefixedFilesReadRecordBuffer(verifier)) {
      return std::unexpected("the build read record did not pass FlatBuffers verification");
    }
    const auto& verified = *record::GetSizePrefixedFilesReadRecord(data);
    if (verified.version() != ReadRecordVersion) {
      return std::unexpected("unknown build read record version");
    }

    FilesRead read;
    read.begun = verified.begun();
    read.linkerTold = verified.linker_reported_inputs();
    read.files.reserve(verified.files()->size());
    std::set<std::string_view> fileNames;
    for (const auto* file : *verified.files()) {
      if (file->path()->size() == 0 || !fileNames.insert(file->path()->string_view()).second) {
        return std::unexpected("the build read record has an empty or duplicate file name");
      }
      auto& received = read.files.emplace_back(file->path()->str());
      const auto* digest = file->digest();
      received.there = digest != nullptr;
      if (received.there) {
        received.size = digest->size();
        received.first = digest->first();
        received.second = digest->second();
      }
    }
    read.commands.reserve(verified.commands()->size());
    std::string_view lastOutput;
    for (const auto* command : *verified.commands()) {
      if (command->output()->string_view() <= lastOutput) {
        return std::unexpected("the build read record has an empty, duplicate or unordered command output");
      }
      lastOutput = command->output()->string_view();
      const auto& indices = *command->files();
      auto& received =
        read.commands.emplace_back(command->output()->str(), std::vector(indices.begin(), indices.end()));
      if (
        !received.files.empty() &&
        (received.files.back() >= read.files.size() || !std::ranges::is_sorted(received.files) ||
         std::ranges::adjacent_find(received.files) != received.files.end())
      ) {
        return std::unexpected("the build read record has invalid input indices");
      }
    }
    const auto readEdges = [](const auto& rows, auto& edges) {
      edges.reserve(rows.size());
      for (const auto* edge : rows) {
        edges.emplace_back(edge->output()->str(), edge->input()->str());
      }
    };
    readEdges(*verified.uses(), read.uses);
    readEdges(*verified.other_outputs(), read.others);
    return read;
  }

  void WriteBuildMachineReadReceipt(
    const std::filesystem::path& output,
    const BuildStudyResult& result,
    const BuildReadEvidence& baseline,
    const BuildReadEvidence& candidate,
    const BuildReadEvidence& uncachedBaseline,
    const BuildReadEvidence& uncachedCandidate,
    const BuildDifferenceQuestion& question,
    const std::span<const BuildInputDifference> differences
  )
  {
    flatbuffers::FlatBufferBuilder buffer;
    const auto writeSide = [&](const BuildReadEvidence& side) {
      const auto entries = WriteReadRows<record::MachineReadEntry>(buffer, side.entries, [&](const auto& entry) {
        const record::ReadFileDigest digest(entry.digest.size, entry.digest.first, entry.digest.second);
        return record::CreateMachineReadEntry(
          buffer,
          buffer.CreateString(entry.digest.path),
          &digest,
          buffer.CreateString(BuildDifferenceKindName(entry.kind.value())),
          buffer.CreateString(entry.scope),
          entry.sources
        );
      });
      const auto actions = WriteReadRows<record::ReadingCommand>(buffer, side.actions, [&](const auto& action) {
        std::vector<std::uint32_t> inputs(action.files.begin(), action.files.end());
        const auto archiveMembers =
          WriteReadRows<record::ArchiveMemberRead>(buffer, action.archiveMembers, [&](const auto& member) {
          return record::CreateArchiveMemberRead(
            buffer, static_cast<std::uint32_t>(member.position), buffer.CreateString(member.name)
          );
        });
        return record::CreateReadingCommand(
          buffer, buffer.CreateString(action.output), buffer.CreateVector(inputs), action.ordered, archiveMembers
        );
      });
      return record::CreateMachineBuildReads(buffer, side.filesHashed, side.fileBytes, side.complete, entries, actions);
    };
    const auto left = writeSide(baseline);
    const auto right = writeSide(candidate);
    const auto leftUncached = writeSide(uncachedBaseline);
    const auto rightUncached = writeSide(uncachedCandidate);
    const auto writeLabel = [&](const auto& label) {
      return record::CreateComparisonLabel(
        buffer, static_cast<record::ComparisonKind>(label.kind), buffer.CreateString(label.scope)
      );
    };
    const auto declared = WriteReadRows<record::ComparisonLabel>(buffer, question.selectors, writeLabel);
    const auto changes = WriteReadRows<record::MachineReadDifference>(buffer, differences, [&](const auto& difference) {
      return record::CreateMachineReadDifference(
        buffer,
        buffer.CreateString(difference.subject),
        WriteReadRows<record::ComparisonLabel>(buffer, difference.labels, writeLabel)
      );
    });
    buffer.FinishSizePrefixed(
      record::CreateMachineReadReceipt(
        buffer,
        MachineReceiptVersion,
        left,
        right,
        declared,
        changes,
        leftUncached,
        rightUncached,
        buffer.CreateString(result.experiment),
        buffer.CreateString(result.machine),
        buffer.CreateString(result.form),
        buffer.CreateString(result.revisions[0]),
        buffer.CreateString(result.revisions[1])
      ),
      MachineReceiptIdentifier
    );
    if (!VerifyBuildMachineReadReceipt({reinterpret_cast<const char*>(buffer.GetBufferPointer()), buffer.GetSize()})) {
      throw std::runtime_error("could not verify machine read receipt " + output.string());
    }
    std::ofstream stream(output, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(buffer.GetBufferPointer()), std::streamsize(buffer.GetSize()));
    stream.close();
    if (!stream) {
      throw std::runtime_error("could not write machine read receipt " + output.string());
    }
  }

  static const record::MachineReadReceipt* VerifiedMachineReadReceipt(
    std::string_view bytes
  )
  {
    const auto* data = reinterpret_cast<const std::uint8_t*>(bytes.data());
    if (
      bytes.size() < sizeof(flatbuffers::uoffset_t) || bytes.size() >= FLATBUFFERS_MAX_BUFFER_SIZE ||
      flatbuffers::GetPrefixedSize(data) != bytes.size() - sizeof(flatbuffers::uoffset_t)
    ) {
      return nullptr;
    }
    flatbuffers::Verifier verifier(data, bytes.size());
    if (!verifier.VerifySizePrefixedBuffer<record::MachineReadReceipt>(MachineReceiptIdentifier)) {
      return nullptr;
    }
    const auto* receipt = flatbuffers::GetSizePrefixedRoot<record::MachineReadReceipt>(data);
    if (receipt->version() != MachineReceiptVersion) {
      return nullptr;
    }
    constexpr auto requiredSources = static_cast<std::uint8_t>(BuildReadSource::Configure) |
      static_cast<std::uint8_t>(BuildReadSource::Compile) | static_cast<std::uint8_t>(BuildReadSource::Link) |
      static_cast<std::uint8_t>(BuildReadSource::Program) | static_cast<std::uint8_t>(BuildReadSource::Environment);
    for (const auto* side :
         {receipt->baseline(), receipt->candidate(), receipt->uncached_baseline(), receipt->uncached_candidate()}) {
      if (side->complete_sources() != requiredSources || side->entries()->size() == 0) {
        return nullptr;
      }
      std::string_view previous;
      for (const auto* row : *side->entries()) {
        const auto path = row->path()->string_view();
        if (path <= previous || row->reporting_sources() == 0 || (row->reporting_sources() & ~requiredSources) != 0) {
          return nullptr;
        }
        previous = path;
      }
      previous = {};
      for (const auto* action : *side->actions()) {
        if (action->output()->string_view() <= previous || std::ranges::any_of(*action->files(), [&](auto index) {
          return index >= side->entries()->size();
        })) {
          return nullptr;
        }
        previous = action->output()->string_view();
        if (action->archive_members() && std::ranges::any_of(*action->archive_members(), [&](const auto* member) {
          return member->position() >= action->files()->size() || member->member()->size() == 0;
        })) {
          return nullptr;
        }
      }
    }
    return receipt;
  }

  bool VerifyBuildMachineReadReceipt(
    std::string_view bytes
  )
  {
    return VerifiedMachineReadReceipt(bytes) != nullptr;
  }

  std::expected<BuildDifferenceJudgment, std::string> ReadBuildMachineAdmission(
    std::string_view bytes,
    const BuildStudyResult& result
  )
  {
    const auto* receipt = VerifiedMachineReadReceipt(bytes);
    if (receipt == nullptr) {
      return std::unexpected("missing or invalid machine input record");
    }
    if (
      receipt->experiment()->string_view() != result.experiment ||
      receipt->machine()->string_view() != result.machine || receipt->form()->string_view() != result.form ||
      receipt->baseline_revision()->string_view() != result.revisions[0] ||
      receipt->candidate_revision()->string_view() != result.revisions[1]
    ) {
      return std::unexpected("machine input record belongs to a different build, question or machine");
    }
    const auto readLabels = [](const auto& rows, std::vector<BuildDifferenceLabel>& labels) {
      labels.reserve(rows.size());
      for (const auto* row : rows) {
        if (row->kind() > record::ComparisonKind::MAX) {
          return false;
        }
        labels.push_back({static_cast<BuildDifferenceKind>(row->kind()), row->scope()->str()});
      }
      return true;
    };
    BuildDifferenceQuestion question;
    if (!readLabels(*receipt->declared(), question.selectors)) {
      return std::unexpected("unknown declared comparison kind");
    }
    std::vector<BuildInputDifference> differences;
    differences.reserve(receipt->differences()->size());
    for (const auto* row : *receipt->differences()) {
      auto& difference =
        differences.emplace_back(BuildInputDifference{row->subject()->str(), {}, BuildDifferenceEvidence::Observed});
      if (difference.subject.empty() || !readLabels(*row->labels(), difference.labels)) {
        return std::unexpected("invalid recorded build difference");
      }
    }
    auto judgment = JudgeBuildDifferences(question, differences, true);
    if (!judgment.refusals.empty()) {
      return std::unexpected(judgment.refusals.front());
    }
    return judgment;
  }
} // namespace benchmark_report
