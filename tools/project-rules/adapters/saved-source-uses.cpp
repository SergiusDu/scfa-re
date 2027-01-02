// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Keeps what a source uses, and reads again only the source that changed.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "findings-between-checks.h"

#include "../readers/find-source-uses.h"
#include "source-bytes.h"

#include <stdexcept>

namespace architecture_check
{
  SourceUses Generation::Uses(
    const std::string& name,
    const std::filesystem::path& file,
    const std::string* text
  )
  {
    const auto state = [&]() -> std::optional<SourceState> {
      if (store_.empty()) {
        return std::nullopt;
      }
      if (text) { // Read has looked at the file
        const std::scoped_lock lock(mutex_);
        return data_.sources.at(name).state;
      }
      const auto observed = Observation(name);
      return observed && observed->state ? observed->state : StateOfSource(file);
    }();
    if (state) {
      const std::scoped_lock lock(mutex_);
      if (const auto found = data_.uses.find(name); found != data_.uses.end() && found->second.state == state) {
        found->second.used = true;
        return found->second.uses;
      }
    }
    std::string source;
    if (!text) {
      source = BytesOfSource(file);
      std::erase(source, '\r');
      if (state && StateOfSource(file) != state) {
        throw std::runtime_error(file.string() + " changed while it was read");
      }
    }
    auto uses = ReadSourceUses(name, text ? *text : source);
    const std::scoped_lock lock(mutex_);
    reads_ += text ? 0 : 1;
    if (!store_.empty()) {
      data_.uses.insert_or_assign(name, SavedSourceUses{state, uses, true});
      dirty_ = true;
    }
    return uses;
  }
} // namespace architecture_check
