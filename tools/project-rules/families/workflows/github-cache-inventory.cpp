// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks which cache entries the workflows retain and how much space they reserve.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "github-cache-inventory.h"

#include <cstdint>
#include <set>

namespace architecture_check
{
  namespace
  {
    enum class CacheMode
    {
      Missing,
      Invalid,
      None,
      Read,
      Write,
    };

    CacheMode ModeOf(
      const std::optional<WorkflowScalar>& value
    )
    {
      if (!value) {
        return CacheMode::Missing;
      }
      if (value->quote == 0) {
        if (value->text == "none") {
          return CacheMode::None;
        }
        if (value->text == "read") {
          return CacheMode::Read;
        }
        if (value->text == "write") {
          return CacheMode::Write;
        }
      }
      return CacheMode::Invalid;
    }

    // Only the project's declared cache-writing events may start a job in write mode.
    std::string_view OtherCacheEvent(
      const WorkflowFile& file
    )
    {
      constexpr std::array<std::string_view, 4> allowed{"push", "pull_request", "schedule", "workflow_dispatch"};
      if (file.triggers.empty()) {
        return "an event that this rule cannot read";
      }
      for (const auto& trigger : file.triggers) {
        if (!std::ranges::contains(allowed, trigger.event.text)) {
          return trigger.event.text;
        }
      }
      return {};
    }

    constexpr std::string_view kWorkflowFolder = ".github/workflows/";
    constexpr std::string_view kReplacedEntries = ".github/actions/replaced-entries";
    constexpr std::string_view kReplacedEntriesRun = ".github/workflows/cache-entries.yml";
    constexpr std::uint64_t kCacheMegabytes = 10240;

    bool DeletesReplaced(
      const WorkflowStep& step
    )
    {
      return LocalWorkflowAction(step) == kReplacedEntries;
    }

    std::string_view SavedPrefix(
      const WorkflowStep& step
    )
    {
      const auto* key = StepInput(step, "key");
      return CacheKeyPrefix(key ? std::string_view(key->text) : std::string_view{});
    }

    /** What is saved by each workflow, by its path, and by each action of ours, by its folder. */
    using SavedPrefixes = std::map<std::string_view, std::set<std::string_view>>;

    bool SavesPrefix(
      const WorkflowStep& step,
      std::string_view prefix,
      const SavedPrefixes& saved
    )
    {
      if (SavesCache(step)) {
        return SavedPrefix(step) == prefix;
      }
      const auto action = saved.find(LocalWorkflowAction(step));
      return action != saved.end() && action->second.contains(prefix);
    }

