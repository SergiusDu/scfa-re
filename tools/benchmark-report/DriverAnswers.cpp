// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "DriverAnswers.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <format>
#include <fstream>
#include <optional>
#include <thread>

namespace benchmark_report
{
  namespace
  {

    std::string_view NameOf(
      const std::string_view path
    )
    {
      auto name = path.substr(path.find_last_of("/\\") + 1);
      if (name.ends_with(".exe")) {
        name.remove_suffix(4);
      }
      return name;
    }

    /// Where the words of a driver of clang begin, behind the programs that start it; none when no driver is started.
    /// CMake writes a link as
    /// `: && <link> && :` or `cd . && <link> && cd .`, so it is looked for in each part.
    std::optional<std::size_t> DriverIn(
      const std::vector<std::string>& words
    )
    {
      std::optional<std::size_t> found;
      for (std::size_t at = 0; at < words.size() && !(found && words[at] == "&&"); ++at) {
        const auto name = NameOf(words[at]);
        if (
          words[at].contains('/') && !words[at].contains('=') && !words[at].starts_with('-') &&
          (name == "clang" || name == "clang++" || name == "clang-cl")
        ) {
          found = at;
        }
      }
      return found;
    }

    bool IsInput(
      const std::string_view word
    )
    {
      constexpr std::array<std::string_view, 7> Ends{".o", ".obj", ".a", ".lib", ".res", ".dylib", ".so"};
      return !word.starts_with('-') && std::ranges::any_of(Ends, [&](const auto end) {
        return word.ends_with(end);
      });
    }

  } // namespace

  bool IsMicrosoftCompilerDriver(
    const std::string_view path
  )
  {
    auto name = std::string(NameOf(path));
    std::ranges::transform(name, name.begin(), [](char letter) {
      return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
    });
    return name == "cl" || name == "cl.exe";
  }

