# Benchmarking two builds

## What it is for

Whoever wants to know whether code, an option or a compiler makes the game faster gets the answer by one command. It shows
every difference of the two sides before it times them, and starts nothing when one of them was not asked about.

```
scfa benchmark master                        this checkout as it is, against the project's newest master
scfa benchmark master #947                   a pull request, against master
scfa benchmark master alice:water            a branch of a fork, against master
scfa benchmark here --option <row>[=<words>] one row of cmake/settings changed; a row that is forbidden stops
```

A state is any pointer that [`with` and `--at`](../../COMMANDS.md) take, or `here`: this checkout with its changes. `with` itself
is refused: a set of pull requests is a branch first. The first line of the answer says which question it is.

## How it works

```mermaid
flowchart LR
  Q["question"] --> S["two states, frozen as git trees"]
  S --> P["both configured"]
  P --> T1{"sheet of the plans"}
  T1 -->|"a difference not asked for"| X["stops, names each"]
  T1 --> B["both built"]
  B --> T2{"sheet of the programs"}
  T2 -->|"a difference not asked for"| X
  T2 --> K["package: programs, sheet, work"]
  K --> M["benchmark_program measure, on each machine"]
  M --> R["receipts"]
  R --> A["answer, with the sheet of what ran"]
```

1. **Code** is compared by one build: the build of this checkout makes both sides from the `src` of each state, so compiler,
   options and libraries are the same by construction. That is shown by the sheet, not assumed.
2. The **sheet of the plans** is made before anything is compiled: for each object its source and what the compiler gets, in
   its order, asked by `-###`; assembler, resources and the link likewise. A wrong question ends here. Both forms are kept:
   the words that the build asks for, and what the compiler makes of them.
3. The **sheet of the programs** adds what only a finished build knows: each file that Ninja saw go into the program, by
   digest, the response file of the link, each library, the DLLs that it asks for, the profile. Both folders are made anew
   from one frozen commit of this checkout, new files included, and in one folder of sources after each other,
   for each question and the compile cache gives no object, so each one was made by the command that the sheet names. For each
   object the sheet has the digests of the compiler, the source, the headers that Ninja noted for it and the profile. Each
   object that the link takes, also out of an archive, has to be one of them.
4. A machine gets a **package** and nothing else. The program in it checks the package against the sheet, does a fixed amount
   of work that belongs to neither side, and leaves when the machine is not fit. Then it starts both sides itself, in pairs
   whose order is by chance and equal in number, and writes down what each really loaded.
   Both get the same new environment, made from a list, and nothing of that of the machine.
5. The **answer** takes only receipts of this very sheet. It prints the table again, made from what the machines started.

## Modes: what may differ, and what the answer may claim

### Declared differences

#### Question, plan and evidence

The protocol in this section describes the requirement for all three subjects. The build study uses verified records
for its schedule, machine inputs and result. Game and library still use text carriers for package metadata and primary
observations. Full input closure and observation binding remain open for those subjects.

The question selects a subject and a difference policy. Equality admits no difference, an option comparison admits its
named setting rows, and a declared comparison admits its typed kinds. A source comparison selects the source delta
under the common game recipe. A build comparison uses both recipes and judges their differences. A package carries
the same question as a direct run.

The planner resolves the sides and fixes cases, machine slots, parts and pair order before collecting observations.
One plan identity binds the configured and rebuilt products, machine inputs and terminal results. The admission judge
checks the question against the complete input closure for the recipe that will run. The report checks planned rows
against admitted terminal evidence before calculating an answer. A failed or missing machine leaves its cases
incomplete and preserves the observations that arrived. An incomplete case has no directional verdict.

| Row | Count and layout | Writer | Reader |
|---|---|---|---|
| Question and plan header | One per experiment, two side identities | Launcher and planner | Admission, workers, report |
| Case and part | One per selected case or part, indexed in plan order | Planner | Worker and report |
| Machine slot | One per requested worker and target | Planner | Dispatcher and report |
| Pair order | One side bit per scheduled pair in each case | Planner | Worker and report |
| Action reads | One indexed edge per observed action and input, with shared file identities | Build evidence reader | Admission |
| Terminal result | One per machine slot, with observations indexed by case, part and pair | Worker | Report |

The [benchmark schema](../../../../tools/benchmark-report/files-read-record.fbs) owns interchange. Its generated
verifier checks structure before fields are read. The layer that consumes the record checks identity, completeness
and exact row coverage. Human output is rendered from the same facts. The existing configured command, dependency
and build case readers remain the sources for their facts. The benchmark owns experiment evidence. Build-operation
receipts have their own lifecycle.

The schema generator runs on the build host. Windows cross-builds build it separately from the pinned FlatBuffers sources and track its headers as inputs. [Schema build](../../../../cmake/deps/flatbuffers/record-schema.cmake)

`scfa benchmark <baseline> <candidate> --differs <kind>...` selects the build subject. Use `--sheet-only` to inspect it.
A comparison declaration names sources, compiler, linker, cxx-library, c-runtime, sdk, dependencies, build-tools,
build-files, settings or profile. The toolchain group expands to compiler, linker, cxx-library, c-runtime and sdk.
One member must change for the group and every individually named kind must change. A library or setting can be named
as `dependencies:<library>` or `settings:<row>`. A difference can have several labels and one matching label allows it.
A single-kind result requires that every difference carry that kind alone.

The launcher calls [`scfa_compare_frozen_build_inputs`](../../../../cmake/launch/benchmark/compare-frozen-build-inputs.cmake)
with the resolved commits before configuring either side or sending the question to the fork. The
[frozen-input reader](../../../../tools/benchmark-report/FrozenBuildPreflight.h) returns a provisional judgment.
The build subject saves that sheet as `frozen-inputs.txt` and checks configured command words and effective driver
settings against the declaration. Measurement with explicit kinds waits for complete machine evidence.

| Evidence | Reads | Decision |
|---|---|---|
| Frozen input preflight | Git source tree and changed blobs, tool and dependency pins, setting declarations | Refuse a known undeclared change. Carry conditional rows and unresolved file reads into configure. |
| Configured actions | Selected Ninja product plans, expanded command words and compiler driver answers | Compare corresponding actions by output. An undeclared change or a changed word whose meaning cannot be classified stops the sheet. |
| Built and launched program | The program sheet reads a verified [dependency record](../../../../tools/benchmark-report/files-read-record.fbs) for each side | Final admission of explicit kinds waits for complete read and executable evidence on the measuring machine. |

