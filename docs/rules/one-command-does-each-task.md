# One command does each task

> `scfa <command>` is **the only way** to build, check, test, start and publish the engine, with the same words on macOS, Linux and Windows.

## Why

A second way has other settings: players with two builds leave each other's game.

## How

1. Look for its command first: `scfa help`.
2. **A new command** is one file in [`cmake/launch/commands`](../../cmake/launch/commands). Its head is the help text, from which [`reference.cmake`](../../cmake/launch/reference.cmake) writes [COMMAND-REFERENCE.md](../reference/COMMAND-REFERENCE.md). It gets a row in the [README](../../README.md#one-command-for-each-task), one in [COMMANDS.md](../development/COMMANDS.md#which-command-and-when), and a file to double-click for each system in [`launch`](../../launch).
3. **A system cannot do it?** Its file in [`systems`](../../cmake/launch/systems) says why. The command refuses with it.
4. **A tool that is [not C++ yet](every-program-is-written-in-cpp.md)** lies in [`tools`](../../tools), and a command starts it. A script needs a row with its reason in [SCRIPTS.md](../development/SCRIPTS.md). Unused, it goes.
5. [`scfa`](../../scfa) and [`scfa.cmd`](../../scfa.cmd) only find CMake and the checkout. A script or a workflow calls the first.

## Example

| | |
|---|---|
| wrong | a new script with `cmake --build` |
| wrong | "run `ctest`" in a guide |
| right | `scfa build release`, or a new command |

## Guard

| Who refuses | What |
|---|---|
| [`EntryRules`](../../tests/launch/EntryRules.cpp) | root files, second build paths and old commands |
| [`BuildRules.RulesCarryTheirSamples`](../../tests/launch/BuildRules.cpp) | `workflow-direct-build`, `workflow-entry-paths`, `workflow-command-names`, `workflow-command-triggers` |
| [`CommandRules`](../../tests/launch/CommandRules.cpp) | a command without help, row, starter or system |
| [`check-files.cmake`](../../cmake/launch/check-files.cmake) | a guide that does by hand what a command does |
| [`command.yml`](../../.github/workflows/command.yml) | a command that no shell finds |

## Exception

What stands with its reason in `kBuildThemselves` and `kRoot` of the first. Both lists only get shorter, but for a file that GitHub or a tool finds only in the root, such as a README in another language: the commit that adds it adds its row to `kRoot`, or `rules` fails on master and in every pull request.