  std::expected<std::vector<std::vector<std::string>>, std::string> AskTheDrivers(
    const ProgramCommands& side,
    const SideFolders& folders,
    const std::string& work,
    const bool windows,
    std::vector<std::vector<std::string>>* childPrograms
  )
  {
    for (const auto& words : side.lists) {
      for (std::size_t index = 0; index < words.size(); ++index) {
        const auto& word = words[index];
        if ((index == 0 || word.contains('/') || word.contains('\\')) && IsMicrosoftCompilerDriver(word)) {
          return std::unexpected(MicrosoftCompilerRefusal);
        }
      }
    }
    std::vector<std::vector<std::string>> answers(side.lists.size());
    if (childPrograms != nullptr) {
      childPrograms->resize(side.lists.size());
    }
    std::vector<std::string> sources(side.lists.size()); // the letters behind the point say the language
    for (const auto& command : side.commands) {
      const auto point = command.source.rfind('.');
      sources[command.list] = "empty" + (point == std::string::npos ? "" : command.source.substr(point));
    }
    for (const auto& source : sources) {
      std::ofstream(work + "/" + source, std::ios::binary);
    }
    std::ofstream(work + "/empty.o", std::ios::binary);

    std::atomic<std::size_t> next = 0;
    std::atomic<bool> stopped = false;
    std::vector<std::string> faults(std::max(1U, std::thread::hardware_concurrency()));
    const auto ask = [&](std::string& fault) {
      for (std::size_t at = next++; at < side.lists.size() && !stopped; at = next++) {
        const auto& words = side.lists[at];
        const auto driver = DriverIn(words);
        if (!driver) {
          continue;
        }
        const auto whole = [&](std::string word) {
          for (const auto& [mark, path] :
               {std::pair{"<build>", folders.WhereItWasBuilt()}, std::pair{"<checkout>", folders.checkout}}) {
            for (std::size_t where = word.find(mark); where != std::string::npos;
                 where = word.find(mark, where + path.size())) {
              word.replace(where, std::string_view(mark).size(), path);
            }
          }
          return word;
        };
        const std::string list = std::format("{}/{}.rsp", work, at);
        std::ofstream file(list, std::ios::binary);
        bool input = false;
        // CMake asks clang for a resource's text and names the resource compiler behind `++` (cmake_llvm_rc).
        for (std::size_t word = *driver + 1; word < words.size() && words[word] != "&&" && words[word] != "++"; ++word) {
          std::string text = words[word];
          if (text == "<source>" || text == "--") { // behind a lone -- another option would be the name of a file
            continue;
          }
          if (IsInput(text) && words[word - 1] != "-o" && words[word - 1] != "-Xlinker") {
            continue; // whether both sides link the same files, their own words say; before the build none is there
          }
          text = whole(std::move(text));
          std::string quoted;
          for (const char letter : text) {
            if (letter == '"' || letter == '\\') {
              quoted += '\\';
            }
            quoted += letter;
          }
          input = input || text == "-c" || text == "/c" || text == "-E";
          // One line for all: the driver in Microsoft's style ends an option at the end of a line.
          file << '"' << quoted << "\" ";
        }
        file << "\n--\n"
             << '"' << work << '/' << (input ? sources[at] : "empty.o")
             << "\"\n"; // in the build folder, as the words name files from there
        file.close();
        const std::string line = std::format(
          "cd {}{} && {} --rsp-quoting=posix -### {} <{} 2>&1",
          windows ? "/d " : "",
          AsShellWord(folders.WhereItWasBuilt(), windows),
          AsShellWord(whole(words[*driver]), windows),
          AsShellWord("@" + list, windows),
          windows ? "NUL" : "/dev/null"
        );
#if defined(_WIN32)
        FILE* const pipe = _popen(("\"" + line + "\"").c_str(), "rb");
#else
        FILE* const pipe = popen(line.c_str(), "r");
#endif
        std::string said;
        std::array<char, 4096> part{};
        for (std::size_t got = 0; pipe != nullptr && (got = std::fread(part.data(), 1, part.size(), pipe)) != 0;) {
          said.append(part.data(), got);
        }
#if defined(_WIN32)
        const int status = pipe == nullptr ? -1 : _pclose(pipe);
#else
        const int status = pipe == nullptr ? -1 : pclose(pipe);
#endif
        const auto shortened = [&](std::string word) {
          for (std::size_t where = word.find(work); where != std::string::npos; where = word.find(work, where)) {
            word.replace(where, work.size(), "<work>");
          }
          Shorten(word, folders, windows);
          return word;
        };
        for (std::size_t from = 0; from < said.size();) {
          const auto end = std::min(said.find('\n', from), said.size());
          auto one = std::string_view(said).substr(from, end - from);
          if (one.ends_with('\r')) { // as the drivers end their lines on Windows
            one.remove_suffix(1);
          }
          from = end + 1;
          if (const auto begin = one.find_first_not_of(' '); begin == std::string_view::npos) {
            continue;
          } else if (one[begin] != '"') { // the version and the folder of the compiler, and its warnings: one answer a
                                          // line
            answers[at].push_back(shortened(std::string(one.substr(begin))));
            continue;
          }
          bool value =
            false; // a word without a line before it belongs to the option in front: `-stack-protector 2` is one
          auto words = SplitCommand(one, false);
          if (childPrograms != nullptr && !words.empty()) {
            (*childPrograms)[at].push_back(words.front());
          }
          std::ranges::transform(words, words.begin(), shortened);
          NameFilesOfAMoment(words);
          for (auto& word : words) { // with /Fo clang-cl keeps the text of an assembler file beside the build
            if (word == "empty.asm" && sources[at] != word) {
              word = "<a file of its own for a moment>";
            }
          }
          for (auto& word : words) {
            const bool option = word.starts_with('-');
            if (value && !option) {
              answers[at].back() += " " + word;
            } else {
              answers[at].push_back(std::move(word));
            }
            value = option;
          }
        }
        if (status != 0 || std::ranges::none_of(answers[at], [](const std::string& word) {
          return word.starts_with('-');
        })) {
          fault = std::format(
            "{} does not say what it would start (it ended with {}): {}", words[*driver], status, said.substr(0, 600)
          );
          stopped = true;
        }
      }
    };
    {
      std::vector<std::jthread> threads;
      for (auto& fault : faults) {
        threads.emplace_back(ask, std::ref(fault));
      }
    }
    for (auto& fault : faults) {
      if (!fault.empty()) {
        return std::unexpected(std::move(fault));
      }
    }
    return answers;
  }

} // namespace benchmark_report
