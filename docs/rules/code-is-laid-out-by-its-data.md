# Code is laid out by its data

> Code that works on **many things** is designed from its data: what is read together lies together, in plain arrays, and is worked on in one pass. Classes, objects and calls that are chosen at run time are for what exists **once** or stands at a border.

## Why

The processor mostly waits for memory. An object for each thing scatters the data, reads what no pass needs and hides how much work there is. An array shows it and can be split among threads.

## How

1. **First the questions:** how many are there, which pass reads and writes which fields, how often, in which order? They give the layout.
2. **The right algorithm before the right layout:** no work twice, none for what did not change, no search where an index will do.
3. **Arrays by use:** fields that one pass reads lie together, the rest apart. A thing is named by a small number, not a pointer or a text.
4. **Text is read once** and becomes numbers and ranges at the border. Inside: no copies of it, no look-ups by it.
5. **In the loop:** no allocation, no virtual call, no lock, no branch that could be decided outside.
6. **A pass is a function** from arrays to arrays, without a hidden state. So it can be tested, and run on several threads.
7. **Counted:** memory touched, allocations and look-ups for one and many things, before and after. Time: only a fair comparison.

## Example

| | The words of all commands of the build |
|---|---|
| wrong | an object for each word with its own text, in a map by file name |
| right | the text once, and an array of begin, end and kind for all words; a file is a range of it |

## Guard

Held for one table: [`cpp.h`](../../tools/architecture-guard/facts/cpp.h) refuses a word of a C++ file that owns its text. Not held yet elsewhere: a quarter of the engine's loops may allocate, most run seldom, and none is refused. A pass that has to be fast will **say so**, and the compiler proves it: [function effects](https://clang.llvm.org/docs/FunctionEffectAnalysis.html). [How](../development/architecture/laying-out-data-for-the-processor.md#guards).

## Exception

The order and arithmetic of the simulation never change for a layout: [no option may change its results](no-compiler-option-may-change-simulation-results.md). What Lua, saved games and the original's formats see keeps its form at that border. A few things read once need no table.
