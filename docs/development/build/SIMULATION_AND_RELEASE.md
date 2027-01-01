# Build: simulation, trust and release

How the build keeps the simulation equal, whom it trusts, and what a player gets. The whole: [README.md](README.md).

## Tests and the engine

1. The game, headless and server link the engine's objects one by one, in their order. Recorded games show that the
   simulation is equal; equal commands or bytes are no condition, so the build takes each newer way of its tools.
2. A test links an archive, whole. There is one for each kind of engine: simulation, and simulation with client; on Windows
   one for both, as its engine always has the client. The game and the archive of the client take their object libraries
   from one place, `scfa_client_engine`, and each build compares the members of an archive and their order with the objects
   (`engine-order`). The test [`engine_archive`](../../../tests/launch/engine-archive.cmake) does the rest with the real
   tools on a small engine: all objects start, in the order of a program that takes them by name. Only the link of a test waits for the archive, never the compiling of its
   sources. There is one way on every system: a list of the objects in a response file
   ([#1146](https://github.com/Draiget/scfa-re/pull/1146)) spares CMake the same work on Windows; the archive takes its
   place, as one way serves all systems.
   **On Windows the archive is thin:** it names the objects and copies none (10 MB, a full one 426 MB). The time it takes, as
   a share of the other form's, on 16 of GitHub's Windows machines with the forms in an order by chance, 95 % intervals:

   | | against a full archive | against the objects one by one |
   |---|---|---|
   | build from nothing | 0.999 [0.990, 1.008] | 1.005 [0.992, 1.018] |
   | links of all tests | 0.953 [0.943, 0.962] | 0.993 [0.986, 1.001] |
   | one changed source of the engine, one test | 0.954 [0.911, 1.000] | 1.005 [1.003, 1.006] |
   | configure from nothing | 0.999 [0.964, 1.036] | 0.989 [0.983, 0.996] |

   Apple's linker takes no thin archive, and on Linux it is not measured, so both have a full one. The order is compared when
   the list, the archiver or [`archive.cmake`](../../../cmake/engine/archive.cmake) changes, as nothing else can change it:
   after each edit it would take 140 to 200 ms. The same step refuses a full archive on Windows (`engine-thin`).
3. The archive holds objects that are there. Options of the final program (sanitizers, delayed loading, link-time
   optimization) stay on the program.
4. CMake is asked whether the linker can do it (`CMAKE_<LANG>_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED`, then the same
   without a language). Only one that cannot takes the objects by name: a row in `settings/`, told by `scfa_instead`, with the same proofs.
5. A test has its own program only when it needs a process for itself; its mark says why.
6. **No test has the commit in it.** `BuildInfo.cpp` holds the name of the commit, so each program with it is linked again after
   every commit, and its tests run again. Only programs that people get have it: each calls `scfa_links_commit`
   ([`build-info.cmake`](../../../cmake/engine/build-info.cmake)). The archives hold, in its place, the same file with the text
   of a build without git. The test `commit_reach` asks Ninja what every other program is made from, so a new one cannot
   take it unseen ([what it saves](../../measurements/BUILD_OPTIONS.md#what-a-commit-costs)).

## What changed for the simulation

A changed option looks harmless in a row and can change the game. The commands may change, and recorded games show whether
the simulation did:

1. The commands of `master` and of the change are compared for each system, by target: compiler, options, order of objects.
   That says which games to play. It proves nothing by itself, and no difference is refused for being one.
2. For the simulation every difference is named with the row that made it.
3. A difference asks for recorded games on each pair of system and processor that it reaches, as a change of its code does.
   The proof names the digest of the program that played, the tools, the games, the threads and the result, and counts for
   that program only.
4. No difference is said too, with the systems that were compared.

## Trust

| Who | May | May not |
|---|---|---|
| a person's own checkout | everything below | |
| a workflow of `master` | write the shared stores, sign, publish | build what a pull request brings while it holds a secret |
| a pull request, everybody's | read the stores, use its own part of them | secrets, writing what others read |

- Everything that is fetched has its digest in a row, is checked before it is unpacked or started, and comes in phase 3
  or before. From phase 4 on the build asks no network.
- What is kept for the next build carries the digest of what made it, and what a pull request made is never given to
  `master`.

## What a player gets

1. A row for each package says what belongs into it: programs, libraries, data, licences, symbols, how it is signed, and
   which packages a release cannot go without.
2. `scfa package` puts exactly these files into one folder, and every form of package is made from that folder.
3. A package is opened again where nothing of the build is: it starts, says its version, and each file is one of the row.
4. It carries its commit, preset, tools and digests. Symbols of every program are kept by the same number, so a crash of
   a player can be read on every system.
5. A release is published when all that its row asks for is there and checked, and not before.
