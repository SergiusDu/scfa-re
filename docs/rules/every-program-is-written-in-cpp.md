# Every program is written in cpp

> Whatever is added to the project, engine, tool, check, test or script, is written in **C++**. What only tells the build what to do is CMake. What stands here in another language is a debt: it does not grow, and it moves to C++.

## Why

Each language brings its own programs, versions, packages, linters, tests and people who know it, on every system. The project had eight beside C++ and kept none of them up in full ([#940](https://github.com/Draiget/scfa-re/issues/940)). What the engine knows already was written a second time, and slower.

## How

1. **Search first:** the engine or a tool often has it already.
2. **New: C++,** laid out [by its data](code-is-laid-out-by-its-data.md), started by a command of [`scfa`](one-command-does-each-task.md).
3. **A change to an old script** is a small fix, or the piece that it touches moves to C++ in the same pull request. No new file, no new function there.
4. **Moved means gone:** the old file, its packages and its linter's settings are deleted in the same change, and both gave the same results on real input before.
5. **Nobody uses it any more?** Delete it.

## Example

| | A check of the documents is needed |
|---|---|
| wrong | a Python script, because it is written in ten minutes |
| right | a rule of [`architecture-guard`](../../tools/architecture-guard), which has read the documents already |

## Guard

[`scfa check`](../../cmake/launch/lint.cmake) refuses a language that [`linters`](../../cmake/launch/linters) does not name. Not held yet: a count by language will refuse a pull request that adds to a language that goes, or one that is not listed below (step 1 of [#940](https://github.com/Draiget/scfa-re/issues/940)).

## Exception

Only where C++ cannot do it, and only these:

| Stays | Because |
|---|---|
| TypeScript of the web page | a browser runs nothing else as well |
| the start files of a command shell | they find CMake, before anything of ours can run; no logic in them |
| Lua | the game and its mods are written in it |
| shaders, assembly | the graphics card and the processor ask for them |
| Java and Gradle of the Android app | the system starts an app by them |
| YAML of the workflows | GitHub reads nothing else; its steps start `scfa` |

The servers in Go move last. Another exception is an issue first, with what C++ cannot do there, and a maintainer decides.
