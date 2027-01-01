// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Compares decoded cache steps and the retention job's keys.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "cache-keys.h"

#include "github-cache-inventory.h"
#include "conditions.h"

#include <ranges>

namespace architecture_check
{
  namespace
  {
    constexpr std::string_view kSpaces = " \t\r\n";

    std::string_view Trim(
      std::string_view value
    )
    {
      const auto start = value.find_first_not_of(kSpaces);
      return start == value.npos ? std::string_view{}
                                 : value.substr(start, value.find_last_not_of(kSpaces) - start + 1);
    }

    /** Whether the step runs on the default branch alone, and after a question for the event. */
    bool HasDefaultBranchGuard(
      const WorkflowExpression& condition
    )
    {
      return Requires(
               condition,
               [](const WorkflowExpression& part) {
        return Spelled(part) == "(github.ref == format('refs/heads/{0}', github.event.repository.default_branch))";
      }
             ) &&
        Requires(condition, [](const WorkflowExpression& part) {
        return part.kind == ExpressionKind::Call && part.text == "contains";
      });
    }

    std::string Formula(
      std::string_view key
    )
    {
      std::string formula;
      for (auto start = key.find("${{"); start != key.npos; start = key.find("${{")) {
        const auto end = key.find("}}", start + 3);
        if (end == key.npos) {
          break;
        }
        formula += key.substr(0, start);
        const auto expression = Trim(key.substr(start + 3, end - start - 3));
        if (expression == "env.LLVM_VERSION") {
          // The Windows nightly exports the same tool version that the other jobs read from the tools action.
          formula += "steps.tools.outputs.windows-llvm";
        } else {
          formula += expression;
        }
        key.remove_prefix(end + 2);
        formula += '\0';
      }
      formula += key;
      return formula;
    }

    std::vector<std::string_view> CachePaths(
      std::string_view value
    )
    {
      std::vector<std::string_view> paths;
      for (const auto range : std::views::split(value, '\n')) {
        if (const auto path = Trim(std::string_view(range)); !path.empty()) {
          paths.push_back(path);
        }
      }
      return paths;
    }

    bool StoresBuildOutput(
      std::string_view path
    )
    {
      path = Trim(path);
      if (path.starts_with("${{")) {
        const auto end = path.find("}}/");
        if (end != path.npos && Trim(path.substr(3, end - 3)) == "github.workspace") {
          path.remove_prefix(end + 3);
        }
      }
      if (path.starts_with("./")) {
        path.remove_prefix(2);
      }
      return path == "build" || path.starts_with("build/");
    }

    struct CacheEntry
    {
      std::string_view file;
      std::string_view key;
      std::vector<std::string_view> paths;
    };

    using CacheEntries = std::map<std::string_view, CacheEntry>;

    void Tell(
      Faults& faults,
      std::string_view file,
      int line,
      std::string found,
      std::string next
    )
    {
      faults.push_back(
        {std::string(WorkflowCacheKeys::id), std::string(file), line, {}, std::move(found), std::move(next)}
      );
    }

