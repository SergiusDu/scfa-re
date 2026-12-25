# Architecture of the build

How the project's CMake is cut into layers, what runs when, what marks each step carries, and what checks all of it. How
to build: [BUILDING.md](BUILDING.md).

## What it is for

One description builds the same simulation on every system. It is fast, says at once what is wrong with itself, and can
explain each step afterwards. It never goes on after a fault in silence and never does a piece of work twice.

| Question | Section |
|---|---|
| Who may use whom? | [Layers](#layers) |
| What runs when? | [Phases](#phases) |
| What does each thing say about itself? | [Marks](#marks) |
| What is recorded, and what can one ask? | [Record](#record) |
| What proves it? | [Checks](#checks) |

**Only the newest CMake:** the least version is the one of [`tools.cmake`](../../cmake/settings/tools.cmake), and Ninja is
the generator. Anything else is refused in the first line, with the command that brings it. No file asks which CMake runs.

## Layers

An arrow reads "is used by". A layer uses itself and everything before it.

```mermaid
flowchart LR
  settings --> base --> cache --> options --> deps --> engine --> assets --> programs --> tests --> launch
```

| Folder of `cmake/` | It alone answers for | Parts | It must not |
|---|---|---|---|
| `settings/` | rows: versions, options, systems, parts, limits | one file for each purpose | hold a command other than a row |
| `base/` | what every layer needs | `rows/` readers of `settings/`; `host/` system, processor, memory; `compiler/` toolchain files; `files/` paths, locks, deleting; `run/` starting a program; `marks/`; `tools/` | know the engine, a library or the game |
| `cache/` | what checkouts share | `store/`, `downloads/`, `once/` | decide an option |
| `options/` | rows become options | `names/` of sources, `apply/`, `profile/`, `try/`, `start/` how a compile is started, with its cache | name a target of the game |
| `deps/` | libraries and their state | `state/`, one folder for each library | read the engine's sources |
| `engine/` | the engine's objects | `objects/`, `x87/`, `order/` of initializers, `archive/` | link a program |
| `assets/` | files made for the game: textures, fonts, Lua, build info | one file for each | compile |
| `programs/` | what somebody starts, and its packing | one file for each program; `pack/` | compile an engine source again |
| `tests/` | the table of tests | one file for each part of the engine | hold a test's logic |
| `launch/` | the command `scfa`, the workflows' steps, showing the record | `commands/`, `checks/`, `linters/`, `systems/`, `release/`, `report/` | hold what a plain build needs |

Files that serve two layers are cut before they move:

| File | Goes into |
|---|---|
| `ScfaPosix.cmake`, `ScfaPosixClient.cmake` | `options`, `deps`, `engine`, `assets`, `programs`, `tests` |
| `ScfaCompilerCache.cmake` | `options/names`, `options/start` |
| `ScfaStartOrder.cmake` | reading a program: `base/tools`; its use: `engine/order` |
| `launch/parts.cmake` | reading the rows: `base/rows`; choosing by words: `launch` |
| `ScfaTools.cmake`, `ScfaToolUpdates.cmake` | judging a tool: `base/tools`; looking for a newer one: `launch` |
| `ScfaCheckPresets.cmake` | `launch/checks` |

- **Every file has one owner:** each file that git knows under `cmake/`, of any kind, and each build file outside it.
- **A check lies in the layer that it guards;** one between two layers lies in the upper one.

## Phases

| Phase | What happens | May start programs | May write |
|---|---|---|---|
| 1. open | version and generator; the lock of the folder; the plan of before is marked as not valid | no | lock, `plan-wanted` |
| 2. compiler | CMake reads the toolchain and tries the compiler | the compiler | its own files |
| 3. libraries | each library is fetched beside its place, checked, and put there whole | git, downloads | `dependencies/`, one library at a time |
| 4. describe | names of sources, options and profile, how a compile starts; then a call for each layer | trials of options | the cache of trials |
| 5. judge | marks, borders and limits of all targets | no | nothing |
| 6. write | CMake writes the plan, and with it `plan-made` | no | the plan |
| 7. gate | plan and commands are judged, as a step of the build | the gate's script | its verdict |
| 8. work | compiling, linking, tests | all | objects, results, record |

- **An include defines, a call works.** `CMakeLists.txt` calls one function for each step, on every system in this order;
  systems differ in rows, never in order.
- **A failed configure leaves no plan that looks good.** Phase 1 writes a new number into `plan-wanted`; only a plan that
  was written to its end holds the same number in `plan-made`. The gate compares them, and every compile of the engine
  waits for the gate, also one that somebody asks of Ninja by its name.
- **The lock** is CMake's own (`file(LOCK)`), kept until the process ends. `scfa` takes its lock first, then this one. A
  program that a configure starts is told so and never waits for its parent.
- Phases 1 to 5 compile nothing of the engine. Trials of compiler and options are counted.

## Marks

Whatever the build does says what it is, for a person and for a program. A mark is written once, where the thing is
made; terminal, record, GitHub and editor take it from there. `base/marks/` alone defines them.

| Thing | Marks that it must have | Carried by |
|---|---|---|
| file | duty, layer, section here | its head |
| target | layer, part, what it is for, whether somebody starts it | properties from `define_property`, `FOLDER`, `LABELS` |
| step of the build | what it does in words, target, inputs, outputs, why it cannot be left out | `COMMENT`, `DEPENDS`, `OUTPUT`, `scfa_step` |
| test | part, kind, what it needs, why its own program, what breaks when it fails | `LABELS`, `REQUIRED_FILES`, `RESOURCE_LOCK`, properties |
| program started by a configure | what is asked, of whom, by whom | `scfa_ask`, the configure's log |
| message | phase and place | `CMAKE_MESSAGE_CONTEXT`, `CHECK_START` with its end |
| fault | name of the rule, what, where, found, needed, next step, link | `scfa_fault`, SARIF |
| other way | what was wanted, what was taken, why it is right too | `scfa_instead` |
| download | address, digest, size, from where it came | its row, the configure's log |
| build, run | number, commit, changed or not, preset, system, processors, tools, cache warm or cold | the head of the record |

- **No mark, no step.** A thing without one of its marks stops: in the text check, or in phase 5.
- **No empty mark.** "test", "misc", the name said again or a mark equal to another's is refused.
- **Never in a mark:** a user's name, a path of somebody's computer, a key.
- Nothing is made with CMake's bare command where `scfa_step`, `scfa_ask` or `scfa_test` stands for it.

## Record

Recording is always on: 0.4 s for 300 files on a Mac, nothing when nothing is to do. Showing is asked for. It is
CMake's own instrumentation with the marks beside it, so a failed build is explained without a second one.

| One can ask | It is answered from | Shown by |
|---|---|---|
| what failed first, and what did it say? | end and output of the step, its marks | always |
| broken off or failed? | `interruptSignal` | always |
| which other way was taken? | `scfa_instead` | always |
| what took long: work or waiting? | length beside processor time | `--times`, GitHub |
| were the processors busy, what did all wait for? | begin and end of all steps | `--times`, GitHub, timeline |
| was memory short? | memory of the step and of the host | `--times`, GitHub |
| what came from the cache? | the cache's statistics of this build | `--times`, GitHub |
| why did this step run? | Ninja's reason | `--times` |
| why did the configure run, what did it start? | its log, `scfa_ask` | `--times` |
| what grew since `master`? | CMake's list of targets, both | GitHub |
| what did the compiler do inside? | `compileTrace` | asked for by itself |
| is the record whole? | steps of the plan beside steps recorded | always, when not |

The last ten builds are kept. A fault of the record never fails a build; it says that the record is missing. On GitHub
the page of a run has it always, also after a failure, and faults of a configure stand at their line.

## Failing: first, loud, seen

A step ends right, and says nothing; or wrong, and stops with a fault; or right by another way, and says which. No fourth.

1. **Cheap before dear:** version, inputs, borders, short rules, compiling, linking, tests, games.
2. **All faults that can be found without changing anything are told together,** then the phase ends.
3. **A program is started by `scfa_ask`** (its answer is wanted, each end is named) **or by `scfa_run`** (any end but 0 is
   a fault, for every program of a chain). Both use `execute_process`; nobody else does.
4. **A step proves its output:** it is there, made by this step, and of these inputs. An old file is no result.
5. **A check says how many it looked at.** None, or fewer than the inventory holds, is a fault.

## Checks

| Home | It sees | Cannot see |
|---|---|---|
| **CMake** | unset variables, old commands, options of a whole folder, unused arguments; all of them errors | what is never run |
| **text** (`tests/launch`) | every file, for all systems at once | what a variable holds |
| **targets** (phase 5) | targets, their marks and links | finished commands |
| **gate** (phase 7) | finished commands of compiler, archiver, linker | what tests do |
| **run** | what really ran | what nobody started |

| Between | Check | Home | Planted faults |
|---|---|---|---|
| all | a file without owner; an unknown folder | text | a loose file, one of another kind, a link |
| all | a use that goes upwards; a path that only a variable knows | text | an include, a script, a computed path |
| all | work, or a variable that others read, at file level | text | each |
| all | a missing, empty or repeated mark | text, targets | each mark of each thing, taken away |
| all | a bare `execute_process`, `add_custom_command`, `add_test`, `message(FATAL_ERROR)` outside `base/` | text | each |
| all | an unset variable; an old way ([below](#old-ways)) | CMake, text | each row |
| `settings`, `options` | a row without effect, an option without row, one overridden later | text, gate | each |
| `engine`, `programs` | an engine source compiled twice without a named reason | targets, gate | by a program, by an interface, by a second library |
| `engine`, `tests` | the engine's objects taken by name, or twice | targets, gate | direct, through a library, archive and object |
| `engine`, `tests` | initializers in another order than in `headless`, read from both programs unsorted | run | one dropped, two exchanged, two files of one name |
| `tests`, `launch` | a test that is not built, not chosen or runs no case | run | each |
| phases | a plan after a failed or broken off configure; two configures at once | run | each, and an object asked of Ninja by name |
| build, next build | a step that runs though nothing changed; one that does not though its input did | run | each |
| `settings/limits` | more of what is guarded: programs that a configure starts, exceptions, sources compiled twice | targets, run | one more |
| record | a question that has no answer | run | a planted build for each question |

- **What is guarded has a limit, what is ordinary has none:** a new source or test changes no limit. All counts are shown
  beside those of `master`.
- **A raise needs a maintainer,** as each [change to a check](../rules/a-change-to-a-check-needs-a-maintainer.md), judged
  on the change joined with `master`. A list of exceptions only gets shorter.
- Seconds are shown and never stop a build: they change with what runs beside it.
- **The checks check themselves:** each row above has a test of the same name, each test its planted fault. One without
  the other stops.

## Old ways

| Old | New | Held by |
|---|---|---|
| option for a whole folder | on a target, from a row | CMake (`CMD_NON_TARGET_DIRECTIVE`) |
| deprecated command or policy | what the message says | CMake (`CMD_DEPRECATED`, `CMD_POLICY`) |
| a question which CMake runs, `cmake_policy(SET)` | the least version | text |
| `get_filename_component`, paths put together as text | `cmake_path` | text |
| `CMAKE_SOURCE_DIR`, `CMAKE_BINARY_DIR` | `PROJECT_*_DIR`, the file's own folder | text |
| `macro` | `function`; a macro only where it has to act for its caller, with the reason | text |
| flags changed as text | a row | text, gate |
| `find_*` without its end | `CMAKE_FIND_REQUIRED`; `OPTIONAL` with the reason | text |
| list of files by pattern | rows; a pattern only for data, with `CONFIGURE_DEPENDS` | text |
| links without `PRIVATE`, `PUBLIC` or `INTERFACE` | with it | text |

## Newer versions

A newer release of a tool or library stops nothing. It becomes work that somebody owns:

1. The nightly look at versions finds it and makes one issue for that release: what is new, from the makers' own notes,
   as a list to go through, and the vulnerabilities that it closes.
2. The issue is assigned to the two who answer for the build, a row in `settings/`. Its text names nobody else.
3. The pull request that raises the version goes through the list: taken and where, or not taken and why.
4. The issue closes when each line has its answer. What was taken gets its row in [Old ways](#old-ways): what it replaces
   is refused from then on.

## Tests and the engine

1. The game, headless and server link the engine's objects one by one, in their order. Their commands and objects stay
   the same bytes: so the simulation is not touched.
2. A test links an archive, whole. There is one for each kind of engine: simulation, and simulation with client. Its
   members, their order and what it asks of its users are compared with the objects.
3. The archive holds objects that are there. Options of the final program (sanitizers, delayed loading, link-time
   optimization) stay on the program.
4. A linker that cannot link whole takes the objects by name: a row in `settings/`, told by `scfa_instead`.
5. A test has its own program only when it needs a process for itself; its mark says why.

## States

| State | What happens |
|---|---|
| repeated | libraries are checked by their digest, without network |
| broken off, failed | the plan is not valid; the next build configures again |
| two at once in one folder | the second waits, and names whom it waits for |
| two checkouts | each entry of the shared cache has its lock |
| another compiler, tool or option | what hangs on it is made again |
| another generator, a moved or copied folder | refused, with the command for a new one |
| only a part: Android, server, simulation alone | its own rows, archive and marks |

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

Example, a test of the pathfinder: `scfa_test(path_finder PART sim SOURCES PathFinderTests.cpp ENGINE simulation BREAKS
"units walk through walls")` in `tests/sim.cmake`. Without `BREAKS` the configure stops and says so.

## Form of a file

| Part | Rule |
|---|---|
| Name | lower case with hyphens, its duty; the folder says the layer |
| Head | licence, one sentence on its duty, link to its section here |
| Kind | **module**: guard first, defines only; **table**: rows only; **script**: runs with `-P`, names its inputs |
| Functions | `scfa_` for others, `_scfa_` inside; the variable for the result first |
| Constants | from a function, never a variable at file level |
| Length | 400 lines; the longer ones of today in a list that only gets shorter |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| tests link an archive | on Windows CMake writes the plan in 12.7 s instead of 20.3 s, with 32,831 names of files instead of 117,399 ([run](https://github.com/SergiusDu/scfa-re/actions/runs/51741411880)) | objects by name |
| recording is always on | it costs about 1.3 ms for each file on ten processors | only when asked: the failure has gone by then |
| CMake's own means first | others keep them | own readers of the plan |
| delete, cut, move: apart, in this order | nobody can review a move with an edit | all in one change |
| a move repairs all paths to the file | each commit builds | old names that lead on |

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| Ninja, started by hand during a configure, takes no lock | it builds by the plan of before | the gate refuses that plan |
| the 143.7 s of [#1066](https://github.com/Draiget/scfa-re/issues/1066) are explained in part | a second cause | the record of that computer |
| `scfa` runs CMake though nothing changed | seconds at each build | [#1095](https://github.com/Draiget/scfa-re/pull/1095) |
| disk and network are not measured | a slow disk looks like a slow step | length beside processor time |
| 14,000 lines of `scfa` are CMake | faults that a compiler would show | the text checks |
