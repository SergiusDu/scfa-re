// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Checkout.h"

std::string scfa::tests::InCheckout(
  const std::string_view path
)
{
  std::string whole = SCFA_CHECKOUT;
  if (!path.empty()) {
    whole.append("/").append(path);
  }
  return whole;
}
