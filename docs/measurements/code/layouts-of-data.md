# Layouts of data

What another order in memory brings to the same work. It is the proof behind
[laying out data for the processor](../../development/architecture/laying-out-data-for-the-processor.md).

## 26 December 2026: four layouts of 100,000 things

| | |
|---|---|
| Question | how much time does the layout alone take? |
| Work | one step of movement for each active thing, one in ten is active; a thing has 256 bytes |
| Built | LLVM 23.1.7, `-O3` |
| Machine | Mac with Apple M4, other work beside it; the best of 41 rounds |

| Layout | For each of the 100,000 |
|---|---|
| an object for each, reached by a pointer in random order, virtual call | 9.376 ns |
| one array of whole things | 1.477 ns |
| an array for each field, over all of them | 0.117 ns |
| arrays that hold only the 10,124 active ones | 0.004 ns |

## 26 December 2026: the words of our CMake files

| | |
|---|---|
| Question | what does an object for each word cost a check that reads the build? |
| Data | 235,776 words in 317 files of `cmake/` |
| Built, machine | as above |

| Layout | Allocations | Memory asked for | One pass, each word |
|---|---|---|---|
| each word an object with its own text, in a map by file name | 18,485 | 32,111 KB | 0.999 ns |
| the text once, each word a range of 8 bytes | 3 | 4,032 KB | 0.472 ns |

## 26 December 2026: loops of the engine that may ask for memory

A search by text over `src/`: 15,140 loops, 3,567 of them with a call that may allocate, 147 with a look-up by name, in 706
files. A rough count: it knows no types, and a call that never allocates counts too. It shows that a ban on such calls in every
loop would hit code where nobody waits.

**Conclusion:** the layout alone gave eighty times in the first example and two times in the second. The first is made for it:
scattered objects and almost no work on each. **What it does not show:** a gain of the game, for which
[what made the game slow](../game/what-made-the-game-slow.md) has the measured ones.

## 26 December 2026: one pass in two layouts, for four levels of processors

| | |
|---|---|
| Question | what do newer instructions bring, and what does the layout bring? |
| Pass | which objects does the camera see: the sphere of each against six planes, as `CGeomSolid3::Intersects` and `MeshRenderer::BatchFromSaved` do it |
| Objects | as today: a list of pointers to objects of 424 bytes, as large as `MeshInstance`, scattered in memory; 16 bytes of each are read |
| Table | four arrays of `float`: place and radius |
| Built | Clang 23.1.7, `-O3`, contraction off, the same source for `x86-64`, `-v2`, `-v3` and `-v4` |
| Machines | six of GitHub's `windows-2022`, all AMD: three EPYC 9V45, two 7763, one 9V74. `v4` ran on the four that have it |
| Checked | every form gives the same list of seen objects; no multiply-and-add in one step in any of them |
| Run | [52052217677](https://github.com/SergiusDu/scfa-re/actions/runs/52052217677), the best of 15 rounds on each machine |

How many times as fast as objects for `x86-64`, the median machine:

| Layout, level | 500 objects | 3,000 | 20,000 |
|---|---|---|---|
| objects, `v3` | 1.1 | 1.1 | 1.0 |
| table, `x86-64` | 2.0 | 2.3 | 3.5 |
| table, `v2` | 2.0 | 2.3 | 3.5 |
| table, `v3` | 4.1 | 4.9 | 7.4 |
| table, `v4` | 5.1 | 6.1 | 8.9 |

**Conclusion:** newer instructions bring next to nothing while the data lie in objects. The layout brings 2 to 3.5 times by
itself, on every processor, and only then do the instructions double it. So the layout goes first, and a pass over a table is
what is worth building for several processors. `v2` brings nothing here.

**What it does not show:** the game. The table has to be kept in step with the objects, which costs something at each change and
is not counted here. No Intel processor was among the machines. The objects of the game may lie closer together than these.
