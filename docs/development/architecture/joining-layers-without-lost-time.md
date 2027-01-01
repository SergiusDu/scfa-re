# Joining layers without lost time

How two layers meet, so that they stay apart in the code and cost nothing in the running game. The rule: [Architecture comes before code](../../rules/architecture-comes-before-code.md). The renderer follows it already: [its design](../../graphics/ARCHITECTURE.md).

## The parts

| Part | What it is | What it may know |
|---|---|---|
| **Core** | decides: rules, choices, order of work | its own words and numbers; no system, library, file or card |
| **Port** | what the core needs or offers, in the core's words | nothing else: a header with functions or types |
| **Adapter** | does it for one system, library or card | that one maker, and the port |
| **Assembly** | chooses the adapters and joins them, at one place for each program | all of them |

Uses point inwards only: adapter to port, port to core. The core is tested with numbers alone, without a window, disk or network.

## Which way to join

Decided by **how often the border is crossed**. Take the first that fits:

| Crossed | Join by | Costs | Fits when |
|---|---|---|---|
| any number of times, one adapter in each build | **a function of the port's header, each system with its own `.cpp`** that CMake chooses | nothing in the released game; a call in `dev` | the system decides: files, windows, threads |
| any number of times, type known when compiling | **a template with a concept** | nothing in every build; longer compiling | small work in the innermost loop, more than one type in a build |
| once for a whole array | **any port, given the array** and not its elements | nothing that can be measured | units, vertices, pixels, packets |
| up to once a draw, unit list or packet | **a virtual call**, the adapter `final` | nothing with one adapter in the build, a call with several | the player or the card decides when the game starts |
| at the start, once a frame, on a click | whatever is clearest, `std::function` too | does not count | choosing, menus, settings |

Never at a border: a lock, an allocation, a copy of an array, a search by name.

**Measured** for each element of an array of 4096 numbers, with work so small that only the border counts (Apple M4, the project's LLVM, best of 41 rounds):

| Way | `-O3` | across files, as the released game |
|---|---|---|
| no border | 0.030 ns | 0.030 ns |
| template with a concept | 0.032 ns | 0.032 ns |
| function of another file | 0.70 ns | 0.032 ns |
| virtual, one adapter in the build | 0.72 ns | 0.032 ns |
| virtual, two adapters in the build | not measured | 0.70 ns |
| `std::function` | 1.2 ns | 0.75 ns |
| virtual, one call for the whole array | 0.032 ns | 0.032 ns |

**Conclusion:** the call itself is cheap. What costs is that the compiler cannot see through it, so the loop around it stays slow. So the border moves out of the loop, or the compiler gets to see both sides.

What this rests on: [`fast.cmake`](../../../cmake/settings/fast.cmake) optimizes the released game across files and lets the compiler resolve a virtual call with one target. That works only for [classes that no other library sees](https://clang.llvm.org/docs/LTOVisibility.html).

## What every module has to have

All of it, for a new module, for one cut out of older code, and for one that is only changed. None of it is traded for less work.

| | A module has | Seen by |
|---|---|---|
| 1 | **one duty**, that its name says alone | the name needs no "and" |
| 2 | **one owner for each fact** it holds: a number, table, format or rule stands there and nowhere else | a search for the fact finds one place |
| 3 | **a core without the outside:** no system, library, file, clock, global state or setting that it was not given | its test starts no window, disk or network |
| 4 | **ports in the words of the game,** as small as their users need | no name of a maker or system in the port |
| 5 | **uses that point inwards only,** and no circle | the rules of the layers in `architecture-guard` |
| 6 | **places to grow:** one more system, format or kind is a new adapter or row, not a new `if` in the core | the last case that was added changed no other one |
| 7 | **what it needs and promises in its types:** a wrong use does not compile | no comment that says "never call this before" |
| 8 | **every state and failure answered,** early and loudly | the table in its design |
| 9 | **a test of its duty and a guard of its borders,** each seen failing on a planted fault | [the rule](../../rules/a-test-is-seen-failing-before-it-counts.md) |
| 10 | **borders that cost no time,** by the table above | a measurement where it is crossed often |

## A change never makes a module worse

Before a module is touched, read its design, its tests and who uses it. Afterwards each of these still holds, or the change is not finished:

- **Its layers:** nothing new points outwards, no shortcut past a port, no wider visibility "for now".
- **Its checks:** none left out, loosened or replaced by a weaker one. [A check is never weakened](../../rules/a-check-is-never-weakened.md).
- **Its duty:** a second duty is a second module, not a new branch in this one.
- **Its owner:** no copy of its table, number or rule beside it.
- **Its users:** each old case gives the same as before, shown by its old tests, unchanged.
- **Its speed:** measured where it matters.
- **Its design page:** changed in the same commit.

The module is good and the new need does not fit? Then the need gets a module of its own, or the design is thought through again as a whole. It is never bent until it fits. The module is poor? It is first made good by the list above, in a commit of its own, and then used.

## When both cannot be had

Pure ports and adapters are the aim everywhere. **Lost performance that was measured is the only reason to depart from them,** and then as little as possible:

1. **Measure** in the released form that the border costs time in the game, not in a small trial alone.
2. **Move the border:** outside the loop, whole arrays across it, or a template.
3. Still slower? **Merge inside the adapter.** The port stays as it is, so the next adapter does not pay for the trick of this one.
4. Write the measurement beside the merge.

The simulation is a special case: every way has to give the same result bit for bit, on every system.

## Before the first line of code

1. **What is it for,** and what must never happen?
2. **Is it there already?** Search the project first.
3. **Core, ports, adapters, assembly:** name them, and their folders. Each level of folders answers one question.
4. **How often is each border crossed?** Take its way from the table.
   How the core behind it is laid out: [data for the processor](laying-out-data-for-the-processor.md).
5. **What differs between systems?** Each such thing has one adapter and one owner.
6. **States, failures, limits:** a table, each with its answer.
7. **What guards it?** The rules of the layers and a test of the core.

A large part gets this as its design page, a small change as a few lines in its pull request.
