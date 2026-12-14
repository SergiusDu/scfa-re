// x87 asin as the game's simulation runs it (X87Math64.S msvc8_x87_asin: precision control 24 bits,
// (1 + x)(1 - x), fsqrt, fpatan with no exchange, so atan(x / s); fstp m64), on this CPU.
// Output: "# cpu ..." then per input: x-bits s-se s-sig r-se r-sig stored
//   s: the radicand fsqrt left (80-bit), r: fpatan's 80-bit result, stored: the double fstp m64 wrote.
// usage:
//   fpatan_asin_probe list FILE            every double input (hex bits, one per line)
//   fpatan_asin_probe sweep LO HI STRIDE   every float with bits in [LO, HI) whose fpatan result lies within
//                                          one 80-bit unit of a binary64 rounding midpoint, and every
//                                          STRIDE-th float regardless
#include <cpuid.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
  struct Result
  {
    std::uint16_t radicandSignExponent;
    std::uint64_t radicandSignificand;
    std::uint16_t signExponent;
    std::uint64_t significand;
    std::uint64_t stored;
  };

  Result Asin(const double x)
  {
    std::uint16_t cw = 0, cw24 = 0;
    unsigned char radicand[10] = {};
    unsigned char ext[10] = {};
    double stored = 0.0;
    asm volatile(
      "fnstcw %[cw]\n\t"
      "movzwl %[cw], %%eax\n\t"
      "andl $0xfffffcff, %%eax\n\t"
      "movw %%ax, %[cw24]\n\t"
      "fldcw %[cw24]\n\t"
      "fldl %[x]\n\t"
      "fld1\n\t"
      "fadd %%st(1), %%st\n\t"
      "fld1\n\t"
      "fsub %%st(2), %%st\n\t"
      "fmulp %%st, %%st(1)\n\t"
      "fsqrt\n\t"
      "fld %%st(0)\n\t"
      "fstpt %[radicand]\n\t"
      "fpatan\n\t"
      "fld %%st(0)\n\t"
      "fstpt %[ext]\n\t"
      "fstpl %[stored]\n\t"
      "fldcw %[cw]\n\t"
      : [cw] "+m"(cw), [cw24] "+m"(cw24), [radicand] "=m"(radicand), [ext] "=m"(ext), [stored] "=m"(stored)
      : [x] "m"(x)
      : "eax", "st", "st(1)", "st(2)", "memory", "cc");
    Result r{};
    std::memcpy(&r.radicandSignificand, radicand, 8);
    std::memcpy(&r.radicandSignExponent, radicand + 8, 2);
    std::memcpy(&r.significand, ext, 8);
    std::memcpy(&r.signExponent, ext + 8, 2);
    std::memcpy(&r.stored, &stored, 8);
    return r;
  }

  void Print(const std::uint64_t bits, const Result& r)
  {
    std::printf("%016llx %04x %016llx %04x %016llx %016llx\n", static_cast<unsigned long long>(bits),
      r.radicandSignExponent, static_cast<unsigned long long>(r.radicandSignificand), r.signExponent,
      static_cast<unsigned long long>(r.significand), static_cast<unsigned long long>(r.stored));
  }
}

int main(int argc, char** argv)
{
  unsigned regs[12] = {};
  char brand[49] = {};
  for (unsigned i = 0; i < 3; ++i) {
    __get_cpuid(0x80000002u + i, &regs[4 * i], &regs[4 * i + 1], &regs[4 * i + 2], &regs[4 * i + 3]);
  }
  std::memcpy(brand, regs, 48);
  std::printf("# cpu %s\n", brand);
  unsigned long long n = 0;
  if (argc == 3 && std::strcmp(argv[1], "list") == 0) {
    std::FILE* f = std::fopen(argv[2], "r");
    unsigned long long bits;
    while (f && std::fscanf(f, "%llx", &bits) == 1) {
      double x;
      std::memcpy(&x, &bits, 8);
      Print(bits, Asin(x));
      ++n;
    }
  } else if (argc == 5 && std::strcmp(argv[1], "sweep") == 0) {
    const std::uint32_t lo = static_cast<std::uint32_t>(std::strtoul(argv[2], nullptr, 0));
    const std::uint32_t hi = static_cast<std::uint32_t>(std::strtoul(argv[3], nullptr, 0));
    const std::uint32_t stride = static_cast<std::uint32_t>(std::strtoul(argv[4], nullptr, 0));
    for (std::uint32_t f = lo; f < hi; ++f) {
      float xf;
      std::memcpy(&xf, &f, 4);
      const double x = xf;
      std::uint64_t bits;
      std::memcpy(&bits, &x, 8);
      const Result r = Asin(x);
      const std::uint32_t low = static_cast<std::uint32_t>(r.significand & 0x7ff);
      if ((low >= 0x3ff && low <= 0x401) || (stride != 0 && (f - lo) % stride == 0)) {
        Print(bits, r);
        ++n;
      }
    }
  } else {
    std::fprintf(stderr, "usage: fpatan_asin_probe list FILE | sweep LO HI STRIDE\n");
    return 2;
  }
  std::fprintf(stderr, "printed %llu\n", n);
  return n > 0 ? 0 : 1;
}
