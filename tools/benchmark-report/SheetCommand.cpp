// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "SheetCommand.h"
#include "ToolTextLine.h"

#include "BuiltProgram.h"
#include "DriverAnswers.h"
#include "FilesRead.h"
#include "MachineCode.h"
#include "ResultClosure.h"
#include "SheetComparison.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <print>
#include <ranges>

namespace benchmark_report
{
  namespace
  {

#if defined(_WIN32)
    constexpr bool OnWindows = true;
#else
    constexpr bool OnWindows = false;
#endif

    struct Asked
    {
      Question question;
      std::string mode, target, product, ninja, objdump, work, sheet;
      std::array<std::string, 2>
        read; ///< what `read` has written for each side when it was built; empty before the build
      SideFolders baseline, candidate;
    };

    std::expected<Asked, std::string> ReadWords(
      const std::span<const std::string_view> words
    )
    {
      Asked asked;
      if (words.empty()) {
        return std::unexpected("no mode: control, code or options");
      }
      asked.mode = words[0];
      if (asked.mode == "control") {
        asked.question.mode = Mode::Control;
      } else if (asked.mode == "code") {
        asked.question.mode = Mode::Code;
      } else if (asked.mode == "options") {
        asked.question.mode = Mode::Options;
      } else {
        return std::unexpected("no such mode: " + asked.mode);
      }
      for (std::size_t at = 1; at < words.size();) {
        const auto name = words[at++];
        const auto take = [&](std::string& into) {
          if (at < words.size()) {
            into = words[at++];
          }
        };
        std::string value;
        if (name == "--target") {
          take(asked.target);
        } else if (name == "--product") {
          take(asked.product);
        } else if (name == "--ninja") {
          take(asked.ninja);
        } else if (name == "--objdump") {
          take(asked.objdump);
        } else if (name == "--work") {
          take(asked.work);
        } else if (name == "--sheet") {
          take(asked.sheet);
        } else if (name == "--baseline" || name == "--candidate") {
          auto& side = name == "--baseline" ? asked.baseline : asked.candidate;
          take(side.build);
          take(side.ownBuild);
          take(side.checkout);
          if (side.ownBuild == side.build) {
            side.ownBuild.clear();
          }
        } else if (name == "--read") {
          take(asked.read[0]);
          take(asked.read[1]);
        } else if (name == "--question") {
          take(value);
          std::ifstream lines(value, std::ios::binary);
          if (!lines) {
            return std::unexpected("the question cannot be read: " + value);
          }
          for (std::string line; ReadToolTextLine(lines, line);) {
            if (line.empty()) { // the control asks for nothing
              continue;
            }
            const auto bar = line.find('|');
            const auto what = line.substr(0, bar);
            const auto rest = bar == std::string::npos ? "" : line.substr(bar + 1);
            if (rest.empty()) {
              return std::unexpected("the question has a line without a value: " + line);
            }
            if (what == "source" || what == "new" || what == "gone") {
              asked.question.sources.insert("<checkout>/" + rest);
              if (what != "source") {
                (what == "new" ? asked.question.fresh : asked.question.gone).insert("<checkout>/" + rest);
              }
            } else if (what == "left") {
              asked.question.leftOut.insert(rest);
            } else if (what == "row") { // the words of it follow
              asked.question.rows.push_back({rest, {}, {}});
            } else if ((what == "was" || what == "is") && !asked.question.rows.empty()) {
              auto& row = asked.question.rows.back();
              (what == "was" ? row.was : row.is).push_back(rest);
            } else {
              return std::unexpected("the question has a line that this does not know: " + line);
            }
          }
        } else {
          return std::unexpected(std::format("no such word: {}", name));
        }
      }
      for (const auto* const one :
           {&asked.target,
            &asked.product,
            &asked.ninja,
            &asked.objdump,
            &asked.work,
            &asked.sheet,
            &asked.baseline.build,
            &asked.baseline.checkout,
            &asked.candidate.build,
            &asked.candidate.checkout}) {
        if (one->empty()) {
          return std::unexpected(
            "--target, --product, --ninja, --objdump, --work, --sheet, --baseline and --candidate are all needed"
          );
        }
      }
      if (
        asked.question.mode == Mode::Options &&
        (asked.question.rows.empty() || std::ranges::any_of(asked.question.rows, [](const Row& row) {
        return row.was.empty() && row.is.empty();
      }))
      ) {
        return std::unexpected("a question about options names no row, or one without a word");
      }
      return asked;
    }

