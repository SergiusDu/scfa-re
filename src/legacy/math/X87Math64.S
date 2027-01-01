// The x87 routines of legacy/math/X87Math.cpp for 64-bit processors: the original game's own sequences, one text for Linux,
// Windows and an Intel Mac. What differs is where a caller puts the arguments and where a routine may write:
//
//                         System V                              Windows
//   the n-th float        xmm0..xmm7, counting floats alone     xmm0..xmm3, counting all; from the fifth on the stack
//   the n-th pointer      rdi, rsi, rdx                         rcx, rdx, r8
//   room for values       the 128 bytes below rsp               the caller's 32 bytes above the return address
//
// Every routine is a leaf, so rsp never moves and Windows needs no unwind data. tests/sim_math checks the results bit for
// bit against those of the other systems.

// Included here: scfa_x87_oracle forces it into C++ only, and an undefined macro would read as 0.
#include "platform/PlatformDefines.h"

    .intel_syntax noprefix
    .text

// VALUE(n), for n from 6 to 32: the room that begins n bytes before the end of it. The control words are in the last eight.
#if SCFA_PLATFORM_WINDOWS
#define VALUE(n) [rsp + 40 - n]
#define POINTER_1 rcx
#define POINTER_2 rdx
#define POINTER_3 r8
#else
#define VALUE(n) [rsp - n]
#define POINTER_1 rdi
#define POINTER_2 rsi
#define POINTER_3 rdx
#endif

// Saves the control word at VALUE(8) and loads it with the precision field
// cleared (24-bit) from VALUE(6); RESTORE_CW puts the caller's back.
.macro SET_PC24
    fnstcw  word ptr VALUE(8)
    movzx   eax, word ptr VALUE(8)
    and     eax, 0xfffffcff
    mov     word ptr VALUE(6), ax
    fldcw   word ptr VALUE(6)
.endm

.macro RESTORE_CW
    fldcw   word ptr VALUE(8)
.endm

#if SCFA_PLATFORM_MACOS // Mach-O: a C symbol has a leading underscore, and there is no .type or .size
// For scfa_x87_oracle, which records Intel's results on a Mac with an Intel CPU.
.macro FUNC name
    .globl  _\name
    .p2align 4
_\name:
.endm

.macro ENDF name
.endm
#elif SCFA_PLATFORM_WINDOWS // COFF: a function is an external symbol of type 32, and has no size
.macro FUNC name
    .def    \name
    .scl    2
    .type   32
    .endef
    .globl  \name
    .p2align 4
\name:
.endm

.macro ENDF name
.endm
#else
.macro FUNC name
    .globl  \name
    .type   \name, @function
    .p2align 4
\name:
.endm

.macro ENDF name
    .size   \name, . - \name
.endm
#endif

// int32_t msvc8_x87_round_to_int(float value)
FUNC msvc8_x87_round_to_int
    movss   dword ptr VALUE(16), xmm0
    fld     dword ptr VALUE(16)
    fistp   dword ptr VALUE(16)
    mov     eax, dword ptr VALUE(16)
    ret
ENDF msvc8_x87_round_to_int

// float msvc8_x87_bilinear_height(h00, h01, h10, h11, fracX, fracZ)
FUNC msvc8_x87_bilinear_height
    movss   dword ptr VALUE(32), xmm0    // h00
    movss   dword ptr VALUE(28), xmm1    // h01
    movss   dword ptr VALUE(24), xmm2    // h10
    movss   dword ptr VALUE(20), xmm3    // h11
#if SCFA_PLATFORM_WINDOWS
#define FRACTION_X [rsp + 40]
#define FRACTION_Z [rsp + 48]
#else
    movss   dword ptr VALUE(16), xmm4
    movss   dword ptr VALUE(12), xmm5
