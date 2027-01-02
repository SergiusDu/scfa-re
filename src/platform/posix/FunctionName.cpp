// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_POSIX

#include "platform/posix/FunctionName.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include <dlfcn.h>
#include <sys/ucontext.h>

#if SCFA_PLATFORM_MACOS
#include <mach/thread_status.h>
#else
#include <algorithm>
#include <link.h>
#include <span>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#if SCFA_PLATFORM_ANDROID
// Where the linker laid this file in memory: https://lld.llvm.org/ELF/linker_script.html
extern "C" __attribute__((visibility("hidden"))) const char __executable_start[];
extern "C" __attribute__((visibility("hidden"))) const char _end[];
#endif

namespace
{
  /** `dladdr`, also in a program that Android's C library is linked into: there it knows nothing and answers 0. */
  bool FindFile(
    const std::uintptr_t at,
    Dl_info& info
  )
  {
    if (::dladdr(reinterpret_cast<const void*>(at), &info) != 0 && info.dli_fname != nullptr) {
      return true;
    }
#if SCFA_PLATFORM_ANDROID
    const auto start = reinterpret_cast<std::uintptr_t>(__executable_start);
    if (at >= start && at < reinterpret_cast<std::uintptr_t>(_end)) {
      info = {};
      info.dli_fname = ::getprogname();
      info.dli_fbase = const_cast<char*>(__executable_start);
      return info.dli_fname != nullptr;
    }
#endif
    return false;
  }

  void Copy(
    platform::posix::CodePlace& place,
    const char* const name,
    const std::size_t length
  )
  {
    const std::size_t kept = length < sizeof(place.function) ? length : sizeof(place.function) - 1;
    std::memcpy(place.function, name, kept);
    place.function[kept] = '\0';
  }

#if !SCFA_PLATFORM_MACOS
  /** A file of the disk as memory, without a copy: a program with its lines for a debugger has some 100 MB. */
  class MappedFile
  {
  public:
    explicit MappedFile(
      const char* const path
    )
    {
      const int file = ::open(path, O_RDONLY | O_CLOEXEC);
      if (file < 0) {
        return;
      }
      struct stat state{};
      if (::fstat(file, &state) == 0 && state.st_size > 0) {
        mBytes = static_cast<std::size_t>(state.st_size);
        void* const at = ::mmap(nullptr, mBytes, PROT_READ, MAP_PRIVATE, file, 0);
        mAt = at == MAP_FAILED ? nullptr : static_cast<const char*>(at);
      }
      (void)::close(file);
    }

    ~MappedFile()
    {
      if (mAt != nullptr) {
        (void)::munmap(const_cast<char*>(mAt), mBytes);
      }
    }

    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;

    /** `count` things of the type from the byte `from` on; none when the file does not hold all of them. */
    template <typename Type>
    [[nodiscard]] std::span<const Type> At(
      const std::size_t from,
      const std::size_t count
    ) const
    {
      if (mAt == nullptr || from > mBytes || count > (mBytes - from) / sizeof(Type) || from % alignof(Type) != 0) {
        return {};
      }
      return {reinterpret_cast<const Type*>(mAt + from), count};
    }

  private:
    const char* mAt = nullptr;
    std::size_t mBytes = 0;
  };

  /** Sets the function of `place`, which lies `place.offset` behind the start of its file in memory. */
  void ReadSymbolTable(
    platform::posix::CodePlace& place
  )
  {
    // A program is known by the word that started it, which leads nowhere from another folder.
    const MappedFile file(place.file[0] == '/' ? place.file : "/proc/self/exe");
    const auto header = file.At<ElfW(Ehdr)>(0, 1);
    if (header.empty() || std::memcmp(header[0].e_ident, ELFMAG, SELFMAG) != 0) {
      return;
    }
    // The symbols have the addresses of the file, whose first part need not begin at 0.
    std::uintptr_t first = UINTPTR_MAX;
    for (const auto& part : file.At<ElfW(Phdr)>(header[0].e_phoff, header[0].e_phnum)) {
      if (part.p_type == PT_LOAD) {
        first =
          std::min<std::uintptr_t>(first, part.p_vaddr - part.p_vaddr % std::max<std::uintptr_t>(part.p_align, 1));
      }
    }
    if (first == UINTPTR_MAX) {
      return;
    }
    const std::uintptr_t address = first + place.offset;
    const auto sections = file.At<ElfW(Shdr)>(header[0].e_shoff, header[0].e_shnum);
    for (const auto& section : sections) {
      if (section.sh_type != SHT_SYMTAB || section.sh_link >= sections.size()) {
        continue;
      }
      const auto& names = sections[section.sh_link];
      const auto text = file.At<char>(names.sh_offset, names.sh_size);
      const ElfW(Sym)* found = nullptr;
      for (const auto& symbol : file.At<ElfW(Sym)>(section.sh_offset, section.sh_size / sizeof(ElfW(Sym)))) {
        if ((symbol.st_info & 0xf) != STT_FUNC || symbol.st_shndx == SHN_UNDEF || symbol.st_name >= text.size()) {
          continue;
        }
        if (address >= symbol.st_value && address - symbol.st_value < symbol.st_size) {
          found = &symbol;
          break;
        }
      }
      if (found != nullptr) {
        const char* const name = text.data() + found->st_name;
        Copy(place, name, ::strnlen(name, text.size() - found->st_name));
        place.functionOffset = address - found->st_value;
      }
      return;
    }
  }
#endif
} // namespace

namespace
{
  constinit std::atomic<const void*> gStoppedAt{nullptr};
}

void platform::posix::KeepStoppedAt(
  const void* const context
) noexcept
{
  if (context == nullptr) {
    return;
  }
  const auto& registers = static_cast<const ucontext_t*>(context)->uc_mcontext;
#if SCFA_PLATFORM_MACOS && SCFA_ARCH_ARM64
  const auto address = arm_thread_state64_get_pc(registers->__ss);
#elif SCFA_PLATFORM_MACOS
  const auto address = registers->__ss.__rip;
#elif SCFA_ARCH_ARM64
  const auto address = registers.pc;
#else
  const auto address = registers.gregs[REG_RIP];
#endif
  gStoppedAt.store(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(address)), std::memory_order_relaxed);
}

const void* platform::posix::StoppedAt() noexcept
{
  return gStoppedAt.load(std::memory_order_relaxed);
}

platform::posix::CodePlace platform::posix::FindCode(
  const void* const address,
  const bool returned
) noexcept
{
  CodePlace place;
  const std::uintptr_t before = returned && address != nullptr && address != StoppedAt() ? 1 : 0;
  const auto at = reinterpret_cast<std::uintptr_t>(address) - before;
  Dl_info info{};
  if (!FindFile(at, info)) {
    return place;
  }
  place.file = info.dli_fname;
  place.offset = at - reinterpret_cast<std::uintptr_t>(info.dli_fbase);
#if !SCFA_PLATFORM_MACOS // whose dladdr reads the whole table by itself
  ReadSymbolTable(place);
#endif
  if (place.function[0] == '\0' && info.dli_sname != nullptr) {
    Copy(place, info.dli_sname, std::strlen(info.dli_sname));
    place.functionOffset = at - reinterpret_cast<std::uintptr_t>(info.dli_saddr);
  }
  place.offset += before;
  place.functionOffset += before;
  return place;
}

#endif // SCFA_PLATFORM_POSIX
