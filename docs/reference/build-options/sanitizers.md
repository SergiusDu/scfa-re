<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of the sanitizers

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### address-strings

**TAKEN** · a text that a function of the C library gets has to end within its memory

| Where | Option |
|---|---|
| WINDOWS | `strict_string_checks=1` |
| LINUX | `strict_string_checks=1` |
| MACOS | `strict_string_checks=1` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** else only the part that the function reads is looked at
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a text without an end is named, which nothing names without this option
  - does not: a fault that no test reaches
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a text without an end is named, which nothing names without this option
  - does not: a fault that no test reaches
- **Not shown** for WINDOWS: the earlier test used the Microsoft ABI and its static C runtime. The GNU build uses the dynamic Windows UCRT and needs a native run

### address-bounded-copy

**TAKEN** · strndup is not watched where a library of the system calls it

| Where | Option |
|---|---|
| WINDOWS | none: its C library has no strndup ([page](https://learn.microsoft.com/en-us/cpp/c-runtime-library/string-manipulation-crt)) |
| LINUX | none: no test meets a library there that calls it ([`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md)) |
| MACOS | `intercept_strndup=0` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** address-strings takes the text for one without a bound, and calls the PDF reader of macOS faulty, by which SDL loads a cursor. No source of ours calls strndup
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags)
- **Its effect is looked at by:** nothing, only that the option is there
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a program that copies four bytes with the bound four ends well. Without this option it is called faulty, and so is a window of ours
  - does not: another function of the C library with a bound that is treated so

### address-initializers

**TAKEN** · a global that reads another one before that was made is a fault

| Where | Option |
|---|---|
| WINDOWS | none: AddressSanitizer looks at it on Linux only ([page](https://clang.llvm.org/docs/AddressSanitizer.html#initialization-order-checking)) |
| LINUX | `check_initialization_order=1` |
| MACOS | none: as on Windows |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** the order of initializers between files is that of the link, and the registrations of the engine rely on it
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags), [initialization-order-checking](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#initialization-order-checking)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a planted global that is read too early is named, and the one of issue 900
  - does not: what the compiler can make before the program starts

### address-after-return

**TAKEN** · a pointer to a local of a function that has ended is a fault

| Where | Option |
|---|---|
| WINDOWS | none: it breaks exceptions there, see the row address-returned ([`cmake/settings/diagnose.cmake`](../../../cmake/settings/diagnose.cmake)) |
| LINUX | `detect_stack_use_after_return=1` |
| MACOS | `detect_stack_use_after_return=1` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** the memory of the local is used again at once, so nobody would see it otherwise
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags), [stack-use-after-return-uar](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#stack-use-after-return-uar)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a pointer to a local of a function that has ended is named, which nothing names without this option
  - does not: a fault that no test reaches
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: a pointer to a local of a function that has ended is named, which nothing names without this option
  - does not: a fault that no test reaches

### address-ends

**TAKEN** · a program with a fault ends with a number, and writes no report of a crash

| Where | Option |
|---|---|
| WINDOWS | none: it is off there without a word |
| LINUX | none: it is off there without a word |
| MACOS | `abort_on_error=0` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** on macOS AddressSanitizer ends a program by a crash of its own, else by a number that the test sees
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for MACOS: it follows from the manual

### address-traps

**TAKEN** · a program that stops itself by an instruction is reported with its callers

| Where | Option |
|---|---|
| WINDOWS | `handle_sigill=1` |
| LINUX | `handle_sigill=1` `handle_sigtrap=1` |
| MACOS | `handle_sigill=1` `handle_sigtrap=1` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** the checks of the C++ library stop that way and say nothing: row library-checks in cmake/settings/diagnose.cmake
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags)
- **Its effect is looked at by:** [`tests/platform/PlantedFaultTests.cpp`](../../../tests/platform/PlantedFaultTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: the stop of the C++ library is reported with the function that caused it
  - does not: the reason in words: the library gives none
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: the stop of the C++ library is reported with the function that caused it
  - does not: the reason in words: the library gives none
- **Not shown** for WINDOWS: the pinned runtime handles illegal-instruction and breakpoint exceptions through handle_sigill. The libc++ report needs a native run

### address-no-leaks

**TAKEN** · memory that is not given back at the end is no fault

| Where | Option |
|---|---|
| WINDOWS | none: AddressSanitizer looks for leaks on Linux only ([page](https://clang.llvm.org/docs/AddressSanitizer.html#memory-leak-detection)) |
| LINUX | `detect_leaks=0` |
| MACOS | none: AddressSanitizer looks for leaks on Linux only ([page](https://clang.llvm.org/docs/AddressSanitizer.html#memory-leak-detection)) |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** address
- **Why:** 22 of 211 tests end without giving all back, so the look would stop them. It goes on again when these places are cured
- **Manual:** [user-content-run-time-flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags#user-content-run-time-flags)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for LINUX: counted for Linux only in a run in which 42 tests ended early for another fault: Cluster::SetData 2.7 MB, Tss.h 72 bytes, a test 8 bytes

### races-deadlocks

**TAKEN** · two locks that are taken in both orders are named, with both places

| Where | Option |
|---|---|
| WINDOWS | none: LLVM has no ThreadSanitizer for Windows ([page](https://clang.llvm.org/docs/ThreadSanitizer.html#supported-platforms)) |
| LINUX | `second_deadlock_stack=1` |
| MACOS | `detect_deadlocks=1` `second_deadlock_stack=1` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** races
- **Why:** a deadlock shows only now and then, the two orders at every run
- **Manual:** [user-content-runtime-flags](https://github.com/google/sanitizers/wiki/ThreadSanitizerFlags#user-content-runtime-flags)
- **Its effect is looked at by:** [`tests/platform/LockOrderTests.cpp`](../../../tests/platform/LockOrderTests.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: two locks that are taken in both orders are named
  - does not: a deadlock in the game: no page of ours shows one
- **Shown** for MACOS (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#planted-faults)
  - gives: two locks that are taken in both orders are named
  - does not: a deadlock in the game: no page of ours shows one

### races-in-libraries

**TAKEN** · a race in a library that was not compiled for it counts too

| Where | Option |
|---|---|
| WINDOWS | none: LLVM has no ThreadSanitizer for Windows ([page](https://clang.llvm.org/docs/ThreadSanitizer.html#supported-platforms)) |
| LINUX | none: it does so there without a word |
| MACOS | `ignore_noninstrumented_modules=0` |
| ANDROID | none: no preset runs the tests under a sanitizer there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **For:** races
- **Why:** on macOS ThreadSanitizer passes over them by itself
- **Manual:** [user-content-runtime-flags](https://github.com/google/sanitizers/wiki/ThreadSanitizerFlags#user-content-runtime-flags)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for MACOS: nobody has written down a race that it found
