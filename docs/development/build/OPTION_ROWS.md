# Build: a row for each option

Why each option of each build tool is on, off or forbidden, how that is shown, and what stops a build that goes round it.
The whole: [README.md](README.md). The rows: [`cmake/settings`](../../../cmake/settings).

## What it is for

A reader finds for every option of a build tool our verdict, its reason, its proof and its manual, also for what was
refused. Build and documents take it from one row. It must never show a guess as a fact.

## How it works

```mermaid
flowchart LR
  R["rows in cmake/settings"] --> C["configure: each field, each proof against its options"]
  C --> B["options of the targets"]
  B --> G["gate: finished commands against the rows"]
  R --> M["pull request: rows against those of the merge base"]
  R --> P["a page for each tool"]
  P --> F["first job of a pull request: page as its rows give it"]
  H["help of the pinned tools"] --> U["options that no row names"]
  R --> U
```

1. A row is one decision: options that are taken or refused apart have rows apart. It says verdict, answer of each system, reason, manual and proofs. The configure stops at a field that is missing, empty
   or a placeholder word, and at a proof whose options are no longer those of the row. That a page of `SEEN` is there is asked
   by the gate of each build and by the first job of a pull request, which have the whole repository.
2. Targets get their options from the rows alone. The gate reads the finished commands of our targets, so it does not matter
   which preset, toolchain, variable or environment put an option there: one that neither a row nor the list of what CMake
   itself writes knows stops, and so does one that a row refuses or forbids.
3. What a tool reads from a file of its own, as clang-tidy its checks and a test preset the options of the sanitizers, is
   compared with the rows in the first job of a pull request ([`tool-files.cmake`](../../../cmake/launch/tool-files.cmake)).
   Files in which a computer keeps options for clang are not read at all: each configure plants one that would stop the
   compiler ([`try-file-of-this-computer.cmake`](../../../cmake/options/try-file-of-this-computer.cmake)).
4. The pages are made from the rows, by one command. The first job of a pull request only reads: it makes the
   text again and compares it with each page, and with the list of pages.
5. The first job of a pull request holds the rows against those of the merge base: a proof that was new when its options were
   not, an option that came or changed without a proof, a row that went away without a verdict, each stops.
6. The options that the pinned tools name in their own help are held against the rows. What no row names is listed.
7. Each configure tries the options on small files and looks at the program that comes out: a virtual call with one target
   is direct, a call into the C++ library is not, as its other classes lie in the finished library where no linker looks
   ([`try-settings.cmake`](../../../cmake/options/try-settings.cmake)).

## A row

```cmake
scfa_setting(<name> <verdict> <kind> "<what it does>"
  FOR <who gets it> WHEN <switches> UNLESS <switches>
  WHY "<why this and not the other way>"
  MANUAL "<manual>/<page>#<section>"
  GUARD <file that fails when the option takes no hold>
  PROOF LINUX+X64 OF <digest> WITH "llvm <release>" ON <day>
    GIVES "<what was seen, with its number>" NOT "<what was looked for and not seen, or what it costs>" SEEN "<page>"
  UNPROVED WINDOWS ANDROID BECAUSE "<what is missing to know it>"
  WINDOWS <option> LINUX <option> MACOS "-- <reason> (<where that was seen>)" ANDROID <option>)
```

