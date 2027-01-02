// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks retired command names and missing launch files in GitHub Actions facts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "entry-paths.h"

#include "../build/build-input.h"
#include "started-commands.h"

namespace architecture_check
{
  namespace
  {
    bool Retired(
      std::string_view path
    )
    {
      const auto split = path.rfind('/');
      const auto name = path.substr(split + 1);
      const auto parent = split == path.npos ? std::string_view{} : path.substr(0, split);
      if (std::ranges::contains(WorkflowEntryPaths::retiredNames, name)) {
        return true;
      }
      return path != "cmake/launch/scfa.cmake" && !path.ends_with("/cmake/launch/scfa.cmake") &&
        (parent == "launch" || parent.ends_with("/launch")) &&
        (name == "scfa" || name == "scfa-re" || name == "scfa.cmd" || name == "scfa.cmake");
    }

    bool IsPlatformLauncher(
      std::string_view path
    )
    {
      constexpr std::array folders{"launch/linux/", "launch/macos/", "launch/windows/"};
      return path.find_first_of("*?[]") == path.npos &&
        std::ranges::any_of(
               folders,
               [&](std::string_view folder) {
        return path.starts_with(folder) && !path.substr(folder.size()).contains('/');
      }
        ) &&
        (path.ends_with(".cmd") || path.ends_with(".command") || path.ends_with(".sh"));
    }

    bool MissingScript(
      const WorkflowTree& tree,
      std::string_view file,
      std::string_view script
    )
    {
      if (script.find_first_of("*?[]") != script.npos) {
        return false;
      }
      const auto path = Normal(std::string(script));
      if (path.starts_with("tmp/") || path.starts_with("build/")) {
        return false;
      }
      const auto& sources = tree.entrySources.scriptPaths;
      const std::string folder(file.substr(0, file.rfind('/') + 1));
      constexpr std::array relative{
        "$GITHUB_ACTION_PATH/", "$env:GITHUB_ACTION_PATH/", "$PSScriptRoot/", "$here/", "%~dp0"
      };
      for (const std::string_view prefix : relative) {
        if (script.starts_with(prefix)) {
          return !sources.contains(Normal(folder + std::string(script.substr(prefix.size()))));
        }
      }
      if (sources.contains(path) || sources.contains(Normal(folder + path))) {
        return false;
      }
      if (script.starts_with('/') || script.contains('$') || (script.size() > 2 && script[1] == ':')) {
        const auto variable = script.rfind('$');
        const auto tail = variable == script.npos ? script : script.substr(variable);
        const auto slash = tail.find('/');
        if (slash == tail.npos) {
          return false; // the filename itself comes from the shell
        }
        const auto suffix = "/" + Normal(std::string(tail.substr(slash)));
        return std::ranges::none_of(sources, [&](const std::string& source) {
          const auto rooted = "/" + source;
          return suffix.ends_with(rooted) || rooted.ends_with(suffix);
        });
      }
      return true;
    }

    void VisitPathValues(
      const WorkflowFile& file,
      const auto& visit
    )
    {
      const auto scalar = [&](const std::optional<WorkflowScalar>& value) {
        if (value) {
          visit(value->text, value->line);
        }
      };
      const auto fields = [&](const std::optional<WorkflowMap>& map) {
        if (map) {
          for (const auto& [name, value] : map->value) {
            visit(value.text, value.line);
          }
        }
      };
      for (const auto& trigger : file.triggers) {
        for (const auto* filter : {&trigger.paths, &trigger.pathsIgnore}) {
          if (*filter) {
            for (const auto& item : (*filter)->value) {
              visit(item.text, item.line);
            }
          }
        }
      }
      fields(file.env);
      for (const auto& job : file.jobs) {
        if (job.condition) {
          scalar(job.condition->words);
        }
        scalar(job.uses);
        fields(job.env);
      }
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        if (step.condition) {
          scalar(step.condition->words);
        }
        scalar(step.uses);
        scalar(step.workingDirectory);
        fields(step.inputs);
        fields(step.env);
        if (step.run) {
          for (const auto& script : step.run->commands) {
            for (const auto& word : script.words) {
              visit(word.text, step.run->script.line);
            }
          }
          VisitWorkflowCommands(step, [&](std::span<const Word> words) {
            const auto call = WorkflowArgument(words.front());
            if (call.substr(call.find_last_of("/\\") + 1) == "scfa-re") {
              std::string path(call);
              std::ranges::replace(path, '\\', '/');
              if (!Retired(Normal(path))) {
                visit(call, step.run->script.line, true);
              }
            }
            return false;
          });
        }
      });
    }
  } // namespace

  void WorkflowEntryPaths::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    constexpr std::string_view delimiters = " \t\r\n'\"`(){},;|&=";
    for (const auto& file : tree.files) {
      VisitPathValues(file, [&](std::string_view value, int line, bool retiredCommand = false) {
        for (auto begin = value.find_first_not_of(delimiters); begin != value.npos;
             begin = value.find_first_not_of(delimiters)) {
          value.remove_prefix(begin);
          const auto token = value.substr(0, value.find_first_of(delimiters));
          value.remove_prefix(token.size());
          if (
            (!token.contains("launch") && !token.contains("scfa-re") && !WorkflowScriptPath(token)) ||
            token.contains("://")
          ) {
            continue;
          }
          std::string script(token);
          std::ranges::replace(script, '\\', '/');
          const auto path = Normal(script);
          std::string problem;
          if (retiredCommand || Retired(path)) {
            problem = "an earlier name or place of the command";
          } else if (IsPlatformLauncher(path) && !tree.entrySources.launchers.contains(path)) {
            problem = "which is not there";
          } else if (WorkflowScriptPath(token) && MissingScript(tree, file.path, script)) {
            problem = "which is not there";
          }
          if (!problem.empty()) {
            faults.push_back(
              {std::string(id),
               file.path,
               line,
               {},
               "it names " + path + ", " + problem,
               "Use the path of an existing script"}
            );
          }
        }
      });
    }
  }
} // namespace architecture_check