Both sides use the same build directory in sequence. A declared pin or changed build recipe can inform preflight.
It cannot certify an effective difference, and the final check needs evidence that every named difference took effect.
Git compares tracked bytes and modes. The preflight reads each changed catalog once per side and walks its rows by key.
A repository file is only left out once the selected builds' input evidence excludes it. A file label cannot excuse a
change to an effective setting. The FFmpeg generated compile flags have their own optimization check.

| Setting | Driver evidence |
|---|---|
| Optimization | Effective `-O` level for each compile and link action |
| LTO | Thin, full or off, plus linker optimization level |
| Math | Floating-point model, contraction, errno, builtins and aliasing |
| Processor | Effective CPU and feature switches, including ISA level |
| Exceptions | Language and system unwind options |
| Assertions | Effective `NDEBUG` definition |
| Stack and security | Stack protection and security options |
| Sections | Function and data sections, visibility and linker folding |
| Profile | Profile use or absence, then digest of the input |
| Debug | Debug information kind and debugger names |

Compiler-rt, startup objects and C runtime import libraries belong to c-runtime. Import libraries for Windows APIs
belong to sdk. The meaning table uses driver output so two spellings with the same effect can pass, including
`/clang:-march=x86-64-v2` and `-march=x86-64-v2`.

Nothing of a compiler, a library or a version stands in the benchmark. Both sides take all of it from this checkout as it is.

**Any part is exchanged in one way: by another state of the repository.** The pin of a tool, the layer of a system, the C++
library, a dependency or a file of the build is changed where it stands, here or on a branch. `--differs` names which
changes the question allows when each side uses its own build. `--option` is the short way for a row of `cmake/settings`.

The words of the line say what may differ. **What does differ, the sheet finds,** by kind: sources, what the build asks for,
tools, files of libraries. The fewer kinds, the more the answer says:

| Mode | Line | May differ | The answer is about |
|---|---|---|---|
| control | `here --same` | nothing | how large a difference the way itself makes |
| code | two states | files of `src` that differ between the states, and what is made of them | this change of the code |
| option | `--option` | the words of that row, or of the set of rows | this option, or the set and never one of it: one of a set may have no effect here, and the sheet cannot say so, as two rows can have one word |
| declared kinds | `--differs <kind>...` | every real difference has at least one declared label | one kind alone if every difference carries it alone, otherwise both builds as a whole |

**Asked for and made of it.** An option changes more than its own words, as the compiler makes others of them. So a difference
in what the compiler makes counts as that of the option only in an object whose own words differ in nothing but the rows that
were asked for. A row comes whole or not at all: all that it said is gone where all that it says now has come, and no object
keeps the old words. A word that the row has before and after is no part of the question and has to stay. The same words in
another order, and a word with a space in it, are not asked for with `--option`: both stop.

**The guards of the build judge both sides.** One of them is about the very word that was asked for: `-O2` is forbidden as slow, a
direct call has to become one. In a trial it judges by the row as it is after the exchange, for this word alone (`TRIED_BY` in
[`never.cmake`](../../../../cmake/settings/never.cmake)): a call has to stay indirect when the row is left out. What touches the
arithmetic of the game has no such word and stays refused, also when it is written into the row that was asked for. An inner
switch of LLVM or of the linker, `-mllvm` and its like, may be asked for only by the row that has it, there with another value
too: a new one gets its own row first, `UNDECIDED`, so that somebody has looked at what it does to the arithmetic. A row of
the software x87 is refused as a question, before anything is configured: its way is [X87_MATH.md](../../X87_MATH.md).
An option that all files get reaches the software x87 too. One that no file of `cmake/settings` names was never compared with
Intel, so [its gate](../../../../cmake/engine/gates/check-x87-commands.cmake) ends the build of that side among its first steps.
A row for the archiver alone, such as `thin-archive`, changes no word of a compiler or linker, and the sheet stops with "the
option does not take hold": how a library is packed is no question about speed.
A row that is a variable of CMake, such as `CMAKE_CXX_EXTENSIONS=ON`, is no word of a command, and the sheet stops with "no command
shows it exchanged".

**One rule for every state,** a branch, a pull request or a set: the build comes from this checkout, `src` from the state. The
change itself is what git shows from the last commit that both states share to the candidate, or from the baseline when the candidate is the older one. When it
touches a file that the configure of either side reads, `CMakePresets.json` among them, the code mode stops and names it; the lists of sources, `src/**/sources.cmake`, may differ, as a file of the game that is new, gone or renamed stands in them. The same files in another order stop: nobody could say then whether the order of the link or the code made the time. Each file in which both states differ and that is not of the game, one outside `src` or a file of the
build inside it, stands in the sheet as `LEFT OUT`: both sides have the one of this checkout, also when a step of the build makes a header from it.

### LLVM's Windows build against Microsoft's

The Microsoft-library side uses LLVM's `clang-cl` and `lld-link` with Microsoft's libraries. The benchmark refuses `cl.exe`.
The side's branch carries the same `src` as the LLVM-library side, so `src` is equal and shown to be;
the game's x87 routines come from the same file on both. Both sides are made on one Windows machine of GitHub, for x64 and for
x86, and timed in pairs on others. What tells where a difference sits, in this order:

1. sections, sizes and what each program takes from other DLLs: free, from the packages;
2. the parts of the library alone, timed by a clock of the system that belongs to neither library;
3. the game by its steps: loading, early, late, the slowest ones;
4. a run of its own, never timed, that samples each side and joins both by function;
5. for each cause that is found: that part alone exchanged, as a state of its own, and its share measured.

Each difference that was asked for has to be seen as well: a word that never reaches the compiler stops the start. No
mode turns into another one by itself: a difference that was not asked for stops it.

## The build as the work

`--subject build` runs no game and no test. It asks which of two versions of the project builds faster, by how much, and where
the difference sits. The line takes what every other one takes: one or two states, `--option`, `--same`, `--runner`; and
`--form <word>`, the form that both build. Ordinary build questions default to `dev`. A declared Windows toolchain
change selects `windows-x64-dev` by default and requires a Windows form. Admission checks both frozen build and
configure presets before either side fetches its dependencies or configures. If a preset is unavailable, admission
names the side, form and required host when known.

