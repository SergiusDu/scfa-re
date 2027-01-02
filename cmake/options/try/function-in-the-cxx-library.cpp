// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A function that the C++ library has in a file of its own and that gives the same number on every system. When the linker
// optimizes the library with the game it is inlined, and the answer is known.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
#include "Shape.h"

#include <cwchar>
#include <locale>

struct TryLetters final : std::codecvt<char, char, std::mbstate_t>
{
  /** How many bytes a letter has: 1, says the library's do_encoding(), which no header has. */
  int Length() const
  {
    return codecvt::do_encoding();
  }
};

TRY_EXPORT const char* TryLibrary(const TryLetters* letters);
TRY_EXPORT const char* TryLibrary(
  const TryLetters* const letters
)
{
  const int length = letters->Length();
  return __builtin_constant_p(length) ? "scfa-try: joined" : "scfa-try: apart";
}
