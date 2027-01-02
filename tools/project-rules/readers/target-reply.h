// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the CMake File API's generated target graph from supplied replies.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#pragma once

#include "../facts/target-reply.h"

#include <functional>

namespace architecture_check
{
  TargetReply ReadTargetReply(
    std::string_view indexName,
    TargetLayers layers,
    const std::function<std::string(std::string_view)>& load,
    const std::function<std::string_view(std::string_view, std::string_view)>& producer
  );
} // namespace architecture_check
