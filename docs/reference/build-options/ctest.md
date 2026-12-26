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
