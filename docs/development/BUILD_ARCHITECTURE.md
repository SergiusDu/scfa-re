# Architecture of the build

How the project's CMake is cut into layers, and what checks each border between them. How to build:
[BUILDING.md](BUILDING.md). Which option belongs where:
[every build setting stands in `cmake/settings`](../rules/every-build-setting-stands-in-cmake-settings.md).

## What it is for

One description builds the same simulation on every system, fast, and says at once what is wrong with itself. A build
that grows without anybody's notice is a fault like a wrong result: it stops, with the name of what made it grow.

## How it works

```mermaid
flowchart TD
  launch["launch: the command scfa"] --> tests["tests: table of tests"]
  launch --> report["report: time, load, cause of a failure"]
  tests --> programs["programs: game, headless, server"]
  programs --> engine["engine: what is compiled into the game"]
  engine --> deps["deps: libraries"]
  deps --> options["options: rows become options"]
  options --> cache["cache: what checkouts share"]
  cache --> base["base: files, locks, strictness"]
  base --> settings["settings: rows, no code"]
  checks["checks: borders and limits"] -.reads.-> launch
```

1. A file includes only files of its own layer and of layers below it.
2. `CMakeLists.txt` includes one file for each layer, from the bottom up, and calls the checks last.
3. A check that stands between two layers runs at the end of the configure, before anything is compiled.
4. What only a finished build can show is checked by `scfa` and by the workflows.

## Layers

| Folder of `cmake/` | It alone answers for | It must not |
|---|---|---|
| `settings/` | versions, options, systems, as rows | run a program, branch by system |
| `base/` | paths, locks, deleting, writing, strictness of CMake | know the engine or a library |
| `cache/` | downloads, compiled objects, steps made once for all checkouts | decide an option |
| `options/` | the rows applied, tried with this compiler, and checked; toolchains | name a target of the game |
| `deps/` | the libraries and their state in `dependencies/` | read the engine's sources |
| `engine/` | the engine's objects, their order, `x87/`, `pgo/` | link a program |
| `programs/` | each program that somebody starts, and what is packed with it | compile an engine source again |
| `tests/` | the table of tests: name, source, what it needs | hold a test's logic |
| `checks/` | the borders between layers and the limits of the build | build or change anything |
| `report/` | what took how long and how much, and why a build failed | stop a build |
| `launch/` | the command `scfa` | hold what a plain `cmake --build` needs |

## Form of a file

| Part | Rule |
|---|---|
| Name | lower case with hyphens, says what it answers for; the folder says the layer |
| Head | licence, one sentence on what it alone answers for, a link to its section here |
| Kind | a **module** is included and starts with `include_guard(GLOBAL)`; a **script** runs with `-P` and names each input it takes in its head |
| Functions | `scfa_` for other files, `_scfa_` inside one; the variable for the result comes first |
| State | in properties of targets or the project, never in a variable that another file is expected to set |
| Programs it starts | each `execute_process` takes its result or has `COMMAND_ERROR_IS_FATAL ANY`; where a failure is no fault, the line above says why |
| Length | 400 lines; a longer one of today stands in a list that only gets shorter |

## Checks, each on its border

| Between | Check | Stops with | Planted fault that it has to catch |
|---|---|---|---|
| everything and `base/` | a variable that nobody has set | its name, file and line | a misspelt name in a file of each layer |
| everything and `base/` | a program whose result nobody takes | file and line | a call without its result |
| any two layers | an include or a script that goes upwards | both files | `cache/` includes `launch/` |
| the root of `cmake/` and its folders | a file that lies in no layer, a layer that this page does not name | the file and the table above | a new file in `cmake/` |
| `settings/` and `options/` | an option that no row has, a row that no build takes | the row or the option | an option given to one target by hand |
| `engine/` and `programs/` | a source of the engine compiled a second time | the source and both targets | an engine source added to a program |
| `engine/` and `tests/` | a test that links the engine's objects one by one | the test and the line to write instead | a test linking `scfa_engine` |
| `tests/` and `launch/` | a test that no command starts | the test | a test without its row |
| the plan and its limits | more programs, compiles or names of files than `checks/limits.cmake` allows | what grew, by how much, the target that added most | fifty more names |
| a build and the next one | a step that runs although nothing changed | the step and its reason, as Ninja gives it | a step that is always out of date |

- **Counts stop a build, seconds do not.** A count is the same on every computer; a time changes with what runs beside it.
  Times are shown beside those of `master`.
- A limit is raised in the same change that needs it, with its reason beside the number, so a reviewer sees it.
- A list of exceptions only gets shorter: an entry that is not needed any more stops the check too.

## States

| State | What happens | Shown by |
|---|---|---|
| first configure | all checks at its end | the log of the configure |
| configure again, nothing changed | the same checks; they read targets only, no file of the engine | its time in the report |
| a check fails | every fault of this configure is told, nothing is generated, the last good plan stays | the planted faults |
| configure broken off | the next one starts again; no check keeps a result of its own | the planted end |
| two configures of one folder | the second waits for the lock of `scfa` | tests of the lock |
| CMake at the least version, older than 4.4 | unset variables are not looked for; `scfa` and the workflows have a newer one | the line in the log |
| a system builds only a part (Android, a server) | limits stand for each system by itself | `checks/limits.cmake` |
| a library's own files | not checked: they are not ours to change | `scfa_add_library_folder` |

## Reports

| Where | What |
|---|---|
| a usual build | nothing more than today; a failure begins with the step that failed and its first error |
| `--times` | time, processor and memory of each step, load of the processors, what everything waited for, the slowest files, a timeline |
| a run on GitHub | the same on the run's page, always, also when it failed, beside the last run of `master` |

The numbers are CMake's own (`cmake-instrumentation(7)`); the project only puts them into a table.

## Decisions

| Decision | Why | Refused |
|---|---|---|
| tests take the engine as one archive, linked whole | on Windows CMake writes the plan in 12.7 s instead of 20.3 s, with 32,831 names of files instead of 117,399 ([run](https://github.com/SergiusDu/scfa-re/actions/runs/51741411880)); the tests' own share was 11.5 s | each object by its name |
| the game keeps the engine's objects one by one, in their order | the order of the objects is the order of the static initializers, so of the registered types | one archive for the game too |
| borders are checked at the end of the configure, from the properties of the targets | nothing is compiled before a fault is told | a check after the build |
| the old files move in one change that changes nothing else | a move together with an edit cannot be reviewed | a move in each change that touches a file |

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| a configure of [#1066](https://github.com/Draiget/scfa-re/issues/1066) took 143.7 s on one computer, ours 21 s | a second cause that these limits do not see | the report shows the time of each configure |
| a build with nothing changed still runs CMake through `scfa` | seconds at each build | [#1095](https://github.com/Draiget/scfa-re/pull/1095) |
| the disk and the network are not measured | a slow disk looks like a slow step | the report names steps that waited longer than they worked |

## How to change it

1. A new file: find the one row of [Layers](#layers) that answers for it. No row fits: the row is the first thing to discuss.
2. A new test: one row in the table of tests. Its own program only when it needs a state of the process for itself.
3. A new check: the border it stands on, its planted fault, and its row above, in one change.
