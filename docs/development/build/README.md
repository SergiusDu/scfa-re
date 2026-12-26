# Architecture of the build

How the project's CMake is cut into layers, what runs when, what marks each step carries, and what checks all of it. How
to build: [BUILDING.md](../BUILDING.md).

## What it is for

One description builds the same simulation on every system. It is fast, says at once what is wrong with itself, and can
explain each step afterwards. It never goes on after a fault in silence and never does a piece of work twice.

| Question | Section |
|---|---|
| Where does a fact stand? | [One source](#one-source) |
| Where does it run? | [One way, everywhere](#one-way-everywhere) |
| Who may use whom? | [Layers](#layers) |
| What runs when? | [Phases](#phases) |
| What does each thing say about itself? | [Marks](MARKS_AND_RECORD.md#marks) |
| What is recorded, and what can one ask? | [Record](MARKS_AND_RECORD.md#record) |
| What proves it? | [Checks](CHECKS.md#checks) |

**Only the newest CMake:** the least version is the released one of [`tools.cmake`](../../../cmake/settings/tools.cmake), and
Ninja is the generator. An older one or another generator is refused in the first line, with the command that brings the
right one; a newer CMake passes. After that line no file asks which CMake runs.

## One source

Each fact stands in one row, and everybody reads it there: CMake, `scfa`, workflows, containers, editors, documents.

| Fact | Its row in `settings/` | Who gets it, and how |
|---|---|---|
| version, digest and address of a tool or library | `tools.cmake`, `libraries.cmake` | configure, `scfa health`, workflows and containers through one reader |
| option of compiler, archiver, linker, with its reason | one file for each purpose | targets, by `options/apply` |
| mode of a build and what it means | `modes.cmake` | presets name it, nothing else |
| system, architecture, processor, support | `support.cmake`, `processors.cmake` | presets, toolchains, the list of jobs of a workflow |
| part of the engine, its tests, its words for `scfa` | `parts.cmake` | tests, `scfa`, the plan of a workflow |
| limits | `limits.cmake` | checks |
| what may break a rule still, and until when | `exceptions.cmake` | checks, faults |
| rules: name, border, home, reason | `rules.cmake` | checks, faults, this page |
| what each function of `base/` has to be told, and the command that it stands for | `marks.cmake` | the functions, checks |
| who answers for what | `owners.cmake` | issues for new versions, `CODEOWNERS` |

- **What can be made from a row is made from it, never kept by hand:** presets, lists of jobs, `CODEOWNERS`, tables of the
  documents. A made file says of which row it is, and a check makes it anew and compares.
- **Only `settings/` is written by people.** A file made from rows may hold their values: it names its rows, and is refused
  when it is not byte for byte what they give.
- **A fact said a second time is refused:** a version, digest, address or option outside `settings/`, in any file that git
  knows, a workflow, script, container or document too.
- **A row says all of itself:** value, reason, source, for which systems, since when. A row that nobody reads is refused.
- A person changes a fact for one build only by the command, and the record says so.

Exceptions are rows too, the only place where a rule may be broken:

```cmake
scfa_exception(layer-upwards FILE cmake/programs/test-programs.cmake USES cmake/launch/parts.cmake
  BECAUSE "the reader of the parts lies in launch still" ENDS "with the step that cuts launch/parts.cmake")
```

A rule asks the rows and knows no file of today by itself. A row without `BECAUSE` or `ENDS`, and one that nothing breaks
any more, stop. To turn a rule off in haste is a row for the whole rule, with `UNTIL` a day: it is told in each build, and
after that day it stops by itself.

## One way, everywhere

A person's computer, a workflow, a container and an editor run the same phases of the same files.

| | Computer | Workflow, container |
|---|---|---|
| start | `scfa <do> <how> <part>` | the same words, in one step |
| tools | from the rows, by `scfa` | the same |
| options, targets, checks, marks | the same | the same |
| record | kept here, shown when asked | the same record, shown on the page of the run |
| what differs | | who may read secrets; where a cache is kept; which systems run side by side |

1. **A workflow says when, where and with which rights. It never says how.** It starts `scfa` and nothing else that
   builds or tests: no `cmake`, `ctest`, `ninja` or compiler, no option and no version.
2. **The list of its jobs comes from the rows,** so a new system or part appears there by itself.
3. **What a workflow did can be done here:** each run names the one command that repeats it on a computer of that system.
4. **What passes here passes there:** the same checks in the same order. A check that only a workflow can do says why, by
   its mark.
5. An editor takes the presets, which are made from the rows, and gets the same gate.

### Forms

A form is a mode of [`modes.cmake`](../../../cmake/settings/modes.cmake). A preset, a command and a workflow name one and set
no option of their own.

| Form | For | Inside |
|---|---|---|
| `dev`, the default of a configure that names none | an edit, all C++ tests, each check of a pull request that is not about the game that people get | the options of a release for the simulation, and lines for a crash report; no profile, no optimization across files |
| `release`: `PLAY` here, `RELEASE` in a package | playing, recorded games, what people get, and the checks of just that | all optimizations |
| `debug` | one fault, step by step | no optimization |
| `memory`, `races`, `coverage`, `perf`, `profile` | what its name says | what that search needs |

- A warning stops each of them.
- A test that crashes names the function on each system, with the engine in it or without:
  [`FatalSignals.cpp`](../../../src/platform/posix/FatalSignals.cpp),
  [`FaultStack.cpp`](../../../src/platform/windows/FaultStack.cpp).
- The files and lines for that take the build folder on Linux from 1.9 to 3.1 GB, and to 4.7 GB without the packing. A build
  that takes nothing from the cache lasts 7 % longer than without them (rows `line-tables` and `line-tables-packed` of
  [`diagnose.cmake`](../../../cmake/settings/diagnose.cmake)).
- An object of `dev` that one computer has compiled serves another one: [compiler cache](../../reference/SWITCHES.md#compiler-cache).
- One object of the tests knows the checkout's folder, [`Checkout.cpp`](../../../tests/checkout/Checkout.cpp). A row that gives
  a folder to each of its files stops with `folder-in-test`.
- An older name stops and says the new one: `scfa_mode_was` for a mode, `scfa_was` in
  [`parts.cmake`](../../../cmake/settings/parts.cmake) for a word of `scfa`.
- Guards: `OptimizeRules.EachFormStopsAtAWarning`, `OptimizeRules.ChecksBuildTheDailyOrTheReleasedForm`,
  `OptimizeRules.ThePresetsNameAModeAndNoSwitch`.

## Layers

An arrow reads "is used by". A layer uses itself and everything before it.

```mermaid
flowchart LR
  settings --> base --> cache --> options --> deps --> engine --> assets --> programs --> tests --> launch
```

| Folder of `cmake/` | It alone answers for | Parts | It must not |
|---|---|---|---|
| `settings/` | rows: versions, options, systems, parts, limits | one file for each purpose | hold a command other than a row |
| `base/` | what every layer needs | `rows/` readers of `settings/`; `host/` system, processor, memory; `compiler/` toolchain files; `files/` paths, locks, deleting; `run/` starting a program; `probe/` trials of compiler and linker; `marks/`; `tools/` programs that only make files for others | know the engine, a library or the game |
| `cache/` | what checkouts share | `store/`, `downloads/`, `once/` | decide an option |
| `options/` | rows become options | `names/` of sources, `apply/`, `profile/`, `effect/` trials of each option, `start/` how a compile is started, with its cache | name a target of the game |
| `deps/` | libraries: our side of them, and the state of `dependencies/`, where their own files are | `state/`, one folder for each library | read the engine's sources |
| `engine/` | the engine's objects and what is made to compile them | `objects/`, `made/` (build info), `x87/`, `order/` of initializers, `archive/` | link a program |
| `assets/` | files that the game reads when it runs: textures, fonts, Lua | one file for each | compile |
| `programs/` | what somebody starts, and its packing | one file for each program; `pack/` | compile an engine source again |
| `tests/` | the table of tests | one file for each part of the engine | hold a test's logic |
| `launch/` | the command `scfa`, the workflows' steps, showing the record | `commands/`, `checks/`, `linters/`, `systems/`, `release/`, `report/` | hold what a plain build needs |

Files that serve two layers are cut before they move:

| File | Goes into |
|---|---|
| `cmake/options/compile/compiler-cache.cmake` | `options/names`, `options/start` |
| `cmake/engine/start-order.cmake` | reading a program: `base/tools`; its use: `engine/order` |
| `launch/parts.cmake` | reading the rows: `base/rows`; choosing by words: `launch` |
| `cmake/base/tools/versions.cmake`, `cmake/base/tools/updates.cmake` | judging a tool: `base/tools`; looking for a newer one: `launch` |
| `cmake/launch/check-presets.cmake` | `launch/checks` |

- **The path of a use is written out:** folder of the layer and name of the file. A path that a variable makes is refused, so
  the text shows every use.
- **Every file has one owner:** each file that git knows under `cmake/`, of any kind, and each build file outside it.
- **A check lies in the layer that it guards;** one between two layers lies in the upper one.

## Phases

| Phase | What happens | May start programs | May write |
|---|---|---|---|
| 1. open | version and generator; the lock of the folder; a new number in `plan-wanted`; the rules of the text | git, the program of the rules | lock, `plan-wanted`; that program, once for each change of it |
| 2. compiler | CMake reads the toolchain and tries the compiler; then system, processor and compiler are facts | the compiler | its own files |
| 3. libraries | each library is fetched beside its place, checked, and put there whole | git, downloads | `dependencies/`, one library at a time |
| 4. describe | names of sources, then options and profile, then how a compile starts; then a call for each layer | trials | the cache of trials |
| 5. judge | marks, borders and limits of all targets | no | nothing |
| 6. write | CMake writes the plan | no | the plan |
| 7. gate | plan and commands are judged, as a step of the build | the gate's script | its verdict |
| 8. work | compiling, linking, tests | all | objects, results, record |

- **An include defines, a call works.** `CMakeLists.txt` calls one function for each step up to phase 5, on every system in
  this order; writing the plan is CMake's, the order of steps Ninja's, running tests CTest's;
  systems differ in rows, never in order. A step that finds the one before it not done stops.
- **A library is its release and our patches.** Both have their digest in its row, the patches lie in `deps/<name>/` and go
  on in the order of the row. The copy is made beside its place, patched, marked with both digests and put there whole. A
  repeated configure compares the mark and asks nobody. Another release or patch makes it anew; a change that somebody
  made by hand in it is named, and never overwritten without being asked for.
- **A build inside the build** (a tool for this computer while the game is for a phone, DXC) is a step like another. It says
  which computer builds it and which runs what it makes, with which tools, inputs and outputs, and shares jobs and memory.
- **A test asks the gate too:** a first step of CTest, which every test needs, refuses a plan that is not valid.
- **What costs is asked last and once.** Everything that can be refused without a program or the network is refused in
  phase 1. A trial, a library and a verdict are kept by the digest of what they hang on.
- **A failed configure leaves no plan that looks good:**
  1. Phase 1 opens an attempt: its number goes into `plan-wanted`, and that is all it writes. The number also stands in the gate's own command, inside the plan. A configure or generate that
     fails leaves the old plan with the old number.
  2. The gate depends on `plan-wanted`, compares the two and refuses. It refuses a configure that ended well and has warned too:
     CMake writes its warnings into `.cmake/sarif/cmake.sarif`, whoever started it.
  3. Everything of ours that compiles, links, makes, tests or packs waits for the gate by order only. So an object asked of Ninja
     by its name waits too, and a new configure compiles nothing again.
  4. The gate then judges the finished commands, launchers and lists of files, as CMake's File API and Ninja's own tools
     give them; their digest keeps the verdict.
  5. `scfa` answers a refused plan by a new configure. Ninja by itself stops, with the command to type.
- **`scfa build dev` leaves CMake out when nothing that a configure reads has changed**
  ([`configured.cmake`](../../../cmake/launch/configured.cmake)). What counts is kept beside the plan: the number of the plan,
  the names of all files, the content of those that a configure or the rules of phase 1 read, the environment, the tools,
  the libraries. So a plan that phase 1 or the gate would refuse is never kept. In doubt CMake runs.
- **Two locks, always in this order:** `scfa.lock`, which `scfa` holds from the configure to the last step of the build,
  then `cmake.lock`, which each configure takes before `project()` and holds until it ends (`file(LOCK)`). Who holds one
  writes so beside it. A program that a configure starts is told so and does not wait for its parent.
- **A fault of the language ends the configure at once** (`FATAL_ERROR`), before anything is fetched. The checks
  of phases 1 and 5 change nothing and tell all that they found.

## States

| State | What happens |
|---|---|
| repeated | libraries are checked by their digest, without network |
| broken off, failed | the plan is refused; `scfa` configures again, Ninja by itself stops and says how |
| two at once in one folder | the second waits, and names whom it waits for |
| two checkouts | each entry of the shared cache has its lock |
| another compiler, tool or option | what hangs on it is made again |
| another generator, a moved or copied folder | refused, with the command for a new one |
| only a part: Android, server, simulation alone | its own rows, archive and marks |

## Small, slow or alone

| Situation | What happens |
|---|---|
| nothing installed | `scfa` fetches CMake and Ninja itself, by the digests of the rows, for every system; then the phases begin |
| the first day | `scfa health <part>` says what this part needs and has not: tool, SDK, game files. The shortest way is one test, without game files; playing, the editor and Android say what they ask beyond |
| no network | `scfa` gets a command that fetches all that a part needs, before: tools, SDK, libraries, patches, profiles, data. Without network phase 3 checks it by digest and names what is missing, all at once |
| little memory | jobs follow memory: a row says what a compile, a link, a build inside a step and a test of each kind need. Ninja gets pools, CTest its resources, and all share one sum. A job that does not fit alone is refused; the record shows what each took |
| little room on the disk | asked before phase 3 and before the first compile; the fault names what can go and the command |
| what a build leaves | folders have a mark with their owner; records and caches have a limit in bytes |

## Order of building it

All steps are one pull request, a commit for each. Each leaves everything working.

1. The rows of rules, owners and exceptions; the least CMake is the released one; the functions of the marks; the rules of
   layers, form and marks, with today's exceptions as rows. The program of the rules has a start of its own, by `scfa` and
   as the first job of a pull request; each configure asks the same.
2. Phases 1, 5 and 7: the plan that proves itself, the two locks.
3. CMake's diagnostics as errors; the ban of old ways, each with today's exceptions.
4. The archive for the tests.
5. The record and its views; the caches.
6. Workflows start `scfa` only: of 51 direct starts of CMake, CTest and Ninja today none stays; made files from rows.
7. Delete what is double, cut what serves two layers, move. The lists of exceptions end here.

## Adding something

| New | Where, in this order |
|---|---|
| option | row in `settings/`, trial of its effect |
| system | row, `base/compiler/`, preset, `launch/systems/`, workflow, recorded games |
| library | row with address and digest, `deps/<name>/`, licence |
| program | `programs/<name>.cmake`, its part for `scfa`, `programs/pack/` |
| test | a row in `tests/<part>.cmake`; a new case in a program that exists needs nothing |
| check | a row above, a test of its name, its planted faults |
| layer | a row in [Layers](#layers), then its folder |

Example, a test of the pathfinder, from the first line to green:

1. `tests/sim.cmake`, the file of its part: `scfa_test(path_finder SOURCES PathFinderTests.cpp ENGINE simulation BREAKS
   "units walk through walls")`.
2. `scfa test dev`, asked for this test alone, builds what this test needs, and nothing else, and runs it.
3. Without `BREAKS` it stops with `mark-missing: path_finder says not what breaks when it fails`, the line, and this page.

## Decisions

| Decision | Why | Refused |
|---|---|---|
| exceptions of today stand in lists from the first day | so each rule holds at once for all that is new | rules that begin after the move |
| tests link an archive | on Windows CMake writes the plan in 12.7 s instead of 20.3 s, with 32,831 names of files instead of 117,399 ([run](https://github.com/SergiusDu/scfa-re/actions/runs/51741411880)) | objects by name where the linker can do better |
| one form for daily work and for pull requests | green here is green there, and no object is compiled twice for two forms. A lighter form for workflows was at most 5 % faster without a cache, on Linux; with one, a build takes a quarter of the time ([#1076](https://github.com/Draiget/scfa-re/issues/1076)) | a form of its own for tests or for workflows |
| `test release` runs no C++ test | the optimizer would work through the engine again in each of the many test programs, which takes hours | `release` without that: neither the daily build nor the game |
| recording is always on | it costs about 1.3 ms for each file on ten processors | only when asked: the failure has gone by then |
| CMake's own means first | others keep them | own readers of the plan |
| delete, cut, move: apart, in this order | nobody can review a move with an edit | all in one change |
| a move repairs all paths to the file | each commit builds | old names that lead on |

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| Ninja, started by hand, takes no lock: one that has passed the gate goes on while a configure begins | objects by the commands of the plan before | Ninja keeps each command with its object, so the next build makes them again |
| a plain `cmake`, started without `scfa`, that fails early | its cause is only on the screen and in SARIF | `scfa` keeps it |
| the 143.7 s of [#1066](https://github.com/Draiget/scfa-re/issues/1066) are explained in part | a second cause | the record of that computer |
| a C++ test runs in `dev` alone | a fault that only the optimizations of a release bring is not seen in it | the checks that build the released game (`released-client`, `released`, the x87 gate on Windows) and the recorded games, which play `release` |
| disk and network are not measured | a slow disk looks like a slow step | length beside processor time |
| 14,000 lines of `scfa` are CMake | faults that a compiler would show | the text checks |
