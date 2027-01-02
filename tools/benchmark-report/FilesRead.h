// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "SheetComparison.h"

#include <filesystem>
#include <functional>

namespace benchmark_report
{

  enum class Bytes : std::uint8_t
  {
    Equal,
    Differ,
    Gone,
    Fresh,
    NotThere
  };

  /// What the file `path` of the baseline is to that of the candidate: `Gone` lies on the baseline alone, `Fresh` on
  /// the candidate alone.
  [[nodiscard]] Bytes
  CompareBytes(const std::string& path, const SideFolders& ofBaseline, const SideFolders& ofCandidate);

  /// `path`, which has `<build>` or `<checkout>` in front or is relative to the build folder, as the disk has it.
  [[nodiscard]] std::filesystem::path WholePath(const std::string& path, const SideFolders& folders);

  /// `path` as a command of the sheet names what it makes: without `<build>/` in front, and `a/./b` is `a/b`.
  [[nodiscard]] std::string OutputName(std::string_view path);

  /// When the file, or a link on the way to it, was changed last, in the units of the system: its bytes, its name or
  /// its rights. Unlike the time of its bytes nobody can set it. 0 when there is none.
  [[nodiscard]] std::int64_t ChangedAt(const std::filesystem::path& file);

  struct NinjaDependencyRecord
  {
    std::string_view output;
    std::vector<std::string_view> inputs;
    bool valid;
  };

  [[nodiscard]] std::expected<std::vector<NinjaDependencyRecord>, std::string>
  ReadNinjaDependencies(std::string_view text);

  /// Calls `each` with every part of `word` that could be a path: the word, and what stands behind a `=`, a `,` or a
  /// `:`. No kind of file is left out by its name: `-fprofile-use=<path>` and `-Wl,-map,<path>` name one as an object
  /// does.
  void ForEachPathIn(std::string_view word, const std::function<void(std::string_view)>& each);

  /// What one side was made of, looked at as soon as it is built: its files are shared with the other side, whose build
  /// comes next, and lie under the same names.
  struct FilesRead
  {
    struct File
    {                   ///< some 5,000 of them
      std::string path; ///< with `<build>` and `<checkout>`, as in the commands
      std::uint64_t size = 0, first = 0xcbf29ce484222325, second = 0; ///< two sums of its bytes
      bool there = true;

      [[nodiscard]] bool SameBytes(
        const File& other
      ) const
      {
        return size == other.size && first == other.first && second == other.second;
      }
    };
    struct Command
    {
      std::string output;
      std::vector<std::uint32_t> files; ///< numbers in `files` of the side, sorted
    };

    std::vector<Command> commands; ///< sorted by `output`, without those that only run beside the program
    std::vector<File> files;
    std::int64_t begun = 0;  ///< when the build of this side began, by ChangedAt
    bool linkerTold = false; ///< the linker has named each file that it opened, also those that a library names in turn
    std::vector<std::pair<std::string, std::string>>
      uses; ///< the output of a command, and one of another command that it has read
    std::vector<std::pair<std::string, std::string>>
      others; ///< the output of a command, and what it made beside it without telling Ninja
  };

  [[nodiscard]] FilesRead::File DigestBuildInput(const std::filesystem::path& file);
  [[nodiscard]] FilesRead::File DigestBuildValue(std::string_view value);

  /// Reads the answer of `ninja -t deps`, which has every object of the build folder, for the commands of `side`, and
  /// looks at each file: those that its compiler named to Ninja, and for all of them each file that their words or
  /// those of their compilers name. `begun` is when the build began, by ChangedAt. A command that compiles and has no
  /// valid answer is a fault, and so is an input that is younger.
  [[nodiscard]] std::expected<FilesRead, std::string>
  LookAtFilesRead(SheetSide side, std::string_view deps, const SideFolders& folders, std::int64_t begun, bool windows);

  [[nodiscard]] std::string WriteFilesReadRecord(const FilesRead& read);
  [[nodiscard]] std::expected<FilesRead, std::string> ReadFilesReadRecord(std::string_view bytes);

  /// Compares what both sides read. Adds what differs to `verdict`, and what stops the start. A file of `src` that the
  /// question names may differ; one that is made in the build folder may not. A file that one side alone reads is
  /// looked at where the other one lies now.
  void CompareFilesRead(
    const FilesRead& baseline,
    const FilesRead& candidate,
    const SideFolders& ofBaseline,
    const SideFolders& ofCandidate,
    const Question& question,
    SheetVerdict& verdict
  );

} // namespace benchmark_report
