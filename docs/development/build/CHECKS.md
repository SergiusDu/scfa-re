# Build: checks

What stops a build, where each check stands, which ways of CMake are over, and the form of a file. The whole: [README.md](README.md).

## Checks

| Home | It sees | Cannot see | When |
|---|---|---|---|
| **CMake** | unset variables, old commands, options of a whole folder; unused arguments, asked for by presets and by `scfa`; all of them end the configure | what is never run | each configure |
| **targets** (phase 5) | targets, their marks and links | finished commands | each configure |
| **gate** (phase 7) | finished commands of compiler, archiver, linker | what tests do | a plan that changed |
| **text** | every file, for all systems at once | what a variable holds | at the start of each configure, which only a changed file of the build brings about; the first job of a pull request |
| **run** | what really ran | what nobody started | workflows |

| Between | Check | Home | Planted faults |
|---|---|---|---|
| all | a file without owner; an unknown folder; an entry file that does what its kind may not | text | a loose file, one of another kind, a link, each kind of entry |
| all | a source that lies in no folder for sources | text | one beside the folders of `src/`, `tests/`, `tools/`, in the root, in a new folder |
| all | a use that goes upwards; a path that is not written out | text | an include, a script, a computed path |
| all | a target or a made file that takes one of a layer above | targets | each |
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
- **That program hangs on nothing that it checks.** The configure makes it by itself, as the launcher of compiles today:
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
| a test that ctest leaves out by a number or a word of its own (`SKIP_RETURN_CODE`, `DISABLED`) | it prints `skipped: <why>`, and [`skipped.txt`](../../../tests/skipped.txt) has its reason. A program that a check starts by itself is asked too, on Android's processors as well | text, `scfa check` |
| list of files by pattern | rows; a pattern with `CONFIGURE_DEPENDS`, so that a new file is seen; a library's files change with its digest alone | text |
| links without `PRIVATE`, `PUBLIC` or `INTERFACE` | with it | text |
| building all tests for one | `test_prep/<test>` | text |

**Not old:** `if("${x}" STREQUAL ...)` with its quotes. Without them a variable that nobody has set is compared by its own
name, without a word: `if(x MATCHES "x")` is true. With them the configure stops.

The files of a library are not ours: `deps/` alone relaxes the diagnostics around them (`block(SCOPE_FOR DIAGNOSTICS)`).
The same line in a file of ours still stops, which a planted fault shows.

## What each stage lets pass

Each stage stops at whatever is doubtful ([rule](../../rules/every-stage-is-as-strict-as-it-can-be.md)). What it still lets
pass, and why:

| Stage | Stops at | Lets pass, and nobody is told | Why, or what finds it |
|---|---|---|---|
| configure | each warning of CMake, a plain `message(WARNING)` of a library too: CMake ends well after it, and the first step of the build refuses such a plan (`plan-warned`); deprecated ways, variables that nobody set, arguments that nobody reads | a line that this system or mode does not run | `scfa check build-settings` configures each preset and each mode on each system |
| compiler, our code | each warning of `-Wall -Wextra`, `/W3 -Wextra` on Windows | the warnings that [`strict.cmake`](../../../cmake/settings/strict.cmake) takes away by name | each has its reason there |
| compiler, others' code | errors | their warnings | theirs to mend; their headers are the system's for us |
| archiver | errors | its warnings: it has no option that makes one an error | the linker reads each archive and stops |
| linker | each warning | that a library was named twice, on macOS | it changes nothing |
| programs that a build runs | each status but the ones that its call names | what a program only prints | the call says how its end is judged: `scfa_run`, `scfa_ask` |
| tests | a failure, no test at all, a skipped test without a reason | a test that is skipped with its reason in [`skipped.txt`](../../../tests/skipped.txt); one that is named `DISABLED_` | the list says where the skipped one runs; a disabled one stands for a fault that is known, with its words beside it |
| tests, by system | on Linux every test of the engine, on ARM64 those of the math | on macOS and Windows a fault of the engine that only they have: GitHub runs a few tests there | `scfa test dev` on a computer with that system |
| tests, by form | on Android and 32-bit Windows the math and the simulation of the released form, on real processors | a fault that only `dev` has there | nobody plays that form; both keep the same rows of [`exact.cmake`](../../../cmake/settings/exact.cmake), which every configure compares with its commands |
| scripts, workflows | each finding of the linters, at their strictest | the files of [`not-clean.txt`](../../../cmake/launch/linters/not-clean.txt), for the one linter that stands beside each | from before the linters; a file that is changed leaves the list |
| documents | a command that is not there, a build by hand where a command does it, a link to a file or heading that is gone | a sentence that is no longer true | the review |
| a workflow's job | each of the above, by the same `scfa check` | a job that a path filter does not start | `ActionsCacheRules.WhatABuildReadsIsInItsFilter` compares each filter with what the job reads |

## Newer versions

A newer release of a tool or library stops nothing. It becomes work that somebody owns:

1. The nightly look at versions finds it and makes one issue for that release: what is new, from the makers' own notes,
   as a list to go through, and the vulnerabilities that it closes.
2. The issue is assigned to the two who answer for the build, the row `scfa_answer_for_build` of
   [`owners.cmake`](../../../cmake/settings/owners.cmake). Its text names nobody else.
3. The pull request that raises the version goes through the list: taken and where, or not taken and why.
4. The issue closes when each line has its answer. What was taken gets its row in [Old ways](#old-ways): what it replaces
   is refused from then on.

## Form of a file

| Kind | Where | It may |
|---|---|---|
| entry | `CMakeLists.txt`, `CMakePresets.json`, toolchain files, workflows, containers, `scfa` | what CMake, GitHub or the shell asks of its first line, then calls; each has its row with owner and layer |
| module | every layer | define functions; guard in its first line |
| table | `settings/`, `tests/` | rows |
| script | every layer | run with `-P`, with its inputs named in its head |

What a library's own configure wrote lies in `deps/<library>/generated/` and keeps the names and the form of that library.

| Part | Rule |
|---|---|
| Name | lower case with hyphens, its duty; the folder says the layer |
| Head | licence, one sentence on its duty, link to its section here |
| Functions | `scfa_` for others, `_scfa_` inside; the variable for the result first |
| Constants | from a function, never a variable at file level |
| Length | 400 lines; the longer ones of today in a list that only gets shorter |