    std::expected<SheetSide, std::string> ReadSide(
      const Asked& asked,
      const SideFolders& folders,
      const std::string& name
    )
    {
      const std::string file = asked.work + "/" + name + ".json";
      const std::string line = std::format(
        "{} -C {} -t compdb-targets -x {} > {}",
        AsShellWord(asked.ninja, OnWindows),
        AsShellWord(folders.WhereItWasBuilt(), OnWindows),
        asked.target,
        AsShellWord(file, OnWindows)
      );
      if (std::system((OnWindows ? "\"" + line + "\"" : line).c_str()) != 0) {
        return std::unexpected(std::format("Ninja does not say how {} is made in {}", asked.target, folders.build));
      }
      const std::string graph = asked.work + "/" + name + ".dot";
      const std::string draw = std::format(
        "{} -C {} -t graph {} > {}",
        AsShellWord(asked.ninja, OnWindows),
        AsShellWord(folders.WhereItWasBuilt(), OnWindows),
        asked.target,
        AsShellWord(graph, OnWindows)
      );
      if (std::system((OnWindows ? "\"" + draw + "\"" : draw).c_str()) != 0) {
        return std::unexpected("Ninja does not say what " + asked.target + " is made of in " + folders.build);
      }
      std::ifstream stream(file, std::ios::binary);
      std::ifstream drawn(graph, std::ios::binary);
      auto commands = ReadNinjaProductPlan(
        std::string(std::istreambuf_iterator<char>(stream), {}),
        std::string(std::istreambuf_iterator<char>(drawn), {}),
        asked.target,
        folders,
        OnWindows
      );
      if (!commands) {
        return std::unexpected(folders.build + ": " + commands.error());
      }
      const std::string work = asked.work + "/" + name;
      std::error_code error;
      std::filesystem::create_directory(work, error);
      auto answers = AskTheDrivers(*commands, folders, work, OnWindows);
      if (!answers) {
        return std::unexpected(answers.error());
      }
      PutWhatTheConfigureWrote(*commands, folders, OnWindows);
      return SheetSide{std::move(*commands), std::move(*answers)};
    }

    /// What llvm-objdump says that the finished program of `side` holds.
    struct FinishedProgram
    {
      BuiltProgram result;
      MachineCode code;
    };

    std::expected<FinishedProgram, std::string> LookAtProgram(
      const Asked& asked,
      const SheetSide& side,
      const SideFolders& folders
    )
    {
      const std::string program = folders.WhereItWasBuilt() + "/" + side.commands.program;
      std::error_code error;
      const auto bytes = std::filesystem::file_size(program, error);
      if (error) {
        return std::unexpected("no finished program at " + program);
      }
      const auto ask = [&](const std::string_view words) -> std::expected<std::string, std::string> {
        const std::string file = asked.work + "/objdump.txt";
        const std::string line = std::format(
          "{} {} {} > {}",
          AsShellWord(asked.objdump, OnWindows),
          words,
          AsShellWord(program, OnWindows),
          AsShellWord(file, OnWindows)
        );
        if (std::system((OnWindows ? "\"" + line + "\"" : line).c_str()) != 0) {
          return std::unexpected(std::format("{} {} does not read {}", asked.objdump, words, program));
        }
        std::ifstream stream(file, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream), {});
      };
      const auto sections = ask("-h");
      if (!sections) {
        return std::unexpected(sections.error());
      }
      const bool windowsProgram = sections->contains("\tfile format coff-");
      std::string mapPath;
      std::ifstream map;
      if (windowsProgram) {
        mapPath = folders.WhereItWasBuilt() + "/start-order/" + asked.target + ".map";
        map.open(mapPath, std::ios::binary);
        if (!map) {
          return std::unexpected("cannot open Windows release link map " + mapPath + " for " + program);
        }
      }
      const auto libraries = ask(sections->contains("file format mach-o") ? "--macho --dylibs-used" : "-p");
      if (!libraries) {
        return std::unexpected(libraries.error());
      }
      FinishedProgram finished{ReadBuiltProgram(*sections, *libraries, bytes), {}};
      if (windowsProgram) {
        if (auto named = finished.code.UseWindowsLinkMap(map, finished.result.executableSections); !named) {
          return std::unexpected(mapPath + ": " + named.error());
        }
      }
      // The text of all machine code has gigabytes: it goes from one program into the other and never to the disk.
      const std::string line = std::format(
        "{} --disassemble --no-show-raw-insn {} {}",
        AsShellWord(asked.objdump, OnWindows),
        windowsProgram ? "--disassemble-zeroes" : "--no-leading-addr",
        AsShellWord(program, OnWindows)
      );
#if defined(_WIN32)
      std::FILE* const pipe = _popen(("\"" + line + "\"").c_str(), "rb");
#else
      std::FILE* const pipe = popen(line.c_str(), "r");
#endif
      std::vector<char> part(1 << 20);
      for (std::size_t got = 0; pipe != nullptr && (got = std::fread(part.data(), 1, part.size(), pipe)) != 0;) {
        finished.code.Read({part.data(), got});
      }
#if defined(_WIN32)
      const int status = pipe == nullptr ? -1 : _pclose(pipe);
#else
      const int status = pipe == nullptr ? -1 : pclose(pipe);
#endif
      if (status != 0) {
        return std::unexpected(std::format("{} does not read the machine code of {}", asked.objdump, program));
      }
      if (auto ended = finished.code.End(); !ended) {
        return std::unexpected(program + " with " + mapPath + ": " + ended.error());
      }
      return finished;
    }

