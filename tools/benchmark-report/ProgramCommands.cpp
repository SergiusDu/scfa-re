// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ProgramCommands.h"
#include "ToolTextLine.h"

#include "FilesRead.h"
#include "online/Json.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <ranges>
#include <set>

namespace benchmark_report
{
  namespace
  {
    constexpr char LowerWindowsNameLetter(char letter)
    {
      return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
    }

    /// With `folder` only where a name of a folder ends behind it: `/git/scfa` is no part of `/git/scfa-re`.
    void ReplaceAll(
      std::string& text,
      const std::string_view what,
      const std::string_view with,
      const bool folder = false,
      const bool windows = false
    )
    {
      const auto find = [&](std::size_t at) {
        if (!windows) {
          return text.find(what, at);
        }
        const auto rest = std::string_view(text).substr(at);
        const auto match = std::ranges::search(rest, what, [](char left, char right) {
          return LowerWindowsNameLetter(left) == LowerWindowsNameLetter(right);
        });
        return match.empty() ? std::string::npos : at + static_cast<std::size_t>(match.begin() - rest.begin());
      };
      const auto next = [&](std::size_t at) {
        for (at = find(at); folder && at != std::string::npos && at + what.size() < text.size(); at = find(at + 1)) {
          const char behind = text[at + what.size()];
          if (!(std::isalnum(static_cast<unsigned char>(behind)) || behind == '-' || behind == '_' || behind == '.' ||
                behind == '+')) {
            break;
          }
        }
        return at;
      };
      if (what.empty()) {
        return;
      }
      std::size_t at = what.empty() ? std::string::npos : next(0);
      if (at == std::string::npos) {
        return;
      }
      std::string
        all; // written once from left to right: a list of commands has megabytes and names a folder in each line
      all.reserve(text.size());
      std::size_t from = 0;
      for (; at != std::string::npos; at = next(from)) {
        all.append(text, from, at - from).append(with);
        from = at + what.size();
      }
      text = std::move(all.append(text, from));
    }

  } // namespace

  void Shorten(
    std::string& text,
    const SideFolders& folders,
    const bool windows
  )
  {
    if (windows) {
      std::ranges::replace(text, '\\', '/');
    }
    const auto replaceFolder = [&](const std::string& folder, std::string_view token) {
      if (windows && folder.contains('\\')) {
        auto normalized = folder;
        std::ranges::replace(normalized, '\\', '/');
        ReplaceAll(text, normalized, token, true, windows);
      } else {
        ReplaceAll(text, folder, token, true, windows);
      }
    };
    replaceFolder(folders.ownBuild, "<build>");
    replaceFolder(folders.build, "<build>"); // it can lie in the checkout, so it goes first
    replaceFolder(folders.checkout, "<checkout>");
    // The compiler works in the build folder, and some words name the checkout from there:
    // `-ffile-prefix-map=../../checkout/=`.
    const auto fromBuild = std::filesystem::path(folders.checkout).lexically_relative(folders.build);
    if (!fromBuild.empty() && fromBuild.filename() != ".." && fromBuild.filename() != ".") { // `../..` alone is no name
                                                                                             // of a folder
      ReplaceAll(text, fromBuild.generic_string(), "<checkout>", true, windows);
    }
  }

  std::vector<std::string> SplitCommand(
    const std::string_view command,
    const bool windows,
    std::vector<std::size_t>* shellBoundaries
  )
  {
    std::vector<std::string> words;
    std::string word;
    bool started = false;
    char quote = 0;
    for (std::size_t at = 0; at < command.size(); ++at) {
      const char letter = command[at];
      const char next = at + 1 < command.size() ? command[at + 1] : '\0';
      const bool escapes = windows
        ? next == '"'
        : quote != '\'' && (quote == 0 || next == '"' || next == '\\' || next == '$' || next == '`');
      if (letter == '\\' && escapes && next != '\0') {
        word += next;
        started = true;
        ++at;
      } else if (quote != 0) {
        if (letter == quote) {
          quote = 0;
        } else {
          word += letter;
        }
      } else if (letter == '"' || (letter == '\'' && !windows)) {
        quote = letter;
        started = true;
      } else if (shellBoundaries != nullptr && (letter == ';' || letter == '&' || letter == '|')) {
        if (started) {
          words.push_back(std::move(word));
          word.clear();
          started = false;
        }
        shellBoundaries->push_back(words.size());
        at += next == letter;
      } else if (letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r') {
        if (started) {
          words.push_back(std::move(word));
          word.clear();
          started = false;
        }
      } else {
        word += letter;
        started = true;
      }
    }
    if (started) {
      words.push_back(std::move(word));
    }
    return words;
  }

