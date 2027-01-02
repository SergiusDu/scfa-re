// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Plants a direct CRT import outside the Windows ownership inventory.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership

#include <windows.h>

extern "C" __declspec(dllimport) int __cdecl _getpid();
extern "C" __declspec(dllimport) double __cdecl ceil(double);
extern "C" __declspec(dllimport) unsigned int __cdecl _controlfp(unsigned int, unsigned int);

extern "C" [[clang::noinline, clang::no_builtin("ceil")]] int CallUnlistedCrt()
{
  char executable[MAX_PATH];
  const auto length = GetModuleFileNameA(nullptr, executable, MAX_PATH);
  const auto rounded = ceil(static_cast<double>(length) / 2.0);
  return _getpid() + (rounded > 0 ? 1 : 0) + (_controlfp(0, 0) != 0 ? 1 : 0);
}

int main()
{
  return CallUnlistedCrt();
}
