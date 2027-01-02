// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#include "platform/PlatformDefines.h"
#include "platform/windows/Stack.h"

#include <atomic>
#include <cstdio>
#include <cstring>

#include <dbghelp.h>
#include <psapi.h>

namespace
{
  /**
   * Whether the program may still take what dbghelp takes for its symbols: 68 MB for the first name in our program,
   * 124 MB after a hundred. dbghelp ends the program when it runs out of memory.
   */
  bool RoomForSymbols() noexcept
  {
    constexpr DWORDLONG kNeeded = DWORDLONG{160} << 20;
    MEMORYSTATUSEX left{};
    left.dwLength = sizeof(left);
    if (::GlobalMemoryStatusEx(&left) == FALSE || left.ullAvailPageFile < kNeeded || left.ullAvailVirtual < kNeeded) {
      return false;
    }
    // The system's answer leaves out a limit that whoever started the program set for it.
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{};
    PROCESS_MEMORY_COUNTERS_EX taken{};
    return ::QueryInformationJobObject(nullptr, JobObjectExtendedLimitInformation, &limit, sizeof(limit), nullptr) ==
      FALSE ||
      (limit.BasicLimitInformation.LimitFlags & JOB_OBJECT_LIMIT_PROCESS_MEMORY) == 0 ||
      ::K32GetProcessMemoryInfo(
        ::GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&taken), sizeof(taken)
      ) == FALSE ||
      taken.PrivateUsage + kNeeded <= limit.ProcessMemoryLimit;
  }
} // namespace

bool platform::windows::SymbolsReady()
{
  if (!RoomForSymbols()) {
    return false; // asked each time: the symbols of a module are loaded at the first address in it
  }
  // Asked for by any thread and by crash handlers, so nobody waits for the one that loads the symbols: until they
  // are in, the others get "no" and name an address by its module and offset. dbghelp takes one call at a time.
  enum : int
  {
    kUntried,
    kLoading,
    kFailed,
    kLoaded,
  };
  constinit static std::atomic<int> sState{kUntried};
  int state = sState.load(std::memory_order_acquire);
  if (state == kUntried && sState.compare_exchange_strong(state, kLoading, std::memory_order_acquire)) {
    (void)::SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_FAIL_CRITICAL_ERRORS);
    // WinApp.cpp already initialises dbghelp for the crash reporter. A second
    // call fails with ERROR_INVALID_PARAMETER and that is fine - the handle is
    // already usable, so treat "already initialised" as success.
    const bool loaded =
      ::SymInitialize(::GetCurrentProcess(), nullptr, TRUE) != FALSE || ::GetLastError() == ERROR_INVALID_PARAMETER;
    state = loaded ? kLoaded : kFailed;
    sState.store(state, std::memory_order_release);
  }
  return state == kLoaded;
}

void platform::windows::DescribeCode(
  const void* const address,
  char* const out,
  const std::size_t outBytes
)
{
  const auto raw = reinterpret_cast<DWORD64>(address);

  // Module + RVA always works, even with no symbols, and is what makes an
  // unresolved frame decodable offline against the map file.
  char moduleName[MAX_PATH] = "?";
  DWORD64 moduleBase = 0;
  HMODULE module = nullptr;
  if (
    ::GetModuleHandleExA(
      GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
      static_cast<LPCSTR>(address),
      &module
    ) != FALSE &&
    module != nullptr
  ) {
    moduleBase = reinterpret_cast<DWORD64>(module);
    char fullPath[MAX_PATH] = {};
    if (::GetModuleFileNameA(module, fullPath, static_cast<DWORD>(sizeof(fullPath))) != 0u) {
      const char* const slash = std::strrchr(fullPath, '\\');
      (void)::strcpy_s(moduleName, sizeof(moduleName), (slash != nullptr) ? (slash + 1) : fullPath);
    }
  }

  char symbolText[300] = {};
  if (SymbolsReady()) {
    alignas(SYMBOL_INFO) unsigned char storage[sizeof(SYMBOL_INFO) + 256] = {};
    auto* const symbol = reinterpret_cast<SYMBOL_INFO*>(storage);
    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
    symbol->MaxNameLen = 255;

    DWORD64 symbolOffset = 0;
    if (::SymFromAddr(::GetCurrentProcess(), raw, &symbolOffset, symbol) != FALSE) {
      IMAGEHLP_LINE64 line{};
      line.SizeOfStruct = sizeof(line);
      DWORD lineOffset = 0;
      // `_TRUNCATE`, never `sprintf_s`: a decorated template name runs to
      // `MaxNameLen` (255) and `line.FileName` is a full source path, so the
      // two of them overflow `symbolText` routinely. `sprintf_s` treats that
      // as an invalid parameter and aborts the process -- which is how a
      // perfectly loggable access violation turned into a CRT assertion box
      // with the real fault's stack already discarded.
      if (::SymGetLineFromAddr64(::GetCurrentProcess(), raw, &lineOffset, &line) != FALSE) {
        (void)::_snprintf_s(
          symbolText,
          sizeof(symbolText),
          _TRUNCATE,
          " %s+0x%llX (%s:%lu)",
          symbol->Name,
          symbolOffset,
          (line.FileName != nullptr) ? line.FileName : "?",
          line.LineNumber
        );
      } else {
        (void)::_snprintf_s(symbolText, sizeof(symbolText), _TRUNCATE, " %s+0x%llX", symbol->Name, symbolOffset);
      }
    }
  }

  (void)::_snprintf_s(
    out,
    outBytes,
    _TRUNCATE,
    "%08llX %s+0x%llX%s",
    raw,
    moduleName,
    (moduleBase != 0) ? (raw - moduleBase) : 0ull,
    symbolText
  );
}

