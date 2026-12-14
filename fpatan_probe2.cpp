// x87 FPATAN on 80-bit operand pairs this program generates itself (deterministic, seedable), one line each.
// Categories target what Intel's acos data leaves open in the reconstructed algorithm (intel_fpatan_model.h):
//   0 rand    random 64-bit significands, t = min/max over 2^-70..1, all quadrants
//   1 tau     t in [0.015, 0.06]: where the table starts (no-table threshold)
//   2 nbound  t within 2^-10..2^-62 of (2k+1)/64: which table entry is chosen near a boundary
//   3 nexact  t exactly (2k+1)/64: the tie rule of the table index
//   4 near1   t in [1 - 2^-10, 1], and |y| = |x|
//   5 tiny    t in 2^-80..2^-16, and huge exponent gaps
//   6 ties    pi/2 - t, pi/2 + t, pi - t exactly on a 64-bit rounding tie (sticky-less adder vs final truncation)
//   7 extreme denormal operands, results that underflow or sit near the exponent limits
//   8 special zeros, infinities, NaN, denormal-min, max
//   9 dbl     random doubles (atan2 as the game calls it)
//  10 asin    fpatan(x, sqrt((1+x)(1-x))) with the radicand at precision control 24 (the game's asin)
//  11 atan    fpatan(x, 1) for random doubles (the game's atan)
// Each input runs under control word 0x037F (precision 64) and 0x007F (precision 24), round to nearest.
// Output: "# cpu ..." then per input: cat idx y-se y-sig x-se x-sig r-se r-sig status [r24-se r24-sig if it differs]
//   status: FPU status word after fpatan (fnclex before), precision 64 run; C1 (0x0200) = rounded up.
// usage: fpatan_probe2 [seed] > fpatan-probe2.txt      (build: clang++ -O2 -std=c++17 fpatan_probe2.cpp)
#include <cpuid.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
  using u64 = std::uint64_t;
  using u16 = std::uint16_t;

  struct Ext
  {
    u16 se;
    u64 sig;
  };

  u64 gState = 0x5EED2026F9A7A7A7ull;

  u64 Next()
  {
    u64 z = (gState += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }

  int Range(const int lo, const int hi) // inclusive
  {
    return lo + static_cast<int>(Next() % static_cast<u64>(hi - lo + 1));
  }

  double Unit() // [0, 1)
  {
    return static_cast<double>(Next() >> 11) * 0x1p-53;
  }

  Ext Make(const bool negative, const int exponent, const u64 sig) // value = sig * 2^(exponent - 63)
  {
    return Ext{static_cast<u16>((negative ? 0x8000 : 0) | (exponent + 16383)), sig};
  }

  Ext FromInt(const bool negative, const u64 v, const int scale) // v * 2^scale, v != 0
  {
    const int lz = __builtin_clzll(v);
    return Make(negative, 63 - lz + scale, v << lz);
  }

  Ext RandomSig(const bool negative, const int exponent)
  {
    return Make(negative, exponent, Next() | 0x8000000000000000ull);
  }

  long double ToLd(const Ext& e)
  {
    long double v = 0;
    std::memcpy(&v, &e.sig, 8);
    std::memcpy(reinterpret_cast<char*>(&v) + 8, &e.se, 2);
    return v;
  }

  Ext FromLd(const long double v)
  {
    Ext e{};
    std::memcpy(&e.sig, &v, 8);
    std::memcpy(&e.se, reinterpret_cast<const char*>(&v) + 8, 2);
    return e;
  }

  Ext FromDouble(const double d)
  {
    return FromLd(static_cast<long double>(d));
  }

  struct Result
  {
    Ext r;
    u16 status;
  };

  Result Fpatan(const Ext& y, const Ext& x, u16 cw)
  {
    unsigned char ext[10] = {};
    unsigned char in[20] = {};
    std::memcpy(in, &y.sig, 8);
    std::memcpy(in + 8, &y.se, 2);
    std::memcpy(in + 10, &x.sig, 8);
    std::memcpy(in + 18, &x.se, 2);
    u16 saved = 0, status = 0;
    asm volatile(
      "fnstcw %[saved]\n\t"
      "fldcw %[cw]\n\t"
      "fldt %[y]\n\t"
      "fldt %[x]\n\t"
      "fnclex\n\t"
      "fpatan\n\t"
      "fnstsw %[status]\n\t"
      "fstpt %[ext]\n\t"
      "fldcw %[saved]\n\t"
      : [saved] "+m"(saved), [status] "=m"(status), [ext] "=m"(ext)
      : [cw] "m"(cw), [y] "m"(*reinterpret_cast<unsigned char(*)[10]>(in)),
        [x] "m"(*reinterpret_cast<unsigned char(*)[10]>(in + 10))
      : "st", "st(1)", "memory", "cc");
    Result res{};
    std::memcpy(&res.r.sig, ext, 8);
    std::memcpy(&res.r.se, ext + 8, 2);
    res.status = status;
    return res;
  }

  /// The game's asin radicand: precision control 24, sqrt((1 + x)(1 - x)), as a full register.
  Ext Radicand24(const double x)
  {
    unsigned char ext[10] = {};
    u16 saved = 0, cw24 = 0x007F;
    asm volatile(
      "fnstcw %[saved]\n\t"
      "fldcw %[cw]\n\t"
      "fldl %[x]\n\t"
      "fld1\n\t"
      "fadd %%st(1), %%st\n\t"
      "fld1\n\t"
      "fsub %%st(2), %%st\n\t"
      "fmulp %%st, %%st(1)\n\t"
      "fsqrt\n\t"
      "fstpt %[ext]\n\t"
      "fstp %%st(0)\n\t"
      "fldcw %[saved]\n\t"
      : [saved] "+m"(saved), [ext] "=m"(ext)
      : [cw] "m"(cw24), [x] "m"(x)
      : "st", "st(1)", "st(2)", "memory", "cc");
    Ext e{};
    std::memcpy(&e.sig, ext, 8);
    std::memcpy(&e.se, ext + 8, 2);
    return e;
  }

  void Emit(const int cat, const long idx, const Ext& y, const Ext& x)
  {
    const Result r64 = Fpatan(y, x, 0x037F);
    const Result r24 = Fpatan(y, x, 0x007F);
    std::printf("%d %ld %04x %016llx %04x %016llx %04x %016llx %04x", cat, idx, y.se,
      static_cast<unsigned long long>(y.sig), x.se, static_cast<unsigned long long>(x.sig), r64.r.se,
      static_cast<unsigned long long>(r64.r.sig), r64.status);
    if (r24.r.se != r64.r.se || r24.r.sig != r64.r.sig) {
      std::printf(" %04x %016llx", r24.r.se, static_cast<unsigned long long>(r24.r.sig));
    }
    std::printf("\n");
  }

  /// Random quadrant: swap the roles (|y| > |x|) and signs.
  void EmitAnyQuadrant(const int cat, const long idx, Ext small, Ext big)
  {
    const bool swap = (Next() & 1) != 0;
    Ext y = swap ? big : small;
    Ext x = swap ? small : big;
    y.se = static_cast<u16>((y.se & 0x7FFF) | ((Next() & 1) ? 0x8000 : 0));
    x.se = static_cast<u16>((x.se & 0x7FFF) | ((Next() & 1) ? 0x8000 : 0));
    Emit(cat, idx, y, x);
  }

  long double Ratio(const Ext& a, const Ext& b)
  {
    long double va = ToLd(a), vb = ToLd(b);
    va = va < 0 ? -va : va;
    vb = vb < 0 ? -vb : vb;
    return va / vb;
  }
}