    SavedPrefixes ReadSavedPrefixes(
      std::span<const WorkflowFile> files
    )
    {
      SavedPrefixes saved;
      // An action can use another one that is read behind it.
      for (bool grown = true; grown;) {
        grown = false;
        for (const auto& file : files) {
          const std::string_view path = file.path;
          if (!path.starts_with(".github/")) {
            continue;
          }
          auto& own = saved[file.kind == WorkflowKind::Action ? path.substr(0, path.rfind('/')) : path];
          const auto before = own.size();
          VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
            if (SavesCache(step)) {
              own.insert(SavedPrefix(step));
            } else if (const auto action = saved.find(LocalWorkflowAction(step)); action != saved.end()) {
              const auto through = action->second;
              own.insert(through.begin(), through.end());
            }
          });
          grown = grown || own.size() != before;
        }
      }
      return saved;
    }

    /** The names of the workflows behind whose runs the replaced entries are deleted. */
    std::span<const WorkflowScalar> RunsWithReplacedEntriesDeleted(
      const WorkflowFile* file
    )
    {
      if (!file || std::ranges::none_of(file->jobs, [](const WorkflowJob& job) {
        return std::ranges::any_of(job.steps, DeletesReplaced);
      })) {
        return {};
      }
      const auto* trigger = TriggerOf(*file, "workflow_run");
      return trigger && trigger->workflows ? std::span<const WorkflowScalar>(trigger->workflows->value)
                                           : std::span<const WorkflowScalar>{};
    }

    /** Whether `step` deletes under the same condition as the save, and for the same key before it. */
    bool DeletesForSave(
      const WorkflowStep& step,
      const WorkflowStep& save,
      bool beforeSave
    )
    {
      const auto condition = [](const WorkflowStep& of) {
        return of.condition ? std::string_view(of.condition->words.text) : std::string_view{};
      };
      if (!DeletesReplaced(step) || condition(step) != condition(save)) {
        return false;
      }
      const auto* key = StepInput(save, "key");
      const auto* replacing = StepInput(step, "key-about-to-be-saved");
      return beforeSave ? key && replacing && key->text == replacing->text : true;
    }

    /** The jobs that save a row with TWICE delete the old entry themselves, beside the save: with 0 before it. */
    void JudgeDeletionBesideSave(
      const WorkflowFile& file,
      const WorkflowCacheStore& store,
      const SavedPrefixes& saved,
      Faults& faults
    )
    {
      const bool beforeSave = *store.twice == 0;
      for (const auto& job : file.jobs) {
        for (std::size_t at = 0; at < job.steps.size(); ++at) {
          const auto& save = job.steps[at];
          if (!SavesPrefix(save, store.prefix, saved)) {
            continue;
          }
          const auto beside = beforeSave ? at - 1 : at + 1; // before the first step there is none either
          if (beside < job.steps.size() && DeletesForSave(job.steps[beside], save, beforeSave)) {
            continue;
          }
          faults.push_back(
            {std::string(CacheStores::id),
             file.path,
             save.uses->line,
             {},
             "no step deletes the old entry of " + store.prefix + " right " + (beforeSave ? "before" : "behind") +
               " its save",
             beforeSave ? "Use replaced-entries there, with the condition of the save and its key-about-to-be-saved."
                        : "Use replaced-entries there, with the condition of the save."}
          );
        }
      }
    }
  } // namespace

  void CacheStores::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto tell = [&](std::string_view file, int line, std::string found, std::string next) {
      faults.push_back({std::string(id), std::string(file), line, {}, std::move(found), std::move(next)});
    };
    std::map<std::string_view, const WorkflowCacheStoreRow*> rows;
    std::uint64_t total = 0;
    int roomForNew = 0;
    for (const auto& row : tree.cacheStores) {
      if (!row.store || !rows.try_emplace(row.store->prefix, &row).second) {
        tell(kCacheStores, row.line, "not a row of its own: " + row.text, "Write it as the others");
        continue;
      }
      const auto& store = *row.store;
      if (store.twice > store.megabytes) {
        tell(kCacheStores, row.line, "more of " + store.prefix + " lies there twice than once", "Lower TWICE to MOST");
      }
      total += static_cast<std::uint64_t>(store.megabytes);
      roomForNew = std::max(roomForNew, store.RoomForNew());
    }
    // The largest new entries lie there beside the old ones until these are deleted.
    total += static_cast<std::uint64_t>(roomForNew);
    if (total > kCacheMegabytes) {
      tell(kCacheStores, 1, "its rows take " + std::to_string(total) + " MB", "Keep no more than 10 GB in the cache");
    }

    std::map<std::string_view, const WorkflowFile*> workflows;
    std::set<std::string_view> savedSomewhere;
    for (const auto& file : tree.files) {
      if (!file.path.starts_with(".github/")) {
        continue;
      }
      if (file.kind == WorkflowKind::Workflow) {
        workflows.emplace(file.path, &file);
      }
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        if (!SavesCache(step)) {
          return;
        }
        const auto prefix = SavedPrefix(step);
        savedSomewhere.insert(prefix);
        if (!rows.contains(prefix)) {
          tell(
            file.path, step.uses->line, std::string(prefix) + " has no row", "Add it to " + std::string(kCacheStores)
          );
        }
      });
    }

    const auto saved = ReadSavedPrefixes(tree.files);
    const auto deletingRun = workflows.find(kReplacedEntriesRun);
    const auto* deletes = deletingRun == workflows.end() ? nullptr : deletingRun->second;
    const auto watched = RunsWithReplacedEntriesDeleted(deletes);
    std::set<std::string_view> notWatched;
    for (const auto& [prefix, row] : rows) {
      if (!savedSomewhere.contains(prefix)) {
        tell(kCacheStores, row->line, "no step saves " + std::string(prefix), "Take the row out");
        continue;
      }
      const auto& store = *row->store;
      std::set<std::string_view> savers;
      std::string names;
      for (const auto& [path, file] : workflows) {
        if (!saved.at(path).contains(prefix)) {
          continue;
        }
        const auto name = path.substr(kWorkflowFolder.size());
        savers.insert(name);
        names += ' ' + std::string(name);
        if (!store.replaced) {
          continue;
        }
        if (store.twice) {
          JudgeDeletionBesideSave(*file, store, saved, faults);
          continue;
        }
        const std::string_view title = file->name ? file->name->text : file->path;
        const bool deletesItself = std::ranges::any_of(file->jobs, [](const WorkflowJob& job) {
          return std::ranges::any_of(job.steps, DeletesReplaced);
        });
        if (
          !deletesItself && !std::ranges::contains(watched, title, &WorkflowScalar::text) &&
          notWatched.insert(path).second
        ) {
          const auto* trigger = deletes ? TriggerOf(*deletes, "workflow_run") : nullptr;
          tell(
            kReplacedEntriesRun,
            trigger ? trigger->event.line : 1,
            "nothing deletes what " + std::string(title) + " replaced",
            "Name it behind `workflow_run: workflows:`."
          );
        }
      }
      if (savers != std::set<std::string_view>(store.writers.begin(), store.writers.end())) {
        tell(
          kCacheStores,
          row->line,
          "the row of " + std::string(prefix) + " names other workflows than save it",
          "Write behind WRITER:" + (names.empty() ? " none, as no workflow uses the action that saves it" : names)
        );
      }
    }
  }

  void WorkflowCacheModes::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    std::set<std::string_view> restoringActions;
    for (const auto& file : tree.files) {
      if (
        file.kind == WorkflowKind::Action && file.path.starts_with(".github/actions/") &&
        std::ranges::any_of(file.steps, RestoresCache)
      ) {
        restoringActions.insert(std::string_view(file.path).substr(0, file.path.rfind('/')));
      }
    }
    for (const auto& file : tree.files) {
      if (file.kind != WorkflowKind::Workflow) {
        continue;
      }
      const auto tell = [&](int line, std::string found, const char* next) {
        faults.push_back({std::string(id), file.path, line, {}, std::move(found), next});
      };
      const auto checkedMode = [&](const std::optional<WorkflowScalar>& value) {
        const auto mode = ModeOf(value);
        if (mode == CacheMode::Invalid) {
          const auto text = value->quote ? value->quote + value->text + value->quote : value->text;
          tell(value->line, "it has the cache mode \"" + text + "\"", "Write read, write or none, without quotes.");
        }
        return mode;
      };
      const auto rootMode = checkedMode(file.cacheMode);
      bool touches = false;
      for (const auto& job : file.jobs) {
        const auto jobMode = checkedMode(job.cacheMode);
        const auto mode = jobMode == CacheMode::Missing ? rootMode : jobMode;
        const bool reads = std::ranges::any_of(job.steps, [&](const WorkflowStep& step) {
          return RestoresCache(step) || restoringActions.contains(LocalWorkflowAction(step));
        });
        const bool saves = std::ranges::any_of(job.steps, SavesCache);
        touches = touches || reads || saves;
        const auto tellJob = [&](std::string found, const char* next) {
          tell(job.id.line, "job " + job.id.text + " " + found, next);
        };
        if (saves && mode != CacheMode::Write) {
          tellJob("saves in the cache without the right to", "Give it cache-mode: write.");
        }
        if (reads && mode == CacheMode::None) {
          tellJob("reads the cache without the right to", "Give it cache-mode: read.");
        }
        if (mode != CacheMode::Write) {
          continue;
        }
        if (!saves) {
          tellJob("may write the cache and does not save", "Take cache-mode: write away from it.");
        }
        if (std::ranges::any_of(job.steps, [](const WorkflowStep& step) {
          return StepInput(step, "ref");
        })) {
          tellJob("may write the cache and names a commit", "Let it take the commit of its run.");
        }
        if (const auto event = OtherCacheEvent(file); !event.empty()) {
          tellJob("may write the cache in a run by " + std::string(event), "Save in a run by a push or a schedule.");
        }
      }
      if (file.jobs.empty()) {
        tell(1, "its jobs stand in a form that this rule cannot read", "Name each job under jobs.");
      }
      if (rootMode == CacheMode::Missing) {
        tell(1, "it states no cache mode", "Write cache-mode: read, or none where no job touches the cache.");
      } else if (rootMode == CacheMode::Write) {
        tell(file.cacheMode->line, "it lets every job write the cache", "Write cache-mode: read at the top.");
      } else if (rootMode != (touches ? CacheMode::Read : CacheMode::None)) {
        tell(file.cacheMode->line, "its cache mode does not fit its jobs", "Match cache-mode to what its jobs do.");
      }
    }
  }
} // namespace architecture_check
