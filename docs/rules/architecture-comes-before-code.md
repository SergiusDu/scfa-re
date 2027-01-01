# Architecture comes before code

> First the design, then the code. Every part is built as **a core with ports and adapters** (hexagonal architecture), as pure as it goes **without costing the game time**. The layers are always apart in the code; whether they cost anything in the running game is decided by how they are joined, and that is measured.

## Why

Code that is written first decides the architecture by accident: the core learns of a system, a library or a file, each new platform adds an `if` everywhere, and nothing can be tested alone. Layers have a bad name for being slow, but a border that the compiler sees through costs nothing.

## How

1. **Design first:** purpose, core, ports, adapters, how often each border is crossed, states and failures, guards. [The questions](../development/architecture/joining-layers-without-lost-time.md#before-the-first-line-of-code).
2. **The core knows nothing of the outside.** Uses point inwards only.
3. **Join by how often the border is crossed:** [the table of ways and their measured costs](../development/architecture/joining-layers-without-lost-time.md#which-way-to-join). Never a call through a border for each unit, vertex or pixel.
4. **Every module has** [all ten things](../development/architecture/joining-layers-without-lost-time.md#what-every-module-has-to-have): one duty, one source of truth, room to grow, guards.
5. **[A change never makes a module worse](../development/architecture/joining-layers-without-lost-time.md#a-change-never-makes-a-module-worse):** its layers, checks and speed stay or get better.
6. **No trade and no way round.** Only a measured loss of performance lets a border be merged, inside the adapter, with the measurement beside it.

## Example

| | A second sound system |
|---|---|
| wrong | `if (isLinux)` at each place that plays a sound |
| right | the game calls its port `Sound`; one adapter for each system; the build or the start chooses |

## Guard

[`layer-upwards` and `call-upwards`](../../tools/architecture-guard/families/build/uses.h) and [`target-upwards`](../../cmake/base/marks/target-layers.cmake): no lower layer reaches a higher one. The review judges the design.

## Exception

Code with the address of a function of the original game keeps the shape of the original: its results have to be the same bit for bit.
