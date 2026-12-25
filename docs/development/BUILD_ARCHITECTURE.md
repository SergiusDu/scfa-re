# Architecture of the build

How the project's CMake is cut into layers, in which phases it runs, and what checks each border. How to build:
[BUILDING.md](BUILDING.md). Which option belongs where:
[every build setting stands in `cmake/settings`](../rules/every-build-setting-stands-in-cmake-settings.md).

## What it is for

One description builds the same simulation on every system, fast, and says at once what is wrong with itself. It must
never go on after a fault in silence, do a piece of work twice, or grow without somebody having agreed to it.

Three questions are kept apart, each with its own section:

| Question | Section |
|---|---|
| Who may use whom? | [Layers](#layers) |
| What runs when? | [Phases](#phases) |
| What proves it? | [Checks](#checks) |

## Layers

```mermaid
flowchart BT
  settings["settings"] --> base["base"] --> cache["cache"] --> options["options"] --> deps["deps"]
  deps --> engine["engine"] --> programs["programs"] --> tests["tests"] --> report["report"] --> launch["launch"]
```

A layer uses itself and what is below it. This says nothing about the order in which CMake reads the files.

| Folder of `cmake/` | It alone answers for | Parts | It must not |
|---|---|---|---|
| `settings/` | versions, options, systems, as rows | one file for each purpose | run a program, branch by system |
| `base/` | what every other layer needs | `files/` paths, locks, deleting; `run/` starting programs, telling of another way; `tools/` finding and judging a tool; `strict` | know the engine, a library or the game |
| `cache/` | what checkouts share | `store/`, `objects/` (compiler), `links/` (linker), `downloads/`, `once/` | decide an option |
| `options/` | rows become options of a build | `apply/`, `try/`, `profile/` (stored profiles), `toolchains/`, `order/` (initializers) | name a target of the game |
| `deps/` | libraries and their state in `dependencies/` | `state/`, one folder for each library | read the engine's sources |
| `engine/` | the engine's objects and what holds for them | `objects/`, `x87/`, `archive/` (for the tests) | link a program |
| `programs/` | each program that somebody starts | one file for each: `client`, `headless`, `server`; `pack/` | compile an engine source again |
| `tests/` | the table of tests | `table/` one file for each part of the engine | hold a test's logic |
| `report/` | what took how long and why it failed | `times/`, `failure/` | stop a build |
| `launch/` | the command `scfa` and the workflows' steps | `commands/`, `checks/`, `linters/`, `systems/`, `release/` | hold what a plain `cmake --build` needs |

- **Every file has one owner:** scripts, C++ of the build's own programs, data and trial texts too. A path outside these
  folders, or a folder that this table does not name, stops the check.
- **A check belongs to the layer that it guards.** Only a check between two layers lies in the upper one.
- **A file that serves two layers is cut** before it is moved. `ScfaPosix.cmake` holds seven of them today.

## Phases

| Phase | What happens | Who starts it | What it may leave behind |
|---|---|---|---|
| 1. choose | the mode, names of old options, strictness | `CMakeLists.txt`, before `project()` | nothing |
| 2. compiler | the toolchain file finds and judges the compiler | CMake, inside `project()`, several times | nothing |
| 3. prepare | libraries fetched and patched, under their lock | one call | `dependencies/`, whole or as before |
| 4. describe | options, then targets of the engine, programs, tests | one call for each layer | targets only |
| 5. judge | the checks on targets | one call, last | nothing |
| 6. write | CMake writes the plan | CMake | the plan |
| 7. commands | the checks on the finished commands | the first step of a build; nothing of the engine compiles before it | a stamp |
| 8. build, test, report | | Ninja, CTest, `scfa` | objects, results |

- **An include only defines.** The work is a function that `CMakeLists.txt` calls, once. So a second include does nothing.
- A system differs in what it passes to a phase, never in the order of the phases. The order of options and compiler
  cache, which is another one on Windows than elsewhere today, becomes one: names of sources, options, cache.
- Phases 1 to 5 stop before anything is compiled.

## Failing: first, loud, seen

A step has three ends, and no fourth:

| End | What happens |
|---|---|
| right | nothing is said |
| wrong | it stops: what, where, found, needed, next step |
| another way, right too | only through `scfa_instead(<what> <why>)`: told once, listed by the report and by `scfa health` |

1. **Cheap before dear:** inputs and versions, borders, short rules, compiling, linking, tests, games.
2. **All faults of a phase are told together;** the next phase does not begin.
3. **A program that fails stops the step.** CMake does it by itself with `CMAKE_EXECUTE_PROCESS_COMMAND_ERROR_IS_FATAL`.
4. **A step looks at what it made.** An end with 0 and no file, or an empty one, is a fault.
5. **A check says how many it looked at.** None is a fault.

## Checks

Three homes, by what a check has to see:

| Home | It sees | It covers | Time |
|---|---|---|---|
| **text** (`tests/launch`) | the project's files | every system and mode at once | under a second |
| **targets** (phase 5) | targets and their sources | this build | 1.2 s for 143 programs |
| **commands** (phase 7) | the finished commands of compiler and linker | this build, as it really is | a step, only when the plan changed |

| Border | Check | Home | Planted faults |
|---|---|---|---|
| all, `base` | a variable that nobody has set | language of CMake | an expansion in a configure, in a script, in a library's own adapter |
| all, `base` | a program whose end nobody takes, or whose end is taken and never read; `ERROR_QUIET` without a reason above it | text | each of the three; a first program of a chain that fails while the last succeeds |
| all, all | an include, a script or a call that goes upwards | text | an include, a `-P`, a path from a variable |
| the folders | a file without an owner; work at file level in a module; a variable at file level that a function reads | text | a loose file, an unknown folder, a file of another kind |
| `settings`, `options` | a row that no build takes; an option without a row; an option that does not reach a command | text, commands | a missing option, one that a later one overrides |
| `engine`, `programs` | an engine source compiled by two targets without a listed reason | targets, commands | by a program, through an interface library, by a second object library |
| `engine`, `tests` | a test that takes the engine's objects by name, or archive and objects together | targets | direct, through another library |
| `engine`, `tests` | types registered in another order than in the game | a program of its own | a dropped initializer, two exchanged |
| `tests`, `launch` | a test that no command builds or starts | CTest's own list | a filtered-out test, a program without a test |
| plan, limits | more programs, compiles, names of files, or programs started by a configure than agreed | targets, commands | one more of each |
| build, next build | a step that runs though nothing changed; a step that does not run though its input changed | `scfa`, workflows | a step always out of date; a missing input |

- **Counts stop, seconds do not:** a time changes with what runs beside it. Times are shown beside those of `master`.
- **A limit is exact** for a system, an architecture and a mode. The check prints the new number to write down.
- **A raise needs a maintainer,** as every [change to a check](../rules/a-change-to-a-check-needs-a-maintainer.md), and is
  judged on the change joined with `master`, so that two changes cannot pass alone and break the limit together.
- **A list of exceptions only gets shorter:** an entry that nothing needs stops the check too.
- CMake before 4.4 cannot look for unset variables, before 4.0 it does not stop at a failed program: there the text
  checks stand alone, and the configure says so.

## Tests and the engine

1. The game, headless and server take the engine's objects one by one, in their order: it is the order of the static
   initializers, and so of the registered types.
2. A test takes them as one archive that is linked whole. There is one archive for each kind of engine: with the client on
   Windows, the simulation alone elsewhere.
3. The archive is made of the objects that are there; nothing is compiled for it. What the engine asks of who links it
   goes through it unchanged.
4. A linker is asked whether it can link an archive whole. One that cannot takes the objects by name, and says so.
5. A test has its own program only when it needs a process for itself; the row says why.

## States

| State | What happens |
|---|---|
| first, repeated | the same phases; a repeated one asks the network nothing |
| ended in the middle | the plan is marked as not judged first and as judged last; a build with an unjudged plan configures again |
| failed | the same; a build never uses the plan before it in silence |
| two at once in one folder | the lock lies in `base` and is taken in phase 1, so also for a plain `cmake` and an editor |
| two at once in two checkouts | each piece of the shared cache has its lock |
| another CMake, compiler or option | the piece that depends on it is made again |
| another generator, a moved checkout | refused, with the command that makes the folder new |
| only a part: Android, a server, `SCFA_SIM_ALONE` | its own limits and its own archive |
| a program that a script starts starts the script | it knows who started it and refuses |

## Adding something

| New | Files, in this order |
|---|---|
| option | a row in `settings/`, a trial text for its effect |
| system | row of the system, toolchain, preset, `launch/systems/`, limits, a workflow, recorded games |
| library | its row with address and digest, `deps/<name>/`, licence |
| program | `programs/<name>`, its part for `scfa`, its packing, limits |
| test | one row in `tests/table/` |
| check | the border, its home, its planted faults, its row above |
| layer | a row in [Layers](#layers) first; nothing else before it |

## Form of a file

| Part | Rule |
|---|---|
| Name | lower case with hyphens, says what it answers for |
| Head | licence, one sentence on its one duty, a link to its section here |
| Kind | a **module** defines only, `include_guard(GLOBAL)`; a **table** has rows only, `include_guard()`; a **script** runs with `-P` and names its inputs in its head |
| Functions | `scfa_` for others, `_scfa_` inside; the variable for the result comes first |
| Constants | given by a function, never by a variable at file level: with `include_guard(GLOBAL)` only the first reader has it |
| Length | 400 lines; the longer ones of today stand in a list with their length |
| Change | one duty, so that a reviewer can read it whole |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| tests link one archive | on Windows CMake writes the plan in 12.7 s instead of 20.3 s, 32,831 names of files instead of 117,399 ([run](https://github.com/SergiusDu/scfa-re/actions/runs/51741411880)) | each object by name |
| CMake's own means first: diagnostics, File API, instrumentation, CTest's list, Ninja's reasons | they are there and kept by others | own readers of the plan |
| delete, cut, move, in this order and apart | what is double is not moved, and a move with an edit cannot be reviewed | all in one change |
| a move repairs the paths that name the file in the same change | each commit builds | old names that lead on |

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| a configure of [#1066](https://github.com/Draiget/scfa-re/issues/1066) took 143.7 s, ours 21 s | a second cause that the limits do not see | the report shows each configure's time |
| `scfa` runs CMake though nothing changed | seconds at each build | [#1095](https://github.com/Draiget/scfa-re/pull/1095) |
| disk and network are not measured | a slow disk looks like a slow step | the report names steps that waited longer than they worked |
| logic of `scfa` in CMake, about 14,000 lines | faults that a compiler would show | the text checks |
