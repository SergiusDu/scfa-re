// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads from a configured build folder which compiler CMake has chosen for each source of the simulation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "read-configured-compilers.h"

#include <algorithm>
#include <stdexcept>

namespace scfa::simulation_includes
{
  namespace
  {
    std::map<std::string, std::string> ReadCache(
      const fs::path& build
    )
    {
      std::map<std::string, std::string> cache;
      for (const auto& line : Lines(ReadFile(build / "CMakeCache.txt"))) {
        const auto equal = line.find('=');
        if (equal != std::string::npos && !line.starts_with('#') && !line.starts_with("//")) {
          cache[line.substr(0, std::min(line.find(':'), equal))] = line.substr(equal + 1);
        }
      }
      return cache;
    }

    std::string RequiredCache(
      const std::map<std::string, std::string>& cache,
      const std::string& property
    )
    {
      const auto entry = cache.find(property);
      if (entry == cache.end() || entry->second.empty()) {
        throw std::runtime_error("missing configured setting " + property + " in CMakeCache.txt");
      }
      return entry->second;
    }

    std::string CMakeSetting(
      const fs::path& file,
      const std::string& property
    )
    {
      const std::string prefix = "set(" + property + " \"";
      for (const auto& line : Lines(ReadFile(file))) {
        if (line.starts_with(prefix) && line.ends_with("\")") && line.size() > prefix.size() + 2) {
          const auto value = line.substr(prefix.size(), line.size() - prefix.size() - 2);
          if (!value.contains('"')) {
            return value;
          }
        }
      }
      throw std::runtime_error("missing configured setting " + property + " in " + ToUtf8(file.filename()));
    }

    fs::path ConfiguredCompiler(
      const fs::path& file,
      const std::string& property
    )
    {
      const auto compiler = FromUtf8(CMakeSetting(file, property));
      if (!compiler.is_absolute()) {
        throw std::runtime_error("configured compiler must be absolute: " + ToUtf8(compiler));
      }
      return fs::weakly_canonical(compiler);
    }
  } // namespace

  ConfiguredCompilers ReadConfiguredCompilers(
    const fs::path& build,
    const fs::path& owner,
    const fs::path& sourceList
  )
  {
    const auto cache = ReadCache(build);
    if (RequiredCache(cache, "CMAKE_GENERATOR") != "Ninja") {
      throw std::runtime_error("only single-config Ninja with an explicit build configuration is supported");
    }
    const auto name = RequiredCache(cache, "CMAKE_BUILD_TYPE");
    std::string version;
    for (const auto* key : {"MAJOR", "MINOR", "PATCH"}) {
      const auto part = RequiredCache(cache, std::string("CMAKE_CACHE_") + key + "_VERSION");
      if (part.find_first_not_of("0123456789") != std::string::npos) {
        throw std::runtime_error("invalid configured CMake version");
      }
      version += (version.empty() ? "" : ".") + part;
    }
    const auto metadata = build / "CMakeFiles" / version;
    const auto system = CMakeSetting(metadata / "CMakeSystem.cmake", "CMAKE_SYSTEM_NAME");
    const auto cpp = metadata / "CMakeCXXCompiler.cmake";
    const auto frontend = CMakeSetting(cpp, "CMAKE_CXX_COMPILER_FRONTEND_VARIANT");
    if ((system != "Darwin" && system != "Linux" && system != "Android") || frontend != "GNU") {
      throw std::runtime_error("unsupported configured simulation compiler: " + system + "/" + frontend);
    }
    const auto compiler = ConfiguredCompiler(cpp, "CMAKE_CXX_COMPILER");
    const auto driverName = LowerAscii(ToUtf8(compiler.filename()));
    if (driverName == "cl" || driverName == "cl.exe" || driverName == "clang-cl" || driverName == "clang-cl.exe") {
      throw std::runtime_error("clang-cl compilation and Windows PCH are not supported");
    }
    const auto root = FromUtf8(RequiredCache(cache, "CMAKE_HOME_DIRECTORY"));
    if (!root.is_absolute()) {
      throw std::runtime_error("CMake source directory must be absolute");
    }

    ConfiguredCompilers configured{name, compiler, {}};
    fs::path assembler;
    for (const auto& entry : Lines(ReadFile(sourceList))) {
      const auto source = Resolve(root, entry);
      if (source == owner / "cmake_pch.hxx" || source == owner / "cmake_pch.hxx.cxx") {
        continue;
      }
      const auto suffix = ToUtf8(source.extension());
      const auto extension = LowerAscii(suffix);
      auto driver = compiler;
      if (suffix == ".S") {
        if (assembler.empty()) {
          const auto asmSettings = metadata / "CMakeASMCompiler.cmake";
          const auto id = CMakeSetting(asmSettings, "CMAKE_ASM_COMPILER_ID");
          if (id != "GNU" && id != "Clang" && id != "AppleClang") {
            throw std::runtime_error("unsupported configured compiler for preprocessed assembly");
          }
          assembler = ConfiguredCompiler(asmSettings, "CMAKE_ASM_COMPILER");
        }
        driver = assembler;
      } else if (
        suffix != ".C" && extension != ".cc" && extension != ".cpp" && extension != ".cxx" && extension != ".c++" &&
        extension != ".cp"
      ) {
        throw std::runtime_error("unsupported language in the CMake simulation manifest: " + entry);
      }
      if (!configured.sources.emplace(source, std::move(driver)).second) {
        throw std::runtime_error("duplicate source in the CMake manifest: " + ToUtf8(source));
      }
    }
    if (configured.sources.empty()) {
      throw std::runtime_error("CMake manifest contains no simulation translation units");
    }
    return configured;
  }
} // namespace scfa::simulation_includes
