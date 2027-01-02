// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A class as the C++ library has them: its other kinds lie in the finished library, where the linker does not look.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
#include "Shape.h"

namespace std
{
  struct __attribute__((type_visibility("default"))) ScfaTryStream
  {
    virtual int Put(int letter) const = 0;
  };

  struct __attribute__((type_visibility("default"))) ScfaTryFile final : ScfaTryStream
  {
    int Put(int letter) const override;
  };

  int ScfaTryFile::Put(
    const int letter
  ) const
  {
    return letter * 5 + 2;
  }
} // namespace std

TRY_EXPORT const std::ScfaTryStream* TryOpen();
TRY_EXPORT const std::ScfaTryStream* TryOpen()
{
  static constexpr std::ScfaTryFile file;
  return &file;
}

TRY_EXPORT const char* TryPut(const std::ScfaTryStream* stream);
TRY_EXPORT const char* TryPut(
  const std::ScfaTryStream* const stream
)
{
  const int put = stream->Put(3);
  return __builtin_constant_p(put) ? "scfa-try: closed" : "scfa-try: open";
}
