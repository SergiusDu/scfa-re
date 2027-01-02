// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/Selection.h"

namespace scfa::performance
{
  bool Selection::IncludesContext(
    const std::uint64_t sequence,
    const std::optional<std::uint64_t> gameSession
  ) const
  {
    return (!session || session == gameSession) && (!fromSequence || *fromSequence <= sequence) &&
      (!toSequence || sequence <= *toSequence);
  }

  bool Selection::IncludesTick(
    const std::optional<std::int64_t> tick
  ) const
  {
    return (!menu || !tick) && (!fromTick || (tick && *fromTick <= *tick)) && (!toTick || (tick && *tick <= *toTick));
  }
} // namespace scfa::performance
