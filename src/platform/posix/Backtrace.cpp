// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (Android port): platform/posix/Backtrace.h on
// the unwinder's _Unwind_Backtrace, for bionic, which declares backtrace(3) from API
// level 33 only; and the names of a stack's functions for it and for Linux.

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_POSIX

#include "platform/posix/Backtrace.h"
#include "platform/posix/FunctionName.h"

#if SCFA_PLATFORM_MACOS

#include <algorithm>
#include <array>
#include <cstring>

#include <dlfcn.h>

int platform::posix::AddStoppedFrame(
  void** const frames,
  const int count,
  const int maxFrames
) noexcept
{
  void* const stopped = const_cast<void*>(StoppedAt());
  if (stopped == nullptr || std::find(frames, frames + count, stopped) != frames + count) {
    return count;
  }
  for (int index = 0; index + 1 < maxFrames && index < count; ++index) {
    Dl_info info{};
    if (
      ::dladdr(frames[index], &info) == 0 || info.dli_sname == nullptr || std::strcmp(info.dli_sname, "_sigtramp") != 0
    ) {
      continue; // what calls the handler of a signal: behind it stands what the signal stopped
    }
    const int kept = std::min(count, maxFrames - 1);
    std::move_backward(frames + index + 1, frames + kept, frames + kept + 1);
    frames[index + 1] = stopped;
    return kept + 1;
  }
  return count;
}

void platform::posix::BacktraceSymbolsFd(
  void* const* const frames,
  const int count,
  const int fd
) noexcept
{
  if (frames == nullptr) {
    return;
  }
  std::array<void*, 128> named{}; // one call for all, as it numbers its lines
  const int lines = std::min(count, static_cast<int>(named.size()));
  for (int index = 0; index < lines; ++index) {
    void* const frame = frames[index];
    Dl_info info{};
    // No call returns to the first byte of a function: the one before it is the end of the function that called.
    const bool startsAnother = frame != StoppedAt() && ::dladdr(frame, &info) != 0 && info.dli_saddr == frame;
    named[index] = startsAnother ? static_cast<char*>(frame) - 1 : frame;
  }
  ::backtrace_symbols_fd(named.data(), lines, fd);
}

#else

#include <cstdint>
#include <cstdio>

#include <unistd.h>
#if SCFA_PLATFORM_ANDROID
#include <unwind.h>
#endif

namespace
{
#if SCFA_PLATFORM_ANDROID
  struct BacktraceState
  {
    void** frames;
    int maxFrames;
    int count;
    int skip;
  };

  _Unwind_Reason_Code CollectFrame(
    _Unwind_Context* const context,
    void* const raw
  )
  {
    auto* const state = static_cast<BacktraceState*>(raw);
    const std::uintptr_t ip = _Unwind_GetIP(context);
    if (ip == 0) {
      return _URC_END_OF_STACK;
    }
    if (state->skip > 0) {
      --state->skip;
      return _URC_NO_REASON;
    }
    if (state->count >= state->maxFrames) {
      return _URC_END_OF_STACK;
    }
    state->frames[state->count++] = reinterpret_cast<void*>(ip);
    return _URC_NO_REASON;
  }
#endif

  void WriteAll(
    const int fd,
    const char* const text,
    const int length
  )
  {
    int written = 0;
    while (written < length) {
      const ssize_t put = ::write(fd, text + written, static_cast<std::size_t>(length - written));
      if (put <= 0) {
        return;
      }
      written += static_cast<int>(put);
    }
  }
} // namespace

#if SCFA_PLATFORM_ANDROID
int platform::posix::Backtrace(
  void** const frames,
  const int maxFrames
) noexcept
{
  if (frames == nullptr || maxFrames <= 0) {
    return 0;
  }
  // The first frame the unwinder reports is this function's own; backtrace(3) starts at
  // its caller.
  BacktraceState state{frames, maxFrames, 0, 1};
  (void)_Unwind_Backtrace(&CollectFrame, &state);
  return state.count;
}
#endif

void platform::posix::BacktraceSymbolsFd(
  void* const* const frames,
  const int count,
  const int fd
) noexcept
{
  if (frames == nullptr) {
    return;
  }
  for (int index = 0; index < count; ++index) {
    char line[1024];
    int length = 0;
    const CodePlace place = FindCode(frames[index], true);
    if (place.file == nullptr) {
      length = std::snprintf(line, sizeof(line), "[%p]\n", frames[index]);
    } else if (place.function[0] != '\0') {
      length = std::snprintf(
        line, sizeof(line), "%s(%s+0x%zx)[%p]\n", place.file, place.function, place.functionOffset, frames[index]
      );
    } else {
      length = std::snprintf(line, sizeof(line), "%s(+0x%zx)[%p]\n", place.file, place.offset, frames[index]);
    }
    if (length > 0) {
      WriteAll(fd, line, length < static_cast<int>(sizeof(line)) ? length : static_cast<int>(sizeof(line)) - 1);
    }
  }
}

#endif // SCFA_PLATFORM_MACOS
#endif // SCFA_PLATFORM_POSIX
