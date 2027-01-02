// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks version pins, action references and downloads in workflow facts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "tool-values.h"

#include "../../facts/version-words.h"
#include "started-commands.h"
#include "tool-rows.h"

namespace architecture_check
{
  namespace
  {
    bool WorkflowHex(
      std::string_view text,
      std::size_t size
    )
    {
      return text.size() == size && std::ranges::all_of(text, [](char c) {
        return AsciiDigit(c) || (c >= 'a' && c <= 'f');
      });
    }

    struct WorkflowPins
    {
      std::set<std::string, std::less<>> images;
      std::set<std::string, std::less<>> copiedImages;
      std::set<std::string, std::less<>> values;
      std::set<std::string, std::less<>> digests;
      std::set<std::string, std::less<>> urls;
      std::string_view glibc;
    };

    WorkflowPins ReadWorkflowPins(
      std::span<const WorkflowToolRow> rows
    )
    {
      WorkflowPins pins;
      for (const Command& row : rows) {
        if (row.name != "scfa_image" && row.name != "scfa_tool" && row.name != "scfa_library") {
          continue;
        }
        const auto release = WorkflowToolField(row, "RELEASE");
        if (release.contains("@sha256:")) {
          pins.images.emplace(release);
          if (
            row.name == "scfa_tool" &&
            ((row.At(0) == "LINUX" && row.At(1) == "image") || (row.At(0) == "ALL" && row.At(1) == "redis"))
          ) {
            pins.copiedImages.emplace(release);
          }
        } else if (!WorkflowToolField(row, "SUBMODULE").ends_with("-" + std::string(release))) {
          for (const auto& version : VersionsIn(release)) {
            pins.values.insert(version.value);
          }
        }
        if (row.name == "scfa_tool" && row.At(0) == "LINUX" && row.At(1) == "oldest-glibc") {
          pins.glibc = release;
        }
        for (const Word& word : row.words) {
          const auto tail = std::string_view(word.text).substr(word.text.rfind(':') + 1);
          if (WorkflowHex(tail, 64) || WorkflowHex(tail, 40)) {
            pins.digests.emplace(tail);
            if (!release.contains("@sha256:")) {
              pins.values.emplace(tail);
            }
          }
          if (word.text.starts_with("https://") || word.text.starts_with("http://")) {
            std::string url = word.text;
            constexpr std::string_view mark = "<release>";
            for (auto at = url.find(mark); at != url.npos; at = url.find(mark, at + release.size())) {
              url.replace(at, mark.size(), release);
            }
            pins.urls.insert(std::move(url));
          }
        }
      }
      return pins;
    }

    bool VersionedDownload(
      std::string_view word
    )
    {
      const auto authority = word.find("://");
      if (authority == word.npos || word.contains("/Draiget/scfa-re/")) {
        return false;
      }
      const auto path = word.find('/', authority + 3);
      if (path == word.npos || VersionsIn(word.substr(path)).empty()) {
        return false;
      }
      constexpr std::array routes{
        "/releases/download/",
        "/archive/",
        "//codeload.",
        "//raw.githubusercontent.com",
        "//cdn.",
        "//esm.",
        "//unpkg.",
        "//cdnjs."
      };
      constexpr std::array endings{
        ".zip",
        ".tar",
        ".tgz",
        ".exe",
        ".msi",
        ".7z",
        ".dmg",
        ".jar",
        ".whl",
        ".deb",
        ".rpm",
        ".pkg",
        ".AppImage",
        ".nupkg"
      };
      return std::ranges::any_of(
               routes,
               [&](std::string_view route) {
        return word.contains(route);
      }
             ) ||
        std::ranges::any_of(endings, [&](std::string_view ending) {
        return word.contains(ending);
      });
    }

    bool NamedCompilerVersion(
      std::string_view text,
      const VersionAt& version
    )
    {
      if (text.contains("clang-format") || text.contains("/blob/")) {
        return false;
      }
      constexpr std::array compilers{
        "llvm", "llvmorg", "clang", "clang-cl", "clang++", "lld", "lld-link", "libc++", "ndk"
      };
      auto lower = std::string(text.substr(0, version.begin));
      for (char& c : lower) {
        if (c >= 'A' && c <= 'Z')
          c += 'a' - 'A';
      }
      for (const std::string_view name : compilers) {
        const auto at = lower.rfind(name);
        if (
          at == lower.npos || (at && (IdentifierPart(lower[at - 1]) || lower[at - 1] == '$')) ||
          (at >= 2 && std::string_view(lower).substr(at - 2, 2) == "${")
        ) {
          continue;
        }
        auto tail = std::string_view(lower).substr(at + name.size());
        const auto first = tail.find_first_not_of("_ -");
        if (first != tail.npos && tail.substr(first).starts_with("version")) {
          tail.remove_prefix(first + 7);
        }
        if (!tail.empty() && tail.size() <= 6 && std::ranges::all_of(tail, [](char c) {
          return !IdentifierPart(c) || c == '_';
        })) {
          return version.value.contains('.');
        }
      }
      return false;
    }