[Platform form selection](../../../../cmake/launch/systems/benchmark/form-target.cmake) identifies the target of the
requested form. [Fork routing](../../../../cmake/launch/systems/benchmark/fork.cmake) uses an explicit target first
and falls back to the host for an unqualified form. For a form that needs a different host, the selected fork
runner makes the configured sheet. The fork offers Linux and Windows build runners. Use a local macOS runner
for a macOS form. The same routing rules interpret the branch when downloading its cohorts. The
[routing fixture](../../../../tests/launch/benchmark-target-routing.cmake) checks those choices with made-up
hosts and run responses.

**What is compared is the way to the same product.** The form says it for each version: which presets, which programs come
out. Other programs, or a form that one version does not have, stop the start, and both lists are shown. Everything behind
that may differ and is the answer: options, order, number of steps, cache. The tools are each version's own; where they
differ, the first line of the report names them, and the answer is about both together.

**Each measuring machine builds both.** The other subjects hand finished programs to the machines; here the two frozen
checkouts are handed over, and each machine lays out both sides:

1. Each measuring checkout takes its Git objects from the local repository. Git restricts that clone to the file protocol
   and uses its local object store. Git enables long paths for the measuring checkouts and their submodules. The Windows
   helpers declare long-path support in their [manifest](../../../../tools/benchmark-report/benchmark-long-paths.manifest).
   Each side fetches its own dependencies before measurement.
2. Each side has a folder with all that it may write: build, home, temporary files, and every store of the build: the compile
   cache, the linker's, `SCFA_CACHE_DIR`. The environment forwards the host's tool discovery variables, including the
   Windows installation directories used to find Visual Studio. One side after the other lies under the same path.
   [Snapshot removal](../../../../tools/benchmark-report/BuildWorkspace.cpp) handles Windows read-only files and reports
   the path if the filesystem still refuses deletion. Configure failures keep their original diagnostic lines.
3. Before each observation the state of its case is laid out anew from a kept copy, for both sides alike.

### Machine read evidence