  std::span<const std::string> NinjaInstrumentationStart(
    const std::span<const std::string> words,
    const bool windows
  )
  {
    const std::size_t shellWords = windows ? 0 : 1;
    if (words.size() != shellWords + 3 || (!windows && words.front() != "exec")) {
      return {};
    }
    const auto start = words.subspan(shellWords);
    return start[1] == "--start-instrumentation" ? start : std::span<const std::string>{};
  }

  namespace
  {
    /// A step behind a link stands on Windows as one word of a second `cmd.exe /C`: its words are put in its place.
    void OpenNestedShells(
      std::vector<std::string>& words
    )
    {
      for (std::size_t at = 2; at < words.size(); ++at) {
        const auto shell = std::string_view(words[at - 2]).substr(words[at - 2].find_last_of("/\\") + 1);
        if (words[at - 1] != "/C" || !std::ranges::equal(shell, std::string_view("cmd.exe"), {}, LowerWindowsNameLetter)) {
          continue;
        }
        auto inner = SplitCommand(words[at], true);
        const auto place = words.erase(words.begin() + static_cast<std::ptrdiff_t>(at));
        words.insert(place, std::make_move_iterator(inner.begin()), std::make_move_iterator(inner.end()));
      }
    }
  } // namespace

  bool NamesStepScript(
    const std::string_view script,
    const std::string_view digest
  )
  {
    return (script.ends_with(".bat") || script.ends_with(".sh")) && digest.size() == 16 &&
      digest.find_first_not_of("0123456789abcdef") == digest.npos;
  }

  std::string_view NinjaShellCommand(
    std::string_view command,
    const bool windows
  )
  {
    constexpr std::string_view runs = " /C \"";
    if (windows && command.ends_with('\r')) {
      command.remove_suffix(1);
    }
    const auto at = command.find(runs);
    if (windows && at != command.npos && command.ends_with('"')) {
      auto shell = command.substr(0, at);
      if (shell.ends_with('"')) {
        shell.remove_suffix(1);
      }
      shell.remove_prefix(shell.find_last_of("/\\") + 1);
      if (shell.starts_with('"')) {
        shell.remove_prefix(1);
      }
      if (std::ranges::equal(shell, std::string_view("cmd.exe"), {}, LowerWindowsNameLetter)) {
        return command.substr(at + runs.size(), command.size() - at - runs.size() - 1);
      }
    }
    return command;
  }

