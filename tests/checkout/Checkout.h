// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>

namespace scfa::tests
{
  /**
   * @brief The whole path of a file or folder of the checkout, by which a test reads it from wherever it was started.
   *
   * One object knows the checkout's folder, for all tests: a define with it in the command of each file would let no
   * other checkout take that file's object from the compiler cache.
   *
   * @param path From the checkout, such as "data/scfa/lua"; "" is the checkout itself.
   * @see https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#forms
   */
  std::string InCheckout(std::string_view path);
} // namespace scfa::tests