#define FRACTION_X VALUE(16)
#define FRACTION_Z VALUE(12)
#endif
    SET_PC24
    fld     dword ptr VALUE(28)
    fld     dword ptr VALUE(32)
    fsub    st(1), st(0)
    fld     dword ptr FRACTION_Z
    fmul    st(2), st(0)
    fxch    st(2)
    faddp   st(1), st(0)
    fld     dword ptr VALUE(20)
    fld     dword ptr VALUE(24)
    fsub    st(1), st(0)
    fxch    st(1)
    fmulp   st(3), st(0)
    faddp   st(2), st(0)
    fsub    st(1), st(0)
    fxch    st(1)
    fmul    dword ptr FRACTION_X
    faddp   st(1), st(0)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_bilinear_height
#undef FRACTION_X
#undef FRACTION_Z

// float msvc8_x87_subtract_bilinear_height(top, h00, h01, h10, h11, fracX,
// fracZ). The same block, then top - height before the store.
FUNC msvc8_x87_subtract_bilinear_height
#if SCFA_PLATFORM_WINDOWS
#define TOP VALUE(32)
#define H00 VALUE(28)
#define H01 VALUE(24)
#define H10 VALUE(20)
#define H11 [rsp + 40]
#define FRACTION_X [rsp + 48]
#define FRACTION_Z [rsp + 56]
#else
#define TOP VALUE(36)
#define H00 VALUE(32)
#define H01 VALUE(28)
#define H10 VALUE(24)
#define H11 VALUE(20)
#define FRACTION_X VALUE(16)
#define FRACTION_Z VALUE(12)
#endif
    movss   dword ptr TOP, xmm0
    movss   dword ptr H00, xmm1
    movss   dword ptr H01, xmm2
    movss   dword ptr H10, xmm3
#if !SCFA_PLATFORM_WINDOWS
    movss   dword ptr H11, xmm4
    movss   dword ptr FRACTION_X, xmm5
    movss   dword ptr FRACTION_Z, xmm6
#endif
    SET_PC24
    fld     dword ptr H01
    fld     dword ptr H00
    fsub    st(1), st(0)
    fld     dword ptr FRACTION_Z
    fmul    st(2), st(0)
    fxch    st(2)
    faddp   st(1), st(0)
    fld     dword ptr H11
    fld     dword ptr H10
    fsub    st(1), st(0)
    fxch    st(1)
    fmulp   st(3), st(0)
    faddp   st(2), st(0)
    fsub    st(1), st(0)
    fxch    st(1)
    fmul    dword ptr FRACTION_X
    faddp   st(1), st(0)
    fsubr   dword ptr TOP
    fstp    dword ptr TOP
    RESTORE_CW
    movss   xmm0, dword ptr TOP
    ret
ENDF msvc8_x87_subtract_bilinear_height
#undef TOP
#undef H00
#undef H01
#undef H10
#undef H11
#undef FRACTION_X
#undef FRACTION_Z

// float msvc8_x87_sinf(float x)
FUNC msvc8_x87_sinf
    movss   dword ptr VALUE(16), xmm0
    fld     dword ptr VALUE(16)
    fsin
    fstp    dword ptr VALUE(16)
    movss   xmm0, dword ptr VALUE(16)
    ret
ENDF msvc8_x87_sinf

// float msvc8_x87_cosf(float x)
FUNC msvc8_x87_cosf
    movss   dword ptr VALUE(16), xmm0
    fld     dword ptr VALUE(16)
    fcos
    fstp    dword ptr VALUE(16)
    movss   xmm0, dword ptr VALUE(16)
    ret
ENDF msvc8_x87_cosf

// float msvc8_x87_tanf(float x)
FUNC msvc8_x87_tanf
    movss   dword ptr VALUE(16), xmm0
    fld     dword ptr VALUE(16)
    fptan                               // tan(x), then 1.0
    fstp    st(0)                       // drop the 1.0
    fstp    dword ptr VALUE(16)
    movss   xmm0, dword ptr VALUE(16)
    ret
ENDF msvc8_x87_tanf

// float msvc8_x87_atan2f(float y, float x)
FUNC msvc8_x87_atan2f
    movss   dword ptr VALUE(16), xmm0    // y
    movss   dword ptr VALUE(12), xmm1    // x
    fld     dword ptr VALUE(16)
    fld     dword ptr VALUE(12)
    fpatan                              // atan(y / x) with the quadrant of (x, y)
    fstp    dword ptr VALUE(16)
    movss   xmm0, dword ptr VALUE(16)
    ret