| Source | Evidence |
|---|---|
| A | [CMake File API](https://cmake.org/cmake/help/latest/manual/cmake-file-api.7.html#object-kind-cmakefiles) inputs, the active C and C++ compiler paths, and cached build tool paths |
| B | Ninja dependency records for product objects, product-plan sources and response files |
| C | Link and archive words, Ninja response files and native link input lists. The [LLVM COFF](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/COFF/Options.td) and [Microsoft](https://learn.microsoft.com/en-us/cpp/build/reference/link-repro-full-path-rsp) drivers have a full-path response option. [LLVM's MinGW driver](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/lld/MinGW/Driver.cpp) forwards verbose reporting to COFF. |
| D | Planned executables and compiler-driver children. Program digests are checked again at the start boundary |
| E | Name and value in the environment supplied by the launcher |

The judge joins the two sides by path. Compile actions carry indexed file membership. Link actions also carry input
order and archive member positions. File evidence carries one kind, a digest and the reporting sources. A missing list,
incomplete record, missing file or unknown kind prevents admission.
The judge requires an observed difference for every declaration and a declaration for every observed difference.
It records both recipes' inventories and the admitted differences in `machine-inputs.fb` beside the build result. The
report verifies their experiment, machine, form and revision identities before using the observations.

Each cache configuration has its own preparation build, command identities, retained response files and linker reads.
The Windows link wrapper publishes the native input record after the linker succeeds and the captured report is complete.
The link launcher forwards the original command during observations.
For Windows resource inputs, the benchmark supplies dependency-file flags for GNU-style
[LLVM windres](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/tools/llvm-rc/WindresOpts.td).
CMake's llvm-rc preprocessor rule supplies its own flags. A zero-input Ninja record cannot establish that the resource
compiler wrote its dependency list.

#### Known holes

| What the build tools cannot report | Coverage |
|---|---|
| Windows DLLs loaded by the operating system | Both sides run on the same machine |
| Windows registry reads | Both sides run on the same machine |
| Configure and generator subprocesses absent from the cache, Ninja plan and driver answers | Both sides run on the same machine. The configure files, generated-step command words and launcher environment enter the comparison. |
| Apple runner in the benchmark workflow | Local macOS exercises the benchmark fixtures. The fork workflow still needs an Apple job and an admitted native build pair. |
| Windows package build observations | Windows build-subject jobs exercise their own configured recipes. Rebuilding a delivered package on Windows still needs native verification. The package report names its absence. |

Both revisions fetch their inputs during preparation. The configure case keeps the prepared stores outside the product
directory, including the LLVM and MinGW stores under `SCFA_CACHE_DIR`. After preparation the benchmark sets the HTTP,
HTTPS, and all-proxy variables to `http://127.0.0.1:9`, clears `no_proxy`, and sets `GIT_ALLOW_PROTOCOL=file`. It supplies
both case spellings on POSIX and one spelling on Windows, where environment names are case-insensitive. A failed command
ends the measurement and keeps its diagnostic. A local Git clone remains available.

CMake's `file(DOWNLOAD)`, CMake ExternalProject and FetchContent, standalone curl, and Git are the build's download paths. Ninja can run a custom command, Make or a shell script that starts a downloader. A program that ignores or overrides the variables can still download. This includes a shell command using another downloader or PowerShell's `Invoke-WebRequest`. The benchmark runs trusted revisions.

The clock covers command startup through exit. On Windows the Job Object also waits for the command's descendants and ends them on cleanup. The filesystem cache is warm. An empty compile cache describes the compiler store only.

Build questions default to `uncached,source`. Pass the selected cases with `--cases`, as a comma-separated list.

| Case | State before the clock | The clock is around | The observation counts when |
|---|---|---|---|
| `configure` | prepared tools and dependencies, empty product folder with the File API query | the original configure preset, with the product path fixed | the product plan and cache variables match preparation, with zero Ninja steps and no changed files elsewhere in the active tree |
| `reconfigure` | a finished build | the same configure command | the plan and cache variables stay equal, zero Ninja steps run, and no files change elsewhere in the active tree |
| `uncached` | configured with compiler and linker caches disabled for scfa | the chosen build targets | every planned Ninja command runs and the cache counters show no hits, misses or uncacheable calls |
| `empty` | configured, compiler and linker stores cleared | the same build targets | all planned commands run, no compile cache hit, and every miss names a compiled source |
| `full` | configured product tree with stores restored from that side's completed build | the same build targets | all planned commands run, with one recorded hit for every compilation and zero misses |
| `unchanged` | a finished build | the same build targets | zero new Ninja steps and zero cache activity |
| `source` | a finished build with one shared source edited | the same build targets | the source compiles and every dependent product relinks, with work limited to the edited input's build edges |
| `header` | a finished build with the shared header of greatest minimum fan-out edited | the same build targets | its recorded users compile and every dependent product relinks, with work limited to their build edges |
| `link` | a finished build with only the final programs removed | the same build targets | only the steps that link those products run, with zero cache activity |

**The proof comes from the timed run itself.** Ninja appends each step that it runs to its log, with start and end, and the
compile cache counts for itself. Every observation needs its command hash from the completed preparation build of the same recipe. The cache log ties hits and misses to source files. The benchmark reads both before and after the
clock, never during it. A second run with a recorder would prove nothing about the first one, so there is none.

| Shown for each case and side | From |
|---|---|
| time, each single one and the interval of the difference | a steady clock around the command |
| steps by kind, how long all together, the longest ones, the longest chain | the lines that Ninja's log got in this run |
| asked, hit, missed, not cacheable; what was made anew | the counters of the compile cache, before and after |

**The delta** is the list of steps that one side ran and the other did not, and of the common ones with their durations: so it
is seen where the time went. It explains; the cause is proven by a benchmark of that one change.

**One mathematics,** that of the other subjects: on each machine the mean of ln(candidate / baseline) over its pairs is one
value, over the machines Student's interval, at 95 % for all cases together. The list of cases, pairs and machines is fixed
before the first clock; a case that was left out still counts in that number. An observation is refused by its state alone,
never by its time. Under the independent-machine Student model the family-wide chance of at least one false difference is at most 5%.
A directional verdict in a `--same` control puts an alarm above the table and withholds directional verdicts. The equivalence label means that the interval lies wholly within 2%.

| State | What happens |
|---|---|
| a preparation or measured command fails | stops with its command output before starting another observation |
| an observation has another state than its case | restore and retry once; a second state mismatch leaves that case without an answer |
| a machine fails | its values are missing and named; fewer than two left: no answer |
| an observation has a finite positive duration | its duration changes neither the number of observations nor their admission |
| a version has no cache | the two cases with it are named and have no answer |
| a build step starts a built executable or runs CTest outside its instrumentation launcher | refused, with the name of the step |
| scratch lacks room for the next snapshot | stops before copying that snapshot |
| on this computer | only with `--runner local`, after it has said how much it will write |

The runner keeps configured, uncached configured and finished snapshots. It also keeps a configure-ready snapshot when
that case is selected. Before writing it names the scratch path and planned writes. It checks room for the source and
snapshots before configuring a side, and checks restoration, preparation and predicted observation growth separately.
The growth from the first compile of a new recipe is known only after that compile.

CMake lists the eligible presets and runs configure with the original preset name, including its own `${fileDir}`, `${presetName}` and inheritance. The build runs the chosen targets by explicit folder. Preset fields the runner cannot carry to that invocation, including an inherited configure environment with values, are rejected by name. `LLVM_ROOT` is forwarded when present. The [build sheet](../../../../tools/benchmark-report/BuildStudy.cpp) uses the game sheet's command comparison to show effective command words and target changes. `--option` requires an effective plan difference.

A revision may be older than a switch of the comparison. Whether it knows `SCFA_COMMIT_LEFT_OUT` or the option override is asked of its own CMake files, each switch by itself, before the first configure; what it does not know is not handed over, as its presets refuse an unknown variable.

The runner checks Ninja commands against CMake's executable artifacts. The selected products and test executables are refused. CMake's `Tools` targets can run as build helpers when they are outside the selected products. Unresolved bare executables and opaque shell `-c` commands are refused. Configure and script descendants are untraced. The case check detects changed files within the isolated tree, outside the product folder. It does not observe writes outside that tree.

For CMake instrumentation, the reader verifies the compile, link or custom launcher and checks the command after its delimiter. Ninja's instrumentation start stays in the receipt with its command hash. It contributes to wall time and is recorded separately from product steps. Build gates are admitted even if CTest repeats them, subject to the same executable checks.

The compile cache counter reader uses the pinned ccache's machine format. The project supplies `stats_log=` in the launcher, and that command-line setting wins over `CCACHE_STATSLOG`. The runner reads the project's configured log in this case and uses its private environment log for the plain launcher.

Each finished case atomically replaces the machine receipt. A report can use finished cases from a partial receipt.
Working snapshots are removed when the runner exits and the command log is retained.
An unchanged dependency graph has one output index and one topological order per side, shared across cache settings
and observations. A distinct uncached graph gets its own index. The receipt records this count.

### The build in every other benchmark

Whoever compares two games or two libraries always sees too what the builds of both sides cost: a change that makes the game faster
and its build slower has to show both. It is the case "all, no cache" of the table above, with the same evidence, the same
delta and the same mathematics:

1. The package is made once, as before; its programs are the ones that are timed.
2. Each measuring machine then builds both sides itself, one after the other, in an order by chance, before it measures: one
   pair for each machine, so the build has an interval and not one single number.
3. A receipt is bound to the packaged programs, their manifests and the sheet by digest. A rebuilt source that differs rejects the pair. Absolute paths can affect object and program bytes. The two measured builds share one path and report differences from the package bytes alongside their independent comparison.
4. The report has the build as a part of its own below the answer. It never changes the verdict on the game or the library, and
   its cases count in a family of their own.

The measuring checkout needs the frozen revision and both source revisions named in the package recipe. The fork
workflow fetches that history. If a separately supplied checkout lacks one of those revisions, the build section
records the missing pair and the packaged programs can still run. Windows can capture package plan facts through CMake; the report names Windows build measurement as unavailable. The workflow uploads the command logs with the receipts.

Each package with two build manifests has one [verified recipe](../../../../tools/benchmark-report/files-read-record.fbs).
It carries three exact Git object names, the package digest and the option override. The reporter verifies the
whole record before passing those values to the rebuild worker. The worker checks the package binding and both
executable digests before creating either checkout. A missing, incomplete or foreign recipe leaves the build pair
unmeasured and records the reason beside the other package results.

| Case | What happens |
|---|---|
| on this computer, with one machine | the numbers of both builds without a verdict, and the sentence that one machine gives none |
| both sides have the same commands and sources, as with `--same` | built and shown all the same: it is the control of the build's times |
| a side does not build on a machine | that machine has no build pair; it still measures the package |
| another build case is requested | use `--subject build --cases` to include it |

**Refused.** A tool that times commands, such as hyperfine: no pairs over machines, and it cannot say whether the cache was
empty. CMake's recorder: Ninja's log says the same for every version and costs nothing. Cold downloads, remote caches, sweeps
over the number of jobs: other questions, each a benchmark of `--option` or of two states.

## What comes back

The build subject writes `build-schedule.fb` before observations, `build-study.fb` for the terminal evidence and
`machine-inputs.fb` for input admission. A package rebuild writes its schedule and `build-result.fb`. The report verifies
the planned case sequence, pair order and repeat count against each terminal result. A missing machine or an incomplete
case withholds its verdict and keeps the observations that arrived. The game and library paths still have text carriers.
Receipts for every build operation belong to the separate build-operation design.

| Fork artifact | Writer | Contents | Reader | Retention |
|---|---|---|---|---|
| `builds` | Library packaging job | Both library executables, admission sheet and package metadata | Library worker | One day |
| `result-<processor>-<machine>` | Build worker | Build study, schedule and machine input records, plus command log | Build reporter | One day |
| `result-<machine>` | Library worker | Primary result, supplemental build record and schedule when available, plus rebuild logs | Package reporter | One day |

An explicit combined byte budget for these artifacts remains open.

| Receipt | Holds | One for |
|---|---|---|
| build | the machine and its system, versions and digests of the tools as they started, both states, the words of each object, what was linked; how long configure, compile and link took, the size of the program and of its sections | each side |
| machine | system and its version, model and abilities of the processor, cores, memory and limits that it was given, the load of the whole machine, the fixed work and its time before the first and after the last pair | each machine |
| start | the program's digest, all arguments, the folder, the whole environment, limits, priority, the processors that it may use, the number of threads, the digests of the recorded game, its map, mods and init file, the DLLs with their digests, which way of calculating the game says it took | each side on each machine |
| pair | the order, start and end of each side, time of the work, processor time, memory at its highest, how it ended, the digests of the game, and the file with the time of every step or part | each pair |

The report is made from the receipts alone and goes from the general to the detail:

1. **Answer:** the mode, the question, faster, slower, equal or not decided, with the interval and the number of machines.
2. **Comparable or not:** each line of the sheet that was planned beside the one that ran. One that differs stands first, and
   the answer is withdrawn.
3. **Whole:** both times and the difference for each machine, with its processor; which machine left, and why.
4. **Detail:** which functions differ; where in the game the difference sits: loading and playing, early and late steps, the slowest steps, memory;
   for library parts each part. A detail says where, never whether: that is the answer's alone.
5. **Build:** times and sizes. They are told and never compared, as each side is built once.
6. **Trace:** the folder with the sheet, all receipts and all output, and the line that makes this benchmark again.

What no system tells without more rights, such as the instructions that ran or the neighbours of a rented machine, stands in
the receipt as "not known". Receipts and output come back whole and closed: the public log of a machine shows the exit code
alone, as paths, names of players and mods stand in them. The report that is made for others has the lines of a list, no more.

## Parts

| Part | What it alone answers for |
|---|---|
| `benchmark.cmake` | the words of the line, the order of the steps |
| `pointer.cmake`, `with.cmake` | which commit a state is, and joining several |
| `frozen-checkout.cmake` | the folders that both sides are built from, and that nobody has touched them |
| `two-builds.cmake` | the two builds |
| `question-in-a-commit.cmake` | the question as the message of a commit, for the machines of GitHub. Each state goes along as its commit, a parent of the question: a name means another commit there |
| `benchmark_program sheet` | writing what a side is, comparing two, the table, the refusal |
| `benchmark_program measure` | on a machine: checking, the pairs, the receipt |
| [Build study](../../../../tools/benchmark-report/BuildStudy.cpp) | lays out the cases, measures the pairs and checkpoints the machine receipt |
| [Build evidence](../../../../tools/benchmark-report/BuildEvidence.cpp) | checks build observations against the fixed Ninja dependency graph |
| [Package rebuild](../../../../cmake/launch/benchmark/package-rebuild.cmake) | reconstructs the package's frozen source states for the measuring machine |
| [`testwatch`](../../../../tools/testwatch) | starting a program, watching and ending it, on every system |
| `benchmark_program report` | which receipts count, planned against ran, the arithmetic, the report |
| the carriers | bringing a package to a machine and receipts back; they know nothing of its content |

## All differences, not the known ones

No list says what is worth comparing. Three nets lie behind each other, and what falls through one lies in the next:

Configured actions keep their words in order, including duplicates. Ninja expands response files. The shared command
reader substitutes the two side directories and the action's own input and output names so that it can reuse common lists.
The action still carries its source and output identities. A tool in executable position belongs to its build role.
The configured sheet judges explicit argument differences independently of the tool that processes them. It reports
driver expansion separately, with the changed driver identity or the changed explicit arguments as evidence. Changed
syntax without a classification stops admission.

1. **Everything that is named.** Each word of each command, each line that a compiler answers, and the bytes of each file that a
   word or Ninja's notes name, of whatever kind. New, gone and changed ones are told one by one, never only counted.
2. **Everything that had an effect: the results close the sheet.** Where a command, its answers and its files are equal, what it
   makes has to be equal byte by byte, for each object, each archive and the program. If it is not, something had a hand in it
   that nobody thought of, and nothing starts. So an unknown cause is found by what it does. It stops
   nothing only where witnesses clear it: all that is made of it without a difference of its own is equal. A precompiled header has
   the times of its files, so it differs each time and the objects do not. It is told.
3. **Everything that acts while the program runs.** No comparison of files can show it. What can be read stands in the receipts
   for both sides; the rest is even by the order by chance, and `--same` measures how much it adds up to.

| What could differ | For example | Seen by |
|---|---|---|
| words, tools, libraries, sources, profiles | an option, a header, a file that is new | net 1 |
| somebody edits while it is built | a file saved between the two builds | both sides come from one frozen commit; what changed there since then stops |
| a file that both sides share is exchanged between the builds | a header of the system, a library, the place that a link leads to | the bytes of all that a side has read are taken as soon as it is built, before the other one begins. One that a side alone has read counts as different when it is younger than the first build |
| a file, or a link on the way to it, is changed while a side is built | the same | it is younger than the start of that build: stops |
| the paths of the sources and of the build | the compiler puts them into each object and numbers functions by them, and the linker orders by these numbers | made impossible: both sides have the same two paths, one after the other, and each build folder is moved away when it is finished |
| the commit and the mark of local edits in the program | a text that says which commit it is | made impossible: a side of a benchmark is built without it, and `LEFT OUT` says so |
| what the linker opens by itself | an archive that a linker script or another library names, the first of two folders with one name in both | the linker's own list, where it gives one. Where it gives none, its words are searched as it does it, the sheet says `NOT SEEN`, and net 2 sees the effect |
| a file that a step of the build makes | a generated header that no command names | `build.ninja` says which step makes it, the compiler who has read it. So that step is a part of the program, its command is judged, and its file is compared |
| a file of the game that one state alone has | its object in the list that an archive or a link is made from | the list may differ in the files that git names as new or gone, and in nothing else |
| the libraries that the tools of the build load | the library of the compiler, replaced between the two builds | `NOT SEEN` says so; the tools themselves are compared by their bytes |
| surroundings of the build | clock, variables of the environment, language, time zone, user, order of a folder, number of threads | net 2, by its effect; the sheet names the result, not the cause |
| metadata of a file | time, rights, links, attributes, letter case of a name | net 2, by its effect |
| surroundings of the program | arguments, environment, limits, threads, files of the game, DLLs with their digests | receipts, net 3 |
| the machine | processor, load, power, virus scanner, neighbours | receipts as far as the system tells, else "not known"; `--same` for all together |
| the place in memory and on the disk | where the system lays the program, the heap and the stack | not seen: even over many starts, never within one pair |

### The finished programs, side by side

That they differ is what a benchmark is made for, so this is told and stops nothing. From the whole to the detail:

1. the size of the program and of each section, and the DLLs that one side alone asks for;
2. the objects and archives that came out differently, each with the difference that explains it;
3. **the functions**: those that one side alone has, as they were taken into others or dropped, and those with another size or other
   instructions, the largest first. Addresses are left out of the comparison, as each one moves with what lies before it.

It tells what the change did to the code, and where to look first when a time differs. It is no proof of a cause.

| Finished program | Source of function names | Failure and proof |
|---|---|---|
| Windows PE, x64 and x86 | The release link's `start-order/<target>.map`. [The map reader](../../../../tools/benchmark-report/WindowsLinkMap.h) matches executable sections, turns relative addresses into virtual addresses and supplies ranges to [the disassembly reader](../../../../tools/benchmark-report/MachineCode.cpp). | A missing, unrecognized or mismatched map stops the sheet. [BenchmarkRules](../../../../tests/launch/BenchmarkRules.cpp) uses output from the pinned release linker and disassembler for both architectures. |
| ELF and Mach-O | Labels in the disassembly. | [BenchmarkRules](../../../../tests/launch/BenchmarkRules.cpp) checks the resulting function names. |

Each Windows symbol row holds its address, contribution end and a range in packed name bytes. The disassembly walks
the address table once, with one instruction digest per function start and one result per map symbol row. Aliases
share the digest. The input contribution bounds keep linker padding out of the function range. Each side's release
link produces the program and map that the sheet consumes.

### The processes as they ran

A plan says what should start. What did start is written down by the one who starts it, for both sides, and compared like the build:

| Process | Compared |
|---|---|
| each step of the build | its words and the words of what the compiler starts in turn, by the plan. That the plan is what ran: both folders were new, and afterwards Ninja has nothing left to do for this very plan. Its surroundings are those of one parent for both sides, kept in the build receipt |
| the game or the library parts | program with its digest, all arguments, folder, whole environment, limits, priority, processors that it may use, threads it had, DLLs that it really loaded with their digests |

The benchmark sets all of that itself, equal for both, and reads it back from the running process where the system tells it. One
value that differs and was not asked for withdraws the answer; one that the system does not tell stands as "not known".

What nothing sees is told so in the report. A difference that is asked for can hide an unknown one in the same command: then the
sheet names what was asked for, and not that it is all of it. `--same` on the same machine shows whether such a one is there.

What this does not show: that a named difference is the cause of a time. It guards against mistakes, not against somebody who
forges a record.

## Benchmark guarantees

| Principle | Failure it prevents | Earliest holder and proof |
|---|---|---|
| a. Admit the question before measuring | A pair answers a question nobody asked. | The [sheet judge](../../../../cmake/launch/benchmark/judge-sheet.cmake) and [build study](../../../../tools/benchmark-report/BuildStudy.cpp) gate work. [Package admission](../../../../cmake/launch/benchmark/package-digests.cmake) reads one sheet once and requires both expected digests to match it. |
| b. Compare builds through `scfa benchmark` | Separate clocks or different setup produce an apparent comparison. | The launcher owns pairing. Managed entry points can be checked from parsed commands. Arbitrary programs and indirect subprocesses lack a repository-wide execution boundary. |
| c. Freeze each side and use its own build files for `--subject build` | A moving revision or borrowed recipe hides the effect. | [Frozen checkouts](../../../../cmake/launch/benchmark/frozen-checkout.cmake) and [build workspace](../../../../tools/benchmark-report/BuildWorkspace.cpp). Test changed sources and distinct recipes. |
| d. Balance orders on one machine, then judge independent machines together | Carryover, pseudoreplication or many cases produce a false verdict. | [Receipt reader](../../../../tools/benchmark-report/ResultFile.cpp) and [paired arithmetic](../../../../tools/benchmark-report/PairedRatio.cpp). Plant unbalanced order, repeat a machine, and check a single-machine and a multi-case family. |
| e. Only wrong state permits a retry. Observation magnitude never excludes a valid pair. | Filtering by the observed outcome biases the comparison. | Typed [state failure](../../../../tools/benchmark-report/BuildEvidence.h) and [fixed observation loop](../../../../tools/benchmark-report/BuildStudy.cpp). [Receipt fixtures](../../../../tests/launch/BenchmarkRules.cpp) exercise extreme ratios in both directions. |
| f. Every build case describes and verifies its before and after state | An empty-cache case can use cache hits, or a no-op can compile. | The compiler requires a complete [case table](../../../../tools/benchmark-report/BuildStudy.h). [Observed-state fixtures](../../../../tools/benchmark-report/BuildEvidenceTests.cpp) plant cache and step failures. |
| g. Read each external format at one boundary and stop at unknown input | A format change turns missing evidence into successful admission. | The Ninja [plan reader](../../../../tools/benchmark-report/BuildWorkspace.cpp), ccache [evidence reader](../../../../tools/benchmark-report/BuildEvidence.cpp) and CMake [preset boundary](../../../../cmake/launch/benchmark/build-preset.cmake). Use real tool output with malformed and unsupported variants. |
| h. Explain unavailable observations and platform differences | An unavailable case could be mistaken for a measured case. | [Build usage and reporting](../../../../tools/benchmark-report/BuildStudyResult.cpp) cover unavailable cases. The platform rows above record unavailable build measurement. Complete process readback is open. |
| i. Declare flags once for their stages and subjects | Help advertises a flag a stage ignores, or a stage accepts an unlisted mode. | [Argument rows](../../../../cmake/launch/commands/benchmark.cmake) and [option fixtures](../../../../tests/launch/benchmark-options.cmake). Test misplaced and ignored flags. |
| j. Stop comparing a game on unequal simulation digests | The two times describe different games. | [Replay verdict and final beat](../../../../cmake/launch/benchmark/pairs.cmake) are checked. A direct comparison of both sides' simulation digests needs a digest from each execution. |
| k. The workflow has read-only rights, no secrets and no game files | The fork receives privileged credentials or private game data. | [`workflow-privileged-start`](../../../../tools/architecture-guard/families/workflows/privileged-start.cpp) reuses one parsed workflow per changed YAML file and reads zero additional files. [Package dispatch](../../../../cmake/launch/benchmark/pairs.cmake) refuses replay packages in Actions. |
| l. Compare immutable inputs by bytes throughout | Equal names or counts hide a different input. | [Git trees](../../../../cmake/launch/benchmark/frozen-checkout.cmake), [effective command words](../../../../tools/benchmark-report/ProgramCommands.cpp) and [file digests](../../../../tools/benchmark-report/FilesRead.cpp). A complete account of every input to descendant processes is open. |
| m. Verify the built executable on the measuring machine before each start | A changed executable is timed under an earlier build's identity. | [Package digest fixtures](../../../../tests/launch/benchmark-options.cmake) reject missing and duplicate digests, a missing executable and one replaced after admission. The library launcher hashes one executable per start. Game dispatch checks after replay preparation, before the replay driver starts. |
| n. Compare actual arguments, environment and loaded libraries | Identical plans hide different runtime inputs. | A typed receipt from the launch boundary is required. Build plans and requested environment alone have no authority over child arguments, effective environment or loaded libraries. |

The workflow rule recognizes the benchmark workflow and direct benchmark commands in the existing workflow facts. Wrapped
calls wholly hidden in general-purpose programs and game files acquired by descendants require an execution boundary. For
replays, the replay driver starts the executable after the dispatch check. Full launch-time identity and runtime readback
need evidence at that child launch. None of these facts can be derived from a command line or a matching plan.

| Planted breach | Expected result |
|---|---|
| An unasked command word or input, a changed package sheet, or a sheet attributed to the wrong side | The sheet judge or package admission stops before measurement. |
| Unbalanced orders, a repeated machine, or one machine alone | Unbalanced or duplicate evidence is refused. A single machine gives `not decided`. |
| Finite observations with extreme ratios in either direction | Both orders still count. A zero or non-finite observation fails receipt validation. |
| A new case without a row, or a row for the wrong case | The compiler requires a row in enum order with its name, starting snapshot and evidence requirements. |
| A renamed benchmark workflow with default write rights, a wrapped launcher with job write rights, a Windows launcher with a secret, or a reusable workflow with inherited secrets | `workflow-privileged-start` names the default permission, job right, secret or delegated workflow. A read-only benchmark passes. |
| A replay package on GitHub Actions | Package dispatch stops before replay preparation. |
| An absent or duplicate executable digest, a missing executable, or one replaced after admission | Measurement refuses to launch. An intact package passes its digest checks. |

## States and events

| Check | Earliest phase and input | Why it waits until then | Plant |
|---|---|---|---|
| `arguments` | P0, argument words and option rows | The question is typed. Both the CLI and the commit require a positive even pair count that fits the schedule's unsigned 32-bit field. | Invalid flag, stage, option or pair count |
| `checkout-status` | P0, one Git porcelain status | Git owns the index, ignore rules and submodule status | Uncommitted or untracked source |
| `revision` | P0, resolve the two states and the carrier to commits | Revision names need Git's object database | Missing revision |
| `source-tree` | P0, Git tree identities and changed paths when they differ | The states must resolve before their trees can be compared | One changed source byte, builds with the same state |
| `path-case` | P0, path names from each unique Git tree | Only the tree identifies what will be checked out | Added case-only collision without a filesystem checkout |
| `frozen-input` | P0, both Git trees by blob, tool and dependency pins, declared settings | The trees and pins hold them before anything is built | A changed source byte, a file that no kind owns, a changed pin, a named kind without a difference |
| `preset` | P0, both revisions' CMake build and configure presets | Preset availability is known before dependency downloads and configure | A candidate preset disabled on this host |
| `patch-line-endings` | P0, Git `text` attributes for patch paths from that tree | Target checkout bytes depend on attributes | Patch with `text eol=crlf` |
| Submodule objects, filters, modes and dependency availability | P0, tree entries, pins and locally cached blobs | Checkout rules and pinned objects decide which bytes travel | Open beyond dirty submodules |
| Patch application and case-exact header resolution | P0 for available pinned bases, P2 for selected include paths | A patch needs its base and a header needs its search path | Open beyond patch attributes and path collisions |
| Profile and replay inputs | P0, selected game, profile rows and available replay files | The selected work fixes the required inputs | Existing profile and replay checks |
| `fork-login`, `fork-repository`, `fork-actions`, `fork-queue` | P1, read-only API requests | The fork and its current queue are remote state | Disabled Actions, API failure |
| Frozen tree and carrier ancestry queries | At most three unique commit IDs, in carrier, baseline and candidate order | Git reads each tree in one query. A shared revision needs one tree lookup and one parent. | Equal revisions, one previously resolved side, and distinct revisions |
| Fork query arguments | One REST endpoint and an optional response selector | GitHub CLI supplies the transport. Queue and run filters come from the validated fork, generated branch and published commit. | Discovery of an empty, unavailable, ambiguous or unique run |
| `workflow` | P1, lint the workflow from the carrier's tree | The sent tree identifies the workflow | Invalid YAML in the worktree, then in the carrier commit |
| `configure-plan` | P2, host configure, declared assembly, Ninja graph and selected products | Targets, commands and generated sources are fixed by configure | Missing assembler compile group on both sides, instrumented build gate |
| Executable in a package plan | One primary artifact for the selected target from each CMake codemodel | A shared recipe needs the same path inside both product folders. Ninja confirms it at admission, and the built sheet checks the admitted path again. | Renamed target, different product paths, retargeting on both sides, and a display sheet naming another file |
| Cross configuration and test/product registration | P2, target toolchain, codemodel and CTest registration | The generated plan fixes the commands and targets | Open beyond local plans and selected executable products |
| `runner-workspace`, `runner-disk` | Before preparing either side on the Linux fork runner | The runner must supply a writable checkout and scratch space. Snapshot capacity is checked on every system before copying. | Missing workspace and available blocks |
| `declared` | P3, before the measurement, the named kinds against what the machine has read | Only the machine shows what a build really read | A question with `--differs` that asks to be measured |
| Read-input comparison | P3, merge the two sets of observed input identities and compare presence and digests | Each identity needs one owning kind. Missing and changed bytes both require that kind. | One-sided reads and same paths with changed bytes are covered by the existing sheet. Exact kind ownership of all reads is open. |
| Build read record | The sheet judge verifies each size-prefixed FlatBuffer before reading its rows | Length, file identifier, version and file indices must be valid. A verified record covers only the collector's observed inputs. | A record cut short, two joined records, or a reference to a missing file row |
| SDK and tool admission | P3, installed SDK and tool paths on the allocated machine | Only that machine can confirm its installed files | Open for Windows SDK |
| Windows build runner | The requested Windows form selects a native x64 or x86 target cohort. | Both cohorts run on an x64 Windows host. | The routing fixture checks each target. |
| Incomplete processor cohort | The runner reports every downloaded cohort and returns the failure after the reports. | The two targets have independent receipts and verdicts. The published branch stays available when a report is incomplete. | An incomplete x64 report must leave the x86 report visible and return a failed command. |
| Compiler, linker and package | P3, actual command exits, linked inputs and package digests | The objects and binary exist only after their commands | Existing build, sheet and package integrity checks |
| Program starts, simulation and pairs | P3, process environment, replay beats and order/count receipts | Only the started processes and measured pairs can attest to these | Existing package identity and control checks |
| Published question with no unique run ID | The workflow run list filtered by branch, commit and push event | A confirmed push establishes the question. Only a unique run ID establishes a run to watch. | Empty, unreadable and ambiguous lookups return a recovery command without polling. A unique lookup reaches the run observer. |
| Active or unavailable run observation | P3, run API polls by ID | The API owns the run state | Failed observation, then in-progress, then completed |
| Shared work and machine count | P3, outcomes of admission and measurement jobs | Actual package and worker outcomes are known only there | Runner inputs planted locally. Matrix cancellation remains open |
| Incomplete, duplicate or conflicting reports | P3, report receipts from the identified run | Evidence exists after its writers finish | Existing receipt and duplicate-machine checks |

P0 passes the resolved revisions and carrier forward. P1 reads the fork and lints the carrier workflow. P2 uses the existing
sheet-only path on the local host. P3 starts only after that sheet passes. If GitHub has not confirmed a unique run for the
published commit, the command exits with the read-only lookup for that commit. Once the lookup gives an ID,
`scfa benchmark --resume-run <id>` observes it. The run API supplies the conclusion and a branch deletion lease uses the confirmed head.
Cross-configure admission, transfer of the local plan, and worker-count cancellation still need proof and implementation.

| State | What happens |
|---|---|
| a state is no commit, or a set does not merge | stops before the first configure, with the files that clash |
| the change touches the build too | a declared-kind comparison checks it before admitting either build |
| a result differs, and nothing that it was made by or of does | stops and names it: something unseen had a hand in it |
| a file of the frozen folders changes while both sides are built | stops and names it |
| the question changes nothing, or both programs and all that they load are the same bytes | stops, but for `--same` |
| an object, library or tool of the program has no line, a line is unknown, or one name has two | stops: the list of the link says what has to be there |
| the folder for both builds holds something, or a command of ours empties it | stops before the first build: an older result there would be told as theirs |
| the pairs are back, all or fewer | the precision is worked out from what came; not enough is "not decided" |
| the sides with different declared kinds are made on two computers | one request is frozen first, with both states, the system to run on and the work; only the two records that answer it are joined |
| a machine is not fit, stands still, or stops half way | its place is told in the answer; no other one takes it unseen |
| a process ran with another argument, variable, priority or DLL than the other side, unasked | its times do not count; the report names it |
| a benchmark fixture is selected by CTest | It uses the reporter and verifier from that build and gives the suite its own scratch directory. |
| one machine twice | stops and names it: which of the two counts is for nobody to guess |
| the recorded game comes out differently on a side | no time counts |

## Agents

One skill holds the recipe, which is this command; every other text only names it. The carriers of the game's files take
packages alone, and the starter of trials refuses a trial that times two programs.
