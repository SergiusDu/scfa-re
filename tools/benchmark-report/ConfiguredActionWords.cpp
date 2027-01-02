// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ConfiguredActionWords.h"

#include <algorithm>
#include <array>
#include <compare>
#include <format>
#include <map>
#include <optional>

namespace benchmark_report
{
  namespace
  {
    using enum BuildDifferenceKind;

    BuildDifferenceKind ExecutableKind(
      const std::string_view rule
    )
    {
      if (rule.starts_with("RC_COMPILER_")) {
        return Sdk;
      }
      if (rule.contains("_LINKER_") || rule.contains("_ARCHIVER_")) {
        return Linker;
      }
      if (rule.contains("_COMPILER_")) {
        return Compiler;
      }
      return BuildTools;
    }

    std::string_view ExecutableName(
      std::string_view word
    )
    {
      word.remove_prefix(word.find_last_of("/\\") + 1);
      if (word.ends_with(".exe")) {
        word.remove_suffix(4);
      }
      return word;
    }

    /// What a file on a command's line belongs to, by its name; none for a name that nobody has judged.
    std::optional<BuildDifferenceKind> NamedFileKind(
      const std::string_view word
    )
    {
      constexpr std::array ends{".lib", ".a", ".o", ".obj", ".res"};
      if (std::ranges::none_of(ends, [&](const std::string_view end) {
        return word.ends_with(end);
      })) {
        return std::nullopt;
      }
      constexpr std::array<std::string_view, 12> cRuntime{
        "crt2.o", "dllcrt2.o", "crtbegin.o", "crtend.o", "CRT_fp8.o", "libucrt.lib", "libvcruntime.lib", "libcmt.lib",
        "legacy_stdio_definitions.lib", "legacy_stdio_wide_specifiers.lib", "oldnames.lib", "delayimp.lib"
      };
      constexpr std::array<std::string_view, 35> windows{
        "advapi32.lib", "bcrypt.lib", "comctl32.lib", "comdlg32.lib", "crypt32.lib", "d3d10.lib", "d3d11.lib",
        "d3d9.lib", "d3dcompiler.lib", "dbghelp.lib", "dsound.lib", "dxgi.lib", "dxguid.lib", "faultrep.lib",
        "gdi32.lib", "imm32.lib", "iphlpapi.lib", "kernel32.lib", "odbc32.lib", "odbccp32.lib", "ole32.lib",
        "oleaut32.lib", "psapi.lib", "setupapi.lib", "shell32.lib", "shlwapi.lib", "user32.lib", "uuid.lib",
        "version.lib", "wbemuuid.lib", "windowscodecs.lib", "winhttp.lib", "winmm.lib", "winspool.lib", "ws2_32.lib"
      };
      const auto name = word.substr(word.find_last_of("/\\") + 1);
      if (std::ranges::contains(cRuntime, name) || name.starts_with("clang_rt.builtins")) {
        return CRuntime;
      }
      if (std::ranges::contains(windows, name)) {
        return Sdk;
      }
      if (name == "d3dx9.lib") {
        return Dependencies;
      }
      // A plan names from its build folder what the build itself makes.
      return word.contains('/') && !word.starts_with('/') && !word.contains(':') ? std::optional(BuildFiles)
                                                                                 : std::nullopt;
    }

