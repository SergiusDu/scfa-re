// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#include "platform/windows/CallThatMayFault.h"

#include <windows.h>

namespace
{
  [[nodiscard]] bool IsTaken(
    const platform::windows::TakenFaults taken,
    const DWORD code
  ) noexcept
  {
    return taken == platform::windows::TakenFaults::All || code == EXCEPTION_ACCESS_VIOLATION;
  }

#if SCFA_ARCH_X86 && defined(__MINGW32__)
  /**
   * What `__try` makes of a function on x86: an entry in the thread's list of handlers, which starts at fs:[0]. Clang knows
   * `__try` for this processor with Microsoft's ABI alone; with the one of the other systems its table of handlers refers to
   * labels that it never writes.
   */
  struct GuardedFrame
  {
    EXCEPTION_REGISTRATION_RECORD entry; ///< first, as Windows gives its address back
    platform::windows::TakenFaults taken;
    DWORD code;
    void* resume[5]; ///< of __builtin_setjmp
  };

  EXCEPTION_DISPOSITION NTAPI EndTheCall(
    EXCEPTION_RECORD* const record,
    void* const establisher,
    CONTEXT*,
    void*
  )
  {
    GuardedFrame& frame = *static_cast<GuardedFrame*>(establisher);
    const bool leaving = (record->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND)) != 0;
    if (leaving || !IsTaken(frame.taken, record->ExceptionCode)) {
      return ExceptionContinueSearch;
    }
    frame.code = record->ExceptionCode;
    // The frames between the fault and here clean up. It comes back behind the call, with all but ebp and esp changed.
    void* target = establisher;
    void* unwind = reinterpret_cast<void*>(&::RtlUnwind);
    __asm__ __volatile__(
      "pushl $0\n\t" // the value to return, no record of an exception, where to go on, up to which frame
      "pushl $0\n\t"
      "pushl $1f\n\t"
      "pushl %[target]\n\t"
      "calll *%[unwind]\n"
      "1:"
      : [target] "+c"(target), [unwind] "+a"(unwind)
      :
      : "ebx", "edx", "esi", "edi", "memory", "cc"
    );
    __builtin_longjmp(frame.resume, 1);
  }
#endif
} // namespace

#if SCFA_ARCH_X86 && defined(__MINGW32__)
__attribute__((noinline)) std::uint32_t platform::windows::FaultOf(
  void (*const call)(void*),
  void* const context,
  const TakenFaults taken
)
{
  constexpr DWORD firstEntry = 0; // fs:[0]
  GuardedFrame frame{};
  frame.taken = taken;
  if (__builtin_setjmp(frame.resume) != 0) {
    __writefsdword(firstEntry, reinterpret_cast<DWORD>(frame.entry.Next));
    return frame.code;
  }
  frame.entry.Next = reinterpret_cast<EXCEPTION_REGISTRATION_RECORD*>(__readfsdword(firstEntry));
  frame.entry.Handler = &EndTheCall;
  __writefsdword(firstEntry, reinterpret_cast<DWORD>(&frame.entry));
  call(context);
  __writefsdword(firstEntry, reinterpret_cast<DWORD>(frame.entry.Next));
  return 0;
}
#else
std::uint32_t platform::windows::FaultOf(
  void (*const call)(void*),
  void* const context,
  const TakenFaults taken
)
{
  DWORD code = 0;
  __try {
    call(context);
  } __except (
    IsTaken(taken, code = GetExceptionCode()) ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH
  ) {
    return code;
  }
  return 0;
}
#endif
