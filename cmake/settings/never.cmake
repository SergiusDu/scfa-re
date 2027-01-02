# Never, in any build of any system, or in none that is optimized (WHEN OPTIMIZED). The option of the chosen row of
# cmake/settings/processors.cmake is the one exception to the rows about processors, and a row that names an -mllvm switch the one for that.
#
# A row is its name, a regular expression for one whole argument, what it would do, its manual and proof, and arguments LIKE those that it is about: the
# check plants each of them at every run. An option of clang can stand behind /clang: too, which the reader adds. That the
# opposite of an option in the other files is not there, as -fstrict-aliasing for -fno-strict-aliasing, needs no row.
#
# TRIED_BY <rows>, only for one that is about nothing but speed: `scfa benchmark` may exchange such a row on one side, and the very words that
# the row has then are not refused in that build. What touches the game's arithmetic never has it: no trial may play another game.

scfa_never(fast-math "-(ffast-math|Ofast)|/fp:(fast|strict|contract)|-ffp-model=(fast|aggressive|strict)"
  "the compiler may compute other bits"
  MANUAL "clang/UsersManual.html#cmdoption-ffast-math"
    "clang/UsersManual.html#cmdoption-ffp-model"
    "msvc/fp-specify-floating-point-behavior#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the manual says it, and nobody has played a recorded game with it"
  LIKE -ffast-math -Ofast /fp:fast -ffp-model=fast)
scfa_never(fused-operations "-ffp-contract=(on|fast|fast-honor-pragmas)"
  "a product and a sum become one operation, which rounds once"
  MANUAL "clang/UsersManual.html#cmdoption-ffp-contract"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the manual says it, and nobody has played a recorded game with it"
  LIKE -ffp-contract=on -ffp-contract=fast)
scfa_never(unsafe-math "-f(un|no-un)?safe-math-optimizations|-f(associative|reciprocal|finite)-math(-only)?"
  "the compiler may compute other bits"
  MANUAL "clang/UsersManual.html#cmdoption-f-no-unsafe-math-optimizations"
    "clang/UsersManual.html#cmdoption-f-no-associative-math"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the manual says it, and nobody has played a recorded game with it"
  LIKE -funsafe-math-optimizations -freciprocal-math -ffinite-math-only)
scfa_never(zeros-and-nans "-fno-(signed-zeros|honor-nans|honor-infinities)|-fdenormal-fp-math.*|-ffp-exception-behavior=.*"
  "the compiler may compute other bits"
  MANUAL "clang/UsersManual.html#cmdoption-f-no-signed-zeros"
    "clang/UsersManual.html#cmdoption-f-no-honor-nans"
    "clang/UsersManual.html#cmdoption-ffp-exception-behavior"
    "clang/UsersManual.html#cmdoption-fdenormal-fp-math"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the manual says it, and nobody has played a recorded game with it"
  LIKE -fno-signed-zeros -fdenormal-fp-math=preserve-sign)
scfa_never(unsigned-char "-funsigned-char"
  "a char loses its sign, and the simulation reads its data wrong"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-funsigned-char"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the types of the data, and nobody has tried it"
  LIKE -funsigned-char)
scfa_never(other-processor "-m(arch|cpu|tune)=.*|-m(fma|avx.*|f16c|bmi2?)|/arch:.*"
  "a game for a processor that nobody chose does not start on an older one"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-march"
    "clang/ClangCommandLineReference.html#cmdoption-clang-mcpu"
    "msvc/arch-x64#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the instructions of the processors, and nobody has written down a case"
  LIKE -march=native -mcpu=apple-m4 -mfma -mavx2 /arch:AVX2)
# The name of a target can name a processor too. CMake gives each command the one of its toolchain file, so those pass:
# the plain 64-bit and 32-bit processors of the systems that the game is for.
set(SCFA_TARGETS "--target=((x86_64|i686)-w64-windows-gnu|(aarch64|x86_64)-none-linux-android[0-9]+)")
scfa_never(other-target "--?target[= ][^ \"]+|-arch (x86_64h|arm64e)"
  "the name of a target chooses a processor by the back door"
  MANUAL "clang/CrossCompilation.html#target-triple"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the names of the targets, and nobody has written down a case"
  LIKE --target=x86_64h-apple-macos14 --target=armv9-none-linux-android28 "-target x86_64h-apple-macos14" "-arch arm64e")
scfa_never(strict-vtable-pointers "-fstrict-vtable-pointers"
  "the compiler may go on with the class that an object's memory had before"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fstrict-vtable-pointers"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the manual. Nobody has counted where the engine makes one object in the place of another"
  LIKE -fstrict-vtable-pointers)
scfa_never(inner-switches "-mllvm(=[^ \";]*)?"
  "an inner switch of the compiler is for its authors: one that no row of cmake/settings names was never measured"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-mllvm"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it is about switches that nobody has looked at"
  LIKE -mllvm -mllvm=-inline-threshold=9)