    std::vector<BuildDifferenceLabel> ArgumentKind(
      std::string_view word,
      const std::string_view operand,
      const BuildDifferenceKind executable,
      const BuildArgumentOrigin origin,
      const bool microsoft
    )
    {
      if (microsoft) {
        const auto startsWord = [&](const std::string_view start) {
          return word.starts_with(start);
        };
        constexpr std::array sdk{"/vctoolsdir", "/winsdkdir", "/winsdkversion"};
        if (std::ranges::any_of(sdk, startsWord)) {
          return {{Sdk, {}}};
        }
        // Their value is a path, so that they look like one: precompiled and forced headers, names of what is made.
        constexpr std::array withPath{"/FI", "/Fp", "/Fd", "/Fo", "/Yu", "/Yc", "/pdb:", "/implib:"};
        if (std::ranges::any_of(withPath, startsWord)) {
          return {{Settings, {}}};
        }
      }
      constexpr std::array cmakeSteps{"vs_link_exe", "vs_link_dll", "cmake_llvm_rc", "++"};
      if (std::ranges::contains(cmakeSteps, word)) {
        return {{BuildFiles, {}}};
      }
      if (word == "(in-process)") {
        return {{Compiler, {}}};
      }
      if (origin == BuildArgumentOrigin::Driver && word.contains('/')) { // the programs that the driver starts
        const auto program = ExecutableName(word);
        if (program == "clang" || program == "clang++" || program == "clang-cl" ||
            (program.starts_with("clang-") && program.find_first_not_of("0123456789", 6) == program.npos)) {
          return {{Compiler, {}}};
        }
        if (program == "ld.lld" || program == "lld-link") {
          return {{Linker, {}}};
        }
      }
      if (word == "-target") {
        return {{Sdk, {}}};
      }
      if (word == "-stdlib++-isystem") {
        return {{CxxLibrary, {}}};
      }
      if (const auto kind = NamedFileKind(word)) {
        return {{*kind, {}}};
      }
      if (word.starts_with("/clang:")) {
        word.remove_prefix(std::string_view("/clang:").size());
      }
      if (
        word.starts_with("InstalledDir: ") || word.starts_with("clang version ") ||
        word.starts_with("Apple clang version ") || word.starts_with("Thread model: ") ||
        word.starts_with("Build config: ")
      ) {
        return {{Compiler, {}}};
      }
      if (word.starts_with("Target: ")) {
        return {{Sdk, {}}};
      }
      if (word == "-mllvm" || word.starts_with("-mllvm ")) {
        if (
          origin == BuildArgumentOrigin::Driver &&
          (operand == "-extra-vectorizer-passes" || word == "-mllvm -extra-vectorizer-passes")
        ) {
          return {{Settings, "optimize"}};
        }
        if (
          origin == BuildArgumentOrigin::Driver &&
          (operand == "-x86-asm-syntax=intel" || word == "-mllvm -x86-asm-syntax=intel")
        ) {
          return {{Settings, {}}}; // how clang-cl writes assembly as text; no other driver hands it on
        }
        return {};
      }
      if (word.starts_with('/') && word.find('/', 1) < word.find('=')) {
        return {};
      }
      if ((word.size() == 3 && word.starts_with("-O")) || word.starts_with("/O")) {
        return {{Settings, "optimize"}};
      }
      if (word.starts_with("-D") || word.starts_with("/D") || word.starts_with("-U") || word.starts_with("/U")) {
        const auto definition = word.size() == 2 ? operand : word.substr(2);
        return {{Settings, definition == "NDEBUG" || definition.starts_with("NDEBUG=") ? "no-assert" : "definitions"}};
      }
      if (word.starts_with("-ffp-contract=")) {
        return {{Settings, "no-contraction"}};
      }
      if (word.starts_with("-fprofile-") || word.starts_with("/profile")) {
        return {{Profile, {}}};
      }
      if (word.starts_with("--target=") || word.starts_with("--sysroot=") || word.starts_with("-isysroot")) {
        return {{Sdk, {}}};
      }
      if (word.starts_with("-stdlib=") || word.starts_with("-nostdinc++")) {
        return {{CxxLibrary, {}}};
      }
      if (word.starts_with("-rtlib=") || word.starts_with("--rtlib=") || word.starts_with("-unwindlib=")) {
        return {{CRuntime, {}}};
      }
      if (word == "&&" || word == ":" || word == "--" || word == "cd" || word.starts_with("<")) {
        return {{BuildFiles, {}}};
      }
      if (word.starts_with('-') || (word.starts_with('/') && !word.substr(1).contains('/'))) {
        return {{executable == BuildTools ? BuildFiles : Settings, {}}};
      }
      return {};
    }

    struct ConfiguredArgument
    {
      std::string_view word;
      std::string_view operand;
      bool hasOperand = false;
      std::optional<BuildDifferenceKind> executable = std::nullopt;
      auto operator<=>(const ConfiguredArgument&) const = default;
    };

    std::string SpellConfiguredArgument(const ConfiguredArgument& argument)
    {
      return argument.hasOperand ? std::format("{} {}", argument.word, argument.operand) : std::string(argument.word);
    }

