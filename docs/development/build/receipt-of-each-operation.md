# Receipt of each operation

**A draft, one of several hypotheses.** Research comes first and may replace it; nothing of it is built. Work: https://github.com/Draiget/scfa-re/issues/1076.

**What it is for.** A build, a test run or a benchmark must never go on with something that did not happen: a file that could not
be deleted, a download that was cut off, a test run without a test. So each operation says beforehand what it promises, does it,
looks anew whether it is true, and leaves a receipt. What depends on it does not start before that.

It must never slow down a build with nothing to do, and never hide the first fault behind a later one.

## How it works

```mermaid
flowchart LR
  P["promise, in the operation's row"] --> O["owner does it"]
  O --> C["the same owner looks anew"]
  C --> G{"confirmed?"}
  G -->|yes| N["what depends on it starts"]
  G -->|no, or not known| S["nothing that depends on it starts"]
  N --> R["one receipt of the whole run, one exit"]
  S --> R
  R --> T["graph with times"]
```

1. **Row.** Each kind of operation has one row: what it promises, who does it, who confirms it, how deep the look goes and why no
   deeper, what the receipt holds, on which systems. A row without a confirmation is refused when it is read.
2. **Owner.** One part does the operation, for all systems, with one adapter for each system that differs. The pair is known by its
   name: `scfa_delete` and `scfa_confirm_deleted`.
3. **Look.** The confirmation asks the disk, the processes or the connection again, while the owner still holds the thing. The
   exit code is a part of the receipt and never the proof.
4. **Gate.** What depends on an operation takes its receipt, not a path. Without a confirmed one there is nothing to hand over.
5. **Root.** All receipts of a run join into one, which gives the exit. The first fault stays the first one told; what went wrong
   in the cleanup after it stands beside it.

## How deep the look goes

| Depth | Question | Example of what it refuses |
|---|---|---|
| there | Does it exist, is it not empty, is it of this run? | a file of an earlier run that could not be deleted |
| right kind | Is it of the promised format and processor, can it be read to its end? | an object for x86 in a program for x64 |
| holds the promise | Does it hold the promised symbols, version, number of tests? Did the options take hold? | a test run that chose no test |
| works | Does it start and answer? | a tool that lacks a library |

Often `there` is enough. Each kind of operation gets its own criteria: what is checked, what is looked at, what is shown, and the
planted faults that prove it. What the next step or a test shows anyway is not checked twice.

## Parts

| Part | What it alone answers for |
|---|---|
| Rows of operations | what each kind promises and how it is confirmed |
| Owners of effects | doing and confirming: files, processes, network, products, tests |
| Runner | the order promise, work, look, receipt; the clock |
| Receipt | the record, in FlatBuffers, verified before it is read |
| `architecture-guard` | refuses each way past the owners |

CMake's own instrumentation, switched on in [`record.cmake`](../../../cmake/base/record/record.cmake), already runs inside each compile,
link and command and writes down what ran, how it ended, what it made and how long it took. There is no second wrapper around them.

## States and events

| State or event | What happens | Proof to be planted |
|---|---|---|
| done and confirmed | what depends on it starts | the right way beside each fault |
| the command ended well, the promise is not kept | the operation has failed; the difference is told | a command that ends with 0 and makes nothing |
| the state cannot be read | as failed: not known is no yes | a folder without the right to read |
| not done, as nothing has changed | `reused`, with the earlier receipt that it rests on | a changed input beside it |
| not done, as it is not for this system or form | `does not apply`, with the condition of the plan | the condition turned round |
| broken off | the receipt says `begun`; that is a failure | the runner ended in the middle |
| two at once | each receipt names its run; one of another run does not count | two builds of one folder |
| the cleanup fails after a fault | both are told, the first fault first | both planted |

## Times

Each receipt holds begin, end and processor time, and apart from them what the look has cost. The graph module reads them and says
which chain decided the length of the build, what each part cost, what came from a cache, and which time no operation explains.
A time is told; it is never a limit or a reason to fail.

## Nobody goes past it

| Way past it | What refuses it |
|---|---|
| C++ code that uses a result without its receipt | the compiler: only the runner can make the type |
| a row without a confirmation | the reader of the rows, when CMake configures, and `architecture-guard` |
| a raw command that changes disk, processes or network, in a script, list file, workflow or tool | `architecture-guard`, outside the owners |
| a made-up receipt in CMake, where every value is a text | the runner checks which run it comes from; the spelling proves nothing |
| a name put together at run time | `architecture-guard` refuses calls whose name it cannot read |
| a new place in a list of exceptions | there is no such list: each batch cures all old places of its effect |

Each refusal says what was found, what is needed, why it matters and what to write instead.

## Decisions

| Decision | Why | Refused |
|---|---|---|
| The gate stands before the dependent, not at the end | at the end the wrong thing has been used already | one check behind the whole build |
| One owner does and confirms | it knows what it did, and still holds it | a checker beside it that has to guess |
| The next step takes a receipt | a forgotten confirmation is then a missing input, not a missing habit | a rule that asks for a second call |
| No process more for each compile | there are thousands of them | a second wrapper |
| GitHub's workflows come after CMake | they take over the finished form | both at once |

## Known holes

| Hole | What covers it until it is closed |
|---|---|
| Ninja as it is starts a link although a compile has made nothing (tried on macOS, read for Windows and Linux) | the linker refuses a missing object. One look before each link is proposed, not tried |
| An object that is there and readable, but of another run | nothing yet; to be tried: whether CMake's record is written before the link starts |
| The first steps of a fresh checkout run before any program of ours is there | a small launcher that is made beforehand; tried on macOS with a made-up project |
| A tool of others that says something wrong about itself, a machine that is gone | no check sees it. A missing receipt is a failure |

## How to change it

1. A new kind of operation: its row, its owner with the confirmation, its criteria, its planted faults on each system.
2. A deeper look: the fault that it finds and nothing else does, and its count of processes, files and bytes, stand in the row.
3. A new way past it is found: the check that refuses the pattern, before the place is cured.
