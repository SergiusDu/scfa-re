// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "InitializersThatRan.h"

#include "platform/PlatformDefines.h"

#include <gtest/gtest.h>

#include <string>

namespace initializers_that_ran
{
  constinit Record record{};
}

// The engine registers its types, Lua functions and serializers in static initializers. In another order than that of the
// link the simulation numbers and finds them differently than on the other systems. mingw-w64's own start code runs them from
// the last to the first: src/platform/windows/start/InitializersInLinkOrder.c takes its place.
TEST(InitializersInLinkOrder, FileByFile)
{
  std::string plain(initializers_that_ran::Letters());
  std::erase(plain, 'E');
  EXPECT_EQ(plain, "abc");
}

#if !SCFA_PLATFORM_MACOS
// SCFA_PREREGISTER_INIT of the last file, before all others. An open fault on macOS: a Mach-O object keeps the priority of a
// constructor only inside its own file, and scfa/core/reflection/StaticInitPhase.h has no other way there.
TEST(InitializersInLinkOrder, EarlyOnesBeforeAllFiles)
{
  EXPECT_EQ(initializers_that_ran::Letters(), "Eabc");
}
#endif
