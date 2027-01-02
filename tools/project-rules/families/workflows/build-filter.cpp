// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Compares a workflow's path filters with the build files it reads.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "build-filter.h"

#include "../build/build-input.h"
#include "started-commands.h"
#include "paths.h"

#include <map>
#include <set>

namespace architecture_check
{
  namespace
  {
    using CMakeFiles = std::map<std::string, Commands>;

    constexpr std::string_view kSwitches = "docs/reference/SWITCHES.md";
    constexpr std::string_view kLogo = "docs/images/logo.png";
    constexpr std::string_view kX87 = ".github/workflows/x87-reference.yml";

    struct BuildReads
    {
      std::set<std::string> scripts;
      std::set<std::string> parts;
      bool configures = false;
      bool callsAction = false;
      bool posixClient = false;
    };

    std::string IncludePath(
      std::string_view file,
      std::string_view word
    )
    {
      if (!word.starts_with("${")) {
        return Normal(std::string(word));
      }
      const auto slash = word.find("}/");
      if (slash == word.npos || word.substr(slash + 2).contains('$')) {
        return {};
      }
      const auto root =
        word.substr(0, slash).ends_with("_LIST_DIR") ? file.substr(0, file.rfind('/') + 1) : std::string_view{};
      return Normal(std::string(root) + std::string(word.substr(slash + 2)));
    }

    void CollectCommands(
      const WorkflowStep& step,
      BuildReads& reads
    )
    {
      VisitWorkflowCommands(step, [&](std::span<const Word> words) {
        if (IsScfaCheck(words)) {
          const auto part = WorkflowArgument(words[2]);
          reads.parts.insert("cmake/launch/checks/" + std::string(part) + ".cmake");
        } else if (words.size() >= 2 && IsScfaCommand(words.front())) {
          const auto command = WorkflowArgument(words[1]);
          reads.configures |= command == "build" || command == "test";
        }
        if (words.front().text == "cmake" || words.front().text == "cmake.exe") {
          const auto option = std::ranges::find(words, "-P", &Word::text);
          if (option != words.end() && option + 1 != words.end()) {
            const auto path = WorkflowArgument(*(option + 1));
            if (path.starts_with("cmake/") && path.ends_with(".cmake")) {
              reads.scripts.insert(Normal(std::string(path)));
            }
          }
        }
        return false;
      });
    }

    void FollowIncludes(
      const CMakeFiles& cmake,
      std::set<std::string>& scripts
    )
    {
      std::vector<std::string> pending(scripts.begin(), scripts.end());
      for (std::size_t at = 0; at < pending.size(); ++at) {
        const auto source = cmake.find(pending[at]);
        if (source == cmake.end()) {
          continue;
        }
        for (const auto& command : source->second) {
          if (command.name != "include" || command.words.empty()) {
            continue;
          }
          const auto path = IncludePath(source->first, command.words.front().text);
          if (path.ends_with(".cmake") && cmake.contains(path) && scripts.insert(path).second) {
            pending.push_back(path);
          }
        }
      }
    }

