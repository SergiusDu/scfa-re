# A Windows CRT import must match its provider

> Each Windows CRT import must match its provider, program and architecture in the [inventory](../../cmake/deps/cxx-library/windows-crt-symbols.cmake).

## Why

The installed Windows runtime can change the result of a call even when the executable is byte-identical.

## How

1. Identify the finished image's CRT import and the simulation path that can observe its result.
2. Record its provider, reason, allowed programs and architectures in the [inventory](../../cmake/deps/cxx-library/windows-crt-symbols.cmake).
   Append `@x64` or `@x86` to an individual program when that program links the symbol on one processor only.
3. Before changing a simulation-visible provider, prove agreement with the original game's values and recorded games.

## Example

`memcpy` belongs to the selected LLVM overlay. Its result is each source byte copied in order for valid, nonoverlapping buffers.

## Guard

The [shipped executable declaration](../../cmake/programs/properties/shipped-program.cmake) requires a program scope at
configure time and attaches the CRT check to its link. The [configure plant](../../tests/windows/crt/program-coverage.cmake)
registers an executable without a scope and requires that configure stop before it creates the target.

The [finished-image check](../../cmake/programs/properties/check-windows-crt-imports.cmake) refuses an unlisted CRT import,
a different provider or a program or architecture outside the row. The [archive check](../../cmake/deps/cxx-library/windows-libc-overlay.cmake)
checks the overlay's definitions and code forms before a program links.

## Exception

The [Windows ownership rows](../../cmake/deps/cxx-library/windows-crt-symbols.cmake) cover system and runtime operations
that remain with UCRT. The [design](../development/build/README.md#windows-c-runtime-ownership) records the evidence
required to move them.
