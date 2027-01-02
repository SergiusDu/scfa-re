// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "LinkReadInputs.h"
#include "ProgramCommands.h"

#include <charconv>
#include <fstream>
#include <iterator>
#include <map>
#include <print>
#include <stdexcept>

namespace benchmark_report
{
  namespace fs = std::filesystem;
  namespace
  {
    std::vector<fs::path> ReadMachODependencyInfo(
      std::string_view text,
      const fs::path& expectedOutput,
      const fs::path& workingDirectory
    )
    {
      std::vector<fs::path> inputs;
      bool header = false;
      bool finished = false;
      while (!text.empty()) {
        const char operation = text.front();
        text.remove_prefix(1);
        const auto delimiter = text.find('\0');
        if (delimiter == text.npos || delimiter == 0 || finished) {
          throw std::runtime_error("incomplete Mach-O linker dependency record");
        }
        const auto value = text.substr(0, delimiter);
        text.remove_prefix(delimiter + 1);
        if (!header && operation == 0) {
          header = true;
        } else if (header && operation == 0x10) {
          inputs.emplace_back(value);
        } else if (header && operation == 0x11) {
          continue;
        } else if (header && operation == 0x40) {
          finished = (workingDirectory / value).lexically_normal() == expectedOutput.lexically_normal();
          if (!finished) {
            throw std::runtime_error("Mach-O linker report names another output");
          }
        } else {
          throw std::runtime_error("unrecognized Mach-O linker dependency record");
        }
      }
      if (!finished || inputs.empty()) {
        throw std::runtime_error("incomplete Mach-O linker dependency list");
      }
      return inputs;
    }

    std::vector<fs::path> ReadCoffLinkResponse(
      std::string_view text
    )
    {
      if (!text.ends_with('\n')) {
        throw std::runtime_error("incomplete COFF linker input response");
      }
      std::vector<fs::path> inputs;
      for (const auto& word : SplitCommand(text, true)) {
        auto input = std::string_view(word);
        if (input.starts_with("/wholearchive:") || input.starts_with("/defaultlib:")) {
          input.remove_prefix(input.find(':') + 1);
        }
        fs::path path(input);
        if (!path.is_absolute()) {
          throw std::runtime_error("expected a full path in the COFF linker input response: " + word);
        }
        inputs.push_back(std::move(path));
      }
      return inputs;
    }

    std::vector<NativeLinkInput> ReadMinGWLinkReport(
      std::string_view text
    )
    {
      if (!text.starts_with("lld-link -lldmingw ") || !text.ends_with('\n')) {
        throw std::runtime_error("incomplete or unknown MinGW LLD link report");
      }
      std::vector<NativeLinkInput> inputs;
      std::map<std::string, fs::path, std::less<>> archives;
      constexpr std::string_view reading = "ld.lld: Reading ";
      constexpr std::string_view windowsReading = "ld.lld.exe: Reading ";
      // LLD joins the resources of a program in memory and names that object so, like a file that it reads:
      // https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/Object/WindowsResource.cpp#L647
      // What it is made of is recorded by itself: each .res file by the words of the link, each object by a line here.
      constexpr std::string_view joinedResources = "internal .obj file created from .res files";
      bool resourcesJoined = false;
      for (auto newline = text.find('\n'); newline != text.npos; newline = text.find('\n')) {
        text.remove_prefix(newline + 1);
        auto line = text.substr(0, text.find('\n'));
        if (line.ends_with('\r')) {
          line.remove_suffix(1);
        }
        if (line.starts_with(reading) || line.starts_with(windowsReading)) {
          line.remove_prefix(line.starts_with(reading) ? reading.size() : windowsReading.size());
          if (line == joinedResources) {
            if (resourcesJoined) {
              throw std::runtime_error("the MinGW linker reported two joined resource objects for one program");
            }
            resourcesJoined = true;
            continue;
          }
          if (const auto member = line.rfind('('); member != line.npos && line.ends_with(')')) {
            const fs::path named(line.substr(0, member));
            const auto archive = archives.find(named.filename().string());
            const auto name = line.substr(member + 1, line.size() - member - 2);
            if (archive == archives.end() || archive->second.empty() || name.empty()) {
              throw std::runtime_error("the MinGW linker did not identify the unique archive for " + std::string(line));
            }
            inputs.push_back({archive->second, std::string(name)});
            continue;
          }
          if (line.empty()) {
            throw std::runtime_error("the MinGW linker reported an empty input path");
          }
          const auto& file = inputs.emplace_back(NativeLinkInput{fs::path(line), {}}).file;
          if (file.extension() == ".a" || file.extension() == ".lib") {
            auto [archive, inserted] = archives.try_emplace(file.filename().string(), file);
            if (!inserted && archive->second != file) {
              archive->second.clear();
            }
          }
        }
      }
      return inputs;
    }

