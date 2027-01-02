# Build: marks, faults and record

What each thing of the build says about itself, how it fails, what is recorded of it, and what a cache was worth. The whole: [README.md](README.md).

## Marks

Whatever the build does says what it is, for a person and for a program. A mark is written once, where the thing is
made; terminal, record and GitHub take it from there. `base/marks/` alone defines them, as one form for everything:

> owner · layer · part · purpose · inputs · outputs · cause · next step

Nobody writes what can be derived: the owner and the layer come from the folder, inputs and outputs from the step. Phase
5 hands all marks to CMake's record as one text (`cmake_instrumentation(CUSTOM_CONTENT)`).

Each thing that is declared has a **number that stays**: layer, kind and name, `engine/target/scfa_engine`. What CMake
records is joined with it by the target and output, for a test by its name, for a step of ours by this number in its
command. All eight words are given or derived where the thing is declared, and checked there; the gate compares every
step of the plan with its mark. So a missing or doubtful mark always stops. Only a record that was not collected does not:
it is told as missing. What happens before phase 5 writes its mark before it starts.

| Thing | Marks that it must have | Carried by |
|---|---|---|
| file | duty, section here | its head |
| target | what it is for | properties of `define_property` |
| compile, archive, link | those of its target, its source, its output; whether it was taken from the cache ([below](#caches)) | joined by target and output; nothing to write |
| own step of the build | what it does in words, inputs, outputs, why it cannot be left out | `scfa_step` |
| step tied to a program (after its link) | the same; its input is the program | `scfa_step(AFTER ...)` |
| test | a name that no other has, part, kind, what breaks when it fails; why its own program | `scfa_test`: `LABELS`, properties |
| what a test needs | built before it, there when it runs | `BUILD_DEPENDS` of `add_test`; `REQUIRED_FILES` |
| program started by a configure | what is asked, of whom, by whom | `scfa_ask`, the configure's log |
| file written or deleted by a configure | why, of what, by whom | `scfa_write`, `scfa_delete`, the configure's log |
| message | phase and place | `CMAKE_MESSAGE_CONTEXT`, `CHECK_START` with its end |
| fault | name of the rule, what, where, found, needed, next step, link | `scfa_fault`: the screen and the record |
| other way | what was wanted, what was taken, why it is right too | `scfa_instead` |
| download | address, digest, size, from where it came | its row, the configure's log |
| build, run | number of the attempt, commit, changed or not, preset (`${configurePresetName}`), system, processors, tools | the head of the record |

The functions, and where each mark goes. A word in capitals must be given; what stands in brackets is derived.

| Function | Given | Derived | Kept in |
|---|---|---|---|
| `scfa_target(<name> ...)` | `FOR` purpose | (owner, layer, part from the folder; inputs, outputs from CMake; cause: who links it; next step: the one of its rule) | `SCFA_FOR` of the target, record |
| `scfa_step(<name> ...)` | `DOES`, `BECAUSE`, `IN`, `OUT` or `AFTER` a target | (owner, layer, part) | `DOES` in `COMMENT`, `IN` and `OUT` in `DEPENDS`, `OUTPUT` or `BYPRODUCTS`, all in the record |
| `scfa_copy_step(<name> ...)` | `DOES`, `BECAUSE`, one `IN` file and one `OUT` file | (owner, layer, part) | Same dependency and output marks as a step. Identical bytes retain the output's timestamp. |
| `scfa_step_each_time(<name> ...)` | `DOES`, `BECAUSE`, `EACH_TIME` why no list of files says when it is out of date, the program | (owner, layer, part) | `DOES` in `COMMENT`, the reasons in `SCFA_FOR`. It runs each time that somebody builds the target or one that depends on it, so its program writes only what changed. |
| `scfa_test(<name> ...)` | `SOURCES`, `ENGINE` kind, `BREAKS`; `ALONE` with its reason; `NEEDS`; `BECAUSE` for each system named ([below](#tests)) | (part from the file, what to build first) | `LABELS`, `SCFA_BREAKS`, `SCFA_ALONE`, record |
| `scfa_run(...)`, `scfa_ask(<out> ...)` | `WHY`, the program; `scfa_ask`: `ENDS` that are answers, or `EACH_END_BECAUSE` | (who asks: file and line) | log of the configure, record |
| `scfa_write(<file> ...)`, `scfa_delete(<file> ...)` | `WHY` | (who, digest) | log, record |
| `scfa_instead(...)` | `WANTED`, `TAKEN`, `RIGHT_BECAUSE` | (who) | screen, record |
| `scfa_fault(<rule> ...)` | `FOUND`, `NEEDED`, `NEXT` | (reason and page from the rule's row; file and line) | screen, record |

- **No mark, no step.** A target, step or test without one of its marks stops in phase 5; a file in the gate, phase 7.
- **No empty mark.** "test", "misc" or the name said again is refused. What a step does and what breaks with a test is
  said of that one alone; layer, part and owner are shared.
- **Never in a mark:** a user's name, a path of somebody's computer, a key.
- **`AFTER` is for a step whose only changing input is the program that was linked.** One with an input of its own says `IN`
  and `OUT`, else a changed input is never seen.
- Nothing is made with CMake's bare command where one of these functions stands for it ([check](CHECKS.md#checks)).

## Tests

One row for each test program, in [`cmake/tests/`](../../../cmake/tests), read by every system. A row says once what the
test is; what differs on a system stands in the same row behind `ON`, with its reason. All words:
[`test.cmake`](../../../cmake/base/marks/test.cmake).

```mermaid
flowchart LR
  E["engine: which library is `simulation`, which is `client`"] --> T["cmake/tests/*.cmake"]
  P["CMakeLists.txt: which parts this build has"] --> T
  T --> R["program and test, with their marks"]
  R --> A["scfa_tests, scfa_tests_&lt;part&gt;, existing_tests"]
  R --> Q["label Engine, or scfa_quick_tests"]
```

| Question | Answer |
|---|---|
| Where does a new test go? | One row in the file of its part. No system has a list of its own |
| Which engine does it link? | `ENGINE none`: only its own sources, with the engine's options. `simulation`: the simulation, in each build. `client`: the whole game, where the build has it |
| It cannot run somewhere | `ONLY <system or part>`, and `BECAUSE` for a system: whoever adds a system sees whether the reason holds there too |
| It differs somewhere | `ON <system or part>` adds sources, libraries or another engine to the row |
| One program, several tests | `scfa_test_again` with the words for that run; a run that chooses no case fails |
| Some cases need a process or a rule of their own | the row `LEAVES` them, and `scfa_test_cases` takes them; one that nobody takes stops the configure |
| It needs a path of this computer | `scfa_test_path` writes it down, and `scfa::tests::PathFromBuild` reads it while the test runs. A path of the checkout, of the build folder or of a product in `DEFINES` stops the configure: the compiler cache would serve no other checkout |
| It lasts long | `FIRST "<what it waits for>"` starts it before the others, else all wait for it at the end |
| Which job runs it? | It follows from what its program links or waits for, at any distance. With the engine it gets the label `Engine`. An `add_test` beside the rows says its program with `scfa_test_starts` |

**Fails loudly:** a row without what breaks, a system without a reason, a word or part that nobody knows, an engine that the
build has not ([`BuildRules`](../../../tests/launch/BuildRules.cpp), `ATestIsWrittenOnceForAllSystems`); a build in which no
library is known as the engine's (`ATestGetsItsJobByWhatItsProgramTakes`).

**Short tests first:** most tests need no engine, and GitHub shows a red job only when the whole job has ended. So they have
a job of their own, `rules` in [`check-files.yml`](../../../.github/workflows/check-files.yml), which ends while the engine
still compiles. The Linux client runs the others. A test has the label or has it not, so a new one is in one of the two jobs
without a list; one that wrongly has no label fails in `rules`, where its program is not built.

## Only what changed

`scfa test <mode>` leaves out each test that passed and of which nothing has changed since. So a run that follows another one
asks only what is new, and says how many it left out. `-R .`, or any other choice of tests, runs what is chosen.

| A test runs again when this is another one | How it is known |
|---|---|
| its program, and each file behind `NEEDS`, `BESIDE` or `BUILD_DEPENDS` | the content of the built file |
| a file of the checkout that it opens: what stands behind `READS`, and a path in its `ARGUMENTS` or `ENVIRONMENT` | git's name of the content, so another branch and back changes nothing. A folder is all that lies in it, ignored files too |
| a path that the build hands to its tests ([`test-folders.cmake`](../../../cmake/base/marks/test-folders.cmake)) | the text of the files in `paths-for-tests/` of the build folder |
| its command and properties; ctest, the presets, the system | their text |
| a variable that a test may read | only the ones named in [`variables-of-tests.cmake`](../../../cmake/launch/variables-of-tests.cmake) reach a test at all |
| nothing, but it failed, skipped a case, or the run was broken off | it has no line in the record `tests-passed.txt` of the build folder |
| something that no file shows: a driver, a font, the network, another program | its row: `EACH_RUN "<what>"`. A test whose inputs cannot all be named runs every time |

[`passed-tests.cmake`](../../../cmake/launch/passed-tests.cmake) takes the lines of all tests that start out of the record, runs them, and reads
the result that ctest wrote for this one run. A test gets its line back when it passed whole, and what it reads is still the same.

- **A test that says too little is a fault** (`test-inputs`): one without files, one that starts a program this build does not make and
  names nothing that it reads, and a path that is not there. A test program that asks for a driver, a system font or another program has to
  say `EACH_RUN` ([`PartRules`](../../../tests/launch/PartRules.cpp), `ATestThatAsksTheComputerRunsEachTime`).
- **A run of chosen cases proves nothing about the rest,** so it gives a line back only to a test that had one.
- **A test asks [`Checkout.h`](../../../tests/checkout/Checkout.h) for each path of the checkout,** and its row names that path, or a folder
  above it, behind `READS` (`ATestNamesWhatItReadsOfTheCheckout` in the same file). Not seen by any check is a path that a test gets in
  another way; all tests were looked at once with `strace` ([measurement](../../measurements/BUILD_OPTIONS.md#tests-that-passed)).
- **Refused:** `ctest --out-of-date`, whose stamps say when a test ran and not that it passed; the times of files, as git gives a
  file a new time with each change of the branch, and a copy can have an old one; a list of files beside the rows, as the next test would
  not be in it.

**What the compiler read** is held against what the build makes, by the test `made_files` and in Android's jobs
([`check-made-files.cmake`](../../../cmake/engine/gates/check-made-files.cmake)): a made file that its reader does not name is compiled
against an old one. Ninja looks at the targets that it is told, so the tests have to be named, and at files that are compiled.

Guard: the test `passed_tests` ([`passed-tests.cmake`](../../../tests/launch/passed-tests.cmake)), with the real ctest and git.

## Failing: first, loud, seen

A step ends right, and says nothing; or wrong, and stops with a fault; or right by another way, and says which. No fourth.

1. **Cheap before dear:** version, inputs, borders, short rules, compiling, linking, tests, games.
2. **All faults that can be found without changing anything are told together,** then the phase ends.
3. **A program is started by `scfa_run`**, where any end but 0 of any program of a chain is a fault
   (`program-end`, with its `WHY`), **or by `scfa_ask`**, which names each end that is an answer; every other one, and a
   program that cannot start, is a fault (`RESULTS_VARIABLE`). Where no end is a fault, `EACH_END_BECAUSE` says why, and
   what looks at the answer instead. A call of `execute_process` that is not theirs yet takes the end itself and looks at
   it, or stops by `COMMAND_ERROR_IS_FATAL` (`program-unjudged`).
4. **A step proves its output:** it is there, made by this step, and of these inputs. An old file is no result.
5. **A check says how many it looked at.** None, or fewer than the inventory holds, is a fault.
6. **The name of a fault is its cause,** never the place that noticed it. Its first line is enough alone: name, value found,
   value needed; then the one thing to do. All that a failed program said goes unchanged into a file that the fault links.
   One cause is told once, without the faults that only follow from it.

## Record

Recording is always on: 0.4 s for 300 files on a Mac, nothing when nothing is to do. Showing is asked for. It is
CMake's own instrumentation joined with the marks, so a failed build is explained without a second one.

| One can ask | It is answered from | Shown |
|---|---|---|
| what failed first, and what did it say? | end and output of the step that ended first with a fault; for a configure, what the entry kept of it | always |
| broken off or failed? | `interruptSignal`; for a configure its end, for Ninja alone "not known" | always |
| which other way was taken? | `scfa_instead` | always |
| who held the lock, how long? | the note beside the lock | always, when it waited |
| what took long: work or something else? | length beside processor time | `--times`, GitHub |
| were the processors busy, what did the rest hang on? | begin and end of the steps, order of the plan | `--times`, GitHub, timeline |
| was memory short? | the highest use and the pressure of the host over the whole build; beside it the most that each step took; never added up | `--times`, GitHub |
| what came from a cache, what not and why, was it worth it? | [Caches](#caches) | one line always; the rest `--times`, GitHub |
| why did this step run, which input changed? | Ninja's reason: `scfa` starts it with `-d explain` and keeps what it says; for Ninja alone "not known" | `--times` |
| who asked for the configure and why, what did it start? | written by phase 1 when it opens; `scfa_ask` | `--times`; the first line always, when it failed |
| what grew since `master`? | CMake's list of targets, both; the same system and preset | GitHub |
| what did the compiler do inside? | `compileTrace` | only when asked for before the build |
| is the record whole? | steps that this build had to do beside steps recorded | always, when not |

- **What is not known is called so.** Disk, network and waiting for them are not measured: the record says "not work of
  the processor" and no more.
- The last ten builds are kept. A fault of the record never fails a build; it says that the record is missing.
- **Each measurement goes to the run it belongs to.** CMake hands all that lies in a build folder to whoever ends first,
  also to a `ctest -N`, and then deletes it. So `times.cmake` puts back what is not its own: the finished tests for the
  ctest that still runs. Which tests are of the run that is over, ctest's log of it says, also when two run at once. What
  another run had only half written or took is lost, and the page says how much. Tests of another run or of one that was
  broken off are not counted. Guard: the test `record` (`tests/launch/record.cmake`).
- On GitHub the page of a run has it always, also after a failure. CMake's own file of its faults [names one line for all of
  ours](../../measurements/BUILD_OPTIONS.md#a-file-of-faults-for-github), so it is not written.

## Receipt of each build

Decided, to be built under https://github.com/Draiget/scfa-re/issues/1076. Each build leaves one receipt: what it was asked
for, what it read, what it ran and what it made. "It worked yesterday" and "it works on the other machine" are answered by
two receipts laid side by side, without building again.

```mermaid
flowchart LR
  C["configure"] --> K["collector"]
  N["compiles, links, programs"] --> K
  K --> R[("receipt")]
  R --> B["scfa benchmark"]
  R --> D["looking for a fault"]
  R --> W["artifact of a workflow"]
```

| Part of a receipt | Holds |
|---|---|
| asked | commit, changed files by digest, system, processor, form |
| read | files of the configure, sources and headers, members that the linker took, variables of the environment by name and digest |
| ran | programs with their digests, steps with their length, what came from a cache, the first fault and how the build ended |
| made | programs and libraries with their digests |

1. **A module of its own.** One collector serves everybody. The benchmark, a workflow and a person only read. What the
   benchmark collects by itself moves here; nothing collects a second time.
2. **On for every build,** also one that fails or is broken off. A build that has nothing to do writes nothing, and one
   changed file adds its own part only.
3. **Kept without piling up.** A build folder keeps three receipts: the last one, the last that ended well and the last that
   failed. A new one takes the place of the old one of its kind. They go with the folder.
4. **In a workflow** the receipt is an artifact, also when the build has failed, with its row in the list of what is stored.
5. **Nothing private.** Paths begin at the checkout or a named folder, never at a home folder. Of a variable only its name
   and digest are written.
6. **A record, never text:** what people read is made from it, and no program reads that back.

## Caches

Each thing that a cache can give says what became of it. The cache of compiled code writes it for each file itself
(`stats_log`); the others say it by `scfa_step`.

| Mark | Meaning | It also says |
|---|---|---|
| taken | from the cache | from which: this computer, GitHub; its size; how long the taking took |
| made | was not there | what is another than when this file was built last: its text with all headers, options, compiler; or "first time", or "not known" |
| renewed | was there, and made again because somebody asked | who asked |
| not for a cache | this kind is never kept | the reason, by its name |
| thrown out | was there once, and went for want of room | when it was used last |

| Cache | One can ask |
|---|---|
| compiled code, linked code | share taken of those that could be; time saved; which files miss again and again |
| steps made once, downloads, trials, verdicts | the same; how often each entry was used |
| GitHub's stores | the same for each workflow; how long the store itself took to come and to go; its room |

**Does it work today?** Each build that compiled something ends with one line, `Cache: 2496 of 2497 files reused, 1 compiled`.
Its numbers are of this build alone, from the log that ccache writes for each file, never from ccache's sums over all
builds. What went past the cache is named with its most frequent reason, and a folder without ccache says so. `cmake --build`,
`scfa build` and each job of GitHub show the line. Ninja started by itself runs the record in the background, where
nothing reaches the terminal. Few files reused in a new folder, with the same compiler and options as before: look at
`scfa build --times`, then with `CCACHE_DEBUG=1` at what differs between two compiles of one file.

**Is it worth it?** Time saved is the time that this very file took when it was made last, less the time of taking it; from
all of them goes what the cache itself costs: asking, keeping, fetching a store. A cache that costs more than it gives is
named in the report.

**Is it used, by each source?** In a job of GitHub with the cache of compiled code each object is taken from it or kept in
it. ccache has a counter for every reason to let a compile go past it, and each build folder keeps which source it was
(`record/refused.txt`). One that has no row in [`uncached.cmake`](../../../cmake/settings/uncached.cmake) stops the job
with its name, and so does a call that ccache counted and no build folder knows. A compile that never came to ccache has no
counter there: CMake measures each compile, by its role and source, and each has to stand among ccache's calls too
([`judge-use.cmake`](../../../cmake/cache/judge-use.cmake)). A path that ccache could not start once made each compiler go
past it, and every job stayed green.

Windows resource compilation stays in the build record and outside ccache accounting. The
[cache record reader](../../../cmake/base/record/caches.cmake) uses CMake's `RC` language field for that decision.
The `record_resource_compile` test also submits a C++ and a missing-language record with the same file name.

**May it be of two texts?** A source can be saved between the reading of ccache and that of the compiler. At the end of a
build the record compares the times of the checkout's files with the first compile. Is one newer, the cache forgets what it
got since then ([`objects-made-while-a-source-was-saved.cmake`](../../../cmake/base/record/objects-made-while-a-source-was-saved.cmake)),
and [the page of the cache](../../reference/SWITCHES.md#a-file-that-is-saved-during-a-compile) says what that does not see.

**Is it of use to the next one?** The entry of master says what it was made with: all of `cmake/`, the compiler and what the
computer has installed. A job with the same, which finds not one object in it, stops: at least the libraries have not changed.
With another compiler, rows or computer nothing has to fit, and the job only says its share.

**How sure is a number?** Each one says it: *measured* in this build, *from an earlier build* with its number and
computer, or *not known*. Sums say how much of them is of each kind. An unknown is never counted as saved.

**Is it right?** A cache that gives another object than the compiler is worse than none. Each night some of what was
taken is made again and compared byte for byte; one difference empties that cache and is a fault.