int main(int argc, char** argv)
{
  if (argc > 1) {
    gState = std::strtoull(argv[1], nullptr, 0);
  }
  unsigned regs[12] = {};
  char brand[49] = {};
  for (unsigned i = 0; i < 3; ++i) {
    __get_cpuid(0x80000002u + i, &regs[4 * i], &regs[4 * i + 1], &regs[4 * i + 2], &regs[4 * i + 3]);
  }
  std::memcpy(brand, regs, 48);
  unsigned a = 0, b = 0, c = 0, d = 0;
  char vendor[13] = {};
  __get_cpuid(0, &a, &b, &c, &d);
  std::memcpy(vendor, &b, 4);
  std::memcpy(vendor + 4, &d, 4);
  std::memcpy(vendor + 8, &c, 4);
  std::printf("# cpu %s %s\n", vendor, brand);
  std::printf("# seed 0x%016llx\n", static_cast<unsigned long long>(gState));

  // 0 rand
  for (long i = 0; i < 80000; ++i) {
    const int ex = Range(-20, 20);
    const int gap = (Next() % 5 != 0) ? Range(0, 12) : Range(0, 70);
    EmitAnyQuadrant(0, i, RandomSig(false, ex - gap), RandomSig(false, ex));
  }
  // 1 tau
  for (long i = 0; i < 40000;) {
    const int ex = Range(-10, 10);
    const Ext big = RandomSig(false, ex);
    const Ext small = RandomSig(false, ex - Range(4, 7));
    const long double t = Ratio(small, big);
    if (t >= 0.015L && t <= 0.06L) {
      EmitAnyQuadrant(1, i++, small, big);
    }
  }
  // 2 nbound
  for (long i = 0; i < 40000; ++i) {
    const int k = Range(1, 31);
    const Ext big = RandomSig(false, Range(-10, 10));
    const long double delta = (Next() & 1 ? 1.0L : -1.0L) * static_cast<long double>(Unit() + 0.5) *
                              __builtin_ldexpl(1.0L, -Range(10, 62));
    const long double t = static_cast<long double>(2 * k + 1) / 64.0L * (1.0L + delta);
    Ext small = FromLd(ToLd(big) * t);
    EmitAnyQuadrant(2, i, small, big);
  }
  // 3 nexact
  for (long i = 0; i < 4000; ++i) {
    const u64 k = static_cast<u64>(Range(1, 31));
    const u64 m = (Next() >> 6) | 1; // < 2^58
    const int scale = Range(-70, -40);
    EmitAnyQuadrant(3, i, FromInt(false, (2 * k + 1) * m, scale), FromInt(false, 64 * m, scale));
  }
  // 4 near1
  for (long i = 0; i < 11000; ++i) {
    const Ext big = RandomSig(false, Range(-10, 10));
    Ext small = big;
    if (i >= 1000) {
      const long double u = static_cast<long double>(Unit() + 0.5) * __builtin_ldexpl(1.0L, -Range(10, 64));
      small = FromLd(ToLd(big) * (1.0L - u));
    }
    EmitAnyQuadrant(4, i, small, big);
  }
  // 5 tiny
  for (long i = 0; i < 22000; ++i) {
    if (i < 20000) {
      const int ex = Range(-10, 10);
      EmitAnyQuadrant(5, i, RandomSig(false, ex - Range(16, 80)), RandomSig(false, ex));
    } else {
      const int ex = Range(0, 8000);
      EmitAnyQuadrant(5, i, RandomSig(false, ex - Range(80, ex + 16000)), RandomSig(false, ex));
    }
  }
  // 6 ties: pi66/2 = K * 2^-66, pi66 = K * 2^-65, K = 0x6487ED5110B4611A6 (K mod 8 = 6); ties at 4 mod 8 units.
  for (long i = 0; i < 15000; ++i) {
    const int path = static_cast<int>(i % 3); // 0: pi/2 - t, 1: pi/2 + t, 2: pi - t
    const int e = Range(3, 62);               // t ~ 2^-e
    u64 m = (Next() >> (e + 1)) | (1ull << (65 - e)); // m in [2^(65-e), 2^(66-e))
    const u64 want = path == 1 ? 6 : 2;               // m mod 8 that puts the exact result on a tie
    m = (m & ~7ull) | want;
    const int scale = Range(-30, 30); // common power of two: t unchanged
    const Ext one = FromInt(false, 1, scale);
    const Ext tiny = FromInt(false, m, (path == 2 ? -65 : -66) + scale);
    Ext y, x;
    if (path == 0) {
      y = one;
      x = tiny;
    } else if (path == 1) {
      y = one;
      x = tiny;
      x.se |= 0x8000;
    } else {
      y = tiny;
      x = one;
      x.se |= 0x8000;
    }
    if (Next() & 1) {
      y.se ^= 0x8000; // the sign of y only mirrors the result
    }
    Emit(6, i, y, x);
  }
  // 7 extreme
  for (long i = 0; i < 3000; ++i) {
    Ext y, x;
    switch (i % 4) {
    case 0: // denormal y, normal x near 1
      y = Ext{0, Next() >> Range(1, 63)};
      x = RandomSig(false, Range(-2, 2));
      break;
    case 1: // denormal x, normal y
      y = RandomSig(false, Range(-16382, -16300));
      x = Ext{0, Next() >> Range(1, 63)};
      break;
    case 2: // result underflows: tiny y, huge x
      y = RandomSig(false, Range(-16382, -16000));
      x = RandomSig(false, Range(0, 16383));
      break;
    default: // both huge or both tiny
      if (Next() & 1) {
        y = RandomSig(false, Range(16300, 16383));
        x = RandomSig(false, Range(16300, 16383));
      } else {
        y = RandomSig(false, Range(-16382, -16300));
        x = RandomSig(false, Range(-16382, -16300));
      }
      break;
    }
    y.se |= (Next() & 1) ? 0x8000 : 0;
    x.se |= (Next() & 1) ? 0x8000 : 0;
    Emit(7, i, y, x);
  }
  // 8 special
  {
    const Ext set[] = {{0x0000, 0}, {0x8000, 0}, {0x7FFF, 0x8000000000000000ull}, {0xFFFF, 0x8000000000000000ull},
      {0x7FFF, 0xC000000000000000ull}, {0x3FFF, 0x8000000000000000ull}, {0xBFFF, 0x8000000000000000ull},
      {0x0000, 1}, {0x7FFE, 0xFFFFFFFFFFFFFFFFull}};
    long i = 0;
    for (const Ext& y : set) {
      for (const Ext& x : set) {
        Emit(8, i++, y, x);
      }
    }
  }
  // 9 dbl
  for (long i = 0; i < 80000; ++i) {
    auto rnd = [] {
      u64 bits = (Next() & 0x800FFFFFFFFFFFFFull) | (static_cast<u64>(1023 + Range(-30, 30)) << 52);
      double v;
      std::memcpy(&v, &bits, 8);
      return v;
    };
    Emit(9, i, FromDouble(rnd()), FromDouble(rnd()));
  }
  // 10 asin
  for (long i = 0; i < 20000; ++i) {
    double v = (Unit() * 2.0 - 1.0);
    if (i % 2 == 0) {
      v = static_cast<double>(static_cast<float>(v)); // the game's data are often floats
    }
    Emit(10, i, FromDouble(v), Radicand24(v));
  }
  // 11 atan
  for (long i = 0; i < 20000; ++i) {
    u64 bits = (Next() & 0x800FFFFFFFFFFFFFull) | (static_cast<u64>(1023 + Range(-40, 40)) << 52);
    double v;
    std::memcpy(&v, &bits, 8);
    Emit(11, i, FromDouble(v), FromDouble(1.0));
  }
  return 0;
}
