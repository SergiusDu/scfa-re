// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <expected>
#include <map>
#include <istream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace benchmark_report
{

  /// Every command that makes one program, as Ninja would start it: compiler, assembler, archiver, linker and all
  /// others. A program has some thousand commands and some hundred different lists of words, so a command holds the
  /// number of its list. One pass compares the lists, another one counts the commands; nothing is looked up by its text
  /// after the reading.
  struct ProgramCommands
  {
    struct Command
    {
      std::string output; ///< the file that it makes, below the build folder; no other command makes it
      std::string source; ///< its first input, below the checkout or the build folder
      std::uint32_t list = 0;
      bool beside =
        false; ///< a check of the build, say: it has to end before the program is made, and gives no file to it
      std::vector<std::string> others =
        {}; ///< what it makes beside `output`: debug information, the import library of a DLL
      std::vector<std::string> madeOf =
        {}; ///< the outputs of other commands that Ninja has as its inputs, also one that no word names
      std::string ninjaRule = {};
      bool operator==(const Command&) const = default;
    };

    std::vector<Command> commands; ///< sorted by `output`
    std::string program;           ///< the output that the target stands for: `src/headless_x64.exe` for `headless`
    bool startsInstrumentation = false;
    std::vector<std::vector<std::string>>
      lists; ///< the words in their order, without what only names the command's own files
  };

  /// The folders of a side. Both sides are built in the same two, one after the other: a compiler puts their names into
  /// what it makes, and a linker orders by them. So `build` and `checkout` are what stands in the commands, and
  /// `ownBuild` is where the build folder lies when somebody looks. In the words `<build>` and `<checkout>` take the
  /// place of them.
  struct SideFolders
  {
    std::string build;
    std::string checkout;
    std::string ownBuild = {}; ///< the build folder, moved away for the other side; "" when it lies in `build`

    [[nodiscard]] const std::string& WhereItWasBuilt() const
    {
      return ownBuild.empty() ? build : ownBuild;
    }
  };

  /// Puts `<build>` and `<checkout>` in the place of the two folders, and / in that of \ on Windows.
  void Shorten(std::string& text, const SideFolders& folders, bool windows);

  /// The words of `command`, split as the shell of the system does it. A lone `&&` is a word.
  [[nodiscard]] std::vector<std::string>
  SplitCommand(std::string_view command, bool windows, std::vector<std::size_t>* shellBoundaries = nullptr);

  [[nodiscard]] std::string_view NinjaShellCommand(std::string_view command, bool windows);

  /// CTest, its switch and the build folder when `words` are CMake's own step that starts its record of a build, else none.
  /// CMake writes the shell's `exec` before it, but for Windows, which has no such word.
  [[nodiscard]] std::span<const std::string>
  NinjaInstrumentationStart(std::span<const std::string> words, bool windows);

  /// `word` as the shell of the system hands it on unchanged. In double quotes sh still reads $, ` and \: a checkout
  /// may lie below a folder called $Projects.
  [[nodiscard]] std::string AsShellWord(std::string_view word, bool windows);

  /// Gives one name to each file that a driver makes for a moment, as its real one is new each time. The first word is
  /// the tool that it starts, and that keeps its name wherever it lies: another tool is another build.
  void NameFilesOfAMoment(std::vector<std::string>& startedByADriver);

  /// Notes `others` of each command, by the `build` lines of build.ninja: Ninja's own answers name one output of a step
  /// alone.
  void NoteEveryOutput(
    ProgramCommands& all,
    std::istream& ninja,
    const SideFolders& folders,
    bool windows,
    bool includeInputlessCommands = false
  );

  /// Adds to `madeOf` what the compilers and the linker have read of what other commands make: the output of a command,
  /// and the file. A step that seemed to run only beside the program is a part of it when one of its files was read,
  /// and so is what that step is made of.
  void NoteWhatWasRead(ProgramCommands& all, std::span<const std::pair<std::string, std::string>> uses);

  /// Marks the commands that only run beside the making of `program`, by the answer of `ninja -t graph <program>`:
  /// Ninja waits for them and hands none of their files on. A header that is made is such a file too before the first
  /// build, as no object has said yet that it reads it. So they are told apart and never left out. Returns why it
  /// cannot tell; empty when it could.
  [[nodiscard]] std::string MarkWhatRunsBeside(
    ProgramCommands& all,
    std::string_view graph,
    std::string_view program,
    const SideFolders& folders,
    bool windows,
    bool allBuildSteps = false
  );

  /// Reads the answer of `ninja -t compdb-targets -x <program>`, in which a response file stands with its words.
  [[nodiscard]] std::expected<ProgramCommands, std::string>
  ReadProgramCommands(std::string_view json, const SideFolders& folders, bool windows);

  [[nodiscard]] std::expected<ProgramCommands, std::string> ReadNinjaProductPlan(
    std::string_view compdb,
    std::string_view graph,
    std::string_view target,
    const SideFolders& folders,
    bool windows,
    bool allBuildSteps = false
  );

  /// Puts behind each file of the build folder that a word names, and that no command makes, what it holds: the
  /// configure has written it, so it belongs to the command as its words do. A name that is a digest of the content
  /// goes, as the folder is in that content. Only for the comparison: a driver could not be asked with such words.
  inline constexpr std::string_view Holds = " holds {"; ///< between the path of such a file and its text

  void PutWhatTheConfigureWrote(ProgramCommands& all, const SideFolders& folders, bool windows);

  /// CMake writes a long step into a script and puts a digest of its text behind the name, for Ninja alone.
  [[nodiscard]] bool NamesStepScript(std::string_view script, std::string_view digest);

  /// The name of the written file in `word`, and of its text only what `other`, the same file of the other side, lacks.
  [[nodiscard]] std::string WrittenFileAgainst(std::string_view word, std::string_view other);

} // namespace benchmark_report
