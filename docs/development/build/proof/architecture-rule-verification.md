# Verifying architecture rules with Architecture Guard

What shows that a rule of [the project rules](../../../../tools/project-rules) refuses what it has to, and how the check on
the compiled simulation works. The rules themselves are in [CHECKS.md](../CHECKS.md).

## Where each part is proven

`scfa check` judges the files of the checkout, on each system. Everything below runs in CTest under the label `Launch`:

```sh
cmake --build --preset <preset> --target scfa_launch_tests
ctest --test-dir build/<preset> -L '^Launch$' --output-on-failure
```

| Test | What it must distinguish |
| --- | --- |
| [Planted faults of each rule](../../../../tools/project-rules/families/inputs/registry.cpp) | An allowed sample, and a refusal at the right line. Each start of the program after a change of a rule asks for them. |
| [Saved verdict](../../../../tests/launch/project-rules/SavedVerdictTests.cpp) | A failure that is told again without a judgement, from one that would be lost. |
| [Only what changed](../../../../tests/launch/findings-kept-between-checks.cmake) | The verdict on changed files alone, and the same verdict on all of them, with the count of files read. |
| [List of commands](../../../../tests/launch/simulation-includes/configured-commands/ReadNinjaCompileCommandsTests.cpp) | Lists with one meaning, and lists that can be read in two ways or not at all. |
| [Record of the commands](../../../../tests/launch/simulation-includes/configured-commands) | The one command behind each object, and a missing, doubled, foreign or mixed-up one. |
| [Files read by the compiler](../../../../tests/launch/simulation-includes/files-read-by-compiler) | A clean build of a small game, and one with a closed file behind a line, two headers, the precompiled header or the assembler file. |
| [Capture never waits](../../../../tests/launch/input-module/capture-never-waits) | Code that reads the mouse, and each way in which it could wait, by what the build was configured with. |

A rule or test whose code is not in the checkout yet stays registered. It says `A rule is off: ...` with the file that it waits
for, and it counts from the day on which that file is there.

## What the simulation was compiled with

The rule on `#include` lines sees a line. A closed file can also come in through a header of a header, the precompiled header
or a forced include, and then only the compiler knows. So each build looks at what the compiler has read before it links a
program: [`cmake/engine/gates/simulation-includes`](../../../../cmake/engine/gates/simulation-includes).

| Step | Reads | Runs again when |
| --- | --- | --- |
| `scfa_simulation_commands` | The commands of Ninja, the sources and the objects of the simulation, as configured | The build files change |
| `scfa_simulation_includes_gate` | The dependency log of Ninja and that record | An object of the simulation or a command changes |

[One program](../../../../tools/project-rules/adapters/simulation-includes) does both. The build makes it for the computer that
builds, so a build for Windows or Android on another system has the check too. It opens no source and starts no compiler. It
stops when an object is newer than its entry in the log, when the log is cut off or missing, and when a command compiles
another source or writes another object than the configured one.

On Linux, macOS and Android the simulation has objects of its own. On Windows it is cut out of the whole engine, so there the
objects of the client are left out and its precompiled header is looked at, which both share. The closed folders stand in
[closed-folders-gate.cmake](../../../../cmake/engine/gates/simulation-includes/files-read-by-compiler/closed-folders-gate.cmake).

`--graph <file>` writes the files behind each object and the objects behind each file, as a
[record of its own](../../../../tools/project-rules/adapters/simulation-includes/compiled-files/simulation-file-readers.fbs).
The tests read it; no build does.

### The record of the commands

The first step hands the second one a
[FlatBuffers record](../../../../tools/project-rules/adapters/simulation-includes/configured-commands/recorded-compile-commands.fbs):
its version, its target and one row for each object. The whole record is verified before its first field is read. One
that is missing, cut, broken, without rows, of another version, target or format stops the build. The same commands give
the same bytes, so nothing behind an unchanged record runs again.
[The step that makes its C++](../../../../cmake/deps/flatbuffers/record-schema.cmake) is shared with the benchmark.

### Ninja's list of commands

Ninja answers in JSON: one row for each step that compiles, with its directory, command, file and output.
[One border](../../../../tools/project-rules/adapters/simulation-includes/configured-commands/read-ninja-compile-commands.cpp)
reads it with the JSON parser of FlatBuffers, and holds each row against these four texts:

| Refused | By |
| --- | --- |
| A comma, colon, bracket or quote that is missing or too many; a word or escape that JSON does not have, such as `True` or `\q` | The parser |
| Bytes that are no UTF-8, half a surrogate pair, a bare control character, more than 64 levels | The parser |
| A name that one row says twice, also with an escape or with `null` in one of the two | The parser |
| Text behind the list | The border |
| A row without one of the four texts, with another name, or with a value that is no text | The border |
| A zero byte in one of the four texts | The border |

The parser takes a few spellings that JSON does not have and Ninja does not write: single quotes, `\x41`, C++ comments, a
byte order mark at the start, and a zero byte in a name, which ends the name there. Each is read in one way only.

The parser reads the list without a schema. With one, it takes a name twice when one of the two is `null`, and a row
without its names, as a bare list of values.

### What it does not see

- The directive `.include` of an assembler file. The compiler does not report it. `#include` in such a file is seen.
- A build with another generator than Ninja, as only Ninja keeps what the compiler has read. The configure says so.

## Adding a rule

1. Name the property that every file or build must have, and the cheapest facts that decide it.
2. Take these facts from a reader that is there. A second reader of the same thing is refused.
3. Give the definition its planted faults and its clean samples, beside the judgement.
4. Add its row to [rules.cmake](../../../../cmake/settings/rules.cmake) with the reason, and its section to
   [CHECKS.md](../CHECKS.md).
5. When the facts are kept between runs, plant the fault, its cure and the deleted file in
   [findings-kept-between-checks.cmake](../../../../tests/launch/findings-kept-between-checks.cmake).