    constexpr std::size_t Shown = 40; ///< so many lines of a kind are printed; the file of the sheet has all

    std::string_view Name(
      const Difference::Kind kind
    )
    {
      switch (kind) {
      case Difference::Kind::Command:
        return "file or command";
      case Difference::Kind::Word:
        return "the build asks";
      case Difference::Kind::Answer:
        return "the compiler gets";
      case Difference::Kind::Order:
        return "order";
      case Difference::Kind::File:
        return "bytes of a file";
      case Difference::Kind::Reads:
        return "reads a file";
      case Difference::Kind::Result:
        return "result";
      }
      return "";
    }

    /// The words that the compiler gets for most objects of a side: with what the program is made, at one look.
    std::string UsualWords(
      const SheetSide& side
    )
    {
      std::vector<std::uint32_t> uses(side.answers.size());
      for (const auto& command : side.commands.commands) {
        ++uses[command.list];
      }
      std::size_t most = side.answers.size();
      for (std::size_t at = 0; at < uses.size(); ++at) {
        if (!side.answers[at].empty() && (most == side.answers.size() || uses[at] > uses[most])) {
          most = at;
        }
      }
      std::string text;
      if (most == side.answers.size()) {
        return "no compiler";
      }
      for (const auto& word : side.answers[most]) {
        const bool telling = word.starts_with("-O") || word.starts_with("-flto") || word.starts_with("-ffp") ||
          word.starts_with("-fmath") || word.starts_with("-fno-math") || word.starts_with("-fprofile") ||
          word == "-fwrapv" || word == "-relaxed-aliasing" || word == "-ffunction-sections";
        if (
          text.empty() || telling || word.starts_with("-triple ") || word.starts_with("-target-cpu ") ||
          word.starts_with("-stack-protector ")
        ) {
          text += (text.empty() ? "" : " ") + word;
        }
      }
      return text;
    }

  } // namespace

  int WriteSheet(
    const std::span<const std::string_view> words
  )
  {
    auto asked = ReadWords(words);
    if (!asked) {
      std::println(stderr, "benchmark_report sheet: {}", asked.error());
      return 2;
    }
    for (auto& row : asked->question.rows) { // the candidate's configure wrote both, with the names of its own folders
      for (auto* const side : {&row.was, &row.is}) {
        for (auto& word : *side) {
          Shorten(word, asked->candidate, OnWindows);
        }
      }
    }
    auto baseline = ReadSide(*asked, asked->baseline, "baseline");
    auto candidate = baseline ? ReadSide(*asked, asked->candidate, "candidate") : baseline;
    if (!candidate) {
      std::println(stderr, "benchmark_report sheet: {}", candidate.error());
      return 2;
    }
    for (const auto* side : {&*baseline, &*candidate}) {
      if (side->commands.program != asked->product) {
        std::println(
          stderr,
          "benchmark_report sheet: Ninja names {} but CMake configured {}",
          side->commands.program,
          asked->product
        );
        return 2;
      }
    }
    std::string result;
    std::string functions; // each one that differs, for the file of the sheet
    const bool built = !asked->read[0].empty();
    std::array<std::expected<FilesRead, std::string>, 2> read;
    if (built) { // what was read says which steps are a part of the program, so it comes before the commands are judged
      for (const bool isCandidate : {false, true}) {
        std::ifstream stream(asked->read[isCandidate], std::ios::binary);
        read[isCandidate] = ReadFilesReadRecord(std::string(std::istreambuf_iterator<char>(stream), {}));
        if (!read[isCandidate]) {
          std::println(stderr, "benchmark_report sheet: {}: {}", asked->read[isCandidate], read[isCandidate].error());
          return 2;
        }
        NoteWhatWasRead((isCandidate ? candidate : baseline)->commands, read[isCandidate]->uses);
      }
    }
    auto verdict = CompareSides(*baseline, *candidate, asked->question);
    std::string aboutStates; // in what both states differ, known before anything is built
    const auto list =
      [&](const std::string_view word, const std::set<std::string>& files, const std::string_view about) {
      if (files.empty()) {
        return;
      }
      aboutStates += std::format("{:<10} {} files {}\n", word, files.size(), about);
      for (const auto& file : files | std::views::take(Shown)) {
        aboutStates += "  " + file + "\n";
      }
      if (files.size() > Shown) {
        aboutStates += std::format("  and {} more in {}\n", files.size() - Shown, asked->sheet);
        for (const auto& file : files | std::views::drop(Shown)) {
          functions += "both states differ in " + file + "\n";
        }
      }
    };
    list("CHANGED", asked->question.sources, "of the game, which is the question");
    list(
      "LEFT OUT",
      asked->question.leftOut,
      "in which the two states differ, and that no side is built with: both sides are built with those of this checkout"
    );
    const bool byProfile = std::ranges::any_of(candidate->commands.lists, [](const auto& words) {
      return std::ranges::any_of(words, [](const std::string& word) {
        return word.starts_with("-fprofile-use");
      });
    });
    if (asked->question.mode == Mode::Code && byProfile) {
      aboutStates +=
        "NOT SEEN   what a changed function loses: both sides are optimized by one profile, and a function whose "
        "code has changed since it was recorded may have no counts in it\n";
    }
    if (built) {
      result +=
        "LEFT OUT   the commit and the mark of local edits, which each program names otherwise: here both have none\n";
      if (!read[0]->linkerTold || !read[1]->linkerTold) {
        for (std::size_t side = 0; side < read.size(); ++side) {
          if (!read[side]->linkerTold) {
            verdict.refusals.emplace_back(
              side == 0 ? "baseline linker read inventory is missing" : "candidate linker read inventory is missing"
            );
          }
        }
      }
      result += "NOT SEEN   the libraries that compiler, linker and other tools of the build load themselves: only the "
                "tools are compared\n";
      CompareFilesRead(*read[0], *read[1], asked->baseline, asked->candidate, asked->question, verdict);
      for (const bool isCandidate : {false, true}) {
        auto& commands = (isCandidate ? candidate : baseline)->commands.commands;
        const auto find = [&](const std::string& output) -> ProgramCommands::Command* {
          const auto made = std::ranges::lower_bound(commands, output, {}, &ProgramCommands::Command::output);
          return made != commands.end() && made->output == output ? &*made : nullptr;
        };
        for (auto& [output, other] : read[isCandidate]->others) {
          if (
            auto* const command = find(output); command != nullptr && !std::ranges::contains(command->others, other)
          ) {
            command->others.push_back(std::move(other));
          }
        }
      }
      CompareResults(baseline->commands, candidate->commands, asked->baseline, asked->candidate, verdict);
      std::array<FinishedProgram, 2> programs;
      for (const bool isCandidate : {false, true}) {
        auto program =
          LookAtProgram(*asked, isCandidate ? *candidate : *baseline, isCandidate ? asked->candidate : asked->baseline);
        if (!program) {
          std::println(stderr, "benchmark_report sheet: {}", program.error());
          return 2;
        }
        programs[isCandidate] = std::move(*program);
      }
      result += CompareBuiltPrograms(programs[0].result, programs[1].result);
      result += MachineCode::Compare(programs[0].code, programs[1].code, Shown, functions);
    }

    std::string text = std::format("MODE       {}\nPROGRAM    {}\n", asked->mode, baseline->commands.program);
    text += std::format(
      "BASELINE   {}, {} commands\n           {}\n",
      asked->baseline.checkout,
      baseline->commands.commands.size(),
      UsualWords(*baseline)
    );
    text += std::format(
      "CANDIDATE  {}, {} commands\n           {}\n",
      asked->candidate.checkout,
      candidate->commands.commands.size(),
      UsualWords(*candidate)
    );
    text += std::format(
      "EQUAL      {} of {} commands that both have, word by word; {} only run beside the program\n",
      verdict.equal,
      verdict.commands,
      verdict.beside
    );
    text += aboutStates;
    if (built) {
      const auto& files = verdict.files;
      text += std::format(
        "FILES      {} read for the program: {} the same byte by byte, {} changed, {} new, {} gone\n",
        files.read,
        files.equal,
        files.changed,
        files.fresh,
        files.gone
      );
      text += std::format(
        "MADE       {} objects, archives and programs by both sides: {} the same byte by byte, {} not\n",
        verdict.results.made,
        verdict.results.made - verdict.results.differ,
        verdict.results.differ
      );
      text += result;
    }
    const auto line = [](const Difference& one) {
      return std::format(
        "  {:7} {:9} {:17} {:>5}x  {}   ({})\n",
        one.askedFor   ? "asked"
          : one.beside ? "beside"
                       : "REFUSED",
        one.candidate ? "candidate" : "baseline",
        Name(one.kind),
        one.commands,
        one.text,
        one.example
      );
    };
    std::string rows;
    for (const auto& one : verdict.differences) {
      rows += line(one);
    }
    std::string shown = text + std::format("DIFFERENT  {}\n", verdict.differences.size());
    std::size_t told = 0;
    for (const auto& one : verdict.differences) {
      // Files are always told, each of them: which one is new or gone is the first thing that somebody asks.
      const bool file = one.kind == Difference::Kind::File || one.kind == Difference::Kind::Command ||
        (one.kind == Difference::Kind::Result && !one.askedFor);
      const bool counted =
        one.kind == Difference::Kind::Result && one.askedFor; // MADE has their number, the file each of them
      if (!counted && (file || told < Shown) && (!one.beside || one.kind == Difference::Kind::Result)) {
        shown += line(one);
        ++told;
      }
    }
    if (const auto rest = verdict.differences.size() - told; rest != 0) {
      const auto beside = std::size_t(std::ranges::count(verdict.differences, true, &Difference::beside));
      shown += std::format(
        "  {} more in {}, {} of them in commands that give the program no file\n", rest, asked->sheet, beside
      );
    }
    const auto admission = JudgeSheetAdmission(verdict, asked->question.mode, built ? baseline->commands.program : "");
    const auto end = DescribeSheetAdmission(verdict, admission);
    text += std::format("DIFFERENT  {}\n", verdict.differences.size()) + rows + end + verdict.readByOneAlone;
    for (const auto& [name, side] : {std::pair{"BASELINE", &*baseline}, std::pair{"CANDIDATE", &*candidate}}) {
      for (const auto& command : side->commands.commands) {
        text += std::format("{}|{}|{}|{}\n", name, command.output, command.source, command.list);
      }
      for (std::size_t list = 0; list < side->answers.size(); ++list) {
        for (const auto& [what, all] :
             {std::pair{"ASKED", &side->commands.lists[list]}, std::pair{"GETS", &side->answers[list]}}) {
          text += std::format("{}|{}|{}", name, what, list);
          for (const auto& word : *all) {
            text += "\t" + word;
          }
          text += "\n";
        }
      }
    }
    std::ofstream file(asked->sheet, std::ios::binary);
    file << text << functions;
    file.close();
    if (!file) {
      std::println(stderr, "benchmark_report sheet: {} cannot be written", asked->sheet);
      return 2;
    }
    std::print("{}{}", shown, end);
    return static_cast<int>(admission);
  }

  int WriteFilesRead(
    const std::span<const std::string_view> words
  )
  {
    if (words.size() != 7) {
      std::println(
        stderr,
        "benchmark_report read: <target> <ninja> <work> <build folder> <checkout> <a file from the start of the build> "
        "<file to write>"
      );
      return 2;
    }
    Asked asked;
    asked.target = words[0];
    asked.ninja = words[1];
    asked.work = words[2];
    const SideFolders folders{.build = std::string(words[3]), .checkout = std::string(words[4])};
    auto side = ReadSide(asked, folders, "finished");
    if (!side) {
      std::println(stderr, "benchmark_report read: {}", side.error());
      return 2;
    }
    const std::string answer = asked.work + "/finished.deps";
    const std::string line = std::format(
      "{} -C {} -t deps > {}",
      AsShellWord(asked.ninja, OnWindows),
      AsShellWord(folders.build, OnWindows),
      AsShellWord(answer, OnWindows)
    );
    if (std::system((OnWindows ? "\"" + line + "\"" : line).c_str()) != 0) {
      std::println(stderr, "benchmark_report read: Ninja does not say what the compilers read in {}", folders.build);
      return 2;
    }
    std::ifstream deps(answer, std::ios::binary);
    const auto read = LookAtFilesRead(
      std::move(*side), std::string(std::istreambuf_iterator<char>(deps), {}), folders, ChangedAt(words[5]), OnWindows
    );
    if (!read) {
      std::println(stderr, "benchmark_report read: {}: {}", folders.build, read.error());
      return 2;
    }
    std::ofstream file(std::string(words[6]), std::ios::binary);
    file << WriteFilesReadRecord(*read);
    file.close();
    if (!file) {
      std::println(stderr, "benchmark_report read: {} cannot be written", words[6]);
      return 2;
    }
    return 0;
  }

} // namespace benchmark_report