ENDF msvc8_x87_atan2f

// double msvc8_x87_acos(double x), the simulation's original PC24 CRT lane.
FUNC msvc8_x87_acos
    movsd   qword ptr VALUE(24), xmm0
    SET_PC24
    fld     qword ptr VALUE(24)
    fld1
    fadd    st(0), st(1)
    fld1
    fsub    st(0), st(2)
    fmulp   st(1), st(0)
    fsqrt
    fxch    st(1)
    fpatan
    fstp    qword ptr VALUE(24)
    RESTORE_CW
    movsd   xmm0, qword ptr VALUE(24)
    ret
ENDF msvc8_x87_acos

// double msvc8_x87_asin(double x): atan2(x, sqrt((1 + x) * (1 - x))) at PC24.
FUNC msvc8_x87_asin
    movsd   qword ptr VALUE(24), xmm0
    SET_PC24
    fld     qword ptr VALUE(24)
    fld1
    fadd    st(0), st(1)
    fld1
    fsub    st(0), st(2)
    fmulp   st(1), st(0)
    fsqrt
    fpatan
    fstp    qword ptr VALUE(24)
    RESTORE_CW
    movsd   xmm0, qword ptr VALUE(24)
    ret
ENDF msvc8_x87_asin

// double msvc8_x87_pow(double x, double y): fyl2x, then frndint/f2xm1/fscale, at PC24.
FUNC msvc8_x87_pow
    movsd   qword ptr VALUE(24), xmm0    // x
    movsd   qword ptr VALUE(32), xmm1    // y
    SET_PC24
    fld     qword ptr VALUE(32)
    fld     qword ptr VALUE(24)
    fyl2x
    fld     st(0)
    frndint
    fsubr   st(1), st(0)
    fxch    st(1)
    fchs
    f2xm1
    fld1
    faddp   st(1), st(0)
    fscale
    fstp    st(1)
    fstp    qword ptr VALUE(24)
    RESTORE_CW
    movsd   xmm0, qword ptr VALUE(24)
    ret
ENDF msvc8_x87_pow

// float msvc8_x87_atan2_difference(firstY, firstX, secondY, secondX)
FUNC msvc8_x87_atan2_difference
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    movss   dword ptr VALUE(24), xmm2
    movss   dword ptr VALUE(20), xmm3
    SET_PC24
    fld     dword ptr VALUE(32)
    fld     dword ptr VALUE(28)
    fpatan
    fstp    dword ptr VALUE(32)
    fld     dword ptr VALUE(24)
    fld     dword ptr VALUE(20)
    fpatan
    fsubr   dword ptr VALUE(32)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_atan2_difference

// float msvc8_x87_atan2_plus(float y, float x, float addend)
FUNC msvc8_x87_atan2_plus
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    movss   dword ptr VALUE(24), xmm2
    SET_PC24
    fld     dword ptr VALUE(32)
    fld     dword ptr VALUE(28)
    fpatan
    fadd    dword ptr VALUE(24)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_atan2_plus

// float msvc8_x87_sin_times_cos(float sinArg, float cosArg)
FUNC msvc8_x87_sin_times_cos
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    SET_PC24
    fld     dword ptr VALUE(28)
    fcos
    fld     dword ptr VALUE(32)
    fsin
    fmulp   st(1), st(0)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_sin_times_cos

// float msvc8_x87_sin_of_product_times(float a, float b, float factor)
FUNC msvc8_x87_sin_of_product_times
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    movss   dword ptr VALUE(24), xmm2
    SET_PC24
    fld     dword ptr VALUE(32)
    fmul    dword ptr VALUE(28)
    fsin
    fmul    dword ptr VALUE(24)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_sin_of_product_times

