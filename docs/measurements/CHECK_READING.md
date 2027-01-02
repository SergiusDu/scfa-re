# How fast a check can read

Eleven ways to find 20 names of commands in the CMake files of the project, and what it costs to read the whole project. The decision that rests on it: [How a check reads](../development/build/CHECKS.md#how-a-check-reads).

**Taken** on 2026-12-26 on an Apple M4 with the pinned LLVM ([tools.cmake](../../cmake/settings/tools.cmake)) at `-O2` and the newest release of each library on that day; 378 files, 2,492 KB, held in memory; nine rounds in turn, median (least to most). Other builds ran beside it, so the ratios count more than the times.

| Way | ms | Calls found |
|---|---|---|
| tokenizer by hand, table of classes and NEON | 2.31 (2.28-2.37) | 19,616 |
| re2c, a tokenizer made from rules | 2.57 (2.56-2.64) | 19,616 |
| tokenizer by hand, plain | 3.48 (3.45-3.60) | 19,616 |
| Vectorscan, 20 patterns at once | 3.74 (3.69-4.02) | 19,800 |
| RE2, all names in one pattern | 5.08 (5.06-5.80) | 19,800 |
| CTRE, all names in one pattern | 7.85 (7.80-8.06) | 19,800 |
| PCRE2 with JIT, all names in one pattern | 8.58 (8.53-8.78) | 19,800 |
| tree-sitter, the whole syntax tree | 344 (341-356) | - |
| `std::regex`, all names in one pattern | 603 (584-665) | 19,800 |
| `std::regex`, one pattern for each name | 1964 (1956-2093) | 19,800 |
| for scale: reading these files from the system's cache | 5.66 (5.15-7.77) | - |

The 184 calls that only the patterns count stand in comments and texts.

| The whole project: 6,893 text files, 93 MB, read and cut into words | ms |
|---|---|
| the first time | 866 |
| again, 1 thread | 121 to 128 |
| again, 4 threads | 41 to 48 |
| for scale: `git diff --name-only` against the merge base | 79 to 89 |

**Conclusion:** a plain tokenizer is fast enough and right; `std::regex` is what made the checks slow.

**Not measured:** the rules' own work on the words, Windows and Linux.
