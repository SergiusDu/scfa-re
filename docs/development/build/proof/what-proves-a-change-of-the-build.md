# What proves a change of the build

## What it is for

The cheapest proof that can show the fault comes first, and a dear one runs only when nothing cheaper can show it. So a
large change needs few full runs, and loses no certainty.

## The proofs

| | Shows | Cannot show | Costs |
|---|---|---|---|
| **P0** rules, and the checker's own tests | borders, names, forms, documents | what CMake makes of it | the changed files are read, no compiler starts |
| **P1** plans of every [form](#forms), compared | a changed command, order or step; a form that does not configure | what a tool does with an equal command | one configure of each form, nothing is compiled |
| **P2** tests of the commands and scripts | what a person or a workflow types | the game | the commands run on each system, no game is built |
| **P3** everything built and tested | compilers, linkers, tests of the engine | a whole game | every object, program and test of each system |
| **P4** recorded games | the same simulation as before, to the last step | | whole games played, on several machines |

**Equal commands need no build.** The same compiler, given the same words and files, makes the same object. After P1 only
those targets are built whose command, tool, input or environment differs, and the difference is named.

## What P1 does not see

| Fault with equal commands | Who sees it |
|---|---|
| a script or generator that a step runs has changed | it counts as input: its step is built |
| a tool behind the same path is another one | the version and digest of each tool are part of the comparison |
| a variable of the environment | the step names it; one that is not named is refused |
| a file that a program opens without saying so | the trace of a real run |
| scripts of the game or of a mod that a test loads: packed or loose, and their order | they are part of the key of its kept result; a set that nobody can list keeps no result |

## What is not known

A relation that is missing starts every proof that it could have chosen, and the result names it. An answer that is
incomplete stops like a failure, on GitHub too, where a skipped job counts as passed.

## Forms

The list is made, never written: every preset, and every configure that a check or workflow names, also those that run only
when somebody asks. One that is not on it is refused.

## Working in batches

1. What touches the same files lies in one batch, and one person or agent writes it.
2. P0 after each edit. P1 after each piece. P2 once for each batch.
3. P3 when a batch has changed commands, and once before the merge; each form built twice in it, so that the same run
   shows what the cache gives.
4. P4 once, before the merge.
5. A red run: all its faults are cured together, then only the failed jobs run again.

## Not built yet

The comparison of plans as a command. The list of forms is made from the presets and checks by hand.
