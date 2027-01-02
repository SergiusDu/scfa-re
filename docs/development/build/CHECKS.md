# Build: checks

What stops a build, where each check stands, which ways of CMake are over, and the form of a file. The whole: [README.md](README.md).

## Checks

### Simulation math call signatures

The [math call gate](../../../cmake/engine/gates/MathCalls.cpp) compares demangled call
sites with the [reviewed signatures](../../../tests/linux/libm_allowlist.txt). Only the
reviewed signatures contain placeholders for ABI-dependent types and template values.
The gate expands those placeholders for the compiler's target while keeping observed
integer types and template argument suffixes intact. An overload with another integer
type therefore needs its own review. `MathCalls.AFunctionHasOneNameOnEachSystem`
exercises the distinct overloads and the supported ABI spellings.

Each [workflow recipe](../../../cmake/launch/checks) defines `scfa_run_check_recipe`. The launcher includes the selected
file in a fresh function scope and calls the recipe immediately. The variable-scoped `include_guard()` lets a later
invocation reload the same part. Recipe commands share that recipe's scope through `PARENT_SCOPE` assignments, including
the selected job, its requirements and its build folder. [Check-files](../../../cmake/launch/check-files.cmake) validates
the same envelope before running its dry reader over the commands.

The [standalone file check](../../../cmake/launch/check-rules.cmake) uses the same
[pinned host toolchain](../../../cmake/cache/once/words-for-own-toolchain.cmake) as configure.
On Linux the toolchain setup fetches LLVM from the shared tool catalogue if the host lacks the pin.

The [command sweep](../../../tests/launch/on-each-system.cmake) supplies the comparison mode for a benchmark dry run
and separately checks its missing-argument diagnostic. Fetch reports missing tools as planned downloads during a dry run.
The [short failure report](../../../cmake/launch/failures.cmake) keeps the first compiler or linker diagnostic even when
it elides surrounding lines. [The failure tests](../../../tests/launch/FailuresTests.cpp) cover builds, CMake, CTest and
logs without a recognized heading.

When joining a locally available `master` that still has flat recipes, run the merge with the recipe clean filter enabled:

```sh
git -c 'filter.scfa-check-recipe.clean=cmake -P cmake/launch/normalize-check-recipe.cmake' \
    -c 'filter.scfa-check-recipe.smudge=cmake -E cat -- -' \
    -c filter.scfa-check-recipe.required=true merge -Xrenormalize <master-ref>
```

Git merges the normalized base and both sides. The migrated recipe bodies preserve upstream whitespace so a change at
either end enters the function body. Run `cmake -P cmake/launch/check-files.cmake` after the merge to check new recipes
as well. A flat recipe on disk stops with the filename and the required function envelope.

| Home | It sees | Cannot see | When |
|---|---|---|---|
| **CMake** | unset variables, old commands, options of a whole folder; unused arguments, asked for by presets and by `scfa`; all of them end the configure | what is never run | each configure |
| **targets** (phase 5) | target marks, visible link and dependency properties, and marked products | edges added during generation and products of unmarked custom commands | each configure |
| **gate** (phase 7) | finished commands of compiler, archiver, linker | what tests do | a plan that changed |
| **text** | every file, for all systems at once | what a variable holds | at the start of each configure, which only a changed file of the build brings about; the first job of a pull request |
| **run** | what really ran | what nobody started | workflows |

