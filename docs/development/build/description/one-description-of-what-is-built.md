# One description of what is built

## What it is for

One file says everything that is built: engine, programs, libraries, tests, and what lies beside a program. It is the same
for every system. What a system needs differently stands there too, in a row of its own with its reason. Nobody finds a
source, a link or a program that this file does not name.

## How it works

```mermaid
flowchart LR
  D[description] --> R[reader: allowed calls and words only]
  R --> M[model of each form]
  M --> C[CMake makes the targets]
  M --> G[graph of the work]
  C --> P[plan of CMake and Ninja]
  P --> V{plan equals model?}
  G --> V
```

1. The file holds rows of a few calls with plain words: no variable, condition, loop or include. The reader judges its very
   bytes before CMake runs them.
2. A form is a system, an architecture and a set of switches. The rows give one model for each form.
3. CMake makes the targets from the model. The plan that comes out is compared with it: links, order of objects, steps.

## Parts

| Call | Says |
|---|---|
| `scfa_objects` | a list of sources that are compiled once, in their order |
| `scfa_product` | a program or library: kind, sources, links, recipes |
| `scfa_differs` | what one system, architecture or switch adds, leaves out or replaces, `BECAUSE` of what |
| `scfa_external` | a library of others: what it offers, with which options |
| recipe | what is made or laid beside a program: inputs, outputs, command |

Options stay in [`cmake/settings`](../../../../cmake/settings), versions in
[`tools.cmake`](../../../../cmake/settings/tools.cmake). A row names them and never repeats them.

## States and events

| Case | Then | Seen by |
|---|---|---|
| a call or word that the reader does not know | refused before CMake runs it | reader |
| two rows make one name, or a name that nobody makes is used | refused, both places named | reader |
| a target, link or source outside the description | refused | comparison of plan and model |
| a difference without a reason, or one that every system has | refused | reader |
| the order of objects changes | refused until a recorded game has shown the same simulation | comparison |
| a form that nobody configures | refused: each form has its place in the list of [forms](../proof/what-proves-a-change-of-the-build.md#forms) | reader |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| calls of CMake with plain words | one language, read by the program of the rules without running it | YAML, JSON or TOML: a second language and its reader |
| the model is judged, then used | a fault stops before the compiler is looked for | judging the finished targets alone |
| owners are switched one at a time, commands compared each time | equal commands make equal programs, so no build is needed | everything at once |

## Known holes

| Hole | Meanwhile |
|---|---|
| that two descriptions agree does not prove what a program really opens | the trace of CMake is read when a file of the build has changed |

## Not built yet

The file, its reader, the model and the comparison. Until then `src/CMakeLists.txt`, `cmake/engine`, `cmake/programs`
and `cmake/tests` say it, each for its systems.
