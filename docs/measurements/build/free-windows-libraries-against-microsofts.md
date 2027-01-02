# The free Windows libraries against Microsoft's

Whether a Windows program gets slower when its C and C++ libraries come from LLVM and mingw-w64 instead of Microsoft, part by
part. A small program shows **where** something differs. Whether the game gets slower, only the game can say.

## 26 December 2026: 30 parts, each on its own

| | |
|---|---|
| Question | which parts are slower, and by how much? |
| Program | one source that repeats each part; the same LLVM 23.1.7 and `-O2` on both sides |
| Microsoft's | made on the machine, static C and C++ library (`-MT`) |
| Free | made on a Mac: libc++ into the program, C functions from Windows' own `ucrtbase.dll` |
| Machines | four of GitHub's `windows-2022`: three with AMD EPYC 7763, one with EPYC 9V74 |
| Order | six pairs on each machine, the first of a pair changed each time; the best of five rounds in each run |
| Run | [52031997050](https://github.com/SergiusDu/scfa-re/actions/runs/52031997050) of 27 December, 00:32 UTC |

Nanoseconds for one, x64, the median machine. The last two columns: time of the free one against Microsoft's, plus is slower.

| Part | Microsoft's | Free | x64 | x86 |
|---|---|---|---|---|
| copy 4 KB | 42.1 | 712 | +1593 % | -0 % |
| copy 256 bytes | 5.3 | 74.2 | +1306 % | -0 % |
| `std::shared_mutex`, reading | 5.0 | 19.8 | +296 % | +146 % |
| fill 4 KB | 40.8 | 75.5 | +85 % | +0 % |
| throw and catch | 2,829 | 4,425 | +56 % | +1246 % |
| `pow`, `exp`, `log` | 25.0 | 36.7 | +47 % | +0 % |
| `std::map` find | 45.3 | 62.5 | +38 % | +50 % |
| build a text of 27 characters | 62.3 | 79.9 | +30 % | +69 % |
| `steady_clock::now` | 26.9 | 34.2 | +27 % | +62 % |
| variable of a thread | 1.5 | 1.9 | +20 % | -11 % |
| sine and cosine | 7.6 | 8.8 | +16 % | +22 % |
| find by text | 40.0 | 41.1 | +3 % | -18 % |
| `dynamic_cast` | 15.7 | 16.2 | +3 % | +4 % |
| compare 4 KB | 127 | 128 | +1 % | +11 % |
| `malloc` and `free` | 45.7 | 45.6 | +0 % | -2 % |
| virtual call | 10.2 | 10.2 | +0 % | -13 % |
| copy 1 MB | 188,252 | 186,782 | -0 % | +0 % |
| start and join a thread | 125,793 | 125,249 | -0 % | +2 % |
| copy 24 bytes | 2.2 | 2.0 | -7 % | -20 % |
| `strtod` | 107 | 97.3 | -9 % | -14 % |
| code that may throw and does not | 3.1 | 2.8 | -10 % | -58 % |
| `std::mutex`, one thread | 9.9 | 8.7 | -12 % | -46 % |
| two threads in turns, condition variable | 353 | 288 | -17 % | -14 % |
| `std::function` | 1.9 | 1.5 | -17 % | -25 % |
| `std::mutex`, four threads | 58.6 | 45.7 | -22 % | -36 % |
| `snprintf` of a number | 347 | 271 | -22 % | -17 % |
| fill an `unordered_map` with 20,000 | 2,193,884 | 1,512,517 | -32 % | -26 % |
| `unordered_map` find | 12.6 | 6.9 | -45 % | -59 % |
| two threads in turns, atomic wait | 193 | 100 | -50 % | -43 % |
| sort 100,000 numbers | 6,086,242 | 2,521,107 | -59 % | -37 % |

**Conclusion:**

- **Copying of 256 bytes to 4 KB is the great loss on x64,** and it is not the compiler's: `ucrtbase.dll` does it. A copy
  function that is linked in takes its place.
- **A lock that is only read** is made of a mutex and two conditions in libc++; Microsoft's stands on Windows' own `SRWLOCK`.
- **Exceptions that are really thrown on x86** cost thirteen times as much. Code that may throw and does not is more than
  twice as fast there.
- **Sorting, hash tables and waiting threads are faster** with the free ones.

**What it does not show:** the game. How often it does each of these is not counted here. One part, `new` and `delete` in
three threads, is left out: Microsoft's side had it optimized away, so the two did not do the same.

## 26 December 2026: six variants of the whole

| | |
|---|---|
| Question | is the speed kept when the slow parts are exchanged, and does it help to make the library together with the program? |
| Built | the same source, LLVM 23.1.7 with its own linker, `-O3`; Microsoft's static library on the other side |
| As it comes | libc++ of llvm-mingw 20261215, C functions of `ucrtbase.dll` |
| Exchanged | the same with ThinLTO, the memory functions of LLVM's own libc, made for every x64 processor, and a shared lock on Windows' `SRWLOCK` |
| Whole | that, and libc++ made by us from LLVM's source, so that ThinLTO sees through it |
| Machines | six of GitHub's `windows-2022`: three with Intel Xeon 8573C, one each with AMD EPYC 7763, 9V45 and 9V74 |
| Order | three rounds on each machine, the order by chance; the best of three in each run |
| Run | [52038956771](https://github.com/SergiusDu/scfa-re/actions/runs/52038956771) |

Time against Microsoft's, the median machine; plus is slower.

| Part | As it comes, x64 | Exchanged, x64 | Whole, x64 | Whole, x86 |
|---|---|---|---|---|
| fill 4 KB | +18 % | +95 % | +95 % | +56 % |
| copy 256 bytes | +467 % | +80 % | +82 % | -46 % |
| copy 4 KB | +18 % | +63 % | +62 % | +134 % |
| compare 4 KB | -1 % | +54 % | +54 % | +73 % |
| `std::map` find | +59 % | +53 % | +53 % | +83 % |
| throw and catch | +52 % | +54 % | +48 % | +1435 % |
| `pow`, `exp`, `log` | +46 % | +46 % | +46 % | -0 % |
| `steady_clock::now` | +44 % | +42 % | +44 % | +55 % |
| build a text of 27 characters | +29 % | +36 % | +36 % | +68 % |
| `dynamic_cast` | +40 % | +34 % | +27 % | +2 % |
| copy 24 bytes | +11 % | +21 % | +22 % | -51 % |
| virtual call | +9 % | +14 % | +13 % | -12 % |
| sine and cosine | +8 % | +8 % | +8 % | +1 % |
| copy 1 MB | +1 % | +5 % | +6 % | +31 % |
| `new` and `delete`, three threads | -0 % | +2 % | +1 % | +1 % |
| `malloc` and `free` | +1 % | +1 % | +1 % | +4 % |
| start and join a thread | -1 % | +1 % | +1 % | +3 % |
| `std::function` | +0 % | +0 % | +0 % | -7 % |
| `std::shared_mutex`, reading | +129 % | +0 % | +0 % | -7 % |
| variable of a thread | +9 % | +1 % | -1 % | -3 % |
| `std::shared_mutex`, four threads reading | +76 % | -3 % | -2 % | -14 % |
| `strtod` | -9 % | -9 % | -9 % | -8 % |
| `snprintf` of a number | -18 % | -18 % | -18 % | -10 % |
| `std::mutex`, one thread | -11 % | -12 % | -19 % | -25 % |
| find by text | +6 % | -19 % | -19 % | -5 % |
| code that may throw and does not | -20 % | -8 % | -20 % | -52 % |
| `std::mutex`, four threads | -13 % | -12 % | -21 % | -26 % |
| two threads in turns, condition variable | -6 % | -31 % | -22 % | -40 % |
| fill an `unordered_map` with 20,000 | -29 % | -30 % | -29 % | -20 % |
| two threads in turns, atomic wait | -56 % | -57 % | -56 % | -52 % |
| `unordered_map` find | -59 % | -59 % | -59 % | -60 % |
| sort 100,000 numbers | -63 % | -62 % | -63 % | -51 % |

- **Copying depends on the processor.** 4 KB with `ucrtbase.dll`: 17 times as long on EPYC 7763, 8 times on 9V74, and 4 to 28 %
  more on the others. With LLVM's functions, 43 to 96 % more on all of them: made for every x64 processor, they take 16 bytes at
  a time, and Microsoft's choose wider instructions when the program starts.
- **On x86 LLVM's functions** take half the time for 24 and 256 bytes and more than twice as much for 4 KB.
- **The shared lock** is as fast as Microsoft's once it stands on `SRWLOCK`.
- **ThinLTO through the library** made the program 38 % smaller than the free one without it, and hardly faster in these parts.
  Microsoft's is half as large still: 297 KB against 554 KB on x64.

**Conclusion:** the exchange takes the worst loss away and is not enough. What is left on x64: copying needs a choice of wider
instructions; `std::map`, building of texts, the clock and `pow` have to be looked into one by one. Sorting, hash tables and
waiting threads stay faster.

**What it does not show:** the game, for which nothing was measured yet.

## 26 December 2026: small copies without a detour

| | |
|---|---|
| Question | which sizes does the game copy, and are those as fast as Microsoft's? |
| Sizes of the game | counted in one recorded game (28259860, 4 armies, 9,514 beats) on `headless` for macOS: 8.4 million copies, 99 % under 512 bytes; 12.3 million comparisons, nearly all under 256 |
| Chosen | LLVM's functions in two widths, always reached through a pointer that is set at the start |
| Direct | up to 128 bytes at once, with what every x64 processor has; above through the pointer |
| Machines, order | six of GitHub's `windows-2022` with Intel and AMD; three rounds each, the order by chance |
| Run | [52044470825](https://github.com/SergiusDu/scfa-re/actions/runs/52044470825); the widths alone: [52042524169](https://github.com/SergiusDu/scfa-re/actions/runs/52042524169) |

Time against Microsoft's, the median machine; plus is slower.

| Part | Chosen, x64 | Direct, x64 | Direct, x86 |
|---|---|---|---|
| **copy, sizes of the game** | -28 % | -43 % | -58 % |
| **move, sizes of the game** | -25 % | -21 % | -37 % |
| **compare, sizes of the game** | -59 % | -51 % | -48 % |
| copy 4 bytes | +29 % | +0 % | -20 % |
| copy 16 | +32 % | +34 % | -22 % |
| copy 24 | +26 % | +26 % | -27 % |
| copy 48 | -6 % | -14 % | -9 % |
| copy 100 | +14 % | +5 % | +21 % |
| copy 200 | +24 % | +24 % | -39 % |
| copy 256 | +2 % | +1 % | -40 % |
| copy 1,000 | +24 % | +24 % | -8 % |
| copy 4,096 | +40 % | +39 % | +58 % |
| copy 65,536 | +41 % | +41 % | +40 % |
| fill 48 | -66 % | -71 % | -18 % |
| fill 256 | +86 % | +89 % | -56 % |
| fill 4,096 | -11 % | -11 % | -26 % |

**Conclusion:** with the game's own mix of sizes the direct form is faster than Microsoft's on every one of the six machines.
Single sizes stay slower, 16 and 24 bytes and filling 256 the most: in a row of equal sizes the processor foresees Microsoft's
jump, in a mix it does not.

**What it does not show:** a large late game, whose mix can be another one; copies whose memory is not in the cache.

## 26 December 2026: what makes the other parts slower

| | |
|---|---|
| Question | why are the clock, `std::map`, text and `pow` slower with the free libraries? |
| Run | [52044237736](https://github.com/SergiusDu/scfa-re/actions/runs/52044237736), six machines as above |

| Part, x64 | Free against Microsoft's | Cause |
|---|---|---|
| the clock of Windows itself | +0 % | the same call |
| `steady_clock::now` | +27 % | two divisions in libc++ ([`chrono.cpp`](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/libcxx/src/chrono.cpp)) for each question; Microsoft multiplies when the clock has 10 MHz, as here ([`__msvc_chrono.hpp`](https://github.com/microsoft/STL/blob/7581ffdf333eb8d85f5daf254687a0cc332f9336/stl/inc/__msvc_chrono.hpp)) |
| `exp` | +3 % | the function of the machine's own Windows, equal |
| `log` | +2 % | the same |
| `pow` | +47 % | the function of the machine's own Windows against the static one; why it is slower is not known |
| `std::map`, 50 entries | -52 %, **misleading**: the order repeated itself, see [below](#26-december-2026-a-search-in-stdmap-that-does-not-guess) | libc++ ends the search at the hit and lets the processor guess |
| `std::map`, 1,000 entries | -38 %, **misleading** as above | the same |
| `std::map`, 50,000 entries | +35 % | wrong guesses; Microsoft's chooses the side without a jump |
| sorted table, 1,000 entries | +11 % | the same source on both sides |
| number to text | -17 % | not looked into: faster |
| add 12 characters | +86 % | a call where Microsoft's is built in |
| build a text of 20 to 26 characters | +28 % | adding, as above. libc++ asks for no memory up to 22 characters, Microsoft's up to 15 |

LLVM's own `pow`, `exp` and `log` are slower still, up to 148 %. They are not taken.

**Conclusion:** nothing of this is a loss of the whole library. The search in a map is slower only when it is large; passes over
tables, which the project moves to, do not use it.

**What it does not show:** the order of the searches repeats itself, so the processor may have learned it in the small maps.

## 26 December 2026: a search in `std::map` that does not guess

| | |
|---|---|
| Question | does the search get as fast as Microsoft's when it chooses the side without a jump? |
| Changed | `__tree::find` of libc++: it goes down to the first key that is not smaller, chooses left or right without a jump (`__builtin_unpredictable`), and compares for equality once at the end |
| Order | *repeating*: the same keys in the same order again and again, as in the measurement above; *by chance*: a new key each time from a generator, which takes 1.7 ns of each number |
| Machines | six of GitHub's `windows-2022`; three rounds each, the order of the programs by chance |
| Run | [52053892040](https://github.com/SergiusDu/scfa-re/actions/runs/52053892040) |

Time against Microsoft's, x64, the median machine; plus is slower.

| Search | Entries | libc++ as it is | Without a guess |
|---|---|---|---|
| numbers, repeating | 50 | -60 % | -16 % |
| numbers, by chance | 50 | +34 % | **-7 %** |
| numbers, by chance | 1,000 | +13 % | **-7 %** |
| numbers, by chance | 5,000 | +20 % | **-10 %** |
| numbers, by chance | 50,000 | +22 % | **-13 %** |
| texts, by chance | 50 | **-21 %** | -7 % |
| texts, by chance | 1,000 | **-13 %** | -0 % |
| texts, by chance | 5,000 | **-16 %** | -4 % |
| texts, by chance | 50,000 | **-25 %** | -16 % |

On x86: numbers by chance +14 to +28 % as it is and -5 to -10 % without a guess; texts -31 to -39 % and -20 to -32 %.

**Conclusion:** for numbers the search without a guess is faster than Microsoft's at every size, for texts libc++'s own is. The
form is therefore chosen by the kind of the key. The gain of small maps that stood here before came from an order that the
processor had learned.

**What it does not show:** keys that are looked up in their order, inserting and erasing, and the game.
