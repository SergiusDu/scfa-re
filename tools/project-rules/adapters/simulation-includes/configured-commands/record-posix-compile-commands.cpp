// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Holds each compile command of scfa_sim against its target, its source list and its compiler: Linux, macOS, Android.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "configured-commands.h"
#include "read-configured-compilers.h"
#include "split-posix-command.h"

#include <algorithm>
#include <map>
#include <set>
#include <span>
#include <stdexcept>

namespace scfa::simulation_includes
{
  namespace
  {
    using Words = std::vector<std::string>;

    std::set<fs::path> TargetObjects(
      const fs::path& build,
      const fs::path& owner,
      const fs::path& objectList
    )
    {
      std::set<fs::path> outputs;
      for (const auto& entry : Lines(ReadFile(objectList))) {
        const auto output = Resolve(build, entry);
        if (!IsBelow(owner, output) || output.extension() != ".o") {
          throw std::runtime_error("unexpected object owner in the simulation target: " + ToUtf8(output));
        }
        if (!outputs.insert(output).second) {
          throw std::runtime_error("duplicate object in the simulation target: " + ToUtf8(output));
        }
      }
      if (outputs.empty()) {
        throw std::runtime_error("the simulation target has no configured objects");
      }
      return outputs;
    }

    Words CompileArguments(
      const std::string_view command
    )
    {
      auto words = SplitPosixCommand(command);
      if (words.empty()) {
        throw std::runtime_error("invalid compile arguments");
      }
      return words;
    }

    bool IsAssignment(
      const std::string_view word
    )
    {
      const auto equal = word.find('=');
      if (equal == 0 || equal == std::string_view::npos) {
        return false;
      }
      const auto isLetter = [](const char letter) {
        return (letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z') || letter == '_';
      };
      return isLetter(word.front()) && std::ranges::all_of(word.substr(1, equal - 1), [&](const char letter) {
        return isLetter(letter) || (letter >= '0' && letter <= '9');
      });
    }

    /** Behind the programs that start it: the instrumentation of CMake, and ccache with its settings.
     */
    std::size_t CompilerIndex(
      const Words& words
    )
    {
      const auto isCcache = [&](const std::size_t index) {
        return index < words.size() && FromUtf8(words[index]).filename() == "ccache";
      };
      std::size_t begin = 0;
      if (FromUtf8(words[0]).filename().stem() == "ctest") {
        const auto end = std::ranges::find(words, "--");
        if (words.size() < 2 || words[1] != "--instrument" || end == words.end() || end + 1 == words.end()) {
          throw std::runtime_error("unrecognized instrumentation of a compiler command");
        }
        begin = static_cast<std::size_t>(end - words.begin()) + 1;
      }
      if (isCcache(begin)) {
        std::size_t driver = begin + 1;
        while (driver < words.size() && IsAssignment(words[driver])) {
          ++driver;
        }
        return driver;
      }
      if (words[begin] == "/usr/bin/env" && begin + 3 < words.size()) {
        if (!words[begin + 1].starts_with("CCACHE_CONFIGPATH=") || !isCcache(begin + 2)) {
          throw std::runtime_error("unrecognized ccache environment");
        }
        return begin + 3;
      }
      return begin;
    }

    void RequirePathOption(
      const std::span<const std::string> options,
      const fs::path& directory,
      const std::string_view flag,
      const fs::path& required,
      const bool matchPrefix
    )
    {
      std::size_t matches = 0;
      for (std::size_t index = 0; index < options.size(); ++index) {
        const auto& word = options[index];
        if (matchPrefix ? word.starts_with(flag) : word == flag) {
          ++matches;
          if (word != flag || index + 1 == options.size() || Resolve(directory, options[index + 1]) != required) {
            throw std::runtime_error("compile command does not name its configured " + std::string(flag) + " path");
          }
        }
      }
      if (matches != 1) {
        throw std::runtime_error("compile command must name exactly one " + std::string(flag) + " path");
      }
    }

    void VerifyAssembly(
      const std::span<const std::string> options,
      const fs::path& directory,
      const fs::path& output
    )
    {
      const auto languageMode = std::ranges::find_if(options, [](const auto& word) {
        return word.starts_with("-x");
      });
      if (
        languageMode != options.end() &&
        (*languageMode != "-x" || languageMode + 1 == options.end() || languageMode[1] != "assembler-with-cpp" ||
         std::ranges::any_of(languageMode + 1, options.end(), [](const auto& word) {
        return word.starts_with("-x");
      }))
      ) {
        throw std::runtime_error("expected assembler-with-cpp mode");
      }
      if (std::ranges::count(options, "-MD") != 1 || std::ranges::any_of(options, [](const auto& word) {
        return word == "-E" || word == "-S" || word == "-M" || word == "-MM" || word == "-MMD" || word == "-MG" ||
          word.starts_with("--driver-mode=") || word.starts_with("--MD") || word.starts_with("-Xassembler") ||
          word.starts_with("-Wa,");
      })) {
        throw std::runtime_error("expected compiler-generated dependencies for preprocessed assembly");
      }
      RequirePathOption(options, directory, "-MT", output, true);
      RequirePathOption(options, directory, "-MF", fs::path(output).concat(".d"), true);
    }

    Words VerifyCommand(
      const std::string_view command,
      const fs::path& directory,
      const fs::path& compiler,
      const fs::path& source,
      const fs::path& output,
      const fs::path& pch
    )
    {
      try {
        auto words = CompileArguments(command);
        const auto driver = CompilerIndex(words);
        if (
          driver >= words.size() || !FromUtf8(words[driver]).is_absolute() ||
          Resolve(directory, words[driver]) != compiler
        ) {
          throw std::runtime_error("command does not start its configured compiler");
        }
        const auto options = std::span(words).subspan(driver + 1);
        const bool assembly = source.extension() == ".S";
        for (std::size_t index = 0; index < options.size(); ++index) {
          const auto& word = options[index];
          for (const auto* prefix :
               {"@",
                "-fmodules",
                "-fmodule-",
                "/clang:",
                "/Yu",
                "/Fp",
                "-save-temps",
                "-Wp,",
                "-serialize-diagnostics",
                "--serialize-diagnostics"}) {
            if (word.starts_with(prefix)) {
              throw std::runtime_error("unexpanded response file or unsupported compiler configuration");
            }
          }
          if (assembly && (word.starts_with("-include-pch") || word.starts_with("-Xclang"))) {
            throw std::runtime_error("unsupported compiler configuration for preprocessed assembly");
          }
          if (word.starts_with("-include-pch")) {
            auto operand = index + 1;
            while (operand < options.size() && options[operand] == "-Xclang") {
              ++operand;
            }
            if (word != "-include-pch" || operand == options.size() || Resolve(directory, options[operand]) != pch) {
              throw std::runtime_error("precompiled header outside the configured simulation target");
            }
          }
        }
        RequirePathOption(options, directory, "-o", output, false);
        if (
          options.size() < 2 || std::ranges::count(options, "-c") != 1 || options[options.size() - 2] != "-c" ||
          Resolve(directory, options.back()) != source
        ) {
          throw std::runtime_error("compile command does not compile its configured source");
        }
        if (assembly) {
          VerifyAssembly(options, directory, output);
        }
        return words;
      } catch (const std::exception& error) {
        throw std::runtime_error(std::string(error.what()) + ": " + ToUtf8(source));
      }
    }
  } // namespace

