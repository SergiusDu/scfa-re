# No way back to slow checks

## What it is for

The checks once took so long that nobody could work. Whoever changes the project without knowing this, a person or an
AI assistant, is stopped before that can come back, and the message says what to do instead.

## How it works

The price of a change is counted, not timed. For each kind of change (a document, one source, a header that nearly
everything includes, a test, a rule, an option, a workflow) the [graph](../order/graph-of-build-work.md) says which steps,
tests and jobs start. Each has a row that allows it, with its reason. More than the rows allow is refused before anything is
compiled.

## Ways to slow checks, and what refuses each

| Way | Refused by |
|---|---|
| a check or test that starts for any change, as it "reads everything" | its inputs are named; the whole checkout is an exception with a reason and a last day |
| a step that is always out of date, or hangs behind a link | the one door for steps: inputs, outputs, reason |
| a script or test that walks through the repository by itself | the one reader of files, `architecture-guard` |
| one program compiled by two jobs | the graph: one maker for each output |
| a job that finds nothing of its own | its row names what it alone finds |
| a fixed wait, a repeated run, a process for each file | the rules of the text |
| a dear check before a cheap one that could stop it | the order of the graph |
| a rule loosened together with the change that breaks it | the change is judged by the rules of its base, too |
| slower bit by bit, with nothing new started | the nightly record of processor time for each check opens an issue; it never ends a run |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| counts decide, time only informs | a time differs between machines, and nobody believes a guard that fails by chance | a limit in seconds |
| the message teaches | who breaks the rule has not read it | "forbidden" without the right way |

## Not built yet

All of it but the first row for the rules on files. It is built last, when the checks are as they should stay.

[Rule: a check runs only for what changed](../../../rules/a-check-runs-only-for-what-changed.md).
