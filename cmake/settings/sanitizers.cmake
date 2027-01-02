# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the sanitizers read when a program starts: ASAN_OPTIONS and TSAN_OPTIONS of the test presets. CMakePresets.json cannot read
# a row, so cmake/launch/check-option-rows.cmake compares the two.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row


scfa_setting(address-strings TAKEN sanitizer "a text that a function of the C library gets has to end within its memory" FOR address
  WHY "else only the part that the function reads is looked at"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 48754e8939ce WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a text without an end is named, which nothing names without this option"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF cc4a4493e75a WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a text without an end is named, which nothing names without this option"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED WINDOWS BECAUSE "the earlier test used the Microsoft ABI and its static C runtime. The GNU build uses the dynamic Windows UCRT and needs a native run"
  WINDOWS strict_string_checks=1
  LINUX strict_string_checks=1
  MACOS strict_string_checks=1
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(address-bounded-copy TAKEN sanitizer "strndup is not watched where a library of the system calls it" FOR address
  WHY "address-strings takes the text for one without a bound, and calls the PDF reader of macOS faulty, by which SDL loads a cursor. No source of ours calls strndup"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
  PROOF MACOS OF cb1628c25bcb WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a program that copies four bytes with the bound four ends well. Without this option it is called faulty, and so is a window of ours"
    NOT "another function of the C library with a bound that is treated so"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  WINDOWS "-- its C library has no strndup (https://learn.microsoft.com/en-us/cpp/c-runtime-library/string-manipulation-crt)"
  LINUX "-- no test meets a library there that calls it (docs/measurements/BUILD_OPTIONS.md)"
  MACOS intercept_strndup=0
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(address-initializers TAKEN sanitizer "a global that reads another one before that was made is a fault" FOR address
  WHY "the order of initializers between files is that of the link, and the registrations of the engine rely on it"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
    "clang/AddressSanitizer.html#initialization-order-checking"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 48f15c2f8395 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a planted global that is read too early is named, and the one of issue 900"
    NOT "what the compiler can make before the program starts"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  WINDOWS "-- AddressSanitizer looks at it on Linux only (https://clang.llvm.org/docs/AddressSanitizer.html#initialization-order-checking)"
  LINUX check_initialization_order=1
  MACOS "-- as on Windows"
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(address-after-return TAKEN sanitizer "a pointer to a local of a function that has ended is a fault" FOR address
  WHY "the memory of the local is used again at once, so nobody would see it otherwise"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
    "clang/AddressSanitizer.html#stack-use-after-return-uar"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 4af6ca49f65e WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a pointer to a local of a function that has ended is named, which nothing names without this option"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF 29f4320da638 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "a pointer to a local of a function that has ended is named, which nothing names without this option"
    NOT "a fault that no test reaches"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  WINDOWS "-- it breaks exceptions there, see the row address-returned (cmake/settings/diagnose.cmake)"
  LINUX detect_stack_use_after_return=1
  MACOS detect_stack_use_after_return=1
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(address-ends TAKEN sanitizer "a program with a fault ends with a number, and writes no report of a crash" FOR address
  WHY "on macOS AddressSanitizer ends a program by a crash of its own, else by a number that the test sees"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
  UNPROVED MACOS BECAUSE "it follows from the manual"
  WINDOWS "-- it is off there without a word"
  LINUX "-- it is off there without a word"
  MACOS abort_on_error=0
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(address-traps TAKEN sanitizer "a program that stops itself by an instruction is reported with its callers" FOR address
  WHY "the checks of the C++ library stop that way and say nothing: row library-checks in cmake/settings/diagnose.cmake"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
  GUARD tests/platform/PlantedFaultTests.cpp
  PROOF LINUX OF 43110ec51adf WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "the stop of the C++ library is reported with the function that caused it"
    NOT "the reason in words: the library gives none"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF 39d5ac80aa4a WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "the stop of the C++ library is reported with the function that caused it"
    NOT "the reason in words: the library gives none"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  UNPROVED WINDOWS BECAUSE "the pinned runtime handles illegal-instruction and breakpoint exceptions through handle_sigill. The libc++ report needs a native run"
  WINDOWS handle_sigill=1
  LINUX handle_sigill=1 handle_sigtrap=1
  MACOS handle_sigill=1 handle_sigtrap=1
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(address-no-leaks TAKEN sanitizer "memory that is not given back at the end is no fault" FOR address
  WHY "22 of 211 tests end without giving all back, so the look would stop them. It goes on again when these places are cured"
  MANUAL "sanitizers/AddressSanitizerFlags#user-content-run-time-flags"
  UNPROVED LINUX BECAUSE "counted for Linux only in a run in which 42 tests ended early for another fault: Cluster::SetData 2.7 MB, Tss.h 72 bytes, a test 8 bytes"
  WINDOWS "-- AddressSanitizer looks for leaks on Linux only (https://clang.llvm.org/docs/AddressSanitizer.html#memory-leak-detection)"
  LINUX detect_leaks=0
  MACOS "-- AddressSanitizer looks for leaks on Linux only (https://clang.llvm.org/docs/AddressSanitizer.html#memory-leak-detection)"
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(races-deadlocks TAKEN sanitizer "two locks that are taken in both orders are named, with both places" FOR races
  WHY "a deadlock shows only now and then, the two orders at every run"
  MANUAL "sanitizers/ThreadSanitizerFlags#user-content-runtime-flags"
  GUARD tests/platform/LockOrderTests.cpp
  PROOF LINUX OF ac069f187339 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "two locks that are taken in both orders are named"
    NOT "a deadlock in the game: no page of ours shows one"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  PROOF MACOS OF 7c1961101e51 WITH "llvm 23.1.7" ON 2026-12-26
    GIVES "two locks that are taken in both orders are named"
    NOT "a deadlock in the game: no page of ours shows one"
    SEEN "docs/measurements/BUILD_OPTIONS.md#planted-faults"
  WINDOWS "-- LLVM has no ThreadSanitizer for Windows (https://clang.llvm.org/docs/ThreadSanitizer.html#supported-platforms)"
  LINUX second_deadlock_stack=1
  MACOS detect_deadlocks=1 second_deadlock_stack=1
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")

scfa_setting(races-in-libraries TAKEN sanitizer "a race in a library that was not compiled for it counts too" FOR races
  WHY "on macOS ThreadSanitizer passes over them by itself"
  MANUAL "sanitizers/ThreadSanitizerFlags#user-content-runtime-flags"
  UNPROVED MACOS BECAUSE "nobody has written down a race that it found"
  WINDOWS "-- LLVM has no ThreadSanitizer for Windows (https://clang.llvm.org/docs/ThreadSanitizer.html#supported-platforms)"
  LINUX "-- it does so there without a word"
  MACOS ignore_noninstrumented_modules=0
  ANDROID "-- no preset runs the tests under a sanitizer there (CMakePresets.json)")
