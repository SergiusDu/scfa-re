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

## Undecided

### missing-dependencies

**UNDECIDED** · what a source reads of made files, and Ninja does not know, is named

| Where | Option |
|---|---|
| WINDOWS | `-t missingdeps` |
| LINUX | `-t missingdeps` |
| MACOS | `-t missingdeps` |
| ANDROID | `-t missingdeps` |

- **Why:** such a source is not compiled again when the file changes
- **Manual:** [`missingdeps`](https://github.com/ninja-build/ninja/blob/v1.13.2/doc/manual.asciidoc)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has tried it in this project
- **Again:** when it ran in a finished build folder
