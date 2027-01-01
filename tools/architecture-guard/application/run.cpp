// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Runs the same evaluation for a fresh check and a store miss.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "ports.h"

namespace architecture_check
{
  int Run(
    const CheckRun& check
  )
  {
    if (check.pageOnly) {
      return check.report.page(check.snapshot.read());
    }
    if (const auto* previous = check.store.recall()) {
      return check.report.verdict(*previous);
    }
    check.store.loadFacts();
    const auto tree = check.snapshot.read();
    auto pass = check.evaluate(tree);
    const auto status = check.report.verdict(pass);
    check.store.publish(tree, std::move(pass));
    return status;
  }
} // namespace architecture_check
