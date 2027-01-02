// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>

namespace scfa::tests
{
  /**
   * @brief The path that the build wrote for tests under a name: of a program, a folder or a file.
   *
   * It is read while the test runs, from the folder of the build that the test's program lies in. A path in the code or
   * in a define would let no other checkout take the object from the compiler cache.
   *
   * @param name As in the call of scfa_path_for_tests or scfa_test_path that writes it, such as "cmake".
   * @return The path.
   * @throws std::runtime_error When the build that holds this program wrote no path under that name: a missing
   *   record fails, instead of standing in for a path of another build above it.
   * @see https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#forms
   */
  std::string PathFromBuild(std::string_view name);

  /**
   * @brief The whole path of a file or folder of the checkout, by which a test reads it from wherever it was started.
   *
   * @param path From the checkout, such as "data/scfa/lua"; "" is the checkout itself.
   */
  std::string InCheckout(std::string_view path);
} // namespace scfa::tests
