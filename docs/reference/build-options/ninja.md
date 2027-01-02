<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of Ninja

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### build-goes-on

**TAKEN** · a build of the tests goes on after a file that does not compile

| Where | Option |
|---|---|
| WINDOWS | `-k` |
| LINUX | `-k` |
| MACOS | `-k` |
| ANDROID | `-k` |

- **Why:** one run then names all faults
- **Manual:** [`failures_allowed`](https://github.com/ninja-build/ninja/blob/v1.13.2/src/ninja.cc)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted the runs that it saved

### made-files-are-inputs

**TAKEN** · a source that reads a made file, and does not name it as an input, fails a test

| Where | Option |
|---|---|
| WINDOWS | `-t missingdeps` |
| LINUX | `-t missingdeps` |
| MACOS | `-t missingdeps` |
| ANDROID | `-t missingdeps` |

- **Why:** it is not compiled again when that file changes, or is compiled before it is there
- **Manual:** [`missingdeps`](https://github.com/ninja-build/ninja/blob/v1.13.2/doc/manual.asciidoc)
- **Its effect is looked at by:** [`cmake/programs/test-programs.cmake`](../../../cmake/programs/test-programs.cmake)
- **Shown** for MACOS (ninja 1.13.2, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#made-files-that-nobody-names)
  - gives: a planted reader is named, and Ninja ends with 3
  - does not: it knows only what this folder has compiled. In the 2526 steps of the tests for macOS there was none
- **Not shown** for WINDOWS, LINUX, ANDROID: the test made_files looks there too, and nobody has planted one

## Undecided

### shared-jobs

**UNDECIDED** · a build inside a build, and the tests, take their jobs from one sum

| Where | Option |
|---|---|
| WINDOWS | `--jobserver-auth=<where>` |
| LINUX | `--jobserver-auth=<where>` |
| MACOS | `--jobserver-auth=<where>` |
| ANDROID | `--jobserver-auth=<where>` |

- **Why:** else two of them start as many as the computer has processors, each
- **Manual:** [`jobserver-auth`](https://github.com/ninja-build/ninja/blob/v1.13.2/doc/manual.asciidoc), [job-server-integration](https://cmake.org/cmake/help/v4.5/manual/ctest.1.html#job-server-integration)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: read in the manuals: Ninja and CTest take jobs from such a sum and offer none, so somebody else has to
- **Again:** when a release of Ninja has --jobserver-pool, which offers the jobs (https://github.com/ninja-build/ninja/pull/2634, merged on 2026-09-03, not in 1.13)