    BuildReads ReadInputs(
      const WorkflowFile& file,
      const WorkflowTree& tree
    )
    {
      BuildReads reads;
      std::set<std::string> actions;
      std::vector<const WorkflowFile*> pending{&file};
      for (std::size_t at = 0; at < pending.size(); ++at) {
        VisitWorkflowSteps(*pending[at], [&](const WorkflowStep& step) {
          CollectCommands(step, reads);
          const auto local = LocalWorkflowAction(step);
          if (!local.starts_with(".github/actions/")) {
            return;
          }
          reads.callsAction = true;
          const std::string folder = Normal(std::string(local)) + "/";
          if (!actions.insert(folder).second) {
            return;
          }
          for (const auto suffix : {"action.yml", "action.yaml"}) {
            const auto found = std::ranges::find(tree.files, folder + suffix, &WorkflowFile::path);
            if (found != tree.files.end()) {
              pending.push_back(&*found);
            }
          }
          for (auto cmake = tree.cmake.lower_bound(folder);
               cmake != tree.cmake.end() && cmake->first.starts_with(folder);
               ++cmake) {
            if (cmake->first.ends_with(".cmake")) {
              reads.scripts.insert(cmake->first);
            }
          }
        });
      }
      std::erase_if(reads.parts, [&](const std::string& part) {
        return !tree.cmake.contains(part);
      });
      for (const auto& part : reads.parts) {
        for (const auto& command : tree.cmake.at(part)) {
          reads.configures |=
            command.name == "scfa_check_configure" || std::ranges::any_of(command.words, [](const Word& word) {
            return word.text.ends_with("check-presets.cmake");
          });
          reads.posixClient |= std::ranges::contains(command.words, "-DSCFA_POSIX_CLIENT=ON", &Word::text);
        }
      }
      if (file.path == kX87) {
        // Its separate test compares the input list with the programs as configured.
        reads.scripts.clear();
      }
      if (!reads.parts.empty()) {
        reads.scripts.insert(reads.parts.begin(), reads.parts.end());
        reads.scripts.insert({"cmake/launch/commands/check.cmake", "cmake/launch/check-part.cmake"});
        if (file.path != kX87) {
          reads.scripts.insert("cmake/launch/scfa.cmake");
        }
      }
      if (file.path != kX87) {
        FollowIncludes(tree.cmake, reads.scripts);
      }
      if (file.path == ".github/workflows/check-files.yml") {
        reads.configures = false; // It already runs on every pull request.
      }
      return reads;
    }

    std::set<std::string> BuildDocuments(
      const CMakeFiles& cmake
    )
    {
      std::set<std::string> docs;
      for (const auto& [file, commands] : cmake) {
        if (file != "CMakeLists.txt" && (!file.starts_with("cmake/") || file.contains("/launch/"))) {
          continue;
        }
        for (const auto& command : commands) {
          for (const auto& word : command.words) {
            if (const auto start = word.text.find("}/docs/"); start != word.text.npos) {
              docs.insert(word.text.substr(start + 2));
            }
          }
        }
      }
      return docs;
    }

    std::set<std::string> GivenToTests(
      const CMakeFiles& cmake
    )
    {
      std::set<std::string> given;
      for (const auto& entry : cmake) {
        for (const auto& command : entry.second) {
          if (command.name != "target_compile_definitions") {
            continue;
          }
          for (const auto& word : command.words) {
            std::string_view marker;
            if (word.text.contains("${PROJECT_SOURCE_DIR}/")) {
              marker = "${PROJECT_SOURCE_DIR}/";
            } else if (word.text.contains("${CMAKE_SOURCE_DIR}/")) {
              marker = "${CMAKE_SOURCE_DIR}/";
            } else {
              continue;
            }
            std::string path = word.text.substr(word.text.find(marker) + marker.size());
            const auto end = std::min(path.find('"'), path.find('$'));
            if (end != std::string::npos) {
              path.erase(end);
            }
            path.erase(path.find_last_not_of('\\') + 1);
            if (!path.empty()) {
              given.insert(Normal(path));
            }
          }
        }
      }
      return given;
    }

    bool IsFolderPath(
      const WorkflowTree& tree,
      const std::string& path
    )
    {
      return std::ranges::any_of(tree.names, [&](const std::string& name) {
        return name.starts_with(path + "/");
      });
    }
  } // namespace

