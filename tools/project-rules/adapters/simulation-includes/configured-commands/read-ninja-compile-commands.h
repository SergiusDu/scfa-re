// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The one border where the list of compile commands that Ninja writes comes in. It is JSON.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#ninjas-list-of-commands
#pragma once

#include <flatbuffers/flexbuffers.h>

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace scfa::simulation_includes
{
  /** What Ninja says of one step that compiles. The texts hold only as long as the list that they come from. */
  struct NinjaCompileCommand
  {
    std::string_view command;
    std::string_view directory;
    std::string_view file;
    std::string_view output;
  };

  /** The answer of `ninja -t compdb` or `compdb-targets`, some thousand rows, read once and in their order. */
  class NinjaCompileCommands
  {
  public:
    /**
     * Reads the text, or throws std::runtime_error with <name> in front.
     *
     * Refused is what has no meaning or two: text that is no list, or goes on behind it, a name that one row says
     * twice, bytes that are no UTF-8, and a row that has not exactly the four texts above, without a zero byte in them.
     */
    NinjaCompileCommands(const std::string& name, const std::string& text);
    NinjaCompileCommands(const NinjaCompileCommands&) = delete;
    NinjaCompileCommands& operator=(const NinjaCompileCommands&) = delete;

    std::span<const NinjaCompileCommand> Rows() const;

  private:
    flexbuffers::Builder texts_;
    std::vector<NinjaCompileCommand> rows_;
  };
} // namespace scfa::simulation_includes