// float msvc8_x87_twister_word_in_range(float lower, float upper, uint32_t word)
FUNC msvc8_x87_twister_word_in_range
#if SCFA_PLATFORM_WINDOWS
#define WORD r8d
#else
#define WORD edi
#endif
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    mov     dword ptr VALUE(24), WORD
    mov     dword ptr VALUE(20), 0x4F800000   // 2^32
    mov     dword ptr VALUE(16), 0x2F800000   // 2^-32
    SET_PC24
    fild    dword ptr VALUE(24)
    test    WORD, WORD
    jge     1f
    fadd    dword ptr VALUE(20)
1:
    fld     dword ptr VALUE(28)
    fld     dword ptr VALUE(32)
    fsub    st(1), st(0)
    fxch    st(2)
    fmulp   st(1), st(0)
    fmul    dword ptr VALUE(16)
    faddp   st(1), st(0)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_twister_word_in_range
#undef WORD

// void msvc8_x87_slerp_spherical_blend(float* out, const float* q1, const float* rhs,
//                                      float angle, float oneMinusT, float t)
FUNC msvc8_x87_slerp_spherical_blend
#if SCFA_PLATFORM_WINDOWS
    movss   dword ptr VALUE(32), xmm3
    mov     eax, dword ptr [rsp + 40]
    mov     dword ptr VALUE(28), eax
    mov     eax, dword ptr [rsp + 48]
    mov     dword ptr VALUE(24), eax
#else
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    movss   dword ptr VALUE(24), xmm2
#endif
    SET_PC24
    fld     dword ptr VALUE(32)
    fld     st(0)
    fsin
    fld1
    fdivrp  st(1), st(0)
    fld     st(1)
    fmul    dword ptr VALUE(28)
    fsin
    fmul    st(0), st(1)
    fld     dword ptr VALUE(24)
    fmulp   st(3), st(0)
    fxch    st(2)
    fsin
    fmulp   st(1), st(0)
    fld     dword ptr [POINTER_2]
    fmul    st(0), st(2)
    fld     dword ptr [POINTER_3]
    fmul    st(0), st(2)
    faddp   st(1), st(0)
    fstp    dword ptr [POINTER_1]
    fld     dword ptr [POINTER_2+4]
    fmul    st(0), st(2)
    fld     dword ptr [POINTER_3+4]
    fmul    st(0), st(2)
    faddp   st(1), st(0)
    fstp    dword ptr [POINTER_1+4]
    fld     dword ptr [POINTER_2+8]
    fmul    st(0), st(2)
    fld     dword ptr [POINTER_3+8]
    fmul    st(0), st(2)
    faddp   st(1), st(0)
    fstp    dword ptr [POINTER_1+8]
    fld     dword ptr [POINTER_2+12]
    fmulp   st(2), st(0)
    fmul    dword ptr [POINTER_3+12]
    faddp   st(1), st(0)
    fstp    dword ptr [POINTER_1+12]
    RESTORE_CW
    ret
ENDF msvc8_x87_slerp_spherical_blend

// float msvc8_x87_intrinsic_exp(float x): MSVC8's /Oi exp expansion at PC24.
FUNC msvc8_x87_intrinsic_exp
    movss   dword ptr VALUE(32), xmm0
    SET_PC24
    fld     dword ptr VALUE(32)
    fldl2e
    fmulp   st(1), st(0)
    fld     st(0)
    frndint
    fxch    st(1)
    fsub    st(0), st(1)
    f2xm1
    fld1
    faddp   st(1), st(0)
    fscale
    fstp    st(1)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_intrinsic_exp

// float msvc8_x87_intrinsic_ln(float x)
FUNC msvc8_x87_intrinsic_ln
    movss   dword ptr VALUE(32), xmm0
    SET_PC24
    fld     dword ptr VALUE(32)
    fldln2
    fxch    st(1)
    fyl2x
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_intrinsic_ln

// float msvc8_x87_intrinsic_ln_quotient(float x, double base)
FUNC msvc8_x87_intrinsic_ln_quotient
    movss   dword ptr VALUE(32), xmm0
    movsd   qword ptr VALUE(24), xmm1
    SET_PC24
    fld     dword ptr VALUE(32)
    fldln2
    fxch    st(1)
    fyl2x
    fld     qword ptr VALUE(24)
    fldln2
    fxch    st(1)
    fyl2x
    fdivp   st(1), st(0)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_intrinsic_ln_quotient