    std::string LinkInputBytes(
      const fs::path& path
    )
    {
      std::ifstream file(path, std::ios::binary);
      if (!file) {
        throw std::runtime_error("cannot open linker input list " + path.string());
      }
      std::string bytes{std::istreambuf_iterator<char>(file), {}};
      if (file.bad()) {
        throw std::runtime_error("cannot finish reading linker input list " + path.string());
      }
      return bytes;
    }
  } // namespace

  std::vector<NativeLinkInput> ReadLinkInputList(
    const fs::path& output,
    const fs::path& workingDirectory,
    std::span<const std::string_view> nativeDependencies
  )
  {
    if (!nativeDependencies.empty()) {
      std::vector<NativeLinkInput> inputs;
      inputs.reserve(nativeDependencies.size());
      for (const auto file : nativeDependencies) {
        inputs.push_back({fs::path(file), {}});
      }
      return inputs;
    }
    auto sealed = output;
    sealed += ".scfa-link-inputs.fb";
    if (fs::exists(sealed)) {
      auto reads = ReadNativeLinkReceipt(LinkInputBytes(sealed), output);
      if (!reads) {
        throw std::runtime_error(sealed.string() + ": " + reads.error());
      }
      return std::move(*reads);
    }
    auto machO = output;
    machO += ".scfa-macho-inputs";
    if (fs::exists(machO)) {
      const auto files = ReadMachODependencyInfo(LinkInputBytes(machO), output, workingDirectory);
      std::vector<NativeLinkInput> inputs;
      inputs.reserve(files.size());
      for (const auto& file : files) {
        inputs.push_back({file, {}});
      }
      return inputs;
    }
    throw std::runtime_error("the linker did not report input paths for " + output.string());
  }

  int SealNativeLinkInputs(
    const std::span<const std::string_view> arguments
  )
  try {
    if (arguments.size() != 4) {
      throw std::runtime_error("the link inventory needs a product, native report, format and captured byte count");
    }
    const auto count = arguments[3];
    std::size_t size = 0;
    const auto parsed = std::from_chars(count.data(), count.data() + count.size(), size);
    const auto bytes = LinkInputBytes(arguments[1]);
    if (parsed.ec != std::errc{} || parsed.ptr != count.data() + count.size() || bytes.size() != size) {
      throw std::runtime_error("native linker inventory differs from its captured byte count");
    }
    std::vector<NativeLinkInput> inputs;
    if (arguments[2] == "mingw") {
      inputs = ReadMinGWLinkReport(bytes);
    } else if (arguments[2] == "coff") {
      const auto files = ReadCoffLinkResponse(bytes);
      inputs.reserve(files.size());
      for (const auto& file : files) {
        inputs.push_back({file, {}});
      }
    } else {
      throw std::runtime_error("unknown native linker inventory format");
    }
    if (inputs.empty()) {
      throw std::runtime_error("the linker inventory is empty");
    }
    WriteNativeLinkReceipt(arguments[0], inputs);
    return 0;
  } catch (const std::exception& error) {
    std::println(stderr, "Cannot seal the linker read inventory: {}", error.what());
    return 1;
  }
} // namespace benchmark_report