  std::expected<ProgramCommands, std::string> ReadProgramCommands(
    const std::string_view json,
    const SideFolders& folders,
    const bool windows
  )
  {
    constexpr std::array<std::string_view, 4> Names{"directory", "command", "file", "output"};
    ProgramCommands all;
    std::map<std::vector<std::string>, std::uint32_t> known;
    const auto shorten = [&](std::string& text) {
      Shorten(text, folders, windows);
    };
    using scfa::online::JsonNode;
    auto document = scfa::online::ParseJson(std::string(json));
    if (!document) {
      return std::unexpected("Ninja's command document is invalid: " + document.error());
    }
    if (document->kind != JsonNode::Kind::Array) {
      return std::unexpected("Ninja's command document must be an array");
    }
    all.commands.reserve(document->items.size());
    for (auto& record : document->items) {
      if (record.kind != JsonNode::Kind::Object || record.members.size() != Names.size()) {
        return std::unexpected("a Ninja command must have exactly one folder, command, file and output");
      }
      std::array<std::string*, Names.size()> values{};
      for (auto& [name, value] : record.members) {
        const auto which = std::ranges::find(Names, name);
        if (which == Names.end() || value.kind != JsonNode::Kind::String) {
          return std::unexpected(std::format("invalid Ninja command field {:?}", name));
        }
        auto& slot = values[static_cast<std::size_t>(which - Names.begin())];
        if (slot != nullptr) {
          return std::unexpected(std::format("repeated Ninja command field {:?}", name));
        }
        slot = &value.text;
      }
      auto& [folder, command, source, output] = values;
      if (folder->empty() || output->empty() || command->empty()) {
        return std::unexpected("Ninja command has an empty folder, output or command");
      }
      auto words = SplitCommand(NinjaShellCommand(*command, windows), windows);
      if (windows) {
        OpenNestedShells(words);
      }
      shorten(*output);
      shorten(*source);
      ReplaceAll(*output, "<build>/", "");
      for (auto& word : words) {
        shorten(word);
        if (output->contains('/') || word == *output) { // a short name can be a part of any word
          ReplaceAll(word, *output, "<output>");
        }
        if (source->contains('/')) {
          ReplaceAll(word, *source, "<source>");
        }
      }
      const auto [place, fresh] = known.try_emplace(words, std::uint32_t(all.lists.size()));
      if (fresh) {
        all.lists.push_back(std::move(words));
      }
      all.commands.push_back({std::move(*output), std::move(*source), place->second});
    }
    if (all.commands.empty()) {
      return std::unexpected("Ninja names no command that makes the program");
    }
    std::ranges::sort(all.commands, {}, &ProgramCommands::Command::output);
    if (
      const auto twice = std::ranges::adjacent_find(all.commands, {}, &ProgramCommands::Command::output);
      twice != all.commands.end()
    ) {
      return std::unexpected("two commands make " + twice->output);
    }
    // Ninja calls the first object of a link or an archive its source. It is a word like the others, made by a command
    // of its own.
    for (auto& command : all.commands) {
      const bool object =
        std::ranges::any_of(std::array{".o", ".obj", ".a", ".lib", ".res"}, [&](const auto* const end) {
        return command.source.ends_with(end);
      });
      if (!object) {
        continue;
      }
      if (std::ranges::count(all.commands, command.list, &ProgramCommands::Command::list) > 1) {
        all.lists.push_back(all.lists[command.list]);
        command.list = std::uint32_t(all.lists.size() - 1);
      }
      for (auto& word : all.lists[command.list]) {
        ReplaceAll(word, "<source>", command.source);
      }
      command.source.clear();
    }
    return all;
  }

  std::string AsShellWord(
    const std::string_view word,
    const bool windows
  )
  {
    if (windows) {
      return std::format("\"{}\"", word);
    }
    std::string quoted = "'";
    for (const char letter : word) {
      if (letter == '\'') {
        quoted += "'\\''"; // ends the quotes, says one, and begins them again
      } else {
        quoted += letter;
      }
    }
    return quoted + "'";
  }

  void NameFilesOfAMoment(
    std::vector<std::string>& startedByADriver
  )
  {
    for (auto& word : startedByADriver | std::views::drop(1)) {
      const bool drive = word.size() > 2 && word[1] == ':';
      if (
        word.starts_with("/tmp/") || word.starts_with("/var/folders/") || word.contains("\\Temp\\") ||
        (drive && word.contains("/Temp/"))
      ) {
        word = "<a file of its own for a moment>";
      }
    }
  }