// float msvc8_x87_scaled_ln_quotient(float numerator, float denominator, float scale)
FUNC msvc8_x87_scaled_ln_quotient
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    movss   dword ptr VALUE(24), xmm2
    SET_PC24
    fld     dword ptr VALUE(32)
    fdiv    dword ptr VALUE(28)
    fldln2
    fxch    st(1)
    fyl2x
    fmul    dword ptr VALUE(24)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_scaled_ln_quotient

// float msvc8_x87_intrinsic_log10(float x)
FUNC msvc8_x87_intrinsic_log10
    movss   dword ptr VALUE(32), xmm0
    SET_PC24
    fld     dword ptr VALUE(32)
    fldlg2
    fxch    st(1)
    fyl2x
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_intrinsic_log10

// float msvc8_x87_cos_times_cos(float firstArg, float secondArg)
FUNC msvc8_x87_cos_times_cos
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
    SET_PC24
    fld     dword ptr VALUE(28)
    fcos
    fld     dword ptr VALUE(32)
    fcos
    fmulp   st(1), st(0)
    fstp    dword ptr VALUE(32)
    RESTORE_CW
    movss   xmm0, dword ptr VALUE(32)
    ret
ENDF msvc8_x87_cos_times_cos

// void msvc8_x87_scale_vector_max_length(float* x, float* y, float* z, float maxLength, float lengthSq)
FUNC msvc8_x87_scale_vector_max_length
#if SCFA_PLATFORM_WINDOWS
    movss   dword ptr VALUE(32), xmm3
    mov     eax, dword ptr [rsp + 40]
    mov     dword ptr VALUE(28), eax
#else
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
#endif
    SET_PC24
    fld     dword ptr VALUE(28)
    fsqrt
    fdivr   dword ptr VALUE(32)
    fld     dword ptr [POINTER_1]
    fmul    st(0), st(1)
    fstp    dword ptr [POINTER_1]
    fld     dword ptr [POINTER_2]
    fmul    st(0), st(1)
    fstp    dword ptr [POINTER_2]
    fmul    dword ptr [POINTER_3]
    fstp    dword ptr [POINTER_3]
    RESTORE_CW
    ret
ENDF msvc8_x87_scale_vector_max_length

// void msvc8_x87_scale_vector_to_length(float* dest, const float* source, float lengthSq, float length)
FUNC msvc8_x87_scale_vector_to_length
#if SCFA_PLATFORM_WINDOWS
    movss   dword ptr VALUE(32), xmm2
    movss   dword ptr VALUE(28), xmm3
#else
    movss   dword ptr VALUE(32), xmm0
    movss   dword ptr VALUE(28), xmm1
#endif
    SET_PC24
    fld     dword ptr VALUE(32)
    fsqrt
    fdivr   dword ptr VALUE(28)
    fld     dword ptr [POINTER_2]
    fmul    st(0), st(1)
    fstp    dword ptr [POINTER_1]
    fld     st(0)
    fmul    dword ptr [POINTER_2+4]
    fstp    dword ptr [POINTER_1+4]
    fmul    dword ptr [POINTER_2+8]
    fstp    dword ptr [POINTER_1+8]
    RESTORE_CW
    ret
ENDF msvc8_x87_scale_vector_to_length

// void msvc8_x87_scale_vector(float* dest, const float* source, float scale)
FUNC msvc8_x87_scale_vector
#if SCFA_PLATFORM_WINDOWS
    movss   dword ptr VALUE(32), xmm2
#else
    movss   dword ptr VALUE(32), xmm0
#endif
    SET_PC24
    fld     dword ptr VALUE(32)
    fld     dword ptr [POINTER_2]
    fmul    st(0), st(1)
    fstp    dword ptr [POINTER_1]
    fld     dword ptr [POINTER_2+4]
    fmul    st(0), st(1)
    fstp    dword ptr [POINTER_1+4]
    fmul    dword ptr [POINTER_2+8]
    fstp    dword ptr [POINTER_1+8]
    RESTORE_CW
    ret
