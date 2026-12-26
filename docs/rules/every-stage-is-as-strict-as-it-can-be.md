# Every stage is as strict as it can be

> Whatever is doubtful **stops**, at every stage and in every form of a build: configure, compiler, linker, tests, scripts, documents, workflows. **Nothing is only shown.**

## Why

What is only shown is passed by, by people and by AI assistants. The daily form let warnings through until the pull request, where they cost a whole run ([#1076](https://github.com/Draiget/scfa-re/issues/1076)).

## How

1. A new check stops from its first day. Is the code not ready for it? Correct the code in the same change.
2. The strictest level that the tool offers. What is left out has its reason beside it, in the tool's one place.
3. The same strictness in daily work as in the pull request, so that green here is green there.
4. A failure that is caught is told and ends the step. No retry, default or `|| true` hides it.
5. You met something that only warns? Make it stop.

## Example

```cmake
# wrong: the daily form shows it, and nobody looks
scfa_mode(DEV Release "daily work" LINE_TABLES)

# right
scfa_mode(DEV Release "daily work" WARNINGS LINE_TABLES)
```

## Guard

[`OptimizeRules.EachFormStopsAtAWarning`](../../tests/launch/OptimizeRules.cpp) finds a form of a build that lets warnings pass. For the compiler and the linker: [A warning stops the build](a-warning-stops-the-build.md). For scripts and workflows, [`check-files.cmake`](../../cmake/launch/check-files.cmake) refuses what hides a failure.

## Exception

Third-party code. A check that has to be weaker [needs a maintainer](a-change-to-a-check-needs-a-maintainer.md).
