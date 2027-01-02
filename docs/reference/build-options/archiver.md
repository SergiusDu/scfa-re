<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of the archiver

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### thin-archive

**TAKEN** · the archive of the engine for the tests names the objects and holds no copy of them

| Where | Option |
|---|---|
| WINDOWS | `--thin` |
| LINUX | none: nobody has measured one there ([`docs/development/build/SIMULATION_AND_RELEASE.md`](../../../docs/development/build/SIMULATION_AND_RELEASE.md)) |
| MACOS | none: Apple's linker takes no thin archive ([`docs/development/build/SIMULATION_AND_RELEASE.md`](../../../docs/development/build/SIMULATION_AND_RELEASE.md)) |
| ANDROID | none: nobody has measured one there ([`docs/development/build/SIMULATION_AND_RELEASE.md`](../../../docs/development/build/SIMULATION_AND_RELEASE.md)) |

- **For:** named
- **Why:** a full one is a file of 426 MB that each link of a test reads again
- **Manual:** [`L261-L265`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/docs/CommandGuide/llvm-ar.rst)
- **Its effect is looked at by:** [`cmake/engine/archive-order.cmake`](../../../cmake/engine/archive-order.cmake)
- **Not shown** for WINDOWS: it was measured with the tests for x64 alone