ENDF msvc8_x87_scale_vector

// void msvc8_x87_scale_vector_to_length_of(float* dest, const float* source,
//                                          const float* target, float sourceLengthSq)
FUNC msvc8_x87_scale_vector_to_length_of
#if SCFA_PLATFORM_WINDOWS
    movss   dword ptr VALUE(32), xmm3
#else
    movss   dword ptr VALUE(32), xmm0
#endif
    SET_PC24
    fld     dword ptr [POINTER_3]
    fmul    st(0), st(0)
    fld     dword ptr [POINTER_3+4]
    fmul    st(0), st(0)
    faddp   st(1), st(0)
    fld     dword ptr [POINTER_3+8]
    fmul    st(0), st(0)
    faddp   st(1), st(0)
    fdiv    dword ptr VALUE(32)
    fsqrt
    fld     dword ptr [POINTER_2]
    fmul    st(0), st(1)
    fstp    dword ptr [POINTER_1]
    fld     st(0)
    fmul    dword ptr [POINTER_2+4]
    fstp    dword ptr [POINTER_1+4]
    fmul    dword ptr [POINTER_2+8]
    fstp    dword ptr [POINTER_1+8]
    RESTORE_CW
    ret
ENDF msvc8_x87_scale_vector_to_length_of

// float msvc8_x87_box_radius_on_axis(const float* box, const float* axis)
// box: center, axis0..2, extent.
FUNC msvc8_x87_box_radius_on_axis
    SET_PC24
    fld     dword ptr [POINTER_1+0x28]
    fld     dword ptr [POINTER_2+4]
    fmul    st(1), st(0)
    fld     dword ptr [POINTER_1+0x2C]
    fld     dword ptr [POINTER_2+8]
    fmul    st(1), st(0)
    fxch    st(3)
    faddp   st(1), st(0)
    fld     dword ptr [POINTER_1+0x24]
    fld     dword ptr [POINTER_2]
    fmul    st(1), st(0)
    fxch    st(2)
    faddp   st(1), st(0)
    fabs
    fmul    dword ptr [POINTER_1+0x38]
    fld     dword ptr [POINTER_1+0x1C]
    fmul    st(0), st(3)
    fld     dword ptr [POINTER_1+0x20]
    fmul    st(0), st(5)
    faddp   st(1), st(0)
    fld     dword ptr [POINTER_1+0x18]
    fmul    st(0), st(3)
    faddp   st(1), st(0)
    fabs
    fmul    dword ptr [POINTER_1+0x34]
    faddp   st(1), st(0)
    fld     dword ptr [POINTER_1+0x10]
    fmulp   st(3), st(0)
    fld     dword ptr [POINTER_1+0x14]
    fmulp   st(4), st(0)
    fxch    st(2)
    faddp   st(3), st(0)
    fmul    dword ptr [POINTER_1+0x0C]
    faddp   st(2), st(0)
    fxch    st(1)
    fabs
    fmul    dword ptr [POINTER_1+0x30]
    faddp   st(1), st(0)
    fstp    dword ptr VALUE(32)
    movss   xmm0, dword ptr VALUE(32)
    RESTORE_CW
    ret
ENDF msvc8_x87_box_radius_on_axis

// float msvc8_x87_vector_length_zyx(const float* lanes)
FUNC msvc8_x87_vector_length_zyx
    SET_PC24
    fld     dword ptr [POINTER_1+8]
    fmul    st(0), st(0)
    fld     dword ptr [POINTER_1+4]
    fmul    st(0), st(0)
    faddp   st(1), st(0)
    fld     dword ptr [POINTER_1]
    fmul    st(0), st(0)
    faddp   st(1), st(0)
    fsqrt
    fstp    dword ptr VALUE(32)
    movss   xmm0, dword ptr VALUE(32)
    RESTORE_CW
    ret
ENDF msvc8_x87_vector_length_zyx

#if SCFA_PLATFORM_LINUX // ELF: the stack stays non-executable; no other format has such a section
    .section .note.GNU-stack,"",@progbits
#endif