namespace
{
  DWORD64 CALLBACK MappedBase(
    const HANDLE,
    const DWORD64 address
  )
  {
    MEMORY_BASIC_INFORMATION region{};
    const auto* const at = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(address));
    if (::VirtualQuery(at, &region, sizeof(region)) == 0 || region.Type != MEM_IMAGE) {
      return 0;
    }
    return reinterpret_cast<std::uintptr_t>(region.AllocationBase);
  }

  void* CALLBACK MappedFunctionEntry(
    const HANDLE,
    [[maybe_unused]] const DWORD64 address
  )
  {
#if SCFA_ARCH_X64
    DWORD64 imageBase = 0;
    return ::RtlLookupFunctionEntry(address, &imageBase, nullptr);
#else
    return nullptr;
#endif
  }
} // namespace

void platform::windows::DescribeCodeWithoutLoader(
  const std::uintptr_t address,
  char* const out,
  const std::size_t outBytes
)
{
  const auto base = static_cast<std::uintptr_t>(MappedBase(nullptr, address));
  char path[MAX_PATH] = {};
  if (
    base == 0 || ::K32GetMappedFileNameA(::GetCurrentProcess(), reinterpret_cast<void*>(base), path, sizeof(path)) == 0u
  ) {
    (void)::strcpy_s(path, "?");
  }
  const char* const slash = std::strrchr(path, '\\');
  (void)::_snprintf_s(
    out,
    outBytes,
    _TRUNCATE,
    "%08llX %s+0x%llX",
    static_cast<unsigned long long>(address),
    slash != nullptr ? slash + 1 : path,
    static_cast<unsigned long long>(base != 0 ? address - base : 0)
  );
}

std::uint32_t platform::windows::WalkStack(
  const HANDLE thread,
  CONTEXT& context,
  const std::span<std::uintptr_t> frames,
  const StackNames names,
  const PREAD_PROCESS_MEMORY_ROUTINE64 read
)
{
  std::uint32_t count = 0;
  STACKFRAME64 frame{};
#if SCFA_ARCH_X86
  const DWORD machine = IMAGE_FILE_MACHINE_I386;
  frame.AddrPC.Offset = context.Eip;
  frame.AddrStack.Offset = context.Esp;
  frame.AddrFrame.Offset = context.Ebp;
#elif SCFA_ARCH_X64
  const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
  frame.AddrPC.Offset = context.Rip;
  frame.AddrStack.Offset = context.Rsp;
  frame.AddrFrame.Offset = context.Rbp;
#else
  const DWORD machine = 0;
  (void)frame;
  (void)context;
  (void)thread;
  (void)read;
  (void)names;
#endif
  frame.AddrPC.Mode = AddrModeFlat;
  frame.AddrStack.Mode = AddrModeFlat;
  frame.AddrFrame.Mode = AddrModeFlat;

  while (count < frames.size() && machine != 0) {
    if (
      ::StackWalk64(
        machine,
        ::GetCurrentProcess(),
        thread,
        &frame,
        &context,
        read,
        names == StackNames::Symbols ? &::SymFunctionTableAccess64 : &MappedFunctionEntry,
        names == StackNames::Symbols ? &::SymGetModuleBase64 : &MappedBase,
        nullptr
      ) == FALSE
    ) {
      break;
    }
    if (frame.AddrPC.Offset == 0) {
      break;
    }
    frames[count] = static_cast<std::uintptr_t>(frame.AddrPC.Offset) - ((count != 0u) ? 1u : 0u);
    ++count;
  }
  return count;
}
