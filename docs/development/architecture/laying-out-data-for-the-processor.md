# Laying out data for the processor

How the core of a module is built so that the processor works at its best, while its borders stay those of a pure
hexagonal architecture. The rule: [code is laid out by its data](../../rules/code-is-laid-out-by-its-data.md). How a border
is crossed without cost stands in [joining layers](joining-layers-without-lost-time.md).

## Both at once

```mermaid
flowchart LR
  I[adapter in] -->|array of values| P1((port)) --> T[tables of the core]
  T --> F[passes: functions from arrays to arrays] --> T
  T --> P2((port)) -->|array of values| O[adapter out]
```

| Hexagonal architecture asks | Laid out by data it is | So |
|---|---|---|
| the core knows nothing of the outside | tables of plain values and functions over them | there is nothing in it that could know |
| ports in the words of the game | a port is a table: which fields, how many, in which order | it is crossed once for all, not once for each |
| adapters can be exchanged | each fills or reads the same table | chosen when the program is built or started, never in a loop |
| the core is tried alone | arrays in, arrays out | no stand-in objects are needed |

The two do not pull apart. What is given up is only the habit of an object for each thing.

## What it brings, measured

**In the game:** [of 427 speed-ups](../../measurements/game/what-made-the-game-slow.md) 179 left out work that was not needed,
and 62 brought data together. One such change took one to three percent off the time of the whole game, in large battles more
than in small ones. Many of them add up, and that is where this way leads: work that is not there, then memory that is near.

**In small examples:** [the same work over another layout](../../measurements/code/layouts-of-data.md), eighty times faster where
scattered objects became an array for each field, twice as fast and an eighth of the memory for the words of our CMake files.

An example is no proof for another place: there it is counted again. What the original's classes would gain as a whole, nobody
has measured yet.

## The way, step by step

| | Do | Ask |
|---|---|---|
| 1 | **List the passes:** which fields each reads and writes, over how many things, how often | which data are never needed together? |
| 2 | **Choose the algorithm:** count its steps for one and for all | what is done twice, or for what did not change? |
| 3 | **One table for each kind,** no common base with a virtual call | which kinds are there? The list is closed |
| 4 | **Split by use:** fields of one pass together, the rare ones apart | how many bytes does the pass load, how many does it use? |
| 5 | **Name by number:** 32 bits. One that outlives its pass has a generation, and every access compares it | who holds a pointer or a number over a change of the table? |
| 6 | **A state is a table,** not a flag that every pass asks | does a loop begin with "if not active, go on"? |
| 7 | **Text at the border only:** once into numbers and ranges | is a name compared or looked up inside? |
| 8 | **One owner of the memory,** size known before the pass, given back as a whole | what is allocated in the loop? |
| 9 | **A pass is a function:** reads views of tables, writes a view or adds to the one output it was given, keeps nothing `static` | could it run twice at once on two halves? |
| 10 | **Let the compiler see:** no branch that is decided outside, no two names for one memory | does it say that the loop was vectorized? |
| 11 | **Split among threads by ranges,** each writes its own part, joined in a fixed order. Sums of `float`: ranges of a fixed size | are the bytes of the result the same for every number of threads? |

## Which abstractions stay

An abstraction is good when it makes something impossible to do wrong and costs nothing for each thing. Every type, layer,
option and general form answers three questions with a fact; without one of the answers it goes:

| Question | The answer that lets it stay |
|---|---|
| What could be written wrong without it? | one wrong line that it refuses, kept as a test that must not compile, or the border of the core that it is |
| How often is it crossed? | once for each row: it leaves no call and no allocation of its own in the released program. Else once for the whole array |
| What shows that it holds? | a type, a check of the table or a test, by its name |

| Stays | Goes |
|---|---|
| a type for a number that must not be mixed with another (`UnitIndex`, `Tick`) | a class with a getter for each field |
| a concept that a template asks for | a base class with one child |
| a view of an array that somebody else owns | a shared pointer because the owner is not known |
| a list of kinds, decided once outside of the loop; kinds that arrive while the game runs are rows of a table | a tree of classes, asked at each thing |
| one function for one pass | a manager, a handler, a helper that only hands on |
| a table and the pass that keeps it in order | events that wake objects which wake others |

**Ownership as Rust has it,** without its compiler: every table has one owner; others borrow a view for one pass; either one
writes or many read, never both. A view does not outlive the pass.

## Why it is easier to prove

| What | How |
|---|---|
| a pass gives the same for the same arrays | it has no other input: tried on every small case, or against a slow, plain one |
| the tables are in order | sorted, unique, in range, no row without its partner: one pass each, in every test |
| the size of a row does not grow unseen | numbers of fixed width only, then `static_assert(sizeof(T) == ...)` and `std::is_trivially_copyable_v<T>` beside the type |
| threads change nothing | the same arrays for one, two and all threads |
| memory is asked for once | the test counts allocations and the most bytes held, for ten things and for ten thousand |
| the ends hold | no row, one row, equal keys, a removed row asked for by its old number, not-a-number, one more than the most |

## When it is not the way

- One thing, or a few that are read once: write what is clearest.
- At a border whose form somebody else decides: Lua, saved games, the original's files, a system's interface. There it is
  turned into a table once.
- The simulation: order and arithmetic are part of the result. A new layout there keeps both, bit for bit, and is proven by
  [recorded games](../PR_REPLAY_CHECK.md) on every system.

## What a pull request says

For each table: how many rows in a late game, bytes for each, which passes read it. For each pass: rows and bytes touched
for one change and for all, allocations, before and after. Then the time, by a fair comparison.

## Guards

**A pass says that it is one, and the compiler proves it.** Nothing else is refused for an allocation or a virtual call: of
15,140 loops in the engine about 3,600 may allocate, most of them where nobody waits.

```cpp
void Move(std::span<const float> speed, std::span<float> place, float step) SCFA_PASS;  // neither allocates nor waits
```

| | How | State |
|---|---|---|
| the promise holds | [`nonblocking`](https://clang.llvm.org/docs/FunctionEffectAnalysis.html) of Clang: an allocation, a lock, a virtual call or a function without the promise is an error, on every system. Tried with the project's LLVM: five planted faults found, two right passes let through | not built yet |
| it teaches | the message says what was found, what it costs for each thing, the way out and a link to this page | not built yet |
| a good reason passes | the one line stands in `SCFA_PASS_EXCEPT("why", ...)`; no list, no leave from anybody, seen in the review | not built yet |
| the right functions promise it | those that a recorded profile shows to be hot. One without the promise gets an advice in the pull request, never a red check | not built yet |
| old code goes on | [only what a change adds](../../rules/a-check-runs-only-for-what-changed.md) is judged, finding by finding | not built yet |
| a core that includes an adapter or a system | `layer-upwards`, `call-upwards` | holds |
| a type that grows | `static_assert` beside it | by hand, where it is written |
