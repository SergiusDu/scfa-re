# How a test or a probe hides a fault

A test that cannot fail is worse than none: everybody trusts it. A probe that somebody forgot in the code runs for every player,
and nobody reads what it writes. This page names the patterns, where they were found, and what refuses each of them.

The rule behind it: [a fault that can come back is refused by a check](../../rules/a-fault-that-can-come-back-is-refused-by-a-check.md).

## Two nets

```mermaid
flowchart LR
  A[changed file] --> B{known pattern?}
  B -- yes --> C[refused, with the right way]
  B -- no --> D{new or changed test?}
  D -- yes --> E{seen failing?}
  E -- no --> F[refused: break its subject and show it red]
  E -- yes --> G[passes]
  D -- no --> G
```

1. **Known patterns** are refused by [`architecture-guard`](../../../tools/architecture-guard), which judges the changed files only.
2. **Unknown ones** are found by the second net: a new or changed test has to be seen failing once, with its subject broken.

## Patterns

Read on `master` at `968452f185`, 26 December 2026. *Candidates* were found by their form and are not opened yet.

### Probes that stay in the code

| Pattern | Found | What it hides | Refused by |
|---|---|---|---|
| writes to a debugger, past the log | 16 calls in 7 files, [#1270](https://github.com/Draiget/scfa-re/issues/1270) | a real failure that no log names | the call is allowed in the log and in the platform's layer only |
| throws, and catches it in the same function with an empty handler | 2, [#1261](https://github.com/Draiget/scfa-re/issues/1261) | nothing, it misleads | the form itself |
| is switched on by a variable or a file that no page names | 2 seen: `dumpshadow.on`, `SCFA_SHADOW_CASCADE_LOG` | that it exists | each switch has its row in [`SWITCHES.md`](../../reference/SWITCHES.md) |
| counts by itself how often it may speak | 78 counters, 12 of them traces | why it was added | one function of the log does it, with the reason |
| traces in a script or workflow: `set -x`, `echo DEBUG`, `debugger`, `breakpoint()` | none | | the form itself, in each language |

### Tests that cannot fail

| Pattern | Found | What it hides | Refused by |
|---|---|---|---|
| expects nothing, or only `SUCCEED()` | 34 candidates of 6,094 tests; most of them hand on to a helper that does expect | that the call may do anything | no expectation in the test or in what it calls |
| compares a thing with itself or with a constant | 3 candidates | a wrong result that is wrong both times | both sides are the same words |
| expects only inside of a loop or a branch | 43 candidates | that the loop ran zero times | one expectation outside, or on the number of turns |
| lacks its files, prints a line and passes | 4 files, [#1271](https://github.com/Draiget/scfa-re/issues/1271) | that nothing was tested | a test leaves early by `GTEST_SKIP` with its reason only |
| skips everything and counts as passed | [#889](https://github.com/Draiget/scfa-re/issues/889) | the same | the run knows a skip |
| runs on no machine | 13 files in [#1271](https://github.com/Draiget/scfa-re/issues/1271), 21 tests in [#964](https://github.com/Draiget/scfa-re/issues/964), 16 that are switched off by `DISABLED_` | everything | each test ran somewhere in the last run of all systems |
| a step that did nothing says "done" | [#1245](https://github.com/Draiget/scfa-re/issues/1245), [#1257](https://github.com/Draiget/scfa-re/issues/1257), [#1260](https://github.com/Draiget/scfa-re/issues/1260), [#1266](https://github.com/Draiget/scfa-re/issues/1266) | a wrong script | each step ends in a verdict, an unknown one in a failure |
| tests a copy of the code | [#961](https://github.com/Draiget/scfa-re/issues/961) | a change of the original | the copy is made by the build, or compared with its source |
| a failure is swallowed: `\|\| true`, `continue-on-error` | refused already, [`pr-guards.js`](../../../.github/scripts/pr-guards.js) | the red step | that check |

### Tests that pass or fail by luck

| Pattern | Found | What it hides | Refused by |
|---|---|---|---|
| takes a pause for the proof that something happened | 62 candidates; [#1102](https://github.com/Draiget/scfa-re/issues/1102), [#1238](https://github.com/Draiget/scfa-re/issues/1238) | the case that it was written for | a wait for the event, no fixed pause |
| judges by a time | 20 candidates; [#823](https://github.com/Draiget/scfa-re/issues/823) | a slow machine | counts of work instead |
| needs another test, another folder or another checkout | [#923](https://github.com/Draiget/scfa-re/issues/923), [#996](https://github.com/Draiget/scfa-re/issues/996), [#1096](https://github.com/Draiget/scfa-re/issues/1096) | that alone it fails | the tests run in an order by chance and each one alone |
| takes another input each time | 1 candidate; [#824](https://github.com/Draiget/scfa-re/issues/824) | which input failed | a fixed seed that is printed |
| repeats a number of the code | [#1213](https://github.com/Draiget/scfa-re/issues/1213) | that the number was changed on purpose | the test reads it from its owner |
| expects one system | [#622](https://github.com/Draiget/scfa-re/issues/622), [#1237](https://github.com/Draiget/scfa-re/issues/1237) | the others | every system runs it |

## State

Nothing of the two nets is built yet but the row that says so. This page changes with each rule that is.
