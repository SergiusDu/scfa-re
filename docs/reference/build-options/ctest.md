<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of CTest

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### test-output

**TAKEN** · a test that fails shows what it printed

| Where | Option |
|---|---|
| WINDOWS | `--output-on-failure` |
| LINUX | `--output-on-failure` |
| MACOS | `--output-on-failure` |
| ANDROID | `--output-on-failure` |

- **Why:** else its output is in a file of a computer that is gone when somebody reads the log
- **Manual:** [cmdoption-ctest-output-on-failure](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-output-on-failure)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the manual

### test-some

**TAKEN** · a choice that fits no test is a failure

| Where | Option |
|---|---|
| WINDOWS | `--no-tests=error` |
| LINUX | `--no-tests=error` |
| MACOS | `--no-tests=error` |
| ANDROID | `--no-tests=error` |

- **Why:** a renamed test would be left out, and the run would be green
- **Manual:** [cmdoption-ctest-no-tests](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-no-tests)
- **Its effect is looked at by:** [`cmake/launch/check-files.cmake`](../../../cmake/launch/check-files.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the manual

### test-side-by-side

**TAKEN** · as many tests at once as the computer has processors

| Where | Option |
|---|---|
| WINDOWS | `--parallel` |
| LINUX | `--parallel` |
| MACOS | `--parallel` |
| ANDROID | `--parallel` |

- **Why:** each test is a program of its own, and most take less than a second
- **Manual:** [cmdoption-ctest-parallel](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-parallel)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the numbers

### test-no-limit

**TAKEN** · no test is ended because of its time

| Where | Option |
|---|---|
| WINDOWS | `--timeout` |
| LINUX | `--timeout` |
| MACOS | `--timeout` |
| ANDROID | `--timeout` |

- **Why:** a busy computer is slower, and a limit fails a test that is right. CTest has one of 25 minutes by itself
- **Manual:** [cmdoption-ctest-timeout](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-timeout)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: docs/rules/every-program-fails-early-loudly-and-never-stalls.md says why. Nobody has counted the tests that it ended

### test-choice

**TAKEN** · which build folder, and which of its tests

| Where | Option |
|---|---|
| WINDOWS | `--test-dir` `--preset` `-R` `-L` `-LE` `--rerun-failed` `--show-only` `--verbose` |
| LINUX | `--test-dir` `--preset` `-R` `-L` `-LE` `--rerun-failed` `--show-only` `--verbose` |
| MACOS | `--test-dir` `--preset` `-R` `-L` `-LE` `--rerun-failed` `--show-only` `--verbose` |
| ANDROID | `--test-dir` `--preset` `-R` `-L` `-LE` `--rerun-failed` `--show-only` `--verbose` |

- **Why:** a run names what it is about
- **Manual:** [cmdoption-ctest-test-dir](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-test-dir), [cmdoption-ctest-R](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-R)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it chooses tests, and changes none

### tests-without-a-case

**TAKEN** · a program of GoogleTest that has no case, or whose filter names none, fails

| Where | Option |
|---|---|
| WINDOWS | `GTEST_FAIL_IF_NO_TEST_LINKED=1` `GTEST_FAIL_IF_NO_TEST_SELECTED=1` |
| LINUX | `GTEST_FAIL_IF_NO_TEST_LINKED=1` `GTEST_FAIL_IF_NO_TEST_SELECTED=1` |
| MACOS | `GTEST_FAIL_IF_NO_TEST_LINKED=1` `GTEST_FAIL_IF_NO_TEST_SELECTED=1` |
| ANDROID | `GTEST_FAIL_IF_NO_TEST_LINKED=1` `GTEST_FAIL_IF_NO_TEST_SELECTED=1` |

- **Why:** a case with another name, or whose file is no longer linked, would pass without having run
- **Manual:** [`GTEST_FAIL_IF_NO_TEST_LINKED`](https://github.com/google/googletest/blob/v1.18.0/docs/advanced.md), [`GTEST_FAIL_IF_NO_TEST_SELECTED`](https://github.com/google/googletest/blob/v1.18.0/docs/advanced.md)
- **Its effect is looked at by:** [`tests/launch/PartRules.cpp`](../../../tests/launch/PartRules.cpp)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the guard plants it in the text of our file. No page of ours shows a program that failed by it

### names-in-a-report

**TAKEN** · a report of a sanitizer names the function and the line of each address

| Where | Option |
|---|---|
| WINDOWS | none: the runtime asks the system there ([page](https://github.com/llvm/llvm-project/blob/main/compiler-rt/lib/sanitizer_common/sanitizer_symbolizer_win.cpp)) |
| LINUX | `ASAN_SYMBOLIZER_PATH=<llvm-symbolizer>` `TSAN_SYMBOLIZER_PATH=<llvm-symbolizer>` |
| MACOS | none: the runtime finds atos of the system by itself ([page](https://github.com/llvm/llvm-project/blob/main/compiler-rt/lib/sanitizer_common/sanitizer_symbolizer_posix_libcdep.cpp)) |
| ANDROID | none: no preset runs the tests there ([`CMakePresets.json`](../../../CMakePresets.json)) |

- **Why:** bare addresses tell nobody where the fault is, and are others in each build
- **Manual:** [symbolizing-the-reports](https://releases.llvm.org/23.1.0/tools/clang/docs/AddressSanitizer.html#symbolizing-the-reports)
- **Its effect is looked at by:** [`tests/launch/PartRules.cpp`](../../../tests/launch/PartRules.cpp)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#names-in-a-report)
  - gives: each line of a report has its function, file and line. Without it 22 reports had bare addresses only
  - does not: what it costs: a report ends the test

### tests-not-again

**TAKEN** · ctest gets the names of the tests that have not passed with what they would read now, and writes down how each one ends, with all that it printed

| Where | Option |
|---|---|
| WINDOWS | `--tests-from-file <file>` `--output-junit <file>` `--test-output-size-passed 0` |
| LINUX | `--tests-from-file <file>` `--output-junit <file>` `--test-output-size-passed 0` |
| MACOS | `--tests-from-file <file>` `--output-junit <file>` `--test-output-size-passed 0` |
| ANDROID | `--tests-from-file <file>` `--output-junit <file>` `--test-output-size-passed 0` |

- **Why:** a test that passed would say again what it has said. What it read is known by its content, in a record of our own: tests-passed.txt
- **Manual:** [cmdoption-ctest-tests-from-file](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-tests-from-file), [cmdoption-ctest-output-junit](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-output-junit), [cmdoption-ctest-test-output-size-passed](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-test-output-size-passed)
- **Its effect is looked at by:** [`tests/launch/passed-tests.cmake`](../../../tests/launch/passed-tests.cmake)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-26), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#tests-that-passed)
  - gives: with nothing changed 31 of 225 tests run, in 6 s. All of them take 256 s
  - does not: a change of the engine: all programs that have it link again, so their tests run
- **Not shown** for WINDOWS, LINUX: the test passed_tests shows there that it leaves the right ones out, and no second run was timed
- **Not shown** for ANDROID: no preset runs the tests there

## Tried and refused

### tests-by-their-stamps

**REFUSED** · ctest itself leaves out each test whose stamp is newer than the files of its row

| Where | Option |
|---|---|
| WINDOWS | `--out-of-date` |
| LINUX | `--out-of-date` |
| MACOS | `--out-of-date` |
| ANDROID | `--out-of-date` |

- **Why:** a test that failed last time can be left out, as its stamp is there too. Row tests-not-again does it by the content
- **Manual:** [cmdoption-ctest-out-of-date](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-out-of-date)
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#tests-that-passed)
  - gives: a test passes, fails in the next run, and is left out of the third one, which says that no test was found
  - does not: stamps read no file, and ours reads all of them, which takes less than a second
- **Not shown** for WINDOWS, LINUX, ANDROID: ctest is the same there, and nobody has run it
- **Again:** ctest writes a stamp only for a test that passed, and compares contents

## Undecided

### tests-in-another-order

**UNDECIDED** · the tests, and the cases in each program, run in another order each time

| Where | Option |
|---|---|
| WINDOWS | `--schedule-random` `--schedule-random-seed <number>` `GTEST_SHUFFLE=1` |
| LINUX | `--schedule-random` `--schedule-random-seed <number>` `GTEST_SHUFFLE=1` |
| MACOS | `--schedule-random` `--schedule-random-seed <number>` `GTEST_SHUFFLE=1` |
| ANDROID | `--schedule-random` `--schedule-random-seed <number>` `GTEST_SHUFFLE=1` |

- **Why:** a case that passes only behind another one hides a fault, in itself or in the engine
- **Manual:** [cmdoption-ctest-schedule-random](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-schedule-random)
- **Shown** for LINUX (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#tests-in-another-order)
  - gives: in three orders two of 209 tests fail, render_math and netlink, which pass in the order of their files
  - does not: an order shows only a part: 11 and 3333 show one of the two, 222 shows both
- **Shown** for MACOS (cmake 4.5.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#tests-in-another-order)
  - gives: in two of four orders netlink fails
  - does not: render_math passes here in all four
- **Not shown** for WINDOWS, ANDROID: nobody has tried it there
- **Again:** when the two programs that it names pass in any order

### tests-that-end-early

**UNDECIDED** · a program of tests that ends before its last case leaves a file behind

| Where | Option |
|---|---|
| WINDOWS | `TEST_PREMATURE_EXIT_FILE=<file>` |
| LINUX | `TEST_PREMATURE_EXIT_FILE=<file>` |
| MACOS | `TEST_PREMATURE_EXIT_FILE=<file>` |
| ANDROID | `TEST_PREMATURE_EXIT_FILE=<file>` |

- **Why:** a case that calls exit(0) ends the others too, and the program says that all is well
- **Manual:** [`TEST_PREMATURE_EXIT_FILE`](https://github.com/google/googletest/blob/v1.18.0/docs/advanced.md)
- **Shown** for LINUX (googletest 1.18.0, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#a-program-that-ends-before-its-cases-do)
  - gives: none of the 183 programs with GoogleTest leaves the file, so none ends early today
  - does not: ctest does not look for the file: something of ours would have to
- **Not shown** for WINDOWS, MACOS, ANDROID: the programs were run so on Linux alone
- **Again:** when a program ends early once, or ctest looks for the file

### test-under-a-program

**UNDECIDED** · CTest starts each test by a program of ours

| Where | Option |
|---|---|
| WINDOWS | `CMAKE_TEST_LAUNCHER=<program>` `CMAKE_CROSSCOMPILING_EMULATOR=<program>` |
| LINUX | `CMAKE_TEST_LAUNCHER=<program>` `CMAKE_CROSSCOMPILING_EMULATOR=<program>` |
| MACOS | `CMAKE_TEST_LAUNCHER=<program>` `CMAKE_CROSSCOMPILING_EMULATOR=<program>` |
| ANDROID | `CMAKE_TEST_LAUNCHER=<program>` `CMAKE_CROSSCOMPILING_EMULATOR=<program>` |

- **Why:** a test that stands would be named by the one that started it
- **Manual:** [prop_tgt:TEST_LAUNCHER](https://cmake.org/cmake/help/v4.5/prop_tgt/TEST_LAUNCHER.html#prop_tgt:TEST_LAUNCHER), [prop_tgt:CROSSCOMPILING_EMULATOR](https://cmake.org/cmake/help/v4.5/prop_tgt/CROSSCOMPILING_EMULATOR.html#prop_tgt:CROSSCOMPILING_EMULATOR)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: one program watches ctest and all tests at once (tools/testwatch/TestWatch.cpp), which is one start and not one for each test. A phone has its emulator from cmake/base/marks/test.cmake
- **Again:** when a system needs a program before each test

### tests-by-what-they-need

**UNDECIDED** · a test says how many processors, how much memory or which thing it needs for itself, and CTest starts others beside it by that

| Where | Option |
|---|---|
| WINDOWS | `PROCESSORS=<n>` `PROCESSOR_AFFINITY=ON` `RUN_SERIAL=ON` `RESOURCE_LOCK=<name>` `RESOURCE_GROUPS=<what>` `RESOURCE_ERROR_ACTION=<what>` `--resource-spec-file` `--test-load` |
| LINUX | `PROCESSORS=<n>` `PROCESSOR_AFFINITY=ON` `RUN_SERIAL=ON` `RESOURCE_LOCK=<name>` `RESOURCE_GROUPS=<what>` `RESOURCE_ERROR_ACTION=<what>` `--resource-spec-file` `--test-load` |
| MACOS | `PROCESSORS=<n>` `PROCESSOR_AFFINITY=ON` `RUN_SERIAL=ON` `RESOURCE_LOCK=<name>` `RESOURCE_GROUPS=<what>` `RESOURCE_ERROR_ACTION=<what>` `--resource-spec-file` `--test-load` |
| ANDROID | `PROCESSORS=<n>` `PROCESSOR_AFFINITY=ON` `RUN_SERIAL=ON` `RESOURCE_LOCK=<name>` `RESOURCE_GROUPS=<what>` `RESOURCE_ERROR_ACTION=<what>` `--resource-spec-file` `--test-load` |

- **Why:** a test with many threads beside as many others is slow, and one that counts time can fail
- **Manual:** [prop_test:PROCESSORS](https://cmake.org/cmake/help/v4.5/prop_test/PROCESSORS.html#prop_test:PROCESSORS), [resource-allocation](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#resource-allocation), [prop_test:RESOURCE_LOCK](https://cmake.org/cmake/help/v4.5/prop_test/RESOURCE_LOCK.html#prop_test:RESOURCE_LOCK), [cmdoption-ctest-test-load](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#cmdoption-ctest-test-load)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: read in the manual. In a run of 217 tests, ten at a time, none failed because of another one, and nobody has compared the times
- **Again:** when the record shows tests that were slow by each other, or one that fails only beside others