  void PutWhatTheConfigureWrote(
    ProgramCommands& all,
    const SideFolders& folders,
    const bool windows
  )
  {
    constexpr std::string_view Mark = "<build>/";
    constexpr std::string_view NamedByContent = "CMakeFiles/c/"; // CMake keeps the names of a command's files there
    std::set<std::string_view> made;
    for (const auto& command : all.commands) {
      made.insert(command.output);
      made.insert(command.others.begin(), command.others.end());
    }
    std::map<std::string, std::string> known; // several commands name one file
    const auto held = [&](const std::string& name) -> const std::string& {
      const auto [place, fresh] = known.try_emplace(name);
      const auto path = std::filesystem::path(folders.WhereItWasBuilt()) / name;
      std::error_code error;
      if (fresh && !made.contains(OutputName(name)) && std::filesystem::is_regular_file(path, error)) {
        std::ifstream stream(path, std::ios::binary);
        std::string text(std::istreambuf_iterator<char>(stream), {});
        Shorten(text, folders, windows);
        // A profile or an icon: its bytes are compared with those of every other file, after the build.
        if (text.size() > 1'000'000 || text.contains('\0')) {
          std::uint64_t digest = 0xcbf29ce484222325; // FNV-1a
          for (const unsigned char letter : text) {
            digest = (digest ^ letter) * 0x100000001b3;
          }
          text = std::format("{} bytes, {:016x}", text.size(), digest);
        }
        ReplaceAll(text, "\r\n", "\n"); // as CMake writes its files on Windows
        place->second = std::string(Holds) + (stream.bad() ? "it cannot be read" : text) + "}";
      }
      return place->second;
    };
    for (auto& list : all.lists) {
      // CMake puts long steps into a script and hands it a digest of its text, for Ninja alone. The text says more.
      for (std::size_t at = 0; at + 1 < list.size(); ++at) {
        const auto& script = list[at];
        if (NamesStepScript(script, list[at + 1])) {
          const auto name = script.starts_with(Mark) ? script.substr(Mark.size()) : script;
          if (!held(name).empty()) {
            list[at] = std::string(Mark) + name;
            list.erase(list.begin() + static_cast<std::ptrdiff_t>(at + 1));
          }
        }
      }
      for (auto& word : list) {
        const auto at = word.find(Mark);
        if (at == std::string::npos || word.starts_with("stats_log=") || word.starts_with("log_file=")) {
          continue;
        }
        const std::string name = word.substr(at + Mark.size());
        if (const auto& text = held(name); !text.empty()) {
          word = word.substr(0, at + Mark.size()) +
            (name.starts_with(NamedByContent) ? std::string(NamedByContent) : name) + text;
          std::ranges::replace(word, '\n', ' '); // a word is a part of one line of the sheet
        }
      }
    }
  }

  std::string WrittenFileAgainst(
    const std::string_view word,
    const std::string_view other
  )
  {
    const auto pieces = [](const std::string_view held) {
      return held.substr(held.find(Holds) + Holds.size()) | std::views::split(' ') |
        std::views::transform([](const auto piece) {
        return std::string_view(piece);
      });
    };
    const std::set<std::string_view> there(std::from_range, pieces(other));
    std::set<std::string_view> told;
    std::string alone;
    for (const auto piece : pieces(word)) {
      if (!there.contains(piece) && told.insert(piece).second) {
        alone += alone.empty() ? "" : " ";
        alone += piece;
      }
    }
    return std::format(
      "{} holds, unlike the other side's: {}", word.substr(0, word.find(Holds)),
      alone.empty() ? "nothing of its own, the same words in another order or number" : alone
    );
  }

  /** `path` as a name in Ninja's language, where a blank and a colon end a name. */
  std::string NinjaName(
    const std::string_view path
  )
  {
    std::string name;
    for (const char letter : path) {
      if (letter == '$' || letter == ' ' || letter == ':') {
        name += '$';
      }
      name += letter;
    }
    return name;
  }