    bool NumericPackage(
      std::span<const Word> words,
      const std::string_view program
    )
    {
      const auto contains = [&](std::string_view value) {
        return std::ranges::find(words, value, &Word::text) != words.end();
      };
      constexpr std::array node{"npm", "pnpm", "yarn", "npx"};
      constexpr std::array installers{
        "pip",
        "pip3",
        "pipx",
        "uv",
        "apt",
        "apt-get",
        "dnf",
        "yum",
        "apk",
        "brew",
        "choco",
        "winget",
        "cargo",
        "gem",
        "dotnet",
        "go",
        "Install-Module"
      };
      const bool pipModule = (program == "python" || program == "python3") && contains("-m") && contains("pip");
      const bool install = (pipModule || std::ranges::contains(installers, program)) &&
        (contains("install") || contains("add") || program == "Install-Module");
      for (const Word& word : words.subspan(1)) {
        const auto token = WorkflowArgument(word);
        const auto at = token.rfind('@');
        const auto eq = token.rfind('=');
        const bool atVersion = at != token.npos && at + 1 < token.size() &&
          (AsciiDigit(token[at + 1]) || (token[at + 1] == 'v' && at + 2 < token.size() && AsciiDigit(token[at + 2])));
        const bool eqVersion = eq != token.npos && eq + 1 < token.size() && AsciiDigit(token[eq + 1]);
        if (
          (std::ranges::contains(node, program) && atVersion) || (install && (atVersion || eqVersion)) ||
          (program == "sdkmanager" && !VersionsIn(token).empty()) ||
          (install && (contains("--version") || contains("-v")) && !VersionsIn(token).empty())
        ) {
          return true;
        }
      }
      return false;
    }
  } // namespace