| Field | It says | Stops when |
|---|---|---|
| verdict | `TAKEN`; `REFUSED`: tried, and worse; `UNDECIDED`: tried or read, and the trial could not show it. What is forbidden in every build is a row of `scfa_never`, `FORBIDDEN` by that | it is none of them |
| kind | the tool that reads it: `compile`, `link`, `archive`, `cache`, `build`, `test`, `sanitizer`, `lint` | unknown |
| what it does | in words, for a person | empty |
| `WHY` | the reason of the choice | empty, a placeholder word, or what it does said again |
| `MANUAL` | page of the pinned release, by the name of a manual (`scfa_manual`), so that a raise moves every link | no such manual, no section; the look at links finds no such page or section |
| `GUARD` | what shows that it works. Without it the page says "only that the option is there" | the file is not there |
| `PROOF` | for which places, of which options, by which release (`unknown` when nobody wrote it down), when, what it gives and does not give, where to read it | a part is missing; the digest is not that of the options; the page is not there |
| `UNPROVED` | for which places nothing is shown, and what is missing | without words; a place has neither this nor `PROOF`, or both |
| `AGAIN` | what has to change before another try | missing in `REFUSED` and `UNDECIDED` |
| the answers | the option of each system, or `-- ` with its reason and, in brackets at its end, where that was seen | a system without either; in `fast.cmake` and `x87.cmake` a reason without its source. Elsewhere the page lists such a reason, and a new one stops |

A field stands once, in any order, before the answers. `PROOF` and `UNPROVED` may stand several times; the first ends with
`SEEN` and its page, the second with `BECAUSE` and its text, so the places in them are never taken for answers. A row of
`scfa_never` has `MANUAL` and `PROOF` or `UNPROVED` as well; what its option would do is the reason.

A Windows LLVM proof records the measured compiler, ABI, C runtime, MinGW-w64 and LLVM source releases in `WITH`.
The generated pages show the result as historical when its stack differs from the current tool pins or the proof omits its stack.

An option that a tool reads only from a file of its own (`CMakePresets.json`, `.clang-tidy`) has its value in the row. That file
is made from the rows, or a check compares its key with the row; a key there without a row stops.

## The proof and its options

The digest is made of the kind, the fields `FOR`, `WHEN`, `UNLESS`, `LANGUAGES`, `BY` in one order, and each option of the row
that can hold in the places of the proof, in its own order. The words of a reason are not in it. So an option that is added, changed, or given to others stops with the old proof, and one of
another system does not. The message says what is needed: a new proof, or `UNPROVED`.

**The release is beside the digest, not in it.** After a raise nothing stops: page and list name each proof of an older
release, and the pull request of the raise goes through them.

**`SEEN` is a page that stays:** a section of our documents, a line in a tagged source, a page of the maker. A link to a run is
refused, as its log is deleted after some weeks.

**What is unproved is shown and cannot grow.** Page and list name it. Against the merge base an option that is new, changed or
had a proof needs a proof; only what was unproved there may stay so.

## Forms compared

100 rows with ten fields, CMake of [`tools.cmake`](../../../cmake/settings/tools.cmake), Apple M4, median of three, as a script:

| Form | Read and checked | Missing field | Reasons beside the options | Decision |
|---|---|---|---|---|
| **fields in the CMake rows** | 6 ms | the reader stops, file and line named | yes | taken |
| JSON with a schema | 20 ms (`string(JSON ARRAY_SPLIT)`; 80 ms entry by entry) | CMake has no command for schemas: a reader of our own or one more tool | no comments, no lists over several lines | refused: slower, and a second language |
| comments of a fixed form | not measured: each file read again as text | only a second reader sees them; CMake skips them | yes | refused: the build does not know what it does not read |

How others do it, read in their sources:

| Project | Form | What we take | What it lacks |
|---|---|---|---|
| [Bazel](https://github.com/bazelbuild/bazel/blob/master/src/main/java/com/google/devtools/common/options/Option.java) | fields of the declaration itself; `documentationCategory` and `effectTags` have no default, so Java compiles no option without them | fields in the declaration; what is missing cannot be built | why, proof |
| [LLVM](https://github.com/llvm/llvm-project/blob/main/clang/docs/InternalsManual.md) | `HelpText` in the TableGen record; help and reference page are made from it | pages from the record | a record without text passes |
| [GN](https://gn.googlesource.com/gn/+/main/docs/reference.md) | the comment before the declaration, shown by `gn args --list` | the same words for builder and reader | nobody checks the comment |
| [Chromium's flags](https://chromium.googlesource.com/chromium/src/+/main/chrome/browser/flag-metadata.json) | JSON with owner and end, held against the flags by a test; it needs comments all the same, so it is JSON5 | an end for what is not decided: `AGAIN` | why, proof |
| [Meson](https://mesonbuild.com/Build-options.html) | `description` in the call | - | a call without it passes |

None of them records what was tried and refused.

## What nobody has looked at

Each tool is asked for its options once for each raise, by
[`known-options.cmake`](../../../cmake/options/known-options.cmake), which also tells what came, changed and went.
[`known`](../../reference/build-options/known) holds the names, each with a digest of its text in the help, and
[not-looked-at.md](../../reference/build-options/not-looked-at.md) those that no row names, forbids or leaves to others.

A list of an older release than [`tools.cmake`](../../../cmake/settings/tools.cmake) names stops the check of the pages, so
that a raise cannot go out before somebody has seen what is new.

After a raise, the manuals too: [`check-manuals.cmake`](../../../cmake/options/check-manuals.cmake) reads each page that a
row names and stops when the page or its section is gone.

## Decisions

| Decision | Why | Refused | Guard |
|---|---|---|---|
| Verdict is the second word of the row | taken or refused is one word of a change, and all rows have one form | a function for each verdict: the same option in two lists | planted rows |
| Digest of the options, in the proof | a proof is of these options, not of a name | the options written again in the proof: a second place | a planted changed option |
| Fields are checked in each configure, pages only when a row changed | the first costs milliseconds, the second reads and writes files | a stamp for both: one more state that can be wrong | the time of the reader, in the record |
| What is not known is said, and compared with the merge base | an invented proof is worse than none | stopping at each unproved row: it would be filled with guesses; a number of them: it is raised, or one is exchanged for another | planted: a new, a changed and a once proved option |
| A raise stops nothing | a raise for a vulnerability cannot wait for each trial; recorded games are its condition | the release in the digest: all rows at once would lose their proof | page and list name the release of each proof |
| Rows stop only in the reader's own trial without an end | faults are planted into the reader; a build could switch its stops off with the same variable | `SCFA_PLANTING` read in a configure | planted: the variable given to a configure |

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| A person can write a digest and a proof without a trial | a false fact | the page of `SEEN` has to exist; the review reads it |
| An option can work otherwise beside another changed one | the proof of a row is of an older neighbour | recorded games for each change of what the simulation computes |
| A placeholder as `<profile>` stands for a file whose content is not in the digest | a new profile keeps the old proof | [`released.cmake`](../../../cmake/settings/released.cmake) asks for games with it |
| A proof names system and architecture, and may name processor and mode; the others of that pair count as proved with it | an option works otherwise on another processor | the page says which one it was |
| Libraries come with options of their own | one of them is in no row | what is forbidden, and what needs a row, is looked for in their commands too |
| Targets of tests get options of the linker by `LINK_OPTIONS` in [`render.cmake`](../../../cmake/tests/render.cmake) | the option has no reason in a row | the gate refuses one that no row knows |
| `check-manuals.cmake` runs by hand only: a server that is away for a minute says nothing about a change | a link leads nowhere until the next raise | [How to change it](#how-to-change-it) |
| clang-format, the options of the launcher's own program and those of the machines on GitHub have no rows | their reasons stand beside them, not here | their files |
| The help of a tool does not name all that it reads | an option that nobody has looked at is not in the list | the manual of each row |

## How to change it

1. An option: change its answer; the configure names the proofs that no longer hold. Try it, write the page of the trial, put
   in the new proof.
2. A refused option: its `AGAIN` has come true. Try it, then change the verdict with the proof.
3. A raise of a tool: `known-options.cmake` with the new program, `check-manuals.cmake`, then the pages, and a look at each
   option that came or changed.
4. A field: the reader, its planted fault, the page, this table, in one commit.
