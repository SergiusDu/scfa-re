// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "ProgramCommands.h"

#include <set>

namespace benchmark_report
{

  /// What the question names, and with it all that may differ.
  enum class Mode : std::uint8_t
  {
    Control, ///< the same program on both sides: nothing differs
    Code,    ///< files of `src` differ, and nothing that a command says
    Options, ///< the words of the rows that were asked for, and what the compiler makes of them
  };

  /// A row of cmake/settings that one side has with other words. It is exchanged in a command as a whole or not at all.
  struct Row
  {
    std::string name;
    std::vector<std::string> was, is; ///< its words on the baseline and on the candidate; one of them can be empty
  };

  struct Question
  {
    Mode mode = Mode::Control;
    std::set<std::string> sources; ///< Code: the files that differ between both states, as `<checkout>/src/...`
    std::vector<Row> rows;         ///< Options: those that were asked for
    std::set<std::string> fresh = {},
                          gone = {}; ///< Code: those of `sources` that the candidate or the baseline alone has
    std::set<std::string> leftOut =
      {}; ///< Code: in what both states differ and that is not of the game. Both sides have the file of this checkout
  };

  /// One side as the sheet compares it. `answers` belongs to `commands.lists`, number by number.
  struct SheetSide
  {
    ProgramCommands commands;
    std::vector<std::vector<std::string>> answers;
  };

  /// One difference, told once for all commands that have it.
  struct Difference
  {
    enum class Kind : std::uint8_t
    {
      Command, ///< only one side has this command
      Word,    ///< the build asks for it on one side alone
      Answer,  ///< compiler or linker get it on one side alone
      Order,   ///< the same words in another order
      File,    ///< both builds read it, and its bytes differ
      Reads,   ///< one side alone reads this file, which is the same for both
      Result,  ///< a file that came out of equal commands and inputs with other bytes
    };

    Kind kind = Kind::Word;
    bool candidate = false; ///< which side has it
    std::string text;
    std::uint32_t commands = 0;
    std::string example; ///< the first command that has it
    bool askedFor = false;
    bool beside = false; ///< only in commands that give the program no file: told, and no refusal
  };

  struct SheetVerdict
  {
    std::vector<Difference> differences; ///< those that nobody asked for first, then by the number of their commands
    std::vector<std::string> refusals;   ///< why nothing starts; empty when it may
    std::uint32_t beside = 0;            ///< the commands of both sides that only run beside the program
    std::uint32_t commands = 0;          ///< that both sides have
    struct Files
    {
      std::uint32_t read = 0, equal = 0, changed = 0, gone = 0, fresh = 0;
    } files; ///< after the build: what the program was made of. `gone` lies in the baseline alone, `fresh` in the
             ///< candidate alone
    struct Results
    {
      std::uint32_t made = 0, differ = 0;
    } results; ///< after the build: what both sides made, object by object
    std::set<std::string>
      lists; ///< files that the configure wrote, and that differ in the files alone that one state has
    std::string readByOneAlone;   ///< for the file of the sheet: what a command reads on one side alone
    std::set<std::string> unlike; ///< the outputs of the commands that differ in a word, or in a file that they read
    std::uint32_t equal = 0;      ///< of them, those without any difference
  };

  /// Compares both sides command by command. No word is thought unimportant: whatever differs is either asked for or a
  /// refusal.
  [[nodiscard]] SheetVerdict
  CompareSides(const SheetSide& baseline, const SheetSide& candidate, const Question& question);

  enum class SheetAdmission : int
  {
    Admitted = 0,
    Refused = 1,
    IdenticalProducts = 3
  };
  [[nodiscard]] SheetAdmission JudgeSheetAdmission(const SheetVerdict& verdict, Mode mode, const std::string& finished);

  /// The last lines of the sheet. `finished` is the program as both builds have made it, "" before they are built: two
  /// equal ones are timed for a control alone.
  [[nodiscard]] std::string DescribeSheetAdmission(const SheetVerdict& verdict, SheetAdmission admission);

} // namespace benchmark_report
