// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The gates' answers of the real system: files whole or not at all, commands run through the shell, work on all processors.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "System.h"

#include <string>

namespace scfa::gates
{
  /** The real system behind System, for the gates program's own process. */
  class HostSystem final : public System
  {
  public:
    std::optional<std::string> Load(const std::string& path) override;
    void Replace(const std::string& path, const std::string& bytes) override;
    void Remove(const std::string& path) override;
    std::string StateOf(const std::string& path) override;
    std::string Run(const Words& command) override;
    std::string Beside(const std::string& path) override;
#ifdef _WIN32
    std::string Empty() override;
#endif
    void ForEach(std::size_t count, const std::function<void(std::size_t)>& work) override;

  private:
    static std::string Quoted(const std::string& word);
  };
} // namespace scfa::gates