| Between | Check | Home | Planted faults |
|---|---|---|---|
| all | a file without owner; an unknown folder; an entry file that does what its kind may not | text | a loose file, one of another kind, a link, each kind of entry |
| all | a source that lies in no folder for sources | text | one beside the folders of `src/`, `tests/`, `tools/`, in the root, in a new folder |
| all | `layer-upwards`, `path-computed`: an upward file use or an unwritten path | text | an include, a script, a literal dispatch and a computed path |
| all | `call-upwards`: a call into a higher layer | text | direct call and a deferred call |
| all | `dispatch-computed`: an indirect command without a declared dispatch | text, configure | computed CALL and EVAL |
| all | `target-upwards`: a higher target or product, or an unresolved project edge | text, targets | literal link, conditional alias, dependency and unresolved expression |
| all | `global-owner`: two writers of the same global property | text | a second writer of the marked-target settings |
| root | `form-kind`: work in the orchestrator | text | an inline compiler setting |
| all | `exception-needless`: a whole-rule exception for a layer or owner check | text | a request to disable the boundary |
| all | work, or a variable that others read, at file level | text | each |
| all | a missing or empty mark | text, targets | each mark of each thing, taken away |
| all | a bare command where a function of `base/` stands for it | text | each |
| `settings` | a fact said a second time; a row that nobody reads; a made file that is not as its row | text | each kind of fact, in a workflow, a script, a container, a document |
| `launch` | a workflow that builds or tests by another command than `scfa`; a step without the command that repeats it | text | `cmake`, `ctest`, `ninja`, an option, a version |
| `engine` | other commands for the simulation than `master` has, without recorded games that show it equal | run | one option of one source |
| `programs`, `launch` | a package that lacks a file of its row, or has another; symbols of another program; a release without one of its packages | run | each |
| `launch` | a command, or a part of one, that ends well without a word of what it ran and how many, or that there was nothing to do | run | a command without a word, one whose only step is just shown, a dry run |
| `launch` | jobs that together need more memory than there is | run | a large link beside a build inside a step |
| `launch` | a job that may read a secret, sign, publish or write a store, with a checkout or a file that a pull request made | text, run | each |
| `base/tools`, `deps` | a program for the target where one for this computer belongs, and the other way round; a step inside whose input changed | gate, run | each |
| `tests` | a test that runs from a plan that is not valid | run | a failed configure with the old program still there |
| `deps`, `cache` | something fetched without a digest, or after phase 3; a store of `master` written by a pull request | text, run | each |
| all | a computer and a workflow that make other commands of one commit | run | one option added on one side |
| all | a file that breaks its [form](#form-of-a-file): name, head, kind, constants, length | text | each |
| all | an unset variable; an old way ([below](#old-ways)); a diagnostic made weaker outside `deps/` | CMake, text | each row |
| all | an end of a program that is not asked for, or taken and not looked at | text | none named, none read, one overwritten, one that is only printed, one in a text that runs later |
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
- **A raise needs a maintainer,** as each [change to a check](../../rules/a-change-to-a-check-needs-a-maintainer.md), judged
  on the change joined with `master`. A list of exceptions only gets shorter.
- Seconds are shown and never stop a build: they change with what runs beside it.
- **The checks check themselves:** each rule of this page has a name, by which its faults, its test and its row are found.
  Its test shows a clean case that passes and each planted fault refused by this very name at the right place. A rule
  without a test, a test without a planted fault, and a fault refused by another rule stop.
- **Those that stand today** are the rows of [`rules.cmake`](../../../cmake/settings/rules.cmake), their planted faults are in
  [`BuildRules.cpp`](../../../tests/launch/BuildRules.cpp). To ask them: `scfa test dev scripts`.
- **One reading of a rule, two callers:** the rules of the text are plain C++ without a library. A small program for the
  computer that builds calls them; the tests with planted faults call the same.
- A rule that resolves an include or classifies a script against the inventory is a tree rule. File rules take one
  file's facts under the same rule rows. The text check follows literal includes and identifies the target and property
  operands in each supported command. A computed operand needs its exact file, function, command and spelling in the
  target or property operand table. An opaque `EVAL` needs its exact template in the dispatch table. The expanded calls
  and the edges of the configured targets are CMake's evidence for the separate run check.
- **That program hangs on nothing that it checks.** The configure makes it by itself:
  a project of its own, built once for each digest of its sources and kept in the shared cache. So it is there on a clean
  checkout and when the game is built for another system.

## Old ways

| Old | New | Held by |
|---|---|---|
| option, or `CMAKE_<LANG>_FLAGS`, for a whole folder | on a target, from a row; what each target gets, those of libraries too, is noted with `scfa_every_target` | CMake (`CMD_NON_TARGET_DIRECTIVE`), text |
| deprecated command, a warning for the author | what the message says; in a script too, which else ends well after it | CMake (`CMD_AUTHOR`), `least.cmake` |
| behaviour of an older CMake | the policies of the least version, all new. A policy that a newer CMake brings only warns, so a newer CMake passes | CMake |
| a variable read before it is set | set, or asked with `DEFINED` in an `if` of its own | CMake (`CMD_UNINITIALIZED`) |
| what `get_property` gave, compared by its name | `"${x}" STREQUAL ...`: without a value the variable is not there, and CMake takes the word `x` | text |
| a script that starts outside the checkout | `WORKING_DIRECTORY`: CMake looks for unset variables only below the folder where a script starts | `least.cmake` |
| a question which CMake runs, `cmake_policy` | the least version | text |
| `execute_process` outside `base/run/` | `scfa_run`, `scfa_ask` | text |
| `get_filename_component`, paths put together as text | `cmake_path`; `file(REAL_PATH)` for links, `separate_arguments(PROGRAM)` for a command | text |
| `CMAKE_SOURCE_DIR`, `CMAKE_BINARY_DIR` | `PROJECT_*_DIR`, the file's own folder | text |
| `${APPLE}` and the other flags that CMake sets only where they hold | `if(APPLE)`, `$<PLATFORM_ID:Darwin>` | text |
| `macro` | `function`; a macro only where it has to act for its caller, with the reason | text |
| `find_*` without its end | `REQUIRED`, or `OPTIONAL` with `scfa_instead`. CMake's own switch for all searches at once [stops in its own files](../../measurements/BUILD_OPTIONS.md#searches-that-must-find-something) | text |
| own flags for "a warning stops" | `COMPILE_WARNING_AS_ERROR`, `LINK_WARNING_AS_ERROR`; a planted warning shows on every tool that they work (`options/try-warnings.cmake`) | configure |
| `cmake_policy(SET ... OLD)`, a diagnostic made weaker | nothing: the cause is cured | text |
| a test that ctest leaves out by a number or a word of its own (`SKIP_RETURN_CODE`, `DISABLED`) | it prints `skipped: <why>`, and [`may-skip.tsv`](../../../tests/may-skip.tsv) has its reason; a script, which has no row there, is named in [`SkipRules.cpp`](../../../tests/launch/SkipRules.cpp). A program that a check starts by itself is asked too, on Android's processors as well | text, `scfa check` |
| list of files by pattern | rows; a pattern with `CONFIGURE_DEPENDS`, so that a new file is seen; a library's files change with its digest alone | text |
| links without `PRIVATE`, `PUBLIC` or `INTERFACE` | with it | text |
| building all tests for one | `test_prep/<test>` | text |

**Not old:** `if("${x}" STREQUAL ...)` with its quotes. Without them a variable that nobody has set is compared by its own
name, without a word: `if(x MATCHES "x")` is true. With them the configure stops.

The files of a library are not ours: `deps/` alone relaxes the diagnostics around them (`block(SCOPE_FOR DIAGNOSTICS)`).
The same line in a file of ours still stops, which a planted fault shows.

## How a check reads

> A new rule reads facts from the reader of its kind. The old rules run through the build's compatibility adapter.

| Way, on the same files of the build | Time | What it finds |
|---|---|---|
| tokenizer by hand, with NEON | 1 | right |
| tokenizer that re2c makes | 1.1 | right |
| **tokenizer by hand, plain: ours** | 1.5 | right |
| Vectorscan, RE2, CTRE, PCRE2 with JIT | 1.6 to 3.7 | also what a comment or a text speaks of |
| tree-sitter, the whole syntax tree | 149 | right |
| `std::regex`, one for each rule | 850 | also what a comment or a text speaks of |

- **Why the plain one:** reading the files costs more than cutting them, so a library or code for one processor would win about a millisecond.
- **Why no other regular expression:** it takes a comment for the thing itself, and each rule reads the text anew.
- **Numbers and how they were taken:** [CHECK_READING.md](../../measurements/CHECK_READING.md). **Order for people:** [An architecture check reads words](../../rules/an-architecture-guard-reads-words.md).

| Kind of file | Its reader |
|---|---|
| CMake, shell | [`read-build-text.cpp`](../../../tools/project-rules/readers/read-build-text.cpp) |
| C++ | [`read-cpp.cpp`](../../../tools/project-rules/readers/read-cpp.cpp) |
| CMake presets and the generated target graph | [`presets.cpp`](../../../tools/project-rules/readers/presets.cpp), [`read-target-reply.cpp`](../../../tools/project-rules/readers/read-target-reply.cpp) |

[Architecture-check](../../../tools/project-rules/CMakeLists.txt) serves the host command and the launch tests.
Each layer has its own [build target](../../../tools/project-rules/tool-targets.cmake).
[Core](../../../tools/project-rules/core/evaluation.h) evaluates file rules on one file and tree rules on a snapshot.
It [applies exceptions](../../../tools/project-rules/core/excused-findings.h) and counts the findings suppressed by each row.
The [application](../../../tools/project-rules/application/ports.h) runs the check through snapshot, store and
report ports. Readers turn bytes into language facts. Families select their inputs and contribute their own rules
and samples to the [registry](../../../tools/project-rules/families/inputs/registry.cpp). Adapters bind these
operations to files and the saved generation.

The layer rule checks literal includes, cycles, standard headers and host calls. It rejects explicit external
linkage and assembler aliases in isolated sources and checks declarations for writable state. Parser headers are
private to the targets that read their format. Configure and `scfa check check-files` use `project-rules changed`. Run
`cmake -DSCFA_RULES_ALL=ON -P cmake/launch/check-rules.cmake` for a full file pass.

Both modes enumerate the checkout. On the same day, a matching program, inventory and source identity let
`changed` return the saved verdict before opening the facts payload. Otherwise it reassesses tree rules and exceptions. The
[generation store](../../../tools/project-rules/adapters/findings-between-checks.cpp) reuses source facts and file-rule findings by
file identity, SHA-256, program and rows. The program reports source reads and file-rule evaluations.
[`BuildRules.ChangedUsesACompleteGeneration`](../../../tests/launch/BuildRules.cpp) compares both modes after file,
rule and row changes and verifies recovery after a damaged or interrupted write.

### Only what changed

> A run for a change has to give the verdict of a full run. It only leaves out what cannot have changed.

[The rule](../../rules/a-check-runs-only-for-what-changed.md) in ten steps; here is why, and how each stage does it.

| Principle | Why it is right |
|---|---|
| A test runs again when it or something it depends on changed | [Bazel](https://bazel.build/docs/user-manual#cache-test-results) keeps results so, and [Gradle](https://docs.gradle.org/current/userguide/incremental_build.html) by the digests of what goes in and out |
| Dependence goes through all modules between, up to end-to-end tests | few of the tests that a change reaches ever fail, and those that do stand [close to the changed code](https://research.google/pubs/taming-google-scale-continuous-testing/): so near ones first, far ones still |
| Choose by dependence, never by guess | a choice by dependence on files is [safe](https://users.ece.utexas.edu/~gligoric/papers/Gligoric15PhD.pdf). One learned from earlier results is quicker, but [lets some failed tests through](https://engineering.fb.com/2018/11/21/developer-tools/predictive-test-selection/) |
| A check reads nothing that it did not name | else a kept "passed" is a lie; Bazel calls such tests [hermetic](https://bazel.build/reference/test-encyclopedia) |
| The dearer a run, the later it starts and the more exactly it is chosen | [what is known early is checked first](../../rules/what-is-known-early-is-checked-first.md) |

| Stage | For a change | Everything |
|---|---|---|
| rules on files, before each configure | `project-rules changed`: the changed files and the rules that look at all files | `cmake -DSCFA_RULES_ALL=ON -P cmake/launch/check-rules.cmake` |
| tests | `scfa test dev changed` | `scfa test dev` |
| what GitHub checks | `scfa check --quick` | `scfa check --full` |

**Still missing:** one graph of the whole project that says for every test, up to a recorded game, what it hangs on. Until then a stage that cannot tell runs all of its tests.

### Rule coverage

The file check regenerates the [rule page](ARCHITECTURE_RULES.txt) in memory and compares it with the merge-base page.
Each rule has one line with its kind, selectors, refused breaches, exception entries and passed clean samples.
A typed test contributes after its rule ran and its verdict matched the expected result.
[`BuildRules.RulesCarryTheirSamples`](../../../tests/launch/BuildRules.cpp) exercises those samples in memory. The selectors come from the same
typed input definitions used to read source. Runtime CMake checks, generated target graphs, rule and exception rows,
named configuration inputs and resolved includes describe their input roles because their selection is semantic.
To refresh the page
after an intentional change, pipe the Git inventory used by the file check into `project-rules page <checkout>`.
The comparison refuses a missing rule, a changed selector, a lower plant count or a higher exception count. An intentional reduction
has a `scfa_rule_change(<rule> KIND "<kind>" DETAIL "<detail>" BECAUSE "<reason>")` row in
[rules.cmake](../../../cmake/settings/rules.cmake). Use the kind and detail from the diagnostic.

## Specific names

The [naming settings](../../../cmake/settings/specific-names.cmake) select the paths, prescribed filenames and empty
words. The file inventory supplies names before configure. A header and source with the same stem in one folder are
one thing. A collision names every member, and a prefix finding points at the shorter neighbour.
One pair is one thing: a workflow `.github/workflows/<name>.yml` and the check recipe `cmake/launch/checks/<name>.cmake`
that a run of it starts, found by the name. A third file of the name, or a pair in other folders, is refused as before.
Existing findings are recorded by their exact pair of paths without extensions until the naming pass renames them.
The [history check](../../../tools/project-rules/adapters/match-older-breaches.cpp) identifies these
findings by their paths. Editing a file's contents leaves that identity intact. The
[history fixture](../../../tests/launch/ways-round-a-check.cmake) also checks that adding a new participant is refused.

## Letters of an include

> A header is included with the letters of its file. Those of Windows have small ones.

A disk of Linux finds no `<Windows.h>` where the file is `windows.h`, and mingw-w64 names its headers in small letters, as
do our [stand-ins](../../../src/platform/posix/win32) for the systems without them. The rule `include-capitals` reads the
includes of each C, C++, Objective-C and resource source of ours, `__has_include` too, and refuses a capital letter unless

- the header stands in quotes and a file of the repository has exactly this path or its end, or
- it has a row in [`capital-headers.cmake`](../../../cmake/settings/capital-headers.cmake): a library or the build names it
  so. A row that no source needs, or that names a header of Windows, is refused as well.

A stand-in with a capital letter in its own name is refused. The rule takes no exception. The generation store keeps the
includes of each source and none of its text: after a change of one source, one source is read.

## Modules of the game

> A module of the game is reached through its port, and it reaches out through its own.

Three rules hold the borders between modules of the engine. They take no exception.

| Rule | It refuses | Its rows |
|---|---|---|
| `shared-input-includes` | in `src/input` each header but those of the module itself and of the C++ library, and a link in place of a source | none |
| `native-input-owner` | in `src` a [call that reads or sends native input](../../../tools/project-rules/facts/native-input-names.h) outside the sources that own it, and an owner that does not make the call | [`native-input-owners.cmake`](../../../cmake/settings/native-input-owners.cmake) |
| `telemetry-includes` | a header by which the engine reaches past the ports of `src/moho/telemetry`, that module into the panel, or the analysis in `tools/performance` into the engine; a port that nobody uses | [`telemetry-ports.cmake`](../../../cmake/settings/telemetry-ports.cmake) |

A rule whose module has no file in the checkout judges nothing, and each run of the rules says so in one line: "A rule is
off". It stays registered and its planted faults run, so that it holds from the first file of the module on.

The uses of a source are read together with its [includes](#letters-of-an-include), from one read of its text, and lie in
the same generation store: after a change of one source, one source is read.

## Document rules

The build checker reads GitHub Flavored Markdown with the pinned cmark-gfm target. The reader records source locations
for headings, links, images, code and table cells. File rules use one document, and tree rules join those facts with
repository paths, command declarations and the sources of named guards. The generation store reuses both document
facts and file findings. Tests that run commands or inspect dry runs still run under CTest.

[`guide-link-target`](../../../tools/project-rules/families/documents/link-targets.cpp) follows every link, picture
and address in HTML that leads into the project, letter for letter, and leaves other sites alone: one that is down must
not stop a change. [`guide-source-copy`](../../../tools/project-rules/families/documents/source-copies.cpp) counts,
in each paragraph, list and table, the names of one source that the page says itself.

## Workflow rules

The [workflow reader](../../../tools/project-rules/readers/read-workflow.h) projects GitHub Actions YAML into
[typed facts](../../../tools/project-rules/facts/workflow-document.h). It follows aliases against the anchors available at
their use, preserves source lines, and reads commands in decoded `run` blocks, including literal scripts
passed to `bash -c`. It keeps YAML and shell comments as separate facts. Parse errors carry the workflow
path and source line.

The [workflow policy](../../../tools/project-rules/families/workflows/policy.h) uses these facts and carries its
clean and planted cases. The [cache inventory rule](../../../tools/project-rules/families/workflows/github-cache-inventory.h)
checks that the [declared cache entries](../../../cmake/settings/github-cache-entries.cmake) name exactly the workflows
that save them, also through an action of ours. It checks that a step deletes what a newer entry replaces, at the
place that the row asks for, and that all rows fit the repository's cache together with the new entries that lie
beside the old ones. The [cache mode rule](../../../tools/project-rules/families/workflows/github-cache-inventory.h)
checks the declared mode against the workflow's events and the jobs that read or save cache entries.
The [compiled cache rule](../../../tools/project-rules/families/workflows/compiled-cache.h) checks the restore, build
and save sequence against the CMake commands that pass cache settings to the build.
The rule `workflow-cache-keys` checks the shared save action, the paths and keys used by cache steps, and the keys
retained by the download cache.
The rule `workflow-build-filter` follows build commands and their CMake includes, then compares those inputs with
each event's [path patterns](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax#filter-pattern-cheat-sheet).
The [direct build rule](../../../tools/project-rules/families/workflows/direct-build.h) (`workflow-direct-build`)
checks decoded run commands and the shell scripts they directly invoke for builds and tests
that bypass the workflow's `scfa check <part> --job <job>` command.
The [entry path rule](../../../tools/project-rules/families/workflows/entry-paths.h) (`workflow-entry-paths`)
checks launch references in workflow commands, conditions, path filters and inputs against the current
launch files. The script inventory also covers checkout-relative and action-relative references.
The [workflow launcher tests](../../../tests/launch/WorkflowReaderTests.cpp) pass each decoded launcher call to the
launcher argument reader without dispatching it. The planted unknown flag must produce the launcher's refusal.

| Rule | What it checks |
|---|---|
| [`workflow-command-names`](../../../tools/project-rules/families/workflows/entry-commands.h) | Command names, modes and parts against the CMake inventory |
| [`workflow-command-triggers`](../../../tools/project-rules/families/workflows/command-triggers.h) | Paths and runners that must trigger command checks |
| [`workflow-download-retries`](../../../tools/project-rules/families/workflows/download-retries.h) | Retry counts for downloads made with curl |
| [`workflow-composite-folders`](../../../tools/project-rules/families/workflows/composite-folders.h) | Which checkout runs each composite action's scripts |
| [`workflow-unfinished-comments`](../../../tools/project-rules/families/workflows/unfinished-comments.h) | Issue references for unfinished work in comments |
| [`workflow-suppression-reasons`](../../../tools/project-rules/families/workflows/suppressions.h) | Reasons for linter directives in comments |
| [`workflow-tool-values`](../../../tools/project-rules/families/workflows/tool-values.h) | Tool sources, required copies, version limits and build options owned by CMake settings |
| [`workflow-chosen-containers`](../../../tools/project-rules/families/workflows/commit-containers.h) | Container selection for a chosen commit |
| [`workflow-tool-order`](../../../tools/project-rules/families/workflows/tool-order.h) | Whether each job installs the tools before calling them |
| [`workflow-start-before-checkout`](../../../tools/project-rules/families/workflows/start-before-checkout.h) | Whether each job fetches the repository before it starts a file of it |
| [`workflow-check-guard`](../../../tools/project-rules/families/workflows/check-guard.h) | Whether each pull request starts the check of the workflows, and nothing hides its result |
| [`workflow-check-start`](../../../tools/project-rules/families/workflows/check-start.h) | Who starts a job that only checks: each pull request here, a start by hand in a fork |
| [`workflow-privileged-start`](../../../tools/project-rules/families/workflows/privileged-start.h) | Privileged jobs start upstream only. Benchmark workflows declare empty default permissions and every job stays read-only and free of secrets. |
| [`workflow-fork-guide`](../../../tools/project-rules/families/workflows/fork-guide.h) | The list in [CONTRIBUTING.md](../../../CONTRIBUTING.md#workflows-you-cannot-run-by-hand-in-a-fork) against what a fork can start |
| [`workflow-branch-input`](../../../tools/project-rules/families/workflows/branch-input.h) | Whether a run for a branch builds that branch when nobody names a commit |
| [`workflow-test-names`](../../../tools/project-rules/families/workflows/test-names.h) | Whether each test that a workflow selects is registered |


The [download cache](../../../cmake/cache/workflow-yaml.cmake) fetches the pinned release
header. The [tool target](../../../tools/project-rules/tool-targets.cmake) enables rapidyaml runtime assertions in every
build. Actionlint and zizmor run through the existing workflow linter.

### Conditions of workflows

A condition is judged by what it does, not by its words. The [reader](../../../tools/project-rules/readers/read-expression.h)
turns each `if` and each `${{ }}` into a [tree of operators and operands](../../../tools/project-rules/facts/expression.h),
by the whole [grammar of GitHub](https://docs.github.com/en/actions/reference/workflows-and-actions/expressions).
What the grammar does not have ends as `workflow-yaml`, so no rule passes something unread.

| Question | One owner | How it is answered |
|---|---|---|
| Can this condition hold, or fail? | [`conditions.h`](../../../tools/project-rules/families/workflows/conditions.h) | Every value that the condition can tell apart is tried. The run fixes the repository and the event; the result of a job, an input or a branch may be anything. Too many values count as "both" |
| Does this job start, here or in a fork, for this event? | [`job-starts.h`](../../../tools/project-rules/families/workflows/job-starts.h) | By its condition and those of the jobs before it: GitHub leaves a job out with the one that it needs, unless its condition asks how that one ended (`always()`, `failure()`) |
| What may this job do? | the same file | Its own rights, else those of the workflow, else those of the repository's settings, which may be to write; secrets in any expression of the job or the workflow, an environment, a called workflow |

Three things that the words do not show:

- **A line break or a word beside `${{ }}` makes the condition true for ever:** GitHub takes the whole for a text. So
  `if: >` with `${{ }}` below it guards nothing.
- **Case does not count** in names and in the texts that GitHub compares.
- **A job with a secret names this repository in its own condition,** although a job before it would keep it back: who
  changes that other job does not look here.

## What each stage lets pass


Each stage stops at whatever is doubtful ([rule](../../rules/every-stage-is-as-strict-as-it-can-be.md)). What it still lets
pass, and why:

| Stage | Stops at | Lets pass, and nobody is told | Why, or what finds it |
|---|---|---|---|
| configure | each warning of CMake, a plain `message(WARNING)` of a library too: CMake ends well after it, and the first step of the build refuses such a plan (`plan-warned`); deprecated ways, variables that nobody set, arguments that nobody reads | a line that this system or mode does not run | `scfa check build-settings` configures each preset and each mode on each system |
| compiler, our code | each warning of `-Wall -Wextra` | the warnings that [`strict.cmake`](../../../cmake/settings/strict.cmake) takes away by name | each has its reason there |
| compiler, others' code | errors | their warnings | theirs to mend; their headers are the system's for us |
| archiver | errors | its warnings: it has no option that makes one an error | the linker reads each archive and stops |
| linker | each warning | that a library was named twice, on macOS | it changes nothing |
| programs that a build runs | each status but the ones that its call names | what a program only prints | the call says how its end is judged: `scfa_run`, `scfa_ask` |
| tests | a failure, no test at all, a skipped test without a reason | a test that is skipped with its reason in [`may-skip.tsv`](../../../tests/may-skip.tsv); one that is named `DISABLED_` | the list says where the skipped one runs; a disabled one stands for a fault that is known, with its words beside it |
| tests, by system | on Linux every test of the engine, on ARM64 those of the math | on macOS and Windows a fault of the engine that only they have: GitHub runs a few tests there | `scfa test dev` on a computer with that system |
| tests, by form | on Android and 32-bit Windows the math and the simulation of the released form, on real processors | a fault that only `dev` has there | nobody plays that form; both keep the same rows of [`exact.cmake`](../../../cmake/settings/exact.cmake), which every configure compares with its commands |
| scripts, workflows | each finding of the linters, at their strictest | the files of [`not-clean.txt`](../../../cmake/launch/linters/not-clean.txt), for the one linter that stands beside each | from before the linters; a file that is changed leaves the list |
| documents | a command that is not there, a build by hand where a command does it, a link to a file or heading that is gone | a sentence that is no longer true | the review |
| a workflow's job | each of the above, by the same `scfa check` | a job that a path filter does not start | the rule `workflow-build-filter` compares each filter with what the job reads |

## Newer versions

A newer release of a tool or library stops nothing. It becomes work that somebody owns:

1. The nightly look at versions finds it and makes one issue for that release: what is new, from the makers' own notes,
   as a list to go through, and the vulnerabilities that it closes.
2. The issue is assigned to the two who answer for the build, the row `scfa_answer_for_build` of
   [`owners.cmake`](../../../cmake/settings/owners.cmake). Its text names nobody else.
3. The pull request that raises the version goes through the list: taken and where, or not taken and why.
4. The issue closes when each line has its answer. What was taken gets its row in [Old ways](#old-ways): what it replaces
   is refused from then on.

## Exceptions for new code

**No agent and no person goes round a check.** An exception is for code that is older than the check, and for nothing else. What counts is the age of the code, not of the file: a new line in an old file gets none. The rule for people and agents: [no check is bypassed](../../rules/no-check-is-bypassed.md).

[`exception-for-new-code`](../../../tools/project-rules/families/build/exception-for-new-code.h) holds every list against its state before the change, each time the rules are asked: in each configure, in `scfa check` and on GitHub, on every system.

| What a change does to a list | Answer |
|---|---|
| a new row, another file, another use, for a rule that was there | refused |
| a higher count, or none any more | refused |
| the place of one file given to another | refused |
| the file was moved, its old name is gone, and its remaining breaches match old ones | accepted |
| an old breach was replaced at the same count, including in a renamed file | refused |
| a row less, a lower count | accepted |
| a row for a rule that comes with this change | accepted for lines that were there before; refused for a new line, also in a new file |
| a CMake command went to another file with all its words and its function, and the change brings the rule | accepted, once for each place that it left |
| the list itself was moved | compared with its own former text |

| Question | Answer |
|---|---|
| Which lists? | [`exceptions.cmake`](../../../cmake/settings/exceptions.cmake), [`specific-name-exceptions.cmake`](../../../cmake/settings/specific-name-exceptions.cmake), [`not-clean.txt`](../../../cmake/launch/linters/not-clean.txt), and every list declared in [`tests/launch/exception-lists.txt`](../../../tests/launch/exception-lists.txt) |
| How do launch tests declare allowances? | The tests and comparison share the reader of `scfa_allowance_list(Id)` and `scfa_allowance(Id "file" ["operand" ...])`. A list keeps its identifier when empty. An unknown command or row outside a declared list is refused. Historical C++ initializers are read only when comparing against a commit that predates the declarations. A list that was one regular expression there is written out word by word, and refused when it matches more than it names. |
| What is the state before? | Where the change left upstream's `master`. On GitHub it is the checked-out commit's first parent, including for a pull request merge. When locally visible history identifies the introduction of this rule and the comparison predates it, take the parent of the commit that introduced it. A shallow checkout without a comparison point uses the checked-out commit's first parent. |
| By what is the tree before judged? | By its own `rules.cmake`, `marks.cmake`, `owners.cmake` and `specific-names.cmake`, wherever they were before a move. One that it lacks is taken from the tree after the change, so that code from before the declarations counts as old. A breach in such a file itself is new, and the lists of the tree before stay as they were. |
| What makes a breach the same? | One matching old occurrence of the rule and operand in the same file or its Git-recorded predecessor. A whole-file finding keeps its identity while the rule still reports it. Two files with the same or a similar name keep theirs when all files of a name move together. What matches nothing in its file is compared with the old breaches that no file has any more: the rule, every word of the command and its function have to be the same. Names, whole-file findings and lines of C++ are not followed to another file: the function around a line of C++ is not read, and an equal short line can be new. |
| What identifies a CMake command? | Its name, function and the operands below. Indentation, line wrapping and movement within the same function preserve its identity. |
| What does it read? | The lists and rule settings, the inventory of paths, and changed source files. It reconstructs the old text from the patch in memory and reports the number of changed source files opened. |
| Skipped tests and findings of the sanitizers? | [`may-skip.tsv`](../../../tests/may-skip.tsv) and [`memory-ignored.txt`](../../../cmake/settings/memory-ignored.txt) are not held against the state before yet |
| Who guards the guard? | [`no-way-round.cpp`](../../../tools/project-rules/families/build/no-way-round.cpp) checks the presence of each guarded file, the ban in each refusal and the unconditional call to the comparison. |

The check fetches during configure only if Git reports a shallow checkout and the comparison commit is missing. It prints one status line and asks the checkout's remote for the checked-out SHA with `--deepen=1`. This extends the shallow boundary by one generation. For a depth-one merge, Git can bring both parents and their tree objects. The comparison uses the first parent. The request fetches no tags or submodules and does not update remote-tracking branches. Configures sharing Git's object store wait for the same lock and check again before starting a fetch. [Git fetch](https://git-scm.com/docs/git-fetch/2.98.0), [actions/checkout v7.0.1](https://github.com/actions/checkout/tree/3d3c42e5aac5ba805825da76410c181273ba90b1#checkout-head).

History recovery starts no fetch when Git reports complete history or when the comparison commit is already present. A complete local clone can run this check offline. A partial clone can still ask Git for missing trees or blobs when reading history. A shallow checkout that needs history can use a reachable local remote. If the remote cannot supply the commit, configure stops with Git's diagnostic and asks for a checkout that has the comparison history. Git does not prompt in the terminal during the fetch.

| Kind of breach | Identifying operands |
|---|---|
| File length, header or missing `include_guard` | File and rule. The current rule still enforces the allowance count. |
| Computed path | The exact path operand that resolution could not identify. |
| Names that are the same or begin alike | Both names, each followed through the move of its files. |
| Constant at file level | The constant's name for assignments and known list operations. Unclassified constant commands keep their full words. |
| Target declaration | The target's name. |
| Custom command | Its target and event or its outputs, and the programs or scripts it starts. |
| File writes and configuration | The output path. `configure_file` also identifies its input. |
| Process | The executable and script or command operand of each stage, or the expression that supplies the command. |
| Other CMake commands | Words in order, including whether they are quoted. |

## Form of a file

| Kind | Where | It may |
|---|---|---|
| orchestrator | root `CMakeLists.txt` | order the layers and choose the platform path |
| entry | other `CMakeLists.txt`, `CMakePresets.json`, toolchain files, workflows, containers, `scfa` | what CMake, GitHub or the shell asks of its first line, then calls; each has its row with owner and layer |
| module | every layer | define functions; guard in its first line |
| table | `settings/`, `tests/` | rows |
| script | every layer | run with `-P`, with its inputs named in its head |

What a library's own configure wrote lies in `deps/<library>/generated/` and keeps the names and the form of that library.

| Part | Rule |
|---|---|
| Name | lower case with hyphens, its duty: [every name is specific](../../rules/every-name-is-specific.md); the folder says the layer: [folders have many levels](../../rules/folders-have-many-levels.md) |
| Head | licence, one sentence on its duty, link to its section here |
| Functions | `scfa_` for others, `_scfa_` inside; the variable for the result first |
| Constants | from a function, never a variable at file level |
| Length | 400 lines; the longer ones of today in a list that only gets shorter |
