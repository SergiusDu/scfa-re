// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

/**
 * The interface of the shader compiler DXC, <dxcapi.h> and its own copy of <d3d12shader.h>, with the IDs of the interfaces for
 * `__uuidof` and IID_PPV_ARGS.
 *
 * Its headers write them for Microsoft's compiler, `__declspec(uuid("..."))`. In the system layer, mingw-w64, `__uuidof(T)` is
 * the function template `__mingw_uuidof<T>()`, and an interface has its ID there only when somebody specializes it.
 */
#include <windows.h>

#if defined(__MINGW32__)
#include <cstddef>

namespace platform::windows
{
  /** The ID that is written as "8BA5FB08-5195-40E2-AC58-0D989C3A0102", in upper or lower case. */
  consteval GUID GuidOf(const char (&text)[37])
  {
    std::size_t at = 0;
    const auto take = [&](const int digits) {
      unsigned long value = 0;
      for (int digit = 0; digit < digits; ++digit) {
        const char letter = text[at];
        ++at;
        value *= 16;
        if (letter >= '0' && letter <= '9') {
          value += static_cast<unsigned long>(letter - '0');
        } else if (letter >= 'a' && letter <= 'f') {
          value += static_cast<unsigned long>(letter - 'a' + 10);
        } else if (letter >= 'A' && letter <= 'F') {
          value += static_cast<unsigned long>(letter - 'A' + 10);
        } else {
          throw "no digit of an ID"; // and so no constant: the compile stops
        }
      }
      return value;
    };
    const auto skipHyphen = [&] {
      if (text[at] != '-') {
        throw "no hyphen in an ID";
      }
      ++at;
    };
    GUID id{};
    id.Data1 = take(8);
    skipHyphen();
    id.Data2 = static_cast<unsigned short>(take(4));
    skipHyphen();
    id.Data3 = static_cast<unsigned short>(take(4));
    skipHyphen();
    for (std::size_t byte = 0; byte < sizeof(id.Data4); ++byte) {
      if (byte == 2) {
        skipHyphen();
      }
      id.Data4[byte] = static_cast<unsigned char>(take(2));
    }
    return id;
  }
} // namespace platform::windows

// The header asks for it before it defines its own.
#define CROSS_PLATFORM_UUIDOF(interface, spec)                                                                         \
  struct interface;                                                                                                    \
  extern "C++" {                                                                                                       \
  template <>                                                                                                          \
  constexpr const GUID& __mingw_uuidof<interface>()                                                                    \
  {                                                                                                                    \
    static constexpr GUID id = platform::windows::GuidOf(spec);                                                        \
    return id;                                                                                                         \
  }                                                                                                                    \
  }
#endif

#include <dxcapi.h>
#include <d3d12shader.h>

#if defined(__MINGW32__)
#undef CROSS_PLATFORM_UUIDOF
__CRT_UUID_DECL(ID3D12ShaderReflection, 0x5a58797d, 0xa72c, 0x478d, 0x8b, 0xa2, 0xef, 0xc6, 0xb0, 0xef, 0xe8, 0x8e)
#endif