  void NoteEveryOutput(
    ProgramCommands& all,
    std::istream& ninja,
    const SideFolders& folders,
    const bool windows,
    const bool includeInputlessCommands
  )
  {
    // `build <output> <output> | <output that no word names>: <rule> <inputs>`. `$` stands before a blank, a colon or a
    // `$` of a name.
    std::vector<std::string> outputs;
    std::vector<ProgramCommands::Command> inputless;
    const auto noteSecondaryOutputs = [&outputs](ProgramCommands::Command& command) {
      for (auto& output : outputs) {
        if (!output.empty() && output != command.output && !std::ranges::contains(command.others, output)) {
          command.others.push_back(std::move(output));
        }
      }
    };
    const auto buildFolder = NinjaName(folders.build + "/");
    // For Windows CMake writes the paths of a plan with a backslash, but for a GNU compiler with a slash
    // (cmGlobalNinjaGenerator::EncodePath).
    const auto startsInstrumentation = [windows](std::string build) {
      if (windows) {
        std::ranges::replace(build, '\\', '/');
      }
      return build == "build start_instrument: START_INSTRUMENT CMakeFiles/instrument";
    };
    for (std::string line; ReadToolTextLine(ninja, line);) {
      if (!line.starts_with("build ")) {
        continue;
      }
      if (startsInstrumentation(line)) {
        all.startsInstrumentation = true;
      }
      ReplaceAll(line, "${cmake_ninja_workdir}", buildFolder);
      outputs.assign(1, {});
      std::size_t at = 6;
      for (; at < line.size() && line[at] != ':'; ++at) {
        if (line[at] == ' ' || line[at] == '|') {
          outputs.emplace_back();
        } else {
          at += line[at] == '$' && at + 1 < line.size();
          outputs.back() += line[at];
        }
      }
      for (auto& output : outputs) {
        Shorten(output, folders, windows);
        ReplaceAll(output, "<build>/", "");
      }
      const auto command =
        std::ranges::lower_bound(all.commands, outputs.front(), {}, &ProgramCommands::Command::output);
      if (command == all.commands.end() || command->output != outputs.front()) {
        if (includeInputlessCommands && std::string_view(line).substr(at).starts_with(": CUSTOM_COMMAND")) {
          // Ninja's compilation database omits rules without explicit inputs.
          for (std::string binding; ninja.peek() == ' ' && ReadToolTextLine(ninja, binding);) {
            if (binding.starts_with("  COMMAND = ")) {
              auto words = SplitCommand(NinjaShellCommand(std::string_view(binding).substr(12), windows), windows);
              for (auto& word : words) {
                Shorten(word, folders, windows);
              }
              inputless.push_back({outputs.front(), {}, static_cast<std::uint32_t>(all.lists.size())});
              all.lists.push_back(std::move(words));
              noteSecondaryOutputs(inputless.back());
            }
          }
        }
        continue; // of another program
      }
      if (includeInputlessCommands && at + 2 < line.size()) {
        const auto rule = std::string_view(line).substr(at + 2);
        command->ninjaRule = rule.substr(0, rule.find(' '));
      }
      noteSecondaryOutputs(*command);
    }
    if (!inputless.empty()) {
      all.commands.insert(
        all.commands.end(), std::make_move_iterator(inputless.begin()), std::make_move_iterator(inputless.end())
      );
      std::ranges::sort(all.commands, {}, &ProgramCommands::Command::output);
    }
  }

  void NoteWhatWasRead(
    ProgramCommands& all,
    const std::span<const std::pair<std::string, std::string>> uses
  )
  {
    std::map<std::string_view, std::uint32_t> makers;
    for (std::uint32_t at = 0; at < all.commands.size(); ++at) {
      makers.emplace(all.commands[at].output, at);
      for (const auto& other : all.commands[at].others) {
        makers.emplace(other, at);
      }
    }
    for (const auto& [output, used] : uses) {
      if (const auto reader = makers.find(output); reader != makers.end() && makers.contains(used)) {
        all.commands[reader->second].madeOf.push_back(used);
      }
    }
    std::vector<std::uint32_t> open;
    for (std::uint32_t at = 0; at < all.commands.size(); ++at) {
      if (!all.commands[at].beside) {
        open.push_back(at);
      }
    }
    while (!open.empty()) {
      const auto at = open.back();
      open.pop_back();
      for (const auto& part : all.commands[at].madeOf) {
        if (const auto maker = makers.find(part); maker != makers.end() && all.commands[maker->second].beside) {
          all.commands[maker->second].beside = false;
          open.push_back(maker->second);
        }
      }
    }
  }

