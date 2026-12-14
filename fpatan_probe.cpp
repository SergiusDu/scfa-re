// x87 acos as the game's simulation runs it (X87Math64.S msvc8_x87_acos: precision control 24 bits,
// (1 + x)(1 - x), fsqrt, fpatan, fstp m64), on this CPU, for each input of a list.
// usage: fpatan_probe CANDIDATES > results.txt
// Output: a "# cpu" line, then per input: iteration x-bits fpatan-80-bit (sign-exponent, significand) stored-double.
#include <cpuid.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace
{
  struct Result
  {
    std::uint16_t signExponent;
    std::uint64_t significand;
    std::uint64_t stored;
  };

  Result Acos(const double x)
  {
    std::uint16_t cw = 0, cw24 = 0;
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
      "fxch %%st(1)\n\t"
      "fpatan\n\t"
      "fld %%st(0)\n\t"
      "fstpt %[ext]\n\t"
      "fstpl %[stored]\n\t"
      "fldcw %[cw]\n\t"
      : [cw] "+m"(cw), [cw24] "+m"(cw24), [ext] "=m"(ext), [stored] "=m"(stored)
      : [x] "m"(x)
      : "eax", "st", "st(1)", "st(2)", "memory", "cc");
    Result r{};
    std::memcpy(&r.significand, ext, 8);
    std::memcpy(&r.signExponent, ext + 8, 2);
    std::memcpy(&r.stored, &stored, 8);
    return r;
  }
}

int main(int argc, char** argv)
{
  if (argc < 2) {
    return 2;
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
  std::FILE* f = std::fopen(argv[1], "r");
  unsigned long long it, bits;
  unsigned long long n = 0;
  while (f && std::fscanf(f, "%llu %llx", &it, &bits) == 2) {
    double x;
    std::memcpy(&x, &bits, 8);
    const Result r = Acos(x);
    std::printf("%llu %016llx %04x %016llx %016llx\n", it, bits, r.signExponent,
      static_cast<unsigned long long>(r.significand), static_cast<unsigned long long>(r.stored));
    ++n;
  }
  std::fprintf(stderr, "inputs %llu\n", n);
  return n > 0 ? 0 : 1;
}
