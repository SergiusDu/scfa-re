# Architecture of the build

How the project's CMake is cut into layers, what runs when, what marks each step carries, and what checks all of it. How
to build: [BUILDING.md](BUILDING.md).

## What it is for

One description builds the same simulation on every system. It is fast, says at once what is wrong with itself, and can
explain each step afterwards. It never goes on after a fault in silence and never does a piece of work twice.

| Question | Section |
|---|---|
| Where does a fact stand? | [One source](#one-source) |
| Where does it run? | [One way, everywhere](#one-way-everywhere) |
| Who may use whom? | [Layers](#layers) |
| What runs when? | [Phases](#phases) |
| What does each thing say about itself? | [Marks](#marks) |
| What is recorded, and what can one ask? | [Record](#record) |
| What proves it? | [Checks](#checks) |

**Only the newest CMake:** the least version is the released one of [`tools.cmake`](../../cmake/settings/tools.cmake), and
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
| limits and exceptions | `limits.cmake` | checks |
| rules: name, border, home, reason | `rules.cmake` | checks, faults, this page |
| who answers for what | `owners.cmake` | issues for new versions, `CODEOWNERS` |

- **What can be made from a row is made from it, never kept by hand:** presets, lists of jobs, `CODEOWNERS`, tables of the
  documents. A made file says of which row it is, and a check makes it anew and compares.
- **A fact said a second time is refused:** a version, digest, address or option outside `settings/`, in any file that git
  knows, a workflow, script, container or document too.
- **A row says all of itself:** value, reason, source, for which systems, since when. A row that nobody reads is refused.
- A person changes a fact for one build only by the command, and the record says so.

Exceptions are rows too, the only place where a rule may be broken:

```cmake
scfa_exception(layer-upwards FILE cmake/ScfaTests.cmake USES cmake/launch/parts.cmake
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
| `ScfaPosix.cmake`, `ScfaPosixClient.cmake` | `options`, `deps`, `engine`, `assets`, `programs`, `tests` |
| `ScfaCompilerCache.cmake` | `options/names`, `options/start` |
| `ScfaStartOrder.cmake` | reading a program: `base/tools`; its use: `engine/order` |
| `launch/parts.cmake` | reading the rows: `base/rows`; choosing by words: `launch` |
| `ScfaTools.cmake`, `ScfaToolUpdates.cmake` | judging a tool: `base/tools`; looking for a newer one: `launch` |
| `ScfaCheckPresets.cmake` | `launch/checks` |

- **The path of a use is written out:** folder of the layer and name of the file. A path that a variable makes is refused, so
  the text shows every use.
- **Every file has one owner:** each file that git knows under `cmake/`, of any kind, and each build file outside it.
- **A check lies in the layer that it guards;** one between two layers lies in the upper one.

## Phases

| Phase | What happens | May start programs | May write |
|---|---|---|---|
| 1. open | version and generator; the lock of the folder; a new number in `plan-wanted` | no | lock, `plan-wanted` |
| 2. compiler | CMake reads the toolchain and tries the compiler; then system, processor and compiler are facts | the compiler | its own files |
| 3. libraries | each library is fetched beside its place, checked, and put there whole | git, downloads | `dependencies/`, one library at a time |
| 4. describe | names of sources, then options and profile, then how a compile starts; then a call for each layer | trials | the cache of trials |
| 5. judge | marks, borders and limits of all targets | no | nothing |
| 6. write | CMake writes the plan | no | the plan |
| 7. gate | plan and commands are judged, as a step of the build | the gate's script | its verdict |
| 8. work | compiling, linking, tests | all | objects, results, record |

- **An include defines, a call works.** `CMakeLists.txt` calls one function for each step, on every system in this order;
  systems differ in rows, never in order. A step that finds the one before it not done stops.
- **What costs is asked last and once.** Everything that can be refused without a program or the network is refused in
  phase 1. A trial, a library and a verdict are kept by the digest of what they hang on.
- **A failed configure leaves no plan that looks good:**
  1. The number of `plan-wanted` also stands in the gate's own command, inside the plan. A configure or generate that
     fails leaves the old plan with the old number.
  2. The gate depends on `plan-wanted`, compares the two and refuses.
  3. Everything that compiles, archives or links the engine waits for the gate by order only. So an object asked of Ninja
     by its name waits too, and a new configure compiles nothing again.
  4. The gate then judges the finished commands, launchers and lists of files, as CMake's File API and Ninja's own tools
     give them; their digest keeps the verdict.
  5. `scfa` answers a refused plan by a new configure. Ninja by itself stops, with the command to type.
- **Two locks, always in this order:** `scfa.lock`, which `scfa` holds from the configure to the last step of the build,
  then `cmake.lock`, which each configure takes before `project()` and holds until it ends (`file(LOCK)`). Who holds one
  writes so beside it. A program that a configure starts is told so and does not wait for its parent.
- **A fault of the language ends the configure at once** (`FATAL_ERROR`), before anything is fetched or written. The checks
  of phases 1 and 5 change nothing and tell all that they found.

## Marks

Whatever the build does says what it is, for a person and for a program. A mark is written once, where the thing is
made; terminal, record and GitHub take it from there. `base/marks/` alone defines them, as one form for everything:

> owner · layer · part · purpose · inputs · outputs · cause · next step

Nobody writes what can be derived: the owner and the layer come from the folder, inputs and outputs from the step. Phase
5 hands all marks to CMake's record as one text (`cmake_instrumentation(CUSTOM_CONTENT)`), joined by target and output.

| Thing | Marks that it must have | Carried by |
|---|---|---|
| file | duty, section here | its head |
| target | what it is for | properties of `define_property` |
| compile, archive, link | those of its target, its source, its output; whether it was taken from the cache ([below](#caches)) | joined by target and output; nothing to write |
| own step of the build | what it does in words, inputs, outputs, why it cannot be left out | `scfa_step`: `COMMENT`, `DEPENDS`, `OUTPUT` |
| step tied to a program (after its link) | the same; its input is the program | `scfa_step(AFTER ...)`: `BYPRODUCTS` |
| test | a name that no other has, part, kind, what breaks when it fails; why its own program | `scfa_test`: `LABELS`, properties |
| what a test needs | built before it, there when it runs | `BUILD_DEPENDS` of `add_test`; `REQUIRED_FILES` |
| program started by a configure | what is asked, of whom, by whom | `scfa_ask`, the configure's log |
| file written or deleted by a configure | why, of what, by whom | `scfa_write`, `scfa_delete`, the configure's log |
| message | phase and place | `CMAKE_MESSAGE_CONTEXT`, `CHECK_START` with its end |
| fault | name of the rule, what, where, found, needed, next step, link | `scfa_fault`: the record; its line also in SARIF |
| other way | what was wanted, what was taken, why it is right too | `scfa_instead` |
| download | address, digest, size, from where it came | its row, the configure's log |
| build, run | number, commit, changed or not, preset (each preset says its name), system, processors, tools | the head of the record |

The functions, and where each mark goes. A word in capitals must be given; what stands in brackets is derived.

| Function | Given | Derived | Kept in |
|---|---|---|---|
| `scfa_target(<name> ...)` | `FOR` purpose | (owner, layer, part from the folder; inputs, outputs from CMake) | `SCFA_FOR` of the target, record |
| `scfa_step(<name> ...)` | `DOES`, `BECAUSE`, `IN`, `OUT` or `AFTER` a target | (owner, layer, part) | `COMMENT`, record |
| `scfa_test(<name> ...)` | `SOURCES`, `ENGINE` kind, `BREAKS`; `ALONE` with its reason; `NEEDS` | (part from the file, labels, what to build first) | `LABELS`, `SCFA_BREAKS`, record |
| `scfa_run(...)`, `scfa_ask(<out> ...)` | `WHY`, the program; `scfa_ask`: `ENDS` that are answers | (who asks: file and line) | log of the configure, record |
| `scfa_write(<file> ...)`, `scfa_delete(<file> ...)` | `WHY` | (who, digest) | log, record |
| `scfa_instead(...)` | `WANTED`, `TAKEN`, `RIGHT_BECAUSE` | (who) | screen, record |
| `scfa_fault(<rule> ...)` | `FOUND`, `NEEDED`, `NEXT` | (reason and page from the rule's row; file and line) | screen, record, SARIF |

- **No mark, no step.** A target, step or test without one of its marks stops in phase 5; a file in the gate, phase 7.
- **No empty mark.** "test", "misc" or the name said again is refused. What a step does and what breaks with a test is
  said of that one alone; layer, part and owner are shared.
- **Never in a mark:** a user's name, a path of somebody's computer, a key.
- Nothing is made with CMake's bare command where one of these functions stands for it.

## Record

Recording is always on: 0.4 s for 300 files on a Mac, nothing when nothing is to do. Showing is asked for. It is
CMake's own instrumentation joined with the marks, so a failed build is explained without a second one.

| One can ask | It is answered from | Shown |
|---|---|---|
| what failed first, and what did it say? | end and output of the step; for a configure, what `scfa` kept of it | always |
| broken off or failed? | `interruptSignal`; for a configure its end, for Ninja alone "not known" | always |
| which other way was taken? | `scfa_instead` | always |
| who held the lock, how long? | the note beside the lock | always, when it waited |
| what took long: work or something else? | length beside processor time | `--times`, GitHub |
| were the processors busy, what did the rest hang on? | begin and end of the steps, order of the plan | `--times`, GitHub, timeline |
| was memory short? | memory of the step and of the host | `--times`, GitHub |
| what came from a cache, what not and why, was it worth it? | [Caches](#caches) | one line always; the rest `--times`, GitHub |
| why did this step run, which input changed? | Ninja's reason, kept in this build | `--times` |
| why did the configure run, what did it start? | its log, `scfa_ask` | `--times` |
| what grew since `master`? | CMake's list of targets, both; the same system and preset | GitHub |
| what did the compiler do inside? | `compileTrace` | only when asked for before the build |
| is the record whole? | steps that this build had to do beside steps recorded | always, when not |

- **What is not known is called so.** Disk, network and waiting for them are not measured: the record says "not work of
  the processor" and no more.
- The last ten builds are kept. A fault of the record never fails a build; it says that the record is missing.
- On GitHub the page of a run has it always, also after a failure, and faults of a configure stand at their line.

## Caches

Each thing that a cache can give says what became of it. The cache of compiled code writes it for each file itself
(`stats_log`); the others say it by `scfa_step`.

| Mark | Meaning | It also says |
|---|---|---|
| taken | from the cache | from which: this computer, GitHub; its size; how long the taking took |
| made | was not there | what differs from the entry that comes nearest: text, option, compiler, header; or that there was none |
| renewed | was there, and made again because somebody asked | who asked |
| not for a cache | this kind is never kept | the reason, by its name |
| thrown out | was there once, and went for want of room | when it was used last |

| Cache | One can ask |
|---|---|
| compiled code, linked code | share taken of those that could be; time saved; which files miss again and again |
| steps made once, downloads, trials, verdicts | the same; how often each entry was used |
| GitHub's stores | the same for each workflow; how long the store itself took to come and to go; its room |

**Is it worth it?** Time saved is the time that this very file took when it was made last, less the time of taking it; from
all of them goes what the cache itself costs: asking, keeping, fetching a store. A cache that costs more than it gives is
named in the report.

**How sure is a number?** Each one says it: *measured* in this build, *from an earlier build* with its number and
computer, or *not known*. Sums say how much of them is of each kind. An unknown is never counted as saved.

**Is it right?** A cache that gives another object than the compiler is worse than none. Each night some of what was
taken is made again and compared byte for byte; one difference empties that cache and is a fault.

## Failing: first, loud, seen

A step ends right, and says nothing; or wrong, and stops with a fault; or right by another way, and says which. No fourth.

1. **Cheap before dear:** version, inputs, borders, short rules, compiling, linking, tests, games.
2. **All faults that can be found without changing anything are told together,** then the phase ends.
3. **A program is started by `scfa_run`**, where any end but 0 of any program of a chain is a fault
   (`COMMAND_ERROR_IS_FATAL ANY`), **or by `scfa_ask`**, which names each end that is an answer; every other one, and a
   program that cannot start, is a fault (`RESULTS_VARIABLE`). Nobody else calls `execute_process`.
4. **A step proves its output:** it is there, made by this step, and of these inputs. An old file is no result.
5. **A check says how many it looked at.** None, or fewer than the inventory holds, is a fault.

## Checks

| Home | It sees | Cannot see | When |
|---|---|---|---|
| **CMake** | unset variables, old commands, options of a whole folder; unused arguments, by the presets; all of them errors | what is never run | each configure |
| **targets** (phase 5) | targets, their marks and links | finished commands | each configure |
| **gate** (phase 7) | finished commands of compiler, archiver, linker | what tests do | a plan that changed |
| **text** | every file, for all systems at once | what a variable holds | in the gate, when a file of the build changed; the first job of a pull request |
| **run** | what really ran | what nobody started | workflows |

| Between | Check | Home | Planted faults |
|---|---|---|---|
| all | a file without owner; an unknown folder | text | a loose file, one of another kind, a link |
| all | a use that goes upwards; a path that is not written out | text | an include, a script, a computed path |
| all | a target or a made file that takes one of a layer above | targets | each |
| all | work, or a variable that others read, at file level | text | each |
| all | a missing or empty mark | text, targets | each mark of each thing, taken away |
| all | a bare command where a function of `base/` stands for it | text | each |
| `settings` | a fact said a second time; a row that nobody reads; a made file that is not as its row | text | each kind of fact, in a workflow, a script, a container, a document |
| `launch` | a workflow that builds or tests by another command than `scfa`; a step without the command that repeats it | text | `cmake`, `ctest`, `ninja`, an option, a version |
| `engine` | other commands for the simulation than `master` has, without a row | run | one option of one source |
| `deps`, `cache` | something fetched without a digest, or after phase 3; a store of `master` written by a pull request | text, run | each |
| all | a computer and a workflow that make other commands of one commit | run | one option added on one side |
| all | a file that breaks its [form](#form-of-a-file): name, head, kind, constants, length | text | each |
| all | an unset variable; an old way ([below](#old-ways)); a diagnostic made weaker outside `deps/` | CMake, text | each row |
| all | an answer of a program that is taken and not judged | text | none read, one branch only, first of a chain fails |
| `settings`, `options` | a row without effect, an option without row, one overridden later | effect trials, gate | each |
| `options` | names, options and start in another order | targets | two exchanged |
| `engine`, `programs` | an engine source compiled twice without a named reason | targets, gate | by a program, by an interface, by a second library |
| `engine`, `tests` | the engine's objects taken by name without a row that allows it, or twice | targets, gate | direct, through a library, archive and object |
| `engine`, `tests` | initializers in another order than in the program that is shipped: `headless` for the simulation, the game for the client; read unsorted, with whole names | run | one dropped, two exchanged, two files of one name |
| `tests`, `launch` | a test that is not built, not chosen or runs no case | run | each |
| phases | a plan after a failed or broken off configure; two configures at once; a compile that does not wait for the gate | run, gate | each, and an object asked of Ninja by name |
| build, next build | a step that runs though nothing changed; one that does not though its input did | run | each |
| `settings/limits` | more of what is guarded: programs that a configure starts, exceptions, sources compiled twice | targets, run | one more |
| record | a question that has no answer | run | a planted build for each question |
| caches | an object without its mark; a sum that counts what is not known | run | a build that is cold, one that is warm, one with a changed option, one with a full cache |
| caches | an object that differs from a new one | run | one byte changed in an entry |

- **What is guarded has a limit, what is ordinary has none:** a new source or test changes no limit. All counts are shown
  beside those of `master`.
- **A raise needs a maintainer,** as each [change to a check](../rules/a-change-to-a-check-needs-a-maintainer.md), judged
  on the change joined with `master`. A list of exceptions only gets shorter.
- Seconds are shown and never stop a build: they change with what runs beside it.
- **The checks check themselves:** each rule of this page has a name, by which its faults, its test and its row are found.
  Its test shows a clean case that passes and each planted fault refused by this very name at the right place. A rule
  without a test, a test without a planted fault, and a fault refused by another rule stop.
- **One reading of a rule, two callers:** the rules of the text are plain C++ without a test library. A small program calls
  them in the gate; the tests with planted faults call the same.

## Old ways

| Old | New | Held by |
|---|---|---|
| option, or `CMAKE_<LANG>_FLAGS`, for a whole folder | on a target, from a row | CMake (`CMD_NON_TARGET_DIRECTIVE`), text |
| deprecated command, old policy | what the message says | CMake (`CMD_DEPRECATED`, `CMD_POLICY`) |
| a variable read before it is set | set, or asked with `DEFINED` in an `if` of its own | CMake (`CMD_UNINITIALIZED`) |
| a question which CMake runs, `cmake_policy` | the least version | text |
| `execute_process` outside `base/run/` | `scfa_run`, `scfa_ask` | text |
| `get_filename_component`, paths put together as text | `cmake_path`; `file(REAL_PATH)` for links, `separate_arguments(PROGRAM)` for a command | text |
| `CMAKE_SOURCE_DIR`, `CMAKE_BINARY_DIR` | `PROJECT_*_DIR`, the file's own folder | text |
| `macro` | `function`; a macro only where it has to act for its caller, with the reason | text |
| `find_*` without its end | `REQUIRED`, or `OPTIONAL` with `scfa_instead` | text |
| list of files by pattern | rows; a pattern only for data, with `CONFIGURE_DEPENDS` | text |
| links without `PRIVATE`, `PUBLIC` or `INTERFACE` | with it | text |
| building all tests for one | `test_prep/<test>` | text |

The files of a library are not ours: `deps/` alone relaxes the diagnostics around them (`cmake_diagnostic(PUSH)`, `POP`).
The same line in a file of ours still stops, which a planted fault shows.

## Newer versions

A newer release of a tool or library stops nothing. It becomes work that somebody owns:

1. The nightly look at versions finds it and makes one issue for that release: what is new, from the makers' own notes,
   as a list to go through, and the vulnerabilities that it closes.
2. The issue is assigned to the two who answer for the build, a row in `settings/`. Its text names nobody else.
3. The pull request that raises the version goes through the list: taken and where, or not taken and why.
4. The issue closes when each line has its answer. What was taken gets its row in [Old ways](#old-ways): what it replaces
   is refused from then on.

## What changed for the simulation

A changed option looks harmless in a row and can change the game. So each pull request shows what it does to the commands:

1. The commands of `master` and of the change are compared for each system, by target: compiler, options, order of objects.
2. For the simulation every difference is named with the row that made it. One without a row stops.
3. A difference that can change results asks for recorded games, by the same rule as a change of its code.
4. No difference is said too: "the simulation is built by the same commands on seven systems".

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

## Small, slow or alone

| Situation | What happens |
|---|---|
| nothing installed | `scfa` fetches CMake and Ninja itself, by the digests of the rows, for every system; then the phases begin |
| no network | everything that was fetched once is enough; what is missing is named in phase 3, all at once |
| little memory | jobs follow memory: a row says what a compile and a link of each kind need; the record shows what they took |
| little room on the disk | asked before phase 3 and before the first compile; the fault names what can go and the command |
| what a build leaves | folders have a mark with their owner; records and caches have a limit in bytes |

## Tests and the engine

1. The game, headless and server link the engine's objects one by one, in their order. Their commands and objects stay
   the same bytes: so the simulation is not touched.
2. A test links an archive, whole. There is one for each kind of engine: simulation, and simulation with client. Its
   members, their order and what it asks of its users are compared with the objects, and the order in which the test
   starts them with the program that is shipped.
3. The archive holds objects that are there. Options of the final program (sanitizers, delayed loading, link-time
   optimization) stay on the program.
4. CMake is asked whether the linker can do it (`CMAKE_<LANG>_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED`, then the same
   without a language). Only one that cannot takes the objects by name: a row in `settings/`, told by `scfa_instead`, with the same proofs.
5. A test has its own program only when it needs a process for itself; its mark says why.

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

## Order of building it

Each step is a pull request of its own, leaves everything working, and is of use without the next.

1. The rows of rules, owners and exceptions; the least CMake is the released one; the functions of the marks; the rules of
   layers, form and marks, with today's exceptions as rows.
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
2. `scfa test dev path_finder` builds what this test needs, and nothing else, and runs it.
3. Without `BREAKS` it stops with `mark-missing: path_finder says not what breaks when it fails`, the line, and this page.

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
| exceptions of today stand in lists from the first day | so each rule holds at once for all that is new | rules that begin after the move |
| tests link an archive | on Windows CMake writes the plan in 12.7 s instead of 20.3 s, with 32,831 names of files instead of 117,399 ([run](https://github.com/SergiusDu/scfa-re/actions/runs/51741411880)) | objects by name where the linker can do better |
| recording is always on | it costs about 1.3 ms for each file on ten processors | only when asked: the failure has gone by then |
| CMake's own means first | others keep them | own readers of the plan |
| delete, cut, move: apart, in this order | nobody can review a move with an edit | all in one change |
| a move repairs all paths to the file | each commit builds | old names that lead on |

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| Ninja, started by hand, takes no lock: one that has passed the gate goes on while a configure begins | objects by the commands of the plan before | Ninja keeps each command with its object, so the next build makes them again |
| a plain `cmake` that fails keeps nothing for the record | its cause is only on the screen | `scfa` keeps it |
| the 143.7 s of [#1066](https://github.com/Draiget/scfa-re/issues/1066) are explained in part | a second cause | the record of that computer |
| `scfa` runs CMake though nothing changed | seconds at each build | [#1095](https://github.com/Draiget/scfa-re/pull/1095) |
| disk and network are not measured | a slow disk looks like a slow step | length beside processor time |
| 14,000 lines of `scfa` are CMake | faults that a compiler would show | the text checks |
