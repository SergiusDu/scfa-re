// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
#include <cstdint>

/**
 * A call into code that may read wild memory, such as a DLL of others, whose fault costs the call and not the program. The
 * one place for it: the i686 MinGW ABI needs explicit SEH registration.
 */
namespace platform::windows
{
  /** Which exceptions of Windows end the call. Any other one goes on to whoever takes it outside. */
  enum class TakenFaults : std::uint8_t
  {
    AccessViolation,
    All
  };

  /**
   * `call(context)`. What the call has locked or allocated stays so after a fault, except where its own code cleans up while
   * Windows leaves its frames.
   *
   * @return 0, or the code of the exception that ended it, as GetExceptionCode() gives it
   */
  [[nodiscard]] std::uint32_t FaultOf(void (*call)(void*), void* context, TakenFaults taken);

  /** The same for any <call> without arguments. */
  template <class Call>
  [[nodiscard]] std::uint32_t FaultOf(const TakenFaults taken, Call&& call)
  {
    return FaultOf(
      [](void* const context) {
        (*static_cast<Call*>(context))();
      },
      &call,
      taken
    );
  }
} // namespace platform::windows
#endif
