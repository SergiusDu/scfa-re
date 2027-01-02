# A check is never weakened

> Checks only become **stricter, finer and faster**. None finds less than before, and nobody goes round one.

## Why

Each check stands for a fault that has happened or can. A weaker one lets it back in, and nobody sees the day on which that began. One way past a check makes all of it worthless.

It holds for whatever protects the project, **not only** this: architecture and layers, equal simulation, build settings, speed, memory and threads, the original game's files and mods, versions, workflows, documents, names.

## How

1. **What counts is what it finds.** Every planted fault that was refused before is refused after the change.
2. **Weaker is**
   - a rule, test, assertion or planted fault taken out;
   - fewer files, systems, forms or cases looked at;
   - an error that becomes a warning, or is only shown;
   - a limit, tolerance or reference result moved until it passes;
   - one more exception, suppression, skipped test or retry;
   - a check that runs later, more rarely, or only when asked.
3. **Going round is** another command, language, folder, name or spelling that the check does not see.
4. **Welcome is** all that finds the same or more: exact instead of rough, earlier, only what changed, one check for two, a clearer message.
5. **The check is wrong?** Make it exact: the right case passes, each wrong one is still refused.
6. **The code does not pass?** Cure the code, in the same change.
7. **A hole?** It is [closed at once](a-hole-in-a-check-is-closed-at-once.md).

## Example

| | A rule refuses a file that is right |
|---|---|
| wrong | an exception for its folder |
| right | the rule tells the two cases apart, and both are planted |

## Guard

- [`rule-page`](../../tools/project-rules/adapters/write-rule-page.cpp) compares with the merge base: a rule less, a smaller scope, a planted breach less, an exception more.
- [`BuildRules.RulesCarryTheirSamples`](../../tests/launch/BuildRules.cpp): each planted breach is refused today.
- [`pr-guards.js`](../../.github/scripts/pr-guards.js), from the base branch: a changed check [waits for a maintainer](a-change-to-a-check-needs-a-maintainer.md).

## Exception

What it protects is gone from the project. Then both go in one change.