  std::vector<RecordedCommand> PosixCommands(
    const fs::path& build,
    const fs::path& sourceList,
    const fs::path& objectList,
    const std::span<const NinjaCompileCommand> commands
  )
  {
    const auto owner = build / "CMakeFiles/scfa_sim.dir";
    const auto configured = ReadConfiguredCompilers(build, owner, sourceList);
    auto outputs = TargetObjects(build, owner, objectList);
    const auto pch = owner / "cmake_pch.hxx.pch";
    const auto pchSource = owner / "cmake_pch.hxx.cxx";
    std::map<fs::path, RecordedCommand> rows;
    bool sawPch = false;
    bool usesPch = false;
    for (const auto& row : commands) {
      const std::string directoryName(row.directory);
      const auto directory = FromUtf8(directoryName);
      if (!directory.is_absolute()) {
        throw std::runtime_error("Ninja compile directory must be absolute");
      }
      const auto output = Resolve(directory, row.output);
      const bool isPch = output == pch;
      if (!isPch && !outputs.erase(output)) {
        if (IsBelow(owner, output)) {
          throw std::runtime_error("duplicate or unexpected compile row for Ninja object: " + ToUtf8(output));
        }
        continue;
      }
      const auto source = Resolve(directory, row.file);
      const auto configuredSource = configured.sources.find(source);
      if (isPch && (source != pchSource || sawPch)) {
        throw std::runtime_error(
          "unexpected or duplicate source for the configured precompiled header: " + ToUtf8(source)
        );
      }
      if (!isPch && configuredSource == configured.sources.end()) {
        throw std::runtime_error("Ninja compiles a source absent from its CMake manifest: " + ToUtf8(source));
      }
      if (rows.contains(source)) {
        throw std::runtime_error("duplicate configured compile row for simulation source: " + ToUtf8(source));
      }
      const auto words = VerifyCommand(
        row.command,
        fs::weakly_canonical(directory),
        isPch ? configured.compiler : configuredSource->second,
        source,
        output,
        pch
      );
      sawPch |= isPch;
      usesPch |= std::ranges::find(words, "-include-pch") != words.end();
      rows.emplace(
        source,
        RecordedCommand{
          .source = ToUtf8(source), .output = ToUtf8(output), .directory = directoryName, .precompiled = isPch
        }
      );
    }
    if (usesPch && !sawPch) {
      throw std::runtime_error("the simulation compile database omits its configured precompiled header");
    }
    if (!outputs.empty()) {
      throw std::runtime_error("missing compile row for Ninja object: " + ToUtf8(*outputs.begin()));
    }
    for (const auto& [source, compiler] : configured.sources) {
      if (!rows.contains(source)) {
        throw std::runtime_error("missing simulation-owned compile row for " + ToUtf8(source));
      }
    }
    std::vector<RecordedCommand> result;
    result.reserve(rows.size());
    for (auto& [source, row] : rows) {
      result.push_back(std::move(row));
    }
    return result;
  }
} // namespace scfa::simulation_includes
