# Everything is built with the pinned tools or not at all

> Whatever we compile, the game, a helper, a test or a checker, is compiled by the **pinned LLVM** and made with the pinned tools. One is missing or too old? The build **stops before its first step**. It never takes another one.

## Why

A machine without our compiler built the checker of the architecture with the one that lay there. That one was years older, did not know today's C++, and the build failed far from the cause. Where it does not fail, it is worse: a program with other bytes, other warnings and other faults than everybody else's.

## How

1. **One source:** [`tools.cmake`](../../cmake/settings/tools.cmake) names every tool. Its number is [the oldest that builds](a-version-is-a-minimum.md); newer is welcome, older never.
2. **What we can fetch is fetched,** by that row and its digest, on every system.
3. **Look before the first step.** A light script asks whether the computer has all that a build needs: compiler, libraries of the system, SDK, programs. It downloads nothing and builds nothing.
4. **It names everything that is missing at once:** what was found, what is needed, the line that brings it.
5. **No second way.** "Any compiler of this computer", the first one in `PATH`, an older one "for this helper only": none of them.
6. **A program of the machine itself,** such as `sh`, has a row or a reason like every other one.

This look is the one place where a shell script is right: CMake may not be there yet.

## Example

| | The machine has GCC and no LLVM |
|---|---|
| wrong | the helper program is built with GCC |
| right | `llvm-missing: none here, needed: LLVM <release> or newer`, and nothing was built |

## Guard

[`BuildRules.NoOtherCompilerMakesTheChecker`](../../tests/launch/BuildRules.cpp) plants a computer without the pinned compiler: the build has to stop. The toolchain files refuse an older one by `scfa_at_least`.

## Exception

None. A system for which no pinned tool exists is not supported yet, and says so.
