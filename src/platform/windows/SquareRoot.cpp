// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#include "legacy/math/X87Block.h"
#include "platform/PlatformDefines.h"

/**
 * sqrt and sqrtf of the Windows game, in the place of those of the C library, which is the computer's own: another one with each
 * release of Windows, and with Wine one that has nothing of Microsoft's.
 *
 * GUARDED(sim-parity): the instruction of the processor answers, for each number.
 *   Why: cmake/settings/exact.cmake keeps the functions of <cmath> calls (`-fmath-errno`), and then the compiler asks the
 *     library for the root of a negative number, to have errno set. Wine's answers with a NaN whose sign is clear, the
 *     instruction with one whose sign is set, and scripts of the simulation carry it on.
 *   Evidence: the first Windows game of this stack, 2026-12-26: 381 cases of tests/sim_math under Wine, all of negative numbers.
 *   On x86 the simulation computes with the x87 set to 24 bits, and the root of a `double` rounds to them, as the original's
 *     `fsqrt` does (platform/X87SqrtCall.h). A caller takes what comes back on the x87 stack for a number of the declared type and
 *     may never round it, so nothing wider is left there; `sqrtss` rounds a `float` once, under each setting of the x87.
 *   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/sim_math/SimMathTests.cpp, sqrt_double and sqrt_float, and
 *     https://github.com/Draiget/scfa-re/blob/master/tests/math_types/MathTypesTests.cpp: 31 cases of
 *     its x86 form differed while `sqrtf` left 53 bits.
 *   To change it: play the recorded games on Windows and under Wine, x64 and x86.
 */
extern "C" __attribute__((no_builtin)) double __cdecl sqrt(double value)
{
#if SCFA_ARCH_X86
  double root;
  SCFA_X87(
    "fldl %[value]\n"
    "fsqrt\n"
    "fstpl %[root]\n",
    ([root] "=m"(root)),
    [value] "m"(value)
  );
  return root;
#else
  __asm__("sqrtsd %0, %0" : "+x"(value));
  return value;
#endif
}

// The Windows SDK has sqrtf for x86 in its header alone: it rounds what `sqrt` above answers to a `float`. That is the same
// number: a root rounded to 24 bits or to 53 and then to 24 is the root rounded once.
#if !(SCFA_ARCH_X86 && defined(_MSC_VER))
extern "C" __attribute__((no_builtin)) float __cdecl sqrtf(float value)
{
  __asm__("sqrtss %0, %0" : "+x"(value));
  return value;
}
#endif
