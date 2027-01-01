# The checker and its ports

## What it is for

`tools/architecture-guard` judges files by rules, all of them or only what changed, with the same verdict. It is a module
that another project could take: it knows files, facts, rules and verdicts, and nothing of this game or of CMake's rows.

## How it works

```mermaid
flowchart LR
  subgraph core
    A[run of the rules] --> C[rules, facts, verdict]
  end
  I[files of the folder, of the index, of a commit] --> A
  R[readers of languages] --> A
  K[kept verdicts] --> A
  A --> O[text, SARIF, page of the rules]
  F[families: build, workflows, documents, engine] --> A
```

## Parts

| Part | May use | Never |
|---|---|---|
| core | the standard library's values and algorithms | a file, process, clock, environment, thread |
| run of the rules | core, its ports | an adapter by its name |
| readers, store, output | core, one library each | each other |
| families of rules | core, facts | a reader, a file, this machine |
| assembly | everything | a rule of its own |

Each part is a library of its own that links only downwards, so the compiler and the linker hold the table, not a text
search.

## States and events

| Case | Then |
|---|---|
| a rule needs one file | its verdict is kept with that file's content |
| a rule needs several files | judged again over all facts whenever one of them changed |
| a file changes while the run reads | read once more; twice in a row: refused as not stable |
| the kept verdicts are damaged, old or of another program | not used, all is judged |
| a rule that has judged nothing | a fault: the run itself counts what each rule refused and passed |
| damaged, endless or very deep input | the reader says where it stopped; it never ends the program |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| ports are types and functions given at the assembly | no call through a table in the loop over the files | a class with virtual functions for each fact |
| facts are read once and shared by all rules | reading is most of the time | a search of its own for each rule |

## Not built yet

A library for each part, the ports of the store and of the output, the count of what each rule refused.