  std::string MarkWhatRunsBeside(
    ProgramCommands& all,
    const std::string_view graph,
    const std::string_view program,
    const SideFolders& folders,
    const bool windows,
    const bool allBuildSteps
  )
  {
    // Lines of the graph: `"<node>" [label="<file or rule>"...` and `"<from>" -> "<to>" [...style=dotted]` for one that
    // only waits.
    std::map<std::string_view, std::uint32_t> numbers;
    std::vector<std::string> labels;
    std::vector<std::vector<std::uint32_t>> feeds; // for each node those that it is made of
    const auto number = [&](const std::string_view node) {
      const auto [place, fresh] = numbers.try_emplace(node, std::uint32_t(labels.size()));
      if (fresh) {
        labels.emplace_back();
        feeds.emplace_back();
      }
      return place->second;
    };
    for (std::size_t from = 0; from < graph.size();) {
      const auto end = std::min(graph.find('\n', from), graph.size());
      const auto line = graph.substr(from, end - from);
      from = end + 1;
      if (!line.starts_with('"')) {
        continue;
      }
      const auto close = line.find('"', 1);
      const auto node = number(line.substr(1, close - 1));
      if (const auto to = line.find("-> \"", close); to != std::string_view::npos) {
        const auto begin = to + 4;
        if (allBuildSteps || !line.contains("style=dotted")) {
          feeds[number(line.substr(begin, line.find('"', begin) - begin))].push_back(node);
        }
      } else if (const auto label = line.find("[label=\"", close); label != std::string_view::npos) {
        const auto begin = label + 8;
        labels[node] = line.substr(begin, line.find('"', begin) - begin);
        Shorten(labels[node], folders, windows);
        ReplaceAll(labels[node], "<build>/", "");
      }
    }
    std::vector<bool> used(labels.size());
    std::vector<std::uint32_t> open;
    for (std::uint32_t node = 0; node < labels.size(); ++node) {
      if (labels[node] == program) {
        open.push_back(node);
        used[node] = true;
      }
    }
    if (open.empty() && !allBuildSteps) {
      return std::format("Ninja's graph does not name {}", program);
    }
    std::map<std::string_view, bool> files;
    while (!open.empty()) {
      const auto node = open.back();
      open.pop_back();
      files.emplace(labels[node], true);
      for (const auto one : feeds[node]) {
        if (!used[one]) {
          used[one] = true;
          open.push_back(one);
        }
      }
    }
    for (auto& command : all.commands) {
      command.beside = !allBuildSteps && !files.contains(command.output);
    }
    // What each command is made of, through the edges, the names for several files and the steps that make no file.
    std::map<std::string_view, std::uint32_t> nodes;
    for (std::uint32_t node = 0; node < labels.size(); ++node) {
      nodes.emplace(labels[node], node);
    }
    if (allBuildSteps) {
      std::erase_if(all.commands, [&](const ProgramCommands::Command& command) {
        return !nodes.contains(command.output);
      });
    }
    const auto isOutput = [&](const std::string_view file) {
      return std::ranges::binary_search(all.commands, file, {}, [](const ProgramCommands::Command& one) {
        return std::string_view(one.output);
      });
    };
    for (auto& command : all.commands) {
      const auto node = nodes.find(command.output);
      if (node == nodes.end()) {
        continue;
      }
      std::set<std::uint32_t> seen{node->second};
      open.assign(1, node->second);
      while (!open.empty()) {
        const auto at = open.back();
        open.pop_back();
        for (const auto one : feeds[at]) {
          if (!seen.insert(one).second) {
            continue;
          } else if (isOutput(labels[one])) {
            command.madeOf.push_back(labels[one]);
          } else {
            open.push_back(one);
          }
        }
      }
    }
    if (allBuildSteps) {
      return {};
    }
    // The target is the program, or a name for it alone.
    std::string_view name = program;
    const auto makes = [&](const std::string_view file) {
      return std::ranges::binary_search(all.commands, file, {}, [](const ProgramCommands::Command& one) {
        return std::string_view(one.output);
      });
    };
    for (std::uint32_t step = 0; !makes(name) && step < 8; ++step) {
      const auto at = std::ranges::find(labels, name);
      const auto* const parts = at == labels.end() ? nullptr : &feeds[std::size_t(at - labels.begin())];
      if (parts == nullptr || parts->size() != 1) {
        break;
      }
      name = labels[parts->front()];
    }
    if (!makes(name)) {
      return std::format("no command makes what {} stands for", program);
    }
    all.program = name;
    return {};
  }

  std::expected<ProgramCommands, std::string> ReadNinjaProductPlan(
    std::string_view compdb,
    std::string_view graph,
    std::string_view target,
    const SideFolders& folders,
    bool windows,
    bool allBuildSteps
  )
  {
    auto commands = ReadProgramCommands(compdb, folders, windows);
    if (!commands) {
      return commands;
    }
    const auto path = folders.WhereItWasBuilt() + "/build.ninja";
    std::ifstream ninja(path, std::ios::binary);
    if (!ninja) {
      return std::unexpected(path + " cannot be read");
    }
    if (allBuildSteps) {
      NoteEveryOutput(*commands, ninja, folders, windows, true);
    }
    if (!graph.empty() || !target.empty()) {
      if (auto error = MarkWhatRunsBeside(*commands, graph, target, folders, windows, allBuildSteps); !error.empty()) {
        return std::unexpected(std::move(error));
      }
    }
    if (!allBuildSteps) {
      NoteEveryOutput(*commands, ninja, folders, windows);
    }
    return commands;
  }
} // namespace benchmark_report