  void WorkflowToolValues::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto rows = WorkflowToolRows(tree);
    const auto pins = ReadWorkflowPins(rows);
    std::map<std::string_view, std::string_view> commits;
    for (const auto& file : tree.files) {
      const bool workflow = file.kind == WorkflowKind::Workflow;
      const auto fault = [&](int line, std::string found) {
        faults.push_back({std::string(id), file.path, line, {}, std::move(found), "Use the value from its owning row"});
      };
      const auto value = [&](std::string_view text, int line) {
        for (const auto& version : VersionsIn(text)) {
          if (version.value == pins.glibc) {
            fault(line, "the oldest glibc is copied");
          } else if (WorkflowHex(version.value, 64) && !pins.digests.contains(version.value)) {
            fault(line, "a digest has no row");
          } else if (NamedCompilerVersion(text, version)) {
            fault(line, "a compiler's version is written by hand");
          } else if (
            !text.contains("://") && (std::ranges::count(version.value, '.') >= 2 || version.value.size() >= 8) &&
            pins.values.contains(version.value)
          ) {
            fault(line, "a version or digest is copied: " + version.value);
          }
        }
      };
      const auto fields = [&](const std::optional<WorkflowMap>& map, bool input) {
        if (!map)
          return;
        for (const auto& [name, field] : map->value) {
          if (!field.text.empty() && AsciiDigit(field.text.front())) {
            if (!input && (name == "VERSION" || name.ends_with("_VERSION"))) {
              fault(field.line, "a version in the environment");
            } else if (input && name.ends_with("-version")) {
              fault(field.line, "a version of a language");
            }
          }
          value(field.text, field.line);
        }
      };
      const auto uses = [&](const std::optional<WorkflowScalar>& field) {
        if (!field || field->text.starts_with("$/"))
          return;
        const std::string_view target = field->text;
        const auto at = target.rfind('@');
        if (at == target.npos || !WorkflowHex(target.substr(at + 1), 40)) {
          fault(field->line, "an action without the commit of its release");
          return;
        }
        const auto repo = target.substr(0, target.find('/', target.find('/') + 1)).substr(0, at);
        if (commits.emplace(repo, target.substr(at + 1)).first->second != target.substr(at + 1)) {
          fault(field->line, "another version of " + std::string(repo));
        }
        if (workflow && repo == "actions/setup-python") {
          fault(field->line, "Python set up by hand");
        }
      };
      const auto image = [&](const std::optional<WorkflowScalar>& scalar) {
        if (
          !scalar || scalar->text.starts_with("${{") || scalar->text.starts_with("scfa-") ||
          scalar->text == "scratch" || scalar->text == "Dockerfile"
        ) {
          return;
        }
        constexpr std::array copies{"ubuntu:", "debian:", "alpine:", "redis:"};
        const bool copied = std::ranges::any_of(copies, [&](std::string_view prefix) {
          return scalar->text.starts_with(prefix);
        });
        if (!(copied ? pins.copiedImages : pins.images).contains(scalar->text)) {
          fault(scalar->line, "an image: " + scalar->text);
        }
      };
      fields(file.env, false);
      fields(file.defaults, true);
      image(file.actionImage);
      for (const WorkflowTrigger& trigger : file.triggers)
        fields(trigger.defaults, true);
      for (const WorkflowJob& job : file.jobs) {
        fields(job.env, false);
        uses(job.uses);
        if (job.container)
          image(job.container->image);
        for (const WorkflowContainer& service : job.services)
          image(service.image);
      }
      bool fetched = false;
      constexpr std::array allowedFetchers{
        ".github/workflows/nightly-release.yml", ".github/workflows/parity-prewarm.yml"
      };
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        fields(step.env, false);
        fields(step.inputs, true);
        uses(step.uses);
        VisitWorkflowCommands(step, [&](std::span<const Word> words) {
          const auto call = WorkflowArgument(words.front());
          const auto program = call.substr(call.find_last_of("/\\") + 1);
          const auto arg = [&](std::size_t i) {
            return i < words.size() ? WorkflowArgument(words[i]) : std::string_view{};
          };
          const int line = step.run->script.line;
          std::string text;
          for (const Word& word : words) {
            if (!text.empty())
              text += ' ';
            text += word.text;
            const auto token = WorkflowArgument(word);
            if (VersionedDownload(token) && !pins.urls.contains(token)) {
              fault(line, "a download in a version: " + std::string(token));
            }
          }
          value(text, line);
          const bool allowed = WorkflowMayWrite(rows, file.path, text);
          if (!allowed) {
            constexpr std::array system{"apt-get", "apt", "brew", "choco", "winget"};
            if (arg(1) == "install" && std::ranges::contains(system, program)) {
              fault(line, "packages of the system");
            }
            if (
              workflow &&
              (((program == "pip" || program == "pip3") && arg(1) == "install") ||
               ((program == "python" || program == "python3") && arg(1) == "-m" &&
                (arg(2) == "pip" || arg(2) == "pip3") && arg(3) == "install"))
            ) {
              fault(line, "packages of Python");
            }
            if (workflow && (program == "sdkmanager" || text.contains("llvmorg-"))) {
              fault(line, "an installation of LLVM or the NDK");
            }
            if (text.contains("SCFA_DEPENDENCIES_ONLY"))
              fault(line, "a list of dependencies");
          }
          if (NumericPackage(words, program))
            fault(line, "a package in a version, installed by hand");
          if (
            program == "rustup" &&
            (arg(1) == "default" || arg(1) == "update" || arg(1) == "toolchain" || arg(1) == "override") &&
            (arg(2) == "stable" || arg(2) == "beta" || arg(2) == "nightly" || arg(3) == "stable" || arg(3) == "beta" ||
             arg(3) == "nightly")
          ) {
            fault(line, "a release that moves");
          }
          const bool network = ((program == "curl" || program == "curl.exe" || program == "wget") &&
                                (text.contains("https:") || text.contains("http:") || text.contains('$') ||
                                 text.contains(" -o") || text.contains(" -O"))) ||
            program == "Invoke-WebRequest" || program == "Invoke-RestMethod" || program == "Start-BitsTransfer" ||
            (program == "git" && std::ranges::find(words, "clone", &Word::text) != words.end()) ||
            (program == "gh" && arg(1) == "release" && arg(2) == "download") ||
            (program == "docker" && arg(1) == "pull") || (program == "snap" && arg(1) == "install") || program == "npx";
          if (network && !fetched && !std::ranges::contains(allowedFetchers, file.path)) {
            fetched = true;
            fault(line, "a new place that downloads");
          }
          return false;
        });
      });
      VisitWorkflowCommentGroups(file, [&](const std::vector<WorkflowComment>& comments) {
        for (const auto& comment : comments) {
          for (const auto& version : VersionsIn(comment.text)) {
            if (NamedCompilerVersion(comment.text, version))
              fault(comment.line, "a compiler's version is written by hand");
          }
        }
      });
    }
    JudgeCopies(tree, faults);
    JudgeOptions(tree, faults);
  }
} // namespace architecture_check