  void WorkflowBuildFilter::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto docs = BuildDocuments(tree.cmake);
    const auto tell = [&](std::string_view file, int line, std::string found, std::string next) {
      faults.push_back({std::string(id), std::string(file), line, {}, std::move(found), std::move(next)});
    };
    if (!docs.contains(std::string(kSwitches))) {
      tell(
        "cmake/engine/build-info.cmake",
        1,
        "this rule no longer sees SWITCHES.md",
        "Check how the build names its documentation inputs."
      );
    }
    const auto given = GivenToTests(tree.cmake);
    std::map<std::string, std::string> opened;
    std::set<std::string> unread;
    for (const auto& [path, fact] : tree.opens) {
      if (path.starts_with("tests/launch/") || path.starts_with("tools/project-rules/")) {
        continue;
      }
      for (const auto& file : fact.opened) {
        opened.emplace(file, path);
      }
      if (fact.unread) {
        unread.insert(path);
      }
    }
    for (const std::string& path : unread) {
      tell(path, 1, "it uses SCFA_SOURCE_DIR without a path behind it", "Write the path as text right behind it.");
    }
    for (const auto& [path, who] : opened) {
      if (!tree.names.contains(path) && !IsFolderPath(tree, path)) {
        tell(who, 1, "it opens " + path + ", which is not there", "Name the file by the path that it has now.");
      }
    }
    for (const auto& file : tree.files) {
      if (
        file.kind != WorkflowKind::Workflow || std::ranges::none_of(file.triggers, [](const WorkflowTrigger& trigger) {
        return trigger.paths || trigger.pathsIgnore;
      })
      ) {
        continue;
      }
      const auto reads = ReadInputs(file, tree);
      std::vector<std::string_view> folders;
      if (reads.configures && file.path != kX87) {
        folders.insert(folders.end(), {"cmake/", "tools/project-rules/"});
      }
      if (reads.callsAction) {
        folders.push_back(".github/actions/");
      }
      std::set<std::string> wanted;
      if (file.path == settings) {
        for (const auto& [path, commands] : tree.cmake) {
          if (path.ends_with("CMakeLists.txt")) {
            wanted.insert(path);
          }
        }
      } else if (reads.configures) {
        wanted = {"CMakeLists.txt", "CMakePresets.json"};
        wanted.insert(given.begin(), given.end());
        if (file.path != ".github/workflows/net-compat.yml") {
          wanted.insert(docs.begin(), docs.end());
          wanted.insert({".gitmodules", "dependencies/zlib", "dependencies/patches/x.patch"});
        }
        if (std::ranges::any_of(file.jobs, [](const WorkflowJob& job) {
          return job.runner && job.runner->labels &&
            std::ranges::any_of(job.runner->labels->value, [](const WorkflowScalar& label) {
            return label.text.starts_with("windows");
          });
        })) {
          wanted.insert("cmake/tests/core.cmake");
        }
        if (
          file.path == ".github/workflows/macos-vulkan.yml" || file.path == ".github/workflows/windows-commands.yml"
        ) {
          wanted.erase(std::string(kSwitches)); // These programs do without the build-info step.
        }
        if (!reads.posixClient && file.path != ".github/workflows/android-client.yml") {
          wanted.erase(std::string(kLogo));
        }
      }
      for (const auto& trigger : file.triggers) {
        if (trigger.pathsIgnore) {
          tell(file.path, trigger.pathsIgnore->line, "it uses paths-ignore", "List the required paths under paths.");
        }
        if (!trigger.paths) {
          continue;
        }
        const auto& filter = *trigger.paths;
        if (!folders.empty() && std::ranges::any_of(filter.value, [](const auto& entry) {
          return entry.text.starts_with('!');
        })) {
          tell(
            file.path, filter.line, "it takes files out again", "Keep the required folders without negative patterns."
          );
        }
        for (const auto folder : folders) {
          const auto pattern = std::string(folder) + "**";
          if (!std::ranges::contains(filter.value, pattern, &WorkflowScalar::text)) {
            tell(
              file.path,
              filter.line,
              "it leaves out a part of " + std::string(folder),
              "Add " + pattern + " under paths."
            );
          }
        }
        for (const auto& script : reads.scripts) {
          if (!WorkflowFilterReaches(trigger, script)) {
            tell(file.path, filter.line, "its filter leaves out what it runs, " + script, "Add it under paths.");
          }
        }
        for (const auto& path : wanted) {
          if (!WorkflowFilterReaches(trigger, path)) {
            tell(file.path, filter.line, "its filter leaves out " + path, "Add it under paths.");
          }
        }
        if (reads.configures) {
          for (const auto& [path, who] : opened) {
            const bool folder = IsFolderPath(tree, path);
            if (!WorkflowFilterReaches(trigger, folder ? path + "/x" : path)) {
              tell(
                file.path,
                filter.line,
                "its filter leaves out " + path + (folder ? "/**" : "") + ", which a test opens: " + who,
                "Add it under paths."
              );
            }
          }
        }
      }
    }
  }
} // namespace architecture_check
