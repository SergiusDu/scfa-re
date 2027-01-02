// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reuses source facts and findings and publishes one indivisible generation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "findings-between-checks.h"

#include "../readers/read-build-text.h"
#include "../families/build/build-input.h"
#include "source-bytes.h"

#include <fstream>
#include <future>
#include <random>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    struct StagingDirectory
    {
      std::filesystem::path path;

      ~StagingDirectory()
      {
        if (!path.empty()) {
          std::error_code ignored;
          std::filesystem::remove_all(path, ignored);
        }
      }
    };
  } // namespace

  Generation::Generation(
    std::filesystem::path store,
    const std::filesystem::path& program
  )
    : store_(std::move(store))
  {
    if (store_.empty()) {
      return;
    }
    previous_.open(store_, std::ios::binary);
    if (previous_) {
      pass_ = DecodePass(previous_);
    }
    programState_ = StateOfSource(program);
    if (pass_ && programState_ && pass_->programState == programState_) {
      program_ = pass_->program;
      return;
    }
    try {
      program_ = Digest(BytesOfSource(program));
    } catch (const std::runtime_error&) {
      store_.clear();
      return;
    }
    if (pass_ && pass_->program != program_) {
      pass_.reset();
    }
  }

  const SavedPass* Generation::Recall(
    const std::filesystem::path& root,
    std::string_view inventory,
    std::string_view today,
    std::size_t jobs,
    bool needsPage
  )
  {
    if (!pass_ || pass_->inventory != inventory || pass_->day != today || (needsPage && pass_->page.empty())) {
      return nullptr;
    }
    const std::span inputs(pass_->inputs);
    observed_.resize(inputs.size());
    const auto workers = std::max<std::size_t>(1, std::min(jobs, inputs.size()));
    const auto matches = [&](std::size_t worker) {
      const auto first = inputs.size() * worker / workers;
      const auto last = inputs.size() * (worker + 1) / workers;
      SourceObserver observer(root);
      bool same = true;
      for (std::size_t at = first; at < last; ++at) {
        const auto& entry = inputs[at];
        const auto state = observer.Read(entry.name, entry.state.has_value());
        same &= entry.kind != '?' && entry.kind == state.kind && entry.state == state.state;
        observed_[at] = state;
      }
      return same;
    };
    std::vector<std::future<bool>> checks;
    for (std::size_t worker = 1; worker < workers; ++worker) {
      checks.push_back(std::async(std::launch::async, matches, worker));
    }
    bool same = matches(0);
    for (auto& check : checks) {
      same &= check.get();
    }
    return same ? &*pass_ : nullptr;
  }

  const SourceObservation* Generation::Observation(
    std::string_view name
  ) const
  {
    if (!pass_ || observed_.empty()) {
      return nullptr;
    }
    const auto& inputs = pass_->inputs;
    const auto found = std::lower_bound(inputs.begin(), inputs.end(), name, [](const auto& input, auto path) {
      return input.name < path;
    });
    return found != inputs.end() && found->name == name ? &observed_[static_cast<std::size_t>(found - inputs.begin())]
                                                        : nullptr;
  }

  std::optional<char> Generation::ExistingKind(
    std::string_view name
  ) const
  {
    const auto state = Observation(name);
    if (state && state->kind != '?') {
      return state->kind;
    }
    return std::nullopt;
  }

  void Generation::LoadFacts()
  {
    if (pass_) {
      previousFacts_.resize(pass_->payloadSize);
      if (previous_.read(previousFacts_.data(), static_cast<std::streamsize>(previousFacts_.size()))) {
        data_ = DecodeGeneration(previousFacts_, program_);
      }
    }
    previous_.close();
  }

  std::string Generation::Read(
    const std::string& name,
    const std::filesystem::path& file
  )
  {
    const auto observed = Observation(name);
    const auto state = store_.empty() ? std::nullopt
      : observed && observed->state   ? observed->state
                                      : StateOfSource(file);
    if (state) {
      const std::scoped_lock lock(mutex_);
      if (const auto found = data_.sources.find(name); found != data_.sources.end() && found->second.state == state) {
        found->second.used = true;
        return found->second.text;
      }
    }

    auto text = BytesOfSource(file);
    const auto content = store_.empty() ? ContentDigest{} : Digest(text);
    std::erase(text, '\r');
    const auto after = state ? StateOfSource(file) : std::nullopt;
    if (state && after != state) {
      throw std::runtime_error(file.string() + " changed while it was read");
    }
    const std::scoped_lock lock(mutex_);
    ++reads_;
    if (!store_.empty()) {
      const auto [entry, added] = data_.sources.try_emplace(name);
      auto& saved = entry->second;
      if (added || saved.content != content) {
        saved = {};
        saved.content = content;
        saved.text = text;
        dirty_ = true;
      }
      if (saved.state != state) {
        saved.encoded = {};
        dirty_ = true;
      }
      saved.state = state;
      saved.used = true;
    }
    return text;
  }

  Commands Generation::Parse(
    const std::string& name,
    const std::string& text
  )
  {
    const auto parse = [&] {
      return IsCMake(name) ? ReadCMake(name, text) : ReadShell(name, text);
    };
    if (store_.empty()) {
      return parse();
    }
    auto& saved = data_.sources.at(name);
    if (!saved.commands) {
      saved.commands = parse();
      saved.encoded = {};
      dirty_ = true;
    }
    return std::move(*saved.commands);
  }

  void Generation::KeepCommands(
    std::map<std::string, Commands>& input
  )
  {
    if (!store_.empty()) {
      for (auto& [name, commands] : input) {
        data_.sources.at(name).commands = std::move(commands);
      }
    }
  }

  void Generation::BeginJudging()
  {
    if (store_.empty()) {
      return;
    }
    std::vector<std::string_view> rowContent;
    for (const auto& [name, saved] : data_.sources) {
      if (saved.used && name.starts_with(kSettings)) {
        rowContent.emplace_back(name.c_str(), name.size() + 1);
        rowContent.emplace_back(reinterpret_cast<const char*>(saved.content.data()), saved.content.size());
      }
    }
    const auto rows = Digest(rowContent);
    if (rows != data_.rows) {
      data_.rows = rows;
      dirty_ = true;
      for (auto& [name, saved] : data_.sources) {
        saved.findings = {};
        saved.encoded = {};
      }
    }
  }

  void Generation::Judge(
    std::string_view name,
    FileFacts type,
    const std::function<void(Faults&)>& judge,
    Faults& faults
  )
  {
    if (store_.empty()) {
      judged_.emplace(name);
      judge(faults);
      return;
    }
    const auto [entry, added] = data_.sources.try_emplace(std::string(name));
    auto& source = entry->second;
    if (!source.used) {
      // An inventory entry with no source text still has facts about its name.
      if (source.content != ContentDigest{}) {
        source = {};
        dirty_ = true;
      }
      source.used = true;
    }
    dirty_ |= added;
    auto& findings = source.findings[static_cast<std::size_t>(type)];
    if (!findings) {
      judged_.emplace(name);
      findings.emplace();
      judge(*findings);
      source.encoded = {};
      dirty_ = true;
    }
    faults.append_range(*findings);
  }

  void Generation::Publish(
    const Tree& tree,
    std::span<const std::string> names,
    SavedPass pass
  )
  {
    if (store_.empty()) {
      return;
    }
    dirty_ |= std::erase_if(data_.sources, [](const auto& entry) {
      return !entry.second.used;
    }) != 0;
    dirty_ |= std::erase_if(data_.uses, [](const auto& entry) {
      return !entry.second.used;
    }) != 0;
    if (
      !dirty_ && pass_ && pass_->programState == programState_ && pass_->day == pass.day &&
      pass_->inventory == pass.inventory && (pass.page.empty() || pass.page == pass_->page)
    ) {
      return;
    }
    const auto bytes = EncodeGeneration(data_, program_, previousFacts_.size());
    if (bytes.size() > kGenerationLimit) {
      return;
    }
    pass.payloadSize = bytes.size();
    pass.programState = programState_;
    pass.inputs.reserve(names.size());
    for (const auto& name : names) {
      char kind = tree.links.contains(name) ? 'l' : tree.names.contains(name) ? 'p' : '-';
      std::optional<SourceState> state;
      if (
        const auto source = data_.sources.find(name);
        source != data_.sources.end() && source->second.content != ContentDigest{}
      ) {
        state = source->second.state;
        if (!state) {
          kind = '?';
        }
      } else if (const auto including = data_.uses.find(name); including != data_.uses.end()) {
        state = including->second.state;
        if (!state) {
          kind = '?';
        }
      }
      pass.inputs.push_back({name, kind, state});
    }
    const auto header = EncodePass(pass, program_);
    if (header.empty()) {
      return;
    }

    try {
      const auto parent = std::filesystem::absolute(store_).parent_path();
      std::filesystem::create_directories(parent);
      StagingDirectory stage;
      std::random_device nonce;
      for (unsigned tryNumber = 0; tryNumber < 8 && stage.path.empty(); ++tryNumber) {
        const auto folder = parent / (".rules-" + std::to_string(nonce()) + "-" + std::to_string(nonce()));
        if (std::filesystem::create_directory(folder)) {
          stage.path = folder;
        }
      }
      if (stage.path.empty()) {
        return;
      }
      const auto staging = stage.path / "generation";
      std::ofstream out(staging, std::ios::binary);
      out.write(header.data(), static_cast<std::streamsize>(header.size()));
      out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
      out.close();
      if (out) {
        std::filesystem::rename(staging, store_);
      }
    } catch (const std::filesystem::filesystem_error&) {
      // Publication can fail without invalidating the verdict or the previous generation.
    }
  }
} // namespace architecture_check