    void CompareKeptKeys(
      const WorkflowFile& file,
      const CacheEntries& entries,
      std::span<const std::string> lineEndings,
      Faults& faults
    )
    {
      std::size_t count = 0;
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        if (!step.env) {
          return;
        }
        const auto kept = step.env->value.find("KEPT");
        if (kept == step.env->value.end()) {
          return;
        }
        for (const auto range : std::views::split(std::string_view(kept->second.text), '\n')) {
          const auto row = Trim(std::string_view(range));
          if (row.empty()) {
            continue;
          }
          ++count;
          const auto split = row.find_first_of(kSpaces);
          const auto kind = row.substr(0, split);
          const auto key = split == row.npos ? std::string_view{} : Trim(row.substr(split));
          const auto saved = entries.find(CacheKeyPrefix(key));
          if (
            key.empty() || !key.starts_with(kind) || saved == entries.end() ||
            Formula(key) != Formula(saved->second.key)
          ) {
            Tell(
              faults,
              file.path,
              kept->second.line,
              "it keeps " + std::string(key) + ", which no step saves",
              "Write the key as the step does."
            );
          }
          if (!key.starts_with("windows-")) {
            continue;
          }
          for (auto start = key.find('\''); start != key.npos;) {
            const auto end = key.find('\'', start + 1);
            if (end == key.npos) {
              break;
            }
            const auto path = key.substr(start + 1, end - start - 1);
            if (!path.empty() && !path.contains('*') && !std::ranges::contains(lineEndings, path)) {
              Tell(
                faults,
                kCacheAttributes,
                1,
                std::string(path) + " has other line ends on Windows",
                "Give the file text eol=lf."
              );
            }
            start = key.find('\'', end + 1);
          }
        }
      });
      if (count < 4) {
        Tell(
          faults, file.path, 1, "this rule no longer sees which entries it keeps", "Name each retained key in KEPT."
        );
      }
    }
  } // namespace

  void WorkflowCacheKeys::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    CacheEntries entries;
    bool foundSave = false;
    for (const auto& file : tree.files) {
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        const std::string_view uses = step.uses ? step.uses->text : std::string_view{};
        const auto* cache = StepInput(step, "cache");
        if (uses.starts_with("actions/setup-go@") && (!cache || cache->text != "false")) {
          Tell(
            faults, file.path, step.uses->line, "actions/setup-go saves in the cache itself", "Give it cache: false."
          );
        }
        if (file.path == action || file.path == ".github/actions/save-cache/action.yaml") {
          foundSave |= uses.starts_with("actions/cache/save@");
          if (!step.condition || !HasDefaultBranchGuard(step.condition->expression)) {
            Tell(
              faults,
              file.path,
              step.line,
              "a step runs on another branch than the default one",
              "Give each step the default branch and event conditions."
            );
          }
          return;
        }
        const bool directSave = uses.starts_with("actions/cache/save@") || uses.starts_with("actions/cache@");
        if (directSave) {
          Tell(
            faults,
            file.path,
            step.uses->line,
            "it saves in the cache itself",
            "Use the save-cache action to save and actions/cache/restore to read."
          );
        }
        if (!directSave && !SavesCache(step) && !RestoresCache(step)) {
          return;
        }
        const auto* pathInput = StepInput(step, "path");
        const auto paths = pathInput ? CachePaths(pathInput->text) : std::vector<std::string_view>{};
        if (std::ranges::any_of(paths, StoresBuildOutput)) {
          Tell(
            faults, file.path, pathInput->line, "it stores what the build made", "Build it in the run that tests it."
          );
        }
        const auto* keyInput = StepInput(step, "key");
        if (!keyInput) {
          return;
        }
        const std::string_view key = keyInput->text;
        const auto prefix = CacheKeyPrefix(key);
        const auto [known, fresh] = entries.try_emplace(prefix, CacheEntry{file.path, key, paths});
        if (fresh) {
          return;
        }
        const auto& first = known->second;
        if (paths != first.paths) {
          Tell(
            faults,
            file.path,
            pathInput ? pathInput->line : step.line,
            "the paths of " + std::string(prefix) + " are not those in " + std::string(first.file),
            "Write the same paths in the same order."
          );
        }
        if (key.contains("hashFiles(") && Formula(key) != Formula(first.key)) {
          Tell(
            faults,
            file.path,
            keyInput->line,
            "the key of " + std::string(prefix) + " is " + std::string(key) + ", and in " + std::string(first.file) +
              " " + std::string(first.key),
            "Write the same formula for the same content."
          );
        }
      });
    }
    if (!foundSave) {
      Tell(faults, action, 1, "there is no default-branch cache save step", "Keep the shared save-cache action.");
    }
    if (entries.size() < 5) {
      Tell(
        faults, action, 1, "this rule no longer sees the entries of the cache", "Check the cache steps and their keys."
      );
    }
    if (const auto tidy = std::ranges::find(tree.files, downloads, &WorkflowFile::path); tidy != tree.files.end()) {
      CompareKeptKeys(*tidy, entries, tree.cacheLineEndings, faults);
    }
  }
} // namespace architecture_check
