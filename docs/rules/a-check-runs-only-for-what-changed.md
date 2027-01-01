# A check runs only for what changed

> A check or test runs again **only when something that it depends on has changed**. A full run is always there as an option, and is **rare**.

## Why

A run of layers that nobody touched finds nothing, and everybody waits for it: people, AI and the machines of GitHub ([#1009](https://github.com/Draiget/scfa-re/issues/1009)). What is slow is started less often, and then finds faults late.

## How

1. **Start from the difference,** and take in all that depends on it, through every module between.
2. **What a check depends on is more than files:** its own code, its rows, options, tools and their versions. It names them all.
3. **Nobody knows what a change reaches? Then it runs.** Quick never means [weaker](a-check-is-never-weakened.md).
4. **Keep each "passed" by the content of what it saw.** Only a pass is kept, written last.
5. **Cheap before dear:** compiler, text, unit tests, programs, end-to-end and recorded games. A dear one runs when what it shows has changed.
6. **Read once, share the facts.** A file changed: read this file, not all.
7. **No wait and no waste:** one process for many cases, all cores, no fixed sleep, nothing on the disk that memory can hold.
8. **Say what was looked at and what was left out,** as counts.
9. **A full run can be asked for** in each layer, and gives the same verdict: a test shows it.
10. **It runs by itself** after a merge, at night, before a release, and when the check, its tool or its list of dependencies changed.

[Each principle, its source and our ways](../development/build/CHECKS.md#only-what-changed). [`architecture-guard`](../../tools/architecture-guard) is the module where we build quick checks that hold up nobody; a new check of files goes there.

## Example

| | One line of a workflow changed |
|---|---|
| wrong | all tests of the engine |
| right | the rules on this file, and its linter |

## Guard

[`BuildRules.ChangedUsesACompleteGeneration`](../../tests/launch/BuildRules.cpp): the run for a change and the full one agree after each kind of change, and only the changed file is read.

## Exception

A check that takes less time than finding out whether it is needed.