scfa_never(options-in-a-file "@[^ \";]+|--config(-[a-z]+-dir)?([ =][^ \";]+)?"
  "the options in that file are not in the command, where the check of the commands reads them"
  MANUAL "clang/UsersManual.html#configuration-files"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from how the check reads. No case was seen"
  LIKE @more.rsp --config=more.cfg "--config more.cfg")
scfa_never(builtin-functions "-fbuiltin"
  "the compiler may answer a call of the C library itself, with other bits"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fbuiltin"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has played a recorded game with it"
  LIKE -fbuiltin)
scfa_never(split-lto-unit "-fsplit-lto-unit"
  "files that only register something start before all others, in another order than on other systems"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fsplit-lto-unit"
  GUARD cmake/engine/start-order.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the configure for Android stopped with split objects. No page of ours has its message"
  LIKE -fsplit-lto-unit)
scfa_never(no-outline-atomics "-mno-outline-atomics"
  "each atomic operation is slow on all newer phones"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-mno-outline-atomics"
  UNPROVED ANDROID LINUX+ARM64 BECAUSE "it follows from the instructions of newer processors, and nobody has timed it"
  LIKE -mno-outline-atomics)
scfa_never(small-pages "-Wl,-z,max-page-size=(4096|0x1000)"
  "phones with memory pages of 16 KB do not start the game"
  MANUAL "llvm/lld/ELF/Driver.cpp#max-page-size"
  UNPROVED ANDROID BECAUSE "no phone with such pages has tried it here"
  LIKE -Wl,-z,max-page-size=4096)
scfa_never(less-optimized "-O[01sz]|-O2|/O[d1]"
  "the compiler does less than it can for the speed of the game" WHEN OPTIMIZED
  TRIED_BY optimize optimize-link
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-O"
    "msvc/o1-o2-minimize-size-maximize-speed#remarks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared a game with each of these levels"
  LIKE -O0 -O2 -Os /Od)

# The compiler gets new options for floating point and for processors with each release, and one that nobody listed above
# would pass. So each argument that begins like this has to stand in a row of cmake/settings that holds for the build.
# CMake supplies the macOS deployment target and the Windows subsystem selectors. The latter choose the PE entry
# subsystem, with no effect on instruction selection or arithmetic. The exact spellings are covered by the link-of-cmake row.
scfa_only_by_a_row(
  "-f(no-)?(fp-|excess-precision|float-|cx-|complex-arithmetic|approx-func|honor-|denormal-|signed-zeros|veclib|[a-z-]*math)"
  "it can change a result of the simulation" LIKE -ffp-eval-method=double -ffp-invented=1 -fexcess-precision=fast
  -frounding-math -fveclib=SLEEF)
scfa_only_by_a_row("-m[a-z0-9]|-target-(cpu|feature)|[-/](arch|fp):"
  "it chooses the processor, or how it computes" LIKE -mfpmath=387 -mlong-double-64 -msse4.2 -minvented -fp:fast /arch:AVX9
    -mwindows-invented -mconsole-invented
  UNLESS "-mmacosx-version-min=|-mllvm|-mwindows$|-mconsole$")
# What follows -Xclang goes past the options that people have. CMake itself writes these three, for precompiled headers.
scfa_only_by_a_row("-Xclang[ =][-@]" "an inner option of the compiler can change a result, and nobody measured it"
  LIKE "-Xclang -menable-no-nans" "-Xclang -fno-invented" "-Xclang=-disable-llvm-passes"
  UNLESS "-Xclang -(include|include-pch|emit-pch)$")
# With ThinLTO the linker makes the machine code, so its words count like the compiler's. They reach it in one argument
# behind commas (-Wl,), as an argument of their own (-Xlinker), with an equals sign or a colon (lld-link), or in a file.
scfa_only_by_a_row("-Wl,([^ \";]*,)?(--?(mllvm|mcpu|mattr|plugin-opt|lto[-_])|@)|--?(plugin-opt|lto[-_]|mattr)|[-/][mM][lL][lL][vV][mM][:=]"
  "the linker makes the code of a ThinLTO build, and this can change a result"
  LIKE -Wl,-mllvm,-fp-contract=fast -Wl,--gc-sections,-mllvm,-fp-contract=fast -Wl,-mllvm=-fp-contract=fast -Wl,-mcpu,apple-m4
  -Wl,-mcpu=apple-m4 -Wl,-mattr=+fma -Wl,--plugin-opt=-fp-contract=fast -Wl,-plugin-opt,mcpu=x86-64-v3 -Wl,--lto-O1
  -Wl,-lto_library,/other/libLTO.dylib -Wl,@more.rsp
  "-Xlinker -mllvm -Xlinker -fp-contract=fast" "-Xlinker --plugin-opt=-fp-contract=fast" "-Xlinker -mcpu=apple-m4"
  "-Xlinker -lto_library -Xlinker /other/libLTO.dylib" "-Xlinker @more.rsp"
  /mllvm:-fp-contract=fast -mllvm:-fp-contract=fast /MLLVM:-fp-contract=fast /mllvm=-fp-contract=fast)
