# How often the game throws

How many C++ exceptions a game throws, and what they cost. The reason to ask: thrown and caught, one takes 58 microseconds on
32-bit Windows with the [free libraries](../build/free-windows-libraries-against-microsofts.md) and 4 with Microsoft's.

## 26 December 2026: recorded games on `headless`

| | |
|---|---|
| Question | is an exception a rare failure here, or a way of normal behaviour? |
| Way | a library in front of the C++ library counts each throw by the function that throws. It counted 500 of 500 planted ones |
| Built | `headless` of `macos-arm64-dev`, branch for [#1256](https://github.com/Draiget/scfa-re/issues/1256) at `59414eb161` |
| Machine | Mac with Apple M4 |

| Recorded game | Length | Thrown | By |
|---|---|---|---|
| 28259860, 4 armies | 16 minutes, 9,514 beats | 1 | a script error |
| [28041625](https://replay.faforever.com/28041625) | 35 minutes, 21,010 beats | 342 | 335 script errors; 7 from a trace that was left in, [#1261](https://github.com/Draiget/scfa-re/issues/1261) |
| three with 12 players each: [28058778](https://replay.faforever.com/28058778), [28094872](https://replay.faforever.com/28094872), [28011154](https://replay.faforever.com/28011154) | 25, 35 and 35 minutes | 46, 165 and 326; which is whose was not kept | 39, 158 and 319 script errors; 7 from the same trace in each |

All five ran to their end without a difference in their checksums.

The most, 342 in one game, together cost, by the measured price of one: 20 ms on x86 with the free libraries, 1.5 ms with Microsoft's, 1.5 and
1.0 ms on x64. That is in a game that `headless` played in 612 seconds.

**Conclusion:** exceptions are rare failures in the simulation, most of them errors of a script. Their price is no reason to
rewrite them, nor to keep Microsoft's library.

**What it does not show:** the lobby, the interface and loading in the client, which `headless` does not have. Whether many
come in one beat. A price measured on a small program can be another one in the depth of the engine's calls.