    std::vector<ConfiguredArgument> KeepConfiguredArguments(
      const std::span<const std::string> words,
      const BuildDifferenceKind executable
    )
    {
      constexpr std::array wrappers{"ccache", "sccache", "ccache.exe", "sccache.exe"};
      constexpr std::array takesOperand{
        "-mllvm", "-Xclang", "-Xlinker", "-Xassembler", "-isysroot", "-isystem", "-I", "-D", "-U", "/D", "/U",
        "-o", "-MF", "-MT", "-MQ", "-target", "-stdlib++-isystem", "-include", "-include-pch", "/vctoolsdir",
        "/winsdkdir", "/winsdkversion"
      };
      // `cmake -E cmake_llvm_rc <source> <text> <clang> ... ++ <resource compiler> ...` starts two programs.
      const auto resourceStep = std::ranges::find(words, "cmake_llvm_rc");
      const bool resource = resourceStep != words.end();
      const auto resourceClang = static_cast<std::size_t>(resourceStep - words.begin()) + 3;
      std::vector<ConfiguredArgument> result;
      result.reserve(words.size());
      bool starts = true;
      bool instrumented = false;
      bool primaryStarted = false;
      for (std::size_t at = 0; at < words.size(); ++at) {
        const auto& word = words[at];
        const auto name = ExecutableName(word);
        if (resource && at == resourceClang) {
          result.push_back({word, {}, false, Compiler});
        } else if (resource && at > resourceClang && words[at - 1] == "++") {
          result.push_back({word, {}, false, executable});
        } else if (word == "&&" || (instrumented && word == "--")) {
          starts = true;
          instrumented = false;
          result.push_back({word, {}});
        } else if (starts && word != ":" && word != "cd") {
          const bool wrapper = std::ranges::contains(wrappers, name);
          instrumented = name == "ctest" && at + 1 < words.size() && words[at + 1] == "--instrument";
          if (name == "cmake") {
            instrumented = std::ranges::any_of(words.subspan(at + 1), [](const auto& argument) {
              const auto name = ExecutableName(argument);
              return name == "link-read-inputs.cmake" || argument == "vs_link_exe" || argument == "vs_link_dll";
            });
          }
          const bool primary = !wrapper && !instrumented && !primaryStarted && !(resource && name == "cmake");
          result.push_back({word, {}, false, primary ? executable : BuildTools});
          primaryStarted |= primary;
          starts = wrapper;
        } else if (!starts && at + 1 < words.size() && words[at + 1] != "&&" &&
                   (std::ranges::contains(takesOperand, word) || (executable == Sdk && word == "-O"))) {
          result.push_back({word, words[++at], true});
        } else {
          starts = false;
          result.push_back({word, {}});
        }
      }
      return result;
    }
  } // namespace

  std::vector<BuildDifferenceLabel> LoneCompileKind(
    const std::string_view source,
    const bool known
  )
  {
    if (known || source.starts_with("<build>/")) { // one more target of the same file, or what the configure wrote
      return {{BuildFiles, {}}};
    }
    if (source.starts_with("<checkout>/src/")) {
      return {{Sources, {}}};
    }
    // A library of others, from the repository or as the shared cache unpacked it.
    if (source.starts_with("<checkout>/dependencies/") || source.contains("/scfa-cache/built/source-")) {
      return {{Dependencies, {}}};
    }
    // The programs that the build runs for itself: its gates, their plants, its tools.
    constexpr std::array own{"<checkout>/cmake/", "<checkout>/tests/", "<checkout>/tools/"};
    if (std::ranges::any_of(own, [&](const std::string_view folder) {
      return source.starts_with(folder);
    })) {
      return {{BuildFiles, {}}};
    }
    return {};
  }

  std::vector<BuildInputDifference> CompareConfiguredActionWords(
    const std::string_view action,
    const std::string_view rule,
    const std::span<const std::string> baseline,
    const std::span<const std::string> candidate,
    const BuildArgumentOrigin origin
  )
  {
    std::vector<BuildInputDifference> differences;
    if (std::ranges::equal(baseline, candidate)) {
      return differences;
    }
    const auto kind = ExecutableKind(rule);
    const std::array sides{KeepConfiguredArguments(baseline, kind), KeepConfiguredArguments(candidate, kind)};
    const auto startsMicrosoftStyle = [](const std::string& word) {
      constexpr std::array programs{"clang-cl", "lld-link", "link", "llvm-lib", "llvm-rc", "rc"};
      return std::ranges::contains(programs, ExecutableName(word));
    };
    const bool microsoft =
      std::ranges::any_of(baseline, startsMicrosoftStyle) || std::ranges::any_of(candidate, startsMicrosoftStyle);
    std::map<ConfiguredArgument, std::array<std::size_t, 2>> counts;
    for (std::size_t side = 0; side < sides.size(); ++side) {
      for (const auto& argument : sides[side]) {
        ++counts[argument][side];
      }
    }
    for (auto& [argument, count] : counts) {
      if (count[0] != count[1]) {
        auto labels = argument.executable ? std::vector<BuildDifferenceLabel>{{*argument.executable, {}}}
                                          : ArgumentKind(argument.word, argument.operand, kind, origin, microsoft);
        differences.push_back({
          std::format(
            "{} {} {} ({} -> {})", action, argument.executable ? "tool" : "word", SpellConfiguredArgument(argument),
            count[0], count[1]
          ),
          std::move(labels), BuildDifferenceEvidence::Observed
        });
      }
      count.fill(std::min(count[0], count[1]));
    }
    std::array<std::vector<ConfiguredArgument>, 2> ordered;
    for (std::size_t side = 0; side < sides.size(); ++side) {
      for (const auto& argument : sides[side]) {
        if (auto& count = counts.at(argument)[side]; count != 0) {
          --count;
          ordered[side].push_back(argument);
        }
      }
    }
    if (ordered[0] != ordered[1]) {
      const auto [before, after] = std::ranges::mismatch(ordered[0], ordered[1]);
      differences.push_back({std::format("{} word order {} -> {}", action, before->word, after->word),
                             {{kind == BuildTools ? BuildFiles : Settings, {}}}, BuildDifferenceEvidence::Observed});
    }
    return differences;
  }
} // namespace benchmark_report
