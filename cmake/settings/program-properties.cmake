# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Owns the code and link settings of finished distributable images.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties

scfa_setting(windows-stack-canary TAKEN compile "checks eligible stack frames" FOR everything
  WHY "a vulnerable stack frame must fail closed when its guard changes"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fstack-protector"
    "llvm/clang/lib/Driver/ToolChains/MinGW.cpp#OPT_fstack_protector"
  GUARD cmake/programs/properties/check-windows-image.cmake
  PROOF WINDOWS OF 25114cd3ae63 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "one checked function of four in both PE probes, and the linker's map names the guard, the handler and the file that refers to them. Without the option it names none"
    NOT "the PE security cookie stays zero and runtime termination requires a Windows test"
    SEEN "docs/development/build/README.md#finished-program-properties"
  WINDOWS -fstack-protector
  LINUX "-- the ELF policy belongs to its toolchain"
  MACOS "-- the Mach-O policy belongs to its toolchain"
  ANDROID "-- the NDK owns the Android stack protector defaults")

scfa_setting(windows-external-debug TAKEN link "a released Windows program has its names and debug data in the PDB alone" FOR named
  WHY "debug data of other people's libraries and a table of names would only make the program larger. The build id stays: with a PDB lld makes it from that file, whatever --build-id says, and debuggers and symbol servers find the PDB of a crash report by it"
  MANUAL "llvm/lld/MinGW/Driver.cpp#OPT_strip_all"
  GUARD cmake/programs/properties/check-windows-image.cmake
  PROOF WINDOWS OF 152a0b8bd912 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "no name and no debug section, and the CodeView record that names the PDB. A small program has 163,328 bytes on x64 and 175,104 on x86. With --strip-debug it had a table of names, and 246,784 and 264,704"
    NOT "the probe does not exercise a debugger or crash symbolization"
    SEEN "docs/development/build/README.md#finished-program-properties"
  WINDOWS -Wl,--strip-all
  LINUX "-- ELF uses its own debug format and packaging"
  MACOS "-- Mach-O uses its own debug format and packaging"
  ANDROID "-- the APK packaging strips native libraries")

scfa_setting(windows-shadow-stack TAKEN link "declares x64 shadow-stack compatibility" FOR named
  WHY "Windows can enforce return-address integrity for the image on capable hardware"
  MANUAL "msvc/cetcompat#remarks" "llvm/lld/COFF/Driver.cpp#cetCompat"
  GUARD cmake/programs/properties/check-windows-image.cmake
  PROOF WINDOWS+X64 OF 1dcf4aafb9c4 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "one four-byte compatibility payload and zero additional instructions in the x64 PE probe"
    NOT "the probe cannot establish hardware enforcement or unwind compatibility on Windows"
    SEEN "docs/development/build/README.md#finished-program-properties"
  WINDOWS -Wl,/cetcompat
  WINDOWS+X86 "-- Microsoft supports this compatibility contract for x64"
  LINUX "-- ELF advertises hardware support through GNU properties"
  MACOS "-- Apple Silicon has a different return-address ABI"
  ANDROID "-- Android targets a different loader ABI")

scfa_setting(windows-strong-stack-canary REFUSED compile "checks frames with any local array or escaping stack address" FOR everything
  WHY "more frames are protected and each protected entry and return does additional work"
  MANUAL "clang/ClangCommandLineReference.html#cmdoption-clang-fstack-protector-strong"
  AGAIN "count the additional protected functions along the simulation and untrusted-input paths"
  GUARD cmake/programs/properties/check-windows-image.cmake
  PROOF WINDOWS OF 9cc2dd28c371 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "two protected functions in each probe against one with the basic mode"
    NOT "the second protected function adds ten emitted instructions in each probe"
    SEEN "docs/development/build/README.md#finished-program-properties"
  WINDOWS -fstack-protector-strong
  LINUX "-- outside the Windows GNU toolchain comparison"
  MACOS "-- outside the Windows GNU toolchain comparison"
  ANDROID "-- outside the Windows GNU toolchain comparison")

scfa_setting(windows-safe-exception-handlers REFUSED link "requires a table of compatible x86 exception handlers" FOR named
  WHY "the operating system can require that each dispatched in-image handler belongs to a linker-built table"
  MANUAL "msvc/safeseh-image-has-safe-exception-handlers#remarks" "llvm/lld/COFF/Writer.cpp#createSEHTable"
  AGAIN "supply compatible CRT objects, annotate the explicit handler and verify fault recovery on Windows"
  GUARD cmake/programs/properties/check-windows-image.cmake
  PROOF WINDOWS+X86 OF 6292eb85b263 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "four diagnostics for incompatible inputs even when linking a small C program"
    NOT "the pinned MinGW runtime and import objects prevent the link before any table can be emitted"
    SEEN "docs/development/build/README.md#finished-program-properties"
  WINDOWS "-- x64 uses unwind records instead of an x86 handler table"
  WINDOWS+X86 -Wl,/safeseh
  LINUX "-- ELF has a different exception ABI"
  MACOS "-- Mach-O has a different exception ABI"
  ANDROID "-- ELF has a different exception ABI")

scfa_setting(windows-control-flow-guard REFUSED compile "checks indirect calls against Windows control flow metadata" FOR everything
  WHY "both compiler instrumentation and a linker-built target table are required for indirect-call enforcement"
  MANUAL "msvc/guard-enable-control-flow-guard#remarks" "llvm/clang/lib/Driver/ToolChains/MinGW.cpp#OPT_mguard_EQ"
  AGAIN "count the dispatches on the simulation path and verify Windows enforcement with the same CRT"
  GUARD cmake/programs/properties/check-windows-image.cmake
  PROOF WINDOWS OF ca0090dd5d09 WITH "llvm 23.1.7 windows-gnu ucrt mingw-w64 20261215 llvm-source 23.1.7" ON 2026-12-27
    GIVES "both probes emit fifteen targets when the same option is also given to the linker"
    NOT "each instrumented indirect call enters a dispatch on x64 or executes an extra check call on x86"
    SEEN "docs/development/build/README.md#finished-program-properties"
  WINDOWS -mguard=cf
  LINUX "-- Windows CFG is a PE loader policy"
  MACOS "-- Windows CFG is a PE loader policy"
  ANDROID "-- Windows CFG is a PE loader policy")
