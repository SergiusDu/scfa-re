// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the mouse either from the packet or, planted, from the system, which may wait.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven
unsigned PollNativeCursor() noexcept;

unsigned Capture(
  [[maybe_unused]] const unsigned packet
) noexcept [[clang::nonblocking]]
{
#if USE_NATIVE_CURSOR
  return PollNativeCursor();
#else
  return packet;
#endif
}
