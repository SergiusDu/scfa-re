# Architecture of the build

How the project's CMake is cut into layers, what runs when, what marks each step carries, and what checks all of it. How
to build: [BUILDING.md](../BUILDING.md).

## What it is for

One description builds the same simulation on every system. It is fast, says at once what is wrong with itself, and can
explain each step afterwards. It never goes on after a fault in silence and never does a piece of work twice.

| Question | Section |
|---|---|
| Where does a fact stand? | [One source](#one-source) |
| Where does it run? | [One way, everywhere](#one-way-everywhere) |
| Who may use whom? | [Layers](#layers) |
| What runs when? | [Phases](#phases) |
| What does each thing say about itself? | [Marks](MARKS_AND_RECORD.md#marks) |
| What is recorded, and what can one ask? | [Record](MARKS_AND_RECORD.md#record) |
| How does each operation prove that it happened? | [Receipt of each operation](receipt-of-each-operation.md) |
| What is built? | [One description](description/one-description-of-what-is-built.md) |
| What waits for what, and what does a change start? | [The graph of the work](order/graph-of-build-work.md) |
| What does a machine need before anything starts? | [The start on a bare machine](order/start-on-a-bare-machine.md) |
| Which check holds which border? | [Checks](CHECKS.md#checks) |
| How is the program of the checks built? | [The checker and its ports](checker/ports-of-architecture-guard.md) |
| Which languages may the project use, and what happens to the others? | [Which languages the project is written in](checker/which-languages-the-project-is-written-in.md) |
| Which runs prove a change, and which are needless? | [What proves a change](proof/what-proves-a-change-of-the-build.md) |
| Does every system check the same? | [The same checks on every system](proof/the-same-checks-on-every-system.md) |
| With what is each system's game made, and on which computer? | [One stack](stack/one-stack-on-every-system.md) |
| What keeps the checks fast? | [No way back to slow checks](proof/no-way-back-to-slow-checks.md) |

**Only the newest CMake:** the least version is the released one of [`tools.cmake`](../../../cmake/settings/tools.cmake), and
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
| limits | `limits.cmake` | checks |
| what may break a rule still, and until when | `exceptions.cmake` | checks, faults |
| rules: name, border, home, reason | `rules.cmake` | checks, faults, this page |
| what each function of `base/` has to be told, and the command that it stands for | `marks.cmake` | the functions, checks |
| who answers for what | `owners.cmake` | issues for new versions, `CODEOWNERS` |

- **What can be made from a row is made from it, never kept by hand:** presets, lists of jobs, `CODEOWNERS`, tables of the
  documents. A made file says of which row it is, and a check makes it anew and compares.
- **Only `settings/` is written by people.** A file made from rows may hold their values: it names its rows, and is refused
  when it is not byte for byte what they give.
- **A fact said a second time is refused:** a version, digest, address or option outside `settings/`, in any file that git
  knows, a workflow, script, container or document too.
- **A row says all of itself:** value, reason, source, for which systems, since when. A row that nobody reads is refused.
- A person changes a fact for one build only by the command, and the record says so.

Exceptions are rows too, the only place where a rule may be broken:

```cmake
scfa_exception(path-computed FILE cmake/base/files/lock.cmake USES path=1
  BECAUSE "the caller of the lock passes the script path"
  ENDS "when the call names that script directly")
```

A rule asks the rows and knows no file of today by itself. A row without `BECAUSE` or `ENDS`, and one that nothing breaks
any more, stop. A whole-rule row with `UNTIL` can pause other checks until that day. Each build reports the pause.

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

### Forms

A form is a mode of [`modes.cmake`](../../../cmake/settings/modes.cmake). A preset, a command and a workflow name one and set
no option of their own.

| Form | For | Inside |
|---|---|---|
| `dev`, the default of a configure that names none | an edit, all C++ tests, each check of a pull request that is not about the game that people get | the options of a release for the simulation, and lines for a crash report; no profile, no optimization across files |
| `release`: `PLAY` here, `RELEASE` in a package | playing, recorded games, what people get, and the checks of just that | all optimizations |
| `debug` | one fault, step by step | no optimization |
| `memory`, `races`, `coverage`, `perf`, `profile` | what its name says | what that search needs |

- A warning stops each of them.
- A test that crashes names the function on each system, with the engine in it or without:
  [`FatalSignals.cpp`](../../../src/platform/posix/FatalSignals.cpp),
  [`FaultStack.cpp`](../../../src/platform/windows/FaultStack.cpp).
- The files and lines for that take the build folder on Linux from 1.9 to 3.1 GB, and to 4.7 GB without the packing. A build
  that takes nothing from the cache lasts 7 % longer than without them (rows `line-tables` and `line-tables-packed` of
  [`diagnose.cmake`](../../../cmake/settings/diagnose.cmake)).
- An object of `dev` that one computer has compiled serves another one: [compiler cache](../../reference/SWITCHES.md#compiler-cache).
- One object of the tests knows the checkout's folder, [`Checkout.cpp`](../../../tests/checkout/Checkout.cpp). A row that gives
  a folder to each of its files stops with `folder-in-test`.
- An older name stops and says the new one: `scfa_mode_was` for a mode, `scfa_was` in
  [`parts.cmake`](../../../cmake/settings/parts.cmake) for a word of `scfa`.
- Guards: `OptimizeRules.EachFormStopsAtAWarning`, `OptimizeRules.ChecksBuildTheDailyOrTheReleasedForm`,
  `OptimizeRules.ThePresetsNameAModeAndNoSwitch`.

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
| `engine/` | the engine's objects and what is made to compile them | `objects/`, `made/` (build info), `x87/`, `order/` of initializers, `archive/`, `links/` (the system's libraries that go with the objects) | link a program |
| `assets/` | files that the game reads when it runs: textures, fonts, Lua | one file for each | compile |
| `programs/` | what somebody starts, and its packing | one file for each program; `pack/` | compile an engine source again |
| `tests/` | the table of tests | one file for each part of the engine | hold a test's logic |
| `launch/` | the command `scfa`, the workflows' steps, showing the record | `commands/`, `checks/`, `linters/`, `systems/`, `release/`, `report/` | hold what a plain build needs |

Files that serve two layers are cut before they move:

| File | Goes into |
|---|---|
| `cmake/options/compile/compiler-cache.cmake` | `options/names`, `options/start` |
| `cmake/base/tools/versions.cmake`, `cmake/base/tools/updates.cmake` | judging a tool: `base/tools`; looking for a newer one: `launch` |
| `cmake/launch/check-presets.cmake` | `launch/checks` |

- **The path of a use is written out:** folder of the layer and name of the file. A path that a variable makes is refused, so
  the text shows every use.
- **On Windows one folder makes the engine's objects and the programs that link them,**
  [`src/CMakeLists.txt`](../../../src/CMakeLists.txt): in CMake the names of objects, the settings of single files and the
  steps behind made files hold in the folder that declares them. It only calls the layers, in their order.
- **Every file has one owner:** each file that git knows under `cmake/`, of any kind, and each build file outside it.
- **Calls obey the same order.** The text check reads function and macro definitions and follows literal
  `cmake_language(CALL|EVAL|DEFER)` dispatch. A computed call names its possible commands in an owner row and
  checks the selected command before it runs.
- **Targets obey the same order.** The text check reads literal names, locally assigned literal values, and names
  whose literal prefix identifies their owner. It checks written target references even on platforms that skip them.
  Configure checks the finished target properties and the products declared by marked steps. The plan gate then
  reads that configure's codemodel for evaluated link, compile, object and order dependencies before a build or test.
  Global property families have an owning file. Other layers read them through that file's functions.
- **One writer owns a global property.** A second file calls that writer or uses a property for its own meaning.
- **The root has the orchestrator role.** It may call every layer. It orders configure, with a comment beside
  differences between systems. Modules of the owning layers hold the work.
- A whole-rule exception cannot turn off a layer or owner check.
- **A check lies in the layer that it guards;** one between two layers lies in the upper one.

### Windows C runtime ownership

The [inventory reader](../../../cmake/deps/cxx-library/windows-crt-inventory.cmake) requires a provider group,
a reason and an explicit simulation reach for each symbol before the runtime is built or imports are checked.
The [inventory fixture](../../../tests/windows/crt/inventory-rows.cmake) exercises each required field.
The [import fixture](../../../tests/windows/crt/providers/prove-crt-dll-families.cmake) checks that debug UCRT,
Microsoft VCRuntime and Microsoft C++ runtime imports each require ownership in the same inventory.

The [CRT inventory](../../../cmake/deps/cxx-library/windows-crt-symbols.cmake) records every distinct name in the
baseline LLVM headless UCRT import tables and the additional imports observed in the replay and probe links.
The headless baseline has 194 x64 names and 190 x86 names, with 192 x86 slots because
`_fileno` and `_stricmp` each occur twice. The union has 197 names. The architecture and API-set group describe
the observed baseline. Each row gives the required provider and names the programs and architectures that may import it.
The recorded pre-overlay headless baseline has its own scope.

| Provider | x64 | x86 | Union | Ownership |
|---|---:|---:|---:|---|
| LLVM libc | 16 | 16 | 16 | Memory and string operations with defined byte and offset results |
| Windows UCRT | 178 | 174 | 181 | Remaining headless names, including implementation-dependent results |
| Engine | 0 | 0 | 0 | Owns simulation math and Lua number policy outside these import names |
| compiler-rt | 0 | 0 | 0 | Supplies compiler-generated builtins outside this inventory |
| MinGW-w64 static objects | 0 | 0 | 0 | Supply startup code and wrappers that can themselves import UCRT |

The [Windows runtime recipe](../../../cmake/deps/cxx-library/make-once-for-windows.cmake) builds an LLVM libc overlay
alongside libc++ from the [single pinned LLVM source row](../../../cmake/settings/tools.cmake). Its
[`LIBC_CONFIG_PATH` entrypoint configuration](../../../cmake/deps/cxx-library/windows-libc-overlay.cmake) comes from
the inventory. The archive contains machine code and ThinLTO bitcode. The
[COFF i386 patch](../../../cmake/deps/cxx-library/patches/windows-x86-libc-exports.patch) places the leading underscore
on the public assembler labels. The overlay uses LLVM's Apache-2.0 license with LLVM exceptions.

COFF LLD's early scan recognizes raw bitcode in lazy archives. It missed a fat `memmove` object in the Windows
configure probe when the backend introduced a call during ThinLTO. The [late libcall row](../../../cmake/settings/fast.cmake)
roots `memcpy`, `memmove`, and `memset` before the backend. Explicit references select the other archive members.
With the expanded overlay, whole-archive selection in the x64 freestanding settings link pulled in references to
`__stack_chk_fail` and `__stack_chk_guard`, although the probe called none of the new members.

#### Windows CRT link controls

The [shipped-program declaration](../../../cmake/programs/properties/shipped-program.cmake) checks each Windows
executable's inventory scope during configure and attaches the import check to its link. A [configure fixture](../../../tests/windows/crt/program-coverage.cmake)
declares a new executable without a scope and requires the configure diagnostic before any target is created.

The Windows client rows name the CRT-owned process state, file descriptors, streams and environment operations that
the game, MinGW and FFmpeg use. Each row names the programs where that import was observed. Changing an entry that
feeds file selection or network input requires checking the observable input as well as the function result.

The x86 whole-archive freestanding control linked, as did the configure probe with only the three roots. Both production
test links pass the CRT import gate with the targeted roots on each architecture. The link map supplies the GNU stack
protector symbols and the address ranges used to name import callers. The [caller reader](../../../cmake/programs/properties/windows-crt-callers.cmake)
runs only on a rejected image. It matches branch destinations to import slots, including calls through linker-generated
import thunks. The [import plant](../../../tests/windows/crt/WindowsCrtImportPlant.cpp) checks the external-debug layout
and the CRT gate reports `CallUnlistedCrt` and `_getpid` with the COFF symbol table stripped.

| Candidate | Evidence and boundary |
|---|---|
| LLVM libc overlay | Its upstream Windows configuration and entrypoint targets supply the selected byte operations. Fat LTO objects let the ordinary linker and the optimizing linker use the same implementation. |
| MinGW-w64 static objects | Keep the existing startup ABI. Its import stubs still resolve to the installed UCRT and therefore cannot pin an imported implementation. |
| Microsoft's static CRT | The baseline Microsoft binaries have zero UCRT imports. Adopting its SDK archives would require proof of compatibility with the selected MinGW startup, TLS, exception, stream and heap ABIs. |
| Engine implementations | Preserve the existing retail math and simulation text owners. A second implementation of these byte operations would add a maintenance owner. |

| Remaining Windows ownership | Reason and evidence needed to close it |
|---|---|
| Byte, narrow and wide text | Copy and search candidates need per-function buffer and return-value checks. Comparison functions specify the sign of a nonzero result. Verify callers never observe the magnitude before changing the provider. Secure variants require the same failure writes and invalid-parameter behavior. |
| Locale, collation and multibyte conversions | UCRT and MinGW headers mediate process and thread locale. Pin simulation locale and collation at their owners, then compare the retail byte classes, code pages and ordering. |
| Math and floating-point startup | Preserve x87/MXCSR initialization and existing engine adapters. Compare retail values, signed zero, NaN classes and payloads, rounding modes, exceptions and errno before exchanging functions. |
| Numeric input and formatted text | The platform CRT provides parsing and formatting beneath engine/Lua adapters. Prove the retail grammar, end offsets, rounding, range errors, locale and NaN text. |
| Random and entropy | The CRT owns the state behind `rand`/`srand` and the system supplies `rand_s`. Establish the retail seed, sequence and state scope, then give the simulation its own provider. |
| Heap and stream ownership | Retain one CRT allocation and stream domain. Prove ABI, alignment, failure, and cross-owner free/close behavior before crossing that boundary. |
| Files, clocks, environment and startup | Keep the Windows operations at the system boundary. Prove that filesystem ordering, external time, environment, process state and thread setup cannot introduce unrecorded simulation inputs. |

The [finished-image gate](../../../cmake/programs/properties/check-windows-crt-imports.cmake) receives the target name
from its link declaration. It rejects a CRT import unless the name, program, architecture and DLL match the inventory's
UCRT permission. Baseline verification also requires each historical row on its named architecture. Other Windows DLLs,
runtime lookup, transitive imports and the simulation object graph need their own closure.
The [provider rule](../../rules/a-windows-crt-import-must-match-its-provider.md) governs each change to these bindings.

The [Windows packaging command](../../../cmake/launch/release/windows.cmake) checks the direct and delayed DLL imports of the packaged executables, the bundled DXC libraries, and the installer. Each dependency must come with Windows or be present in the package. The optional June 2010 DirectX library is permitted only as a delayed import.

The selected byte operations have a Windows differential probe. Its linked side calls the selected archive and its
reference side resolves the installed `ucrtbase.dll`. UCRT can choose an implementation at runtime based on the
processor. Baseline-ISA `memcpy`, `memmove`, and `memset` on large buffers can lose that dispatch. Inspect
ThinLTO's call sites and run a released workload comparison before making a performance claim.

#### Byte and narrow-string comparisons

[`scfa_windows_crt_byte_probe`](../../../tests/windows/crt/WindowsCrtByteProbe.cpp) walks bounded arrays in offset and
length order without allocating. It compares full destination buffers and return pointers, including untouched bytes.
The input length tops out at 2,048 bytes, with offsets 0, 1, 7, 15 and 31. Each result identifies the function and link form.
It reports the first differing input and returns 1 if any result differs. The [Windows commands check](../../../cmake/launch/checks/windows-commands.cmake)
runs the x64 and x86 executables against the native UCRT. The cross-links show symbol ownership and the two code forms
in the archive. Copy routines with a disjointness contract use separate source and destination arrays. For a machine-code
probe, configure with `SCFA_THINLTO=OFF` and `SCFA_WHOLE_PROGRAM_VTABLES=OFF` and build the same target.

LLVM libc's `memcpy` uses a copy that requires disjoint ranges. Its `memmove` explicitly handles small or overlapping ranges
and uses the same copy for disjoint ranges. The [memory test](../../../tests/platform/PlantedFaultTests.cpp) exercises the
AddressSanitizer build's overlap diagnostic, with the equivalent `memmove` as a passing control.

| Function | Provider decision and probe case |
|---|---|
| `memchr` | LLVM libc. Exact first pointer or null, every byte and signed aliases, zero length and unaligned starts. |
| `memcpy` | LLVM libc. Exact bytes and destination pointer, disjoint input at all offset and length pairs. |
| `memmove` | LLVM libc. Exact bytes and destination pointer for forward and backward overlap, same address and disjoint ranges. |
| `memset` | LLVM libc. Exact bytes and destination pointer for zero, negative and wrapped fill values. |
| `strlen` | LLVM libc. Exact length for empty and long inputs, including unaligned starts. |
| `strchr` | LLVM libc. Exact first pointer or null for all byte values, including NUL, negative and wider integers. |
| `strrchr` | LLVM libc. Exact last pointer or null for the same byte corpus, with repeated occurrences. |
| `strstr` | LLVM libc. Exact first match or null for empty, absent, high-byte and shared-buffer suffix needles. |
| `strspn` | LLVM libc. Exact prefix size for empty, short, high-byte and shared-buffer sets. |
| `strcspn` | LLVM libc. Exact prefix size before an excluded byte for those same sets. |
| `strpbrk` | LLVM libc. Exact first matching pointer or null for those same sets. |
| `strcpy` | LLVM libc. Exact copied bytes, terminator and destination pointer from empty to longest inputs. |
| `strncpy` | LLVM libc. Exact padding or truncation and destination pointer for each bound, including zero. |
| `strcat` | LLVM libc. Exact prefix preservation, appended bytes, terminator and destination pointer. |
| `strncat` | LLVM libc. Exact prefix preservation, bounded append, terminator and destination pointer. |
| `strnlen` | LLVM libc. Exact minimum of length and bound, including zero and bounds on both sides of the terminator. |
| `memcmp` | UCRT. Compare byte `ff` with `00` at length 1. LLVM returns `255`. [N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) §7.24.4 specifies the sign. [Legacy string comparison](../../../src/legacy/containers/String.h#L685) returns the magnitude. |
| `strcmp` | UCRT. Compare `"\xff"` with `"\x01"`. LLVM returns `254`. N1570 §7.24.4 specifies the sign. [Lua auxiliary lookup](../../../src/lua/LuaObjectAuxLib.inl#L495) only checks equality. |
| `strncmp` | UCRT. Compare `"\xffz"` with `"\x01z"` at bound 1. LLVM returns `254`. N1570 §7.24.4 specifies the sign. [Routing](../../../src/remote/SyncRouting.cpp#L266) only checks equality. |

Counts from the pinned `llvm-objdump` on the same Release-mode replay target, before and after the additional
string selections. The baseline is the existing five-member overlay with COFF symbols retained on both sides.
The count includes only direct `call` instructions whose destination is the named symbol or import thunk.

| PE | `memcpy` | `memmove` | `memset` | `memcmp` | `strlen` |
|---|---:|---:|---:|---:|---:|
| x64 before → after | 117 → 117 | 117 → 117 | 22 → 22 | 3 → 3 | 42 → 42 |
| x86 before → after | 123 → 123 | 118 → 118 | 23 → 23 | 24 → 24 | 40 → 40 |

The joined programs use `_write` in MinGW's stack-check failure path. Its row names the checked programs that use
that runtime. The replay-only imports belong to its reporting (`puts`) and [argument parsing](../../../tools/predict-replay/PredictReplayMain.cpp#L179)
(`strtoll`), and to [replay sampling](../../../tools/predict-replay/PredictReplayCore.cpp#L933),
[distance](../../../tools/predict-replay/PredictReplayCore.cpp#L1130), and
[client prediction](../../../src/remote/client/OwnUnitPredictor.cpp#L1473) (`ceil`, `_hypot`, `hypot`, `sqrt`,
`sqrtf`, `expf`, `tanf`). Exchanging their providers requires replay output comparisons including nonfinite input,
integer limits, and preservation of the stack-check diagnostic and termination on both architectures.

#### Retained math, conversion, and character functions

The nonfinite values below specify raw IEEE binary encodings, with `sNaN32 = ff800123` and
`sNaN64 = fff0000000000123`. A math exchange requires bitwise output and output-parameter comparisons,
including both zeros, infinities, signed quiet and signaling NaNs, both neighbors of every exponent boundary
and halfway values. Compare `errno` and exception flags. Save and restore the x86 x87 control and status and
MXCSR, and exercise matched rounding modes and independently chosen x87 and SSE modes, with 24-, 53- and
64-bit x87 precision. The [C11 draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)
identifies which results are open. A permitted difference already justifies retaining the provider until the
game's required behavior is established.

| Function | Why its UCRT provider is retained, including the x86 check |
|---|---|
| `floor` | `sNaN64` at [Lua floor](../../../src/lua/LuaObjectTableMathLib.inl#L570). N1570 Annex F.2.1 leaves signaling NaN behavior open. |
| `floorf` | `sNaN32` at [float rounding](../../../src/remote/client/PredictRoute.cpp#L263). Annex F.2.1 leaves return bits and status open. |
| `ceilf` | `sNaN32` at [route sampling](../../../src/remote/client/PredictRoute.cpp#L72). Annex F.2.1 leaves quieting and invalid status open. |
| `trunc` | `sNaN64` at [time truncation](../../../src/moho/sim/UICommandGraph.cpp#L1623). Annex F.2.1 leaves the NaN result open. |
| `truncf` | `sNaN32` at [graph rounding](../../../src/moho/app/WRenViewport.cpp#L462). Annex F.2.1 leaves the float return and invalid status open. |
| `fmod` | `(+∞, 0.5)` yields `fff8000000000000` on [UCRT x86](../../../tests/sim_math/known_windows-x86.txt#L3). LLVM's [invalid path](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/libc/src/__support/FPUtil/generic/FMod.h) constructs `7ff8000000000000`. |
| `fmodf` | `(-∞, 1.0f)` at [the float remainder](../../../src/editor/doc/EdJson.cpp#L23). Annex F.10.7.1 requires a NaN and leaves its encoding open. |
| `frexp` | `(+∞, exponent initialized to 123)`. Annex F.10.3.4 leaves the stored exponent unspecified. The [retail wrapper](../../../src/legacy/math/X87Math.cpp#L368) supplies its own sentinel. |
| `fma` | `(0, +∞, -qNaN64 with payload 0x123)` at [simulation residual rounding](../../../src/legacy/math/X87Math.cpp#L56). Annex F.10.10 permits either invalid status and leaves the NaN encoding open. |
| `nextafterf` | `(0x1p-126f, +0.0f)` at [product rounding](../../../src/legacy/math/X87Math.cpp#L63). N1570 §7.12.1 ¶6 leaves `errno` on underflow implementation-defined. Annex F.10.8.3 specifies underflow and inexact flags. |
| `nearbyintf` | `sNaN32` at [x87 integer rounding](../../../src/legacy/math/X87Math.cpp#L143). Annex F.2.1 leaves its behavior open. The additional finite case `-0.5f` tests independently set x87 and SSE modes. |
| `lrintf` | `+0x1p31f` at [unit motion](../../../src/moho/unit/CUnitMotion.cpp#L2706). Annex F.10.6.5 leaves the out-of-range integer unspecified. |
| `llround` | `+0x1p63` at [replay beat rounding](../../../tools/predict-replay/PredictReplayCore.cpp#L1573). N1570 §7.12.9.7 leaves the out-of-range integer unspecified. |
| `roundf` | `sNaN32` at [path quantization](../../../src/remote/wire/PathLane.cpp#L35). Annex F.2.1 leaves quieting and the x87 invalid flag open. |

LLVM's [integer parser](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/libc/src/__support/str_to_integer.h)
recognizes `0b1` at base 0. N1570 §7.22.1.4 uses the older grammar. Lua can change the active locale through
[`io_setloc`](../../../src/lua/LuaObjectIoLib.inl#L646). N1570 §7.4 and §7.4.1 leave true-result magnitude and
locale extensions open. LLVM's [narrow character implementations](https://github.com/llvm/llvm-project/tree/llvmorg-23.1.7/libc/src/ctype)
use ASCII. N1570 §7.4.2 leaves additional locale-specific case mappings to the implementation.

One execution of the byte probe on each Windows PE architecture prints both results for the three comparisons,
the four binary-prefix cases, and the character table in both `C` and Windows code page 1252. It prints the pinned
LLVM source-derived value and the actual UCRT export result. The byte routines use the real linked LLVM archive.
The exit status checks equality for the selected routines and measurement availability for the retained functions.

| Function | Why its system provider is retained |
|---|---|
| `atoi` | `"2147483648"` overflows `int`. N1570 §7.22.1 ¶1 leaves the behavior undefined. [Console token conversion](../../../src/moho/console/ClientConCommands.cpp#L536) observes the integer. |
| `atoll` | `"9223372036854775808"` overflows `long long`. N1570 §7.22.1 ¶1 leaves the behavior undefined. [Rejoin parsing](../../../src/moho/net/CRejoinFeed.cpp#L2342) observes the integer. |
| `strtol` | `"0b1"`, base 0. The [input command parser](../../../src/platform/sdl/TestInput.cpp#L317) observes the value and supplies no end pointer. |
| `strtoul` | `"0b1"`, base 0. [Server probe argument parsing](../../../tools/server-probe/ProbeMain.cpp#L633) observes the value. [Lua conversion](../../../src/lua/LuaObjectAuxLib.inl#L60) also observes the end pointer. |
| `strtoull` | `"0b1"`, base 0. [Effect description parsing](../../../src/scfa/gal/effects/EffectDescription.cpp#L115) observes the value and the end pointer. |
| `strtoll` | `"0b1"`, base 0. The [replay tool](../../../tools/predict-replay/PredictReplayMain.cpp#L179) uses base 10 and checks complete consumption. The base-0 probe identifies which grammar the Windows export implements. |
| `isalnum` | `0xe9` after changing `LC_CTYPE` to a Windows Latin-1 code page. [Lua `%w`](../../../src/lua/LuaObjectStringsTables.inl#L255) observes locale classification. |
| `isalpha` | `0xe9` after that locale change. [Lua `%a`](../../../src/lua/LuaObjectStringsTables.inl#L234) observes locale classification. |
| `isblank` | `0xa0` in a non-C locale and `0x09` for the true-result magnitude. Absent from the headless import baseline and no game caller identified. |
| `iscntrl` | `0x85` after a locale change. [Lua `%c`](../../../src/lua/LuaObjectStringsTables.inl#L237) observes locale classification. |
| `isdigit` | `'0'` gives LLVM `1`. [Lua `%d`](../../../src/lua/LuaObjectStringsTables.inl#L240) uses truth only. The baseline has no direct import and the exact UCRT result still needs recording. |
| `isgraph` | `0xe9` after a locale change and `'!'` for the true-result magnitude. Absent from the headless import baseline and no game caller identified. |
| `islower` | `0xe9` after a locale change. [Lua `%l`](../../../src/lua/LuaObjectStringsTables.inl#L243) observes locale classification. |
| `isprint` | `0xe9` after a locale change. [Lua's file loading](../../../src/lua/LuaObjectAuxLib.inl#L1018) uses classification to select the file path. |
| `ispunct` | `0xa1` after a locale change. [Lua `%p`](../../../src/lua/LuaObjectStringsTables.inl#L246) observes locale classification. |
| `isspace` | `0xa0` after a locale change. [Lua trailing input validation](../../../src/lua/LuaObjectAuxLib.inl#L62) observes locale classification. |
| `isupper` | `0xc9` after a locale change. [Lua `%u`](../../../src/lua/LuaObjectStringsTables.inl#L252) observes locale classification. |
| `isxdigit` | `'A'` gives LLVM `1`. [Lua `%x`](../../../src/lua/LuaObjectStringsTables.inl#L258) uses truth only. The exact UCRT result still needs recording. |
| `tolower` | `0xc9` after a locale change. [Lua character-class dispatch](../../../src/lua/LuaObjectStringsTables.inl#L232) observes the mapped byte. |
| `toupper` | `0xe9` after a locale change. [Route name comparison](../../../src/remote/client/GuessRoute.cpp#L59) observes the mapped byte. |

#### Simulation paths through retained CRT functions

These are source-level callers. The math and text adapters run on all three systems. A system call that survives
lowering uses UCRT on Windows, glibc on the supported Linux builds, and libSystem on macOS. The exact results of
the loaded libraries across their supported versions still need to be recorded.

| Functions | Windows, Linux and macOS today | Simulation caller and proof needed |
|---|---|---|
| `srand`, `rand` | Windows uses the UCRT sequence with a 15-bit result. Linux and macOS use their own seed state and sequences. The Lua adapter applies the same modulo and scale. | [Lua seed](../../../src/lua/LuaObjectTableMathLib.inl#L765) and [Lua sample](../../../src/lua/LuaObjectTableMathLib.inl#L800). Compare retail seed vectors, reseeding, and interleaved VM and thread traces. |
| `rand_s` | Windows system entropy. The name is a Windows extension. | The linked simulation caller is untraced. Establish the call graph and keep external entropy out of synchronized state. |
| `strcoll` | All three return a comparison sign using the active locale. Collation data and locale scope can differ. | [Lua VM string ordering](../../../src/lua/LuaObjectVm.inl#L183). Compare retail signs for embedded NUL, high bytes and locale changes. |
| `strtod`, `_strtod_l`, `strtof`, `atof` | The Lua number adapter recognizes Windows NaN spellings itself. Other inputs follow each CRT's conversion and locale. The `_strtod_l` spelling is Windows-specific. | [Lua parsing](../../../src/platform/NumberText.h), [class parsing](../../../src/lua/LuaObjectClasses.inl#L1975), [armor loading](../../../src/moho/unit/core/UnitCollision.inl#L186). Compare retail result bits, end pointers, range behavior and halfway decimals. |
| `atoi`, `atoll`, `strtol`, `strtoul`, `strtoull` | All three convert representable values under the specified grammar. Locale and extensions can change accepted tokens, and the overflow contract depends on the entrypoint. | The linked sim callers for individual names are untraced. Verify the retail domain, ranges, accepted prefixes, end pointers and errno before exchanging an entrypoint. |
| `printf`, `snprintf`, the seven `__stdio_common_*` imports | Windows has UCRT's variadic ABI. Linux and macOS use libc variadic calls. Lua emits the Windows indefinite-NaN spelling itself and delegates other values. | [Lua formatting](../../../src/platform/NumberText.h) and [VM number-to-string](../../../src/lua/LuaObjectVm.inl#L570). Compare retail bytes, widths, truncation, rounding, scans and NaN spelling for each reachable format. |
| `asin`, `pow`, `powf` | The engine handles the regular simulation domain and delegates selected special values to the local math implementation. | [NaN asin](../../../src/legacy/math/X87Math.cpp#L1115), [special pow](../../../src/legacy/math/X87Math.cpp#L1163), [float pow](../../../src/legacy/math/X87Math.cpp#L1239). Compare retail zero, infinity, NaN payloads and out-of-domain vectors. |
| `acos`, `atan2`, `atan2f`, `cos`, `cosf`, `sin`, `sinf`, `tan` | Simulation entrypoints use engine math on all three. Direct library calls retain the platform's approximation. | Lua uses the [engine math entrypoints](../../../src/lua/LuaObjectTableMathLib.inl#L478). Attribute the final import to its callers and compare retail extrema, quadrants and large arguments for any simulation path. |
| `exp`, `exp2`, `log`, `log2`, `log10` | Direct calls retain the platform approximation. The engine also holds its own [exponential and logarithm](../../../src/legacy/math/Libm.cpp#L558). | Linked simulation callers remain untraced. Compare retail subnormals, rounding boundaries, overflow, underflow and NaN behavior where reached. |
| `ceilf`, `floor`, `floorf`, `trunc`, `truncf`, `llround`, `lrintf`, `nearbyintf`, `roundf`, `nextafterf` | Compiler lowering can remove a call on any of the three systems. Remaining calls use the platform's floating environment and special-value behavior. | [Lua floor](../../../src/lua/LuaObjectTableMathLib.inl#L570), [motion rounding](../../../src/moho/unit/CUnitMotion.cpp#L2706) and [product rounding](../../../src/legacy/math/X87Math.cpp#L63). Compare retail sign of zero, exceptions, rounding modes, NaNs and casts outside the integer range. |
| `fmod`, `fmodf`, `frexp`, `fma` | The finite IEC operations have exact remainder or decomposition, or one fused rounding. Exceptional values, errno and the floating environment still matter. | [Remainder](../../../src/legacy/math/X87Math.cpp#L363), [decomposition](../../../src/legacy/math/X87Math.cpp#L379), [rounding residual](../../../src/legacy/math/X87Math.cpp#L56). Compare retail special values, very large quotients, subnormals and exception state. |

## Phases

| Phase | What happens | May start programs | May write |
|---|---|---|---|
| 1. open | version and generator; the lock of the folder; a new number in `plan-wanted`; the rules of the text | git, the program of the rules | lock, `plan-wanted`; that program, once for each change of it |
| 2. compiler | CMake reads the toolchain and tries the compiler; then system, processor and compiler are facts | the compiler | its own files |
| 3. libraries | each library is fetched beside its place, checked, and put there whole | git, downloads | `dependencies/`, one library at a time |
| 4. describe | names of sources, then options and profile, then how a compile starts; then a call for each layer | trials | the cache of trials |
| 5. judge | marks, borders and limits of all targets | no | nothing |
| 6. write | CMake writes the plan | no | the plan |
| 7. gate | plan and commands are judged, as a step of the build | the gate's script | its verdict |
| 8. work | compiling, linking, tests | all | objects, results, record |

- **An include defines, a call works.** `CMakeLists.txt` calls one function for each step up to phase 5, on every system in
  this order; writing the plan is CMake's, the order of steps Ninja's, running tests CTest's;
  systems differ in rows, never in order. A step that finds the one before it not done stops.
- **A library is its release and our patches.** Both have their digest in its row, the patches lie in `deps/<name>/` and go
  on in the order of the row. The copy is made beside its place, patched, marked with both digests and put there whole. A
  repeated configure compares the mark and asks nobody. Another release or patch makes it anew; a change that somebody
  made by hand in it is named, and never overwritten without being asked for.
- **A build inside the build** (a tool for this computer while the game is for a phone, DXC) is a step like another. It says
  which computer builds it and which runs what it makes, with which tools, inputs and outputs, and shares jobs and memory.
- **A test asks the gate too:** a first step of CTest, which every test needs, refuses a plan that is not valid.
- **Fail first.** The phases follow [one order for the whole project](../../rules/what-is-known-early-is-checked-first.md):
  what costs is asked last and once. Everything that can be refused without a program or the network is refused in phase 1. A trial, a library and a verdict are kept by the digest of what they hang on.
- **A failed configure leaves no plan that looks good:**
  1. Phase 1 opens an attempt: its number goes into `plan-wanted`, and that is all it writes. The number also stands in the gate's own command, inside the plan. A configure or generate that
     fails leaves the old plan with the old number.
  2. The gate depends on `plan-wanted`, compares the two and refuses. It refuses a configure that ended well and has warned too:
     CMake writes its warnings into `.cmake/sarif/cmake.sarif`, whoever started it.
  3. Everything of ours that compiles, links, makes, tests or packs waits for the gate by order only. So an object asked of Ninja
     by its name waits too, and a new configure compiles nothing again.
  4. The gate then judges the finished commands, launchers and lists of files, as CMake's File API and Ninja's own tools
     give them; their digest keeps the verdict.
  5. `scfa` answers a refused plan by a new configure. Ninja by itself stops, with the command to type.
- **`scfa build dev` leaves CMake out when nothing that a configure reads has changed**
  ([`configured.cmake`](../../../cmake/launch/configured.cmake)). What counts is kept beside the plan: the number of the plan,
  the names of all files, the content of those that a configure or the rules of phase 1 read, the environment, the tools,
  the libraries. So a plan that phase 1 or the gate would refuse is never kept. In doubt CMake runs.
- **Two locks, always in this order:** `scfa.lock`, which `scfa` holds from the configure to the last step of the build,
  then `cmake.lock`, which each configure takes before `project()` and holds until it ends (`file(LOCK)`). Who holds one
  writes so beside it. A program that a configure starts is told so and does not wait for its parent.
- **A fault of the language ends the configure at once** (`FATAL_ERROR`), before anything is fetched. The checks
  of phases 1 and 5 change nothing and tell all that they found.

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

## Small, slow or alone

| Situation | What happens |
|---|---|
| nothing installed | `scfa` fetches CMake and Ninja itself, by the digests of the rows, for every system; then the phases begin |
| the first day | `scfa health <part>` says what this part needs and has not: tool, SDK, game files. The shortest way is one test, without game files; playing, the editor and Android say what they ask beyond |
| no network | `scfa` gets a command that fetches all that a part needs, before: tools, SDK, libraries, patches, profiles, data. Without network phase 3 checks it by digest and names what is missing, all at once |
| little memory | jobs follow memory: a row says what a compile, a link, a build inside a step and a test of each kind need. Ninja gets pools, CTest its resources, and all share one sum. A job that does not fit alone is refused; the record shows what each took |
| little room on the disk | asked before phase 3 and before the first compile; the fault names what can go and the command |
| what a build leaves | folders have a mark with their owner; records and caches have a limit in bytes |

## Adding something

| New | Where, in this order |
|---|---|
| option | row in `settings/`, trial of its effect |
| system | row, `base/compiler/`, preset, `launch/systems/`, workflow, recorded games |
| library | row with address and digest, `deps/<name>/`, licence |
| program | `programs/<name>.cmake`, `scfa_shipped_program` for a distributable executable, its part for `scfa`, `programs/pack/` |
| test | a row in `tests/<part>.cmake`; a new case in a program that exists needs nothing |
| check | a row above, a test of its name, its planted faults |
| record that one of our programs hands to another | its schema, a `.fbs` file beside the program that writes it; `scfa_record_schema_header` of [record-schema.cmake](../../../cmake/deps/flatbuffers/record-schema.cmake) makes the C++ |
| layer | a row in [Layers](#layers), then its folder |

Example, a test of the pathfinder, from the first line to green:

1. `tests/sim.cmake`, the file of its part: `scfa_test(path_finder SOURCES PathFinderTests.cpp ENGINE simulation BREAKS
   "units walk through walls")`.
2. `scfa test dev`, asked for this test alone, builds what this test needs, and nothing else, and runs it.
3. Without `BREAKS` it stops with `mark-missing: path_finder says not what breaks when it fails`, the line, and this page.

## Decisions

| Decision | Why | Refused |
|---|---|---|
| exceptions of today stand in lists from the first day | so each rule holds at once for all that is new | rules that begin after the move |
| tests link an archive | on Windows CMake writes the plan in 12.7 s instead of 20.3 s, with 32,831 names of files instead of 117,399 ([run](https://github.com/SergiusDu/scfa-re/actions/runs/51741411880)) | objects by name where the linker can do better |
| one form for daily work and for pull requests | green here is green there, and no object is compiled twice for two forms. A lighter form for workflows was at most 5 % faster without a cache, on Linux; with one, a build takes a quarter of the time ([#1076](https://github.com/Draiget/scfa-re/issues/1076)) | a form of its own for tests or for workflows |
| `test release` runs no C++ test | the optimizer would work through the engine again in each of the many test programs, which takes hours | `release` without that: neither the daily build nor the game |
| recording is always on | it costs about 1.3 ms for each file on ten processors | only when asked: the failure has gone by then |
| CMake's own means first | others keep them | own readers of the plan |
| delete, cut, move: apart, in this order | nobody can review a move with an edit | all in one change |
| a move repairs all paths to the file | each commit builds | old names that lead on |

## Finished program properties

[`scfa_shipped_program`](../../../cmake/programs/properties/shipped-program.cmake) supplies the process manifest and checks the linked Windows image before packaging. [The settings rows](../../../cmake/settings/program-properties.cmake) own the compiler and linker options. The baseline is the same-source headless pair from each Windows toolchain. Values are LLVM / Microsoft when they differ.

| Property | Windows x64 | Windows x86 | Linux | macOS | Android |
|---|---|---|---|---|---|
| ASLR, NX and large addresses | Both use dynamic base, high entropy, NX and large addresses. Base relocations occupy 50,612 / 36,768 bytes. | Both use dynamic base, NX and large addresses. Base relocations occupy 449,092 / 531,320 bytes. | PIE, RELRO, binding and GNU stack permissions belong to the ELF program headers and dynamic table. A separate ELF fixture is required. | PIE and stack permission are Mach-O header flags. Mach-O has no ELF RELRO or BIND_NOW tags. | ELF executables and the packaged shared libraries have different PIE semantics. A single executable PIE policy would reject the app libraries. |
| Process manifest | 0 / 364 bytes. Take the shared 733-byte asInvoker manifest. | Same. It disables installer heuristics and legacy file and registry virtualization for the process. | ELF has no Windows loader manifest. | Bundle metadata is assembled after link. | The manifest is merged during APK assembly. |
| Stack protector | PE cookie zero / nonzero. Take the MinGW guard and failure handler. | Same. The GNU runtime uses separate symbols. | ELF runtime symbols differ by libc. | The Mach-O stack check uses different symbols and loader metadata. | The NDK supplies the stack protector runtime. |
| Exception dispatch | Both use x64 unwind information. | SafeSEH entries 0 / 8,441. Refuse SafeSEH with the pinned CRT objects. Keep in-image SEH available. | ELF unwind data. | Mach-O unwind data. | ELF unwind data. |
| Indirect calls and return addresses | CFG off on both. Take standard CET compatibility. | CFG off on both. Microsoft's CET compatibility contract applies to x64. | ELF uses GNU properties for hardware control-flow features. | The ARM64 ABI uses different return-address controls. | The NDK architecture and Android loader determine the available controls. |
| Debug data | One CodeView record each. A released program has neither the 7 embedded DWARF sections, 154,624 raw bytes, nor a table of names. | One CodeView record each. A released program has neither the 8 embedded DWARF sections, 138,752 raw bytes, nor a table of names. | ELF debug sections and symbol retention follow the release format. | Mach-O debug data uses symbol files. | APK packaging strips native libraries. |
| Loads and reserves | 20 / 7 DLL imports, including 194 / 0 UCRT functions. Both reserve 4,000,000 stack and 1,048,576 heap bytes. | 20 / 7 DLL imports, including 192 / 0 UCRT functions. Both reserve 2,000,000 stack and 1,048,576 heap bytes. | The ELF loader resolves this system's libc and library versions. | The Mach-O loader resolves this system's libraries. | The Android loader resolves the NDK system ABI. |
| Signing and image identity | Release-file-list signing is outside the PE link. Both are Terminal Server aware. | Same as x64. | Release-file-list signing is outside the ELF link. | [App bundle signing](../../../cmake/programs/macos-app.cmake) follows bundle assembly. | [APK signing](../../../android/app/build.gradle.kts) follows APK assembly. |

The Windows probes used a 32-byte local array, a 4-byte local array, a scalar and an indirect caller. Basic, strong and all-functions stack protection checked 1, 2 and 4 functions respectively. The checked array bodies gained ten emitted instructions each, including the failure edge. Basic protection added 1,024 file bytes in each release-shaped probe. The GNU implementation initializes its guard from the MinGW runtime and leaves the PE load configuration cookie field zero.

Full CFG emitted 15 targets of four bytes each. The x64 call became a guarded dispatch and x86 added a check call. The fixture file grew by zero bytes on x64 and 512 bytes on x86. Metadata-only CFG emitted 18 / 15 targets without instrumenting the calls.

LLD can mark CET compatibility with a four-byte extended-characteristics payload in a 28-byte debug-directory entry. The x64 probe had no instruction or file-size change. Strict compatibility requires a separate unwind and non-local transfer proof. SafeSEH failed against two UCRT import objects, the stack probe assembly and the MinGW load configuration. The existing explicit [fault boundary](../../../src/platform/windows/CallThatMayFault.cpp) rules out the NO_SEH substitution. UCRT imports remain part of the pinned system ABI. A forced integrity mark would require signed PE files. AppContainer would restrict normal desktop file access and IPC. Both are left unset.

The link gate starts one header reader per changed PE and reads the [map](../../../cmake/engine/links/link-map.cmake) that the linker has written of it. It reads only the manifest path through the PE resource directory. A full resource dump would also render more than 13 MB of embedded payload in the baseline x64 programs. The manifest and the reader are inputs of the link edge.

**The canary is read in the linker's map.** The image cannot say it: the names of a program lie in its PDB, and a GNU canary leaves the cookie of the load configuration zero. The map is there in every form of the build. It names the guard, the failure handler and the first file that refers to the guard, and the handler once more for each file that calls it. Without `-fstack-protector` it names none of them, because the linker takes the runtime's guard only when something asks for it. The [check](../../../cmake/programs/properties/windows-stack-canary.cmake) also refuses a map whose sections are not those of the image, and a program in which only the C++ library refers to the guard. One file that was compiled without the option it does not see: each compile command has the option from its row, and only resource scripts and the assembler source go without.

**The build id is the signature of the PDB.** A debugger and a symbol server find the PDB of a crash report by the CodeView record of the image. With a PDB lld takes that signature from the PDB even when the link strips embedded symbols. The [symbol check](../../../cmake/programs/properties/windows-pdb-identity.cmake) compares the PE record's GUID and age with the PDB information stream after the link and again on the staged package pair. The hosted server's executable and PDB travel together in the x64 package.

Both Release presets linked `scfa_predict_replay` through the gate with six canary failure call sites each. The x86 link exposed missing large-address awareness in standalone tools. The executable declaration now applies the existing address-space row to every distributable x86 target. An x64 diagnostic link disables large addresses through LLD's native `/largeaddressaware:no` option.

[`FinishedWindowsImageTests.cpp`](../../../tests/launch/FinishedWindowsImageTests.cpp) links a small program right, and then once more for each property without that one, for both architectures: the manifest and its level, the canary and its map, the names and debug data, the PDB record, ASLR, NX, large addresses, relocations and the Terminal Server flag, on x64 CET and high-entropy ASLR, on x86 the exception handlers. The gate has to refuse each. Windows must still exercise UAC under a standard account, canary initialization and termination, fault recovery and CET-enabled unwinding.

The [crash-symbol check](../../../cmake/programs/properties/windows-pdb-identity.cmake) reads the GUID and age from LLVM's COFF debug directory and PDB summary at link and packaging. It requires exactly one value for each field and refuses a mismatch or unreadable symbol file. The pinned COFF reader's JSON mode emits non-JSON lines for the CodeView debug directory, so this boundary reads the default report.

### Lua number conversion

On macOS the magnitude is read with the system's `strtod_l` in the C locale (a null locale), because the system's exported floating-point `from_chars` starts at a newer macOS release than the engine's deployment target; the correctly rounded result is the same one the pinned parser gives, and the consumed length is the same on the texts the reader passes. Windows and Linux use the parser exported by their pinned C++ libraries. [Lua conversion cases](../../platforms/build/windows-stack.md#lua-number-text) capture the required text and values.

[PE fields](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format), [UAC for games](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/user-account-control-for-game-developers), [SafeSEH](https://learn.microsoft.com/en-us/cpp/build/reference/safeseh-image-has-safe-exception-handlers), [CFG](https://learn.microsoft.com/en-us/cpp/build/reference/guard-enable-control-flow-guard), [CET](https://learn.microsoft.com/en-us/cpp/build/reference/cetcompat).

## Known holes

| Hole | What could happen | Meanwhile |
|---|---|---|
| Ninja, started by hand, takes no lock: one that has passed the gate goes on while a configure begins | objects by the commands of the plan before | Ninja keeps each command with its object, so the next build makes them again |
| a plain `cmake`, started without `scfa`, that fails early | its cause is only on the screen | `scfa` keeps it |
| the 143.7 s of [#1066](https://github.com/Draiget/scfa-re/issues/1066) are explained in part | a second cause | the record of that computer |
| a C++ test runs in `dev` alone | a fault that only the optimizations of a release bring is not seen in it | the checks that build the released game (`released-client`, `released`, the x87 gate on Windows) and the recorded games, which play `release` |
| disk and network are not measured | a slow disk looks like a slow step | length beside processor time |
| 14,000 lines of `scfa` are CMake | faults that a compiler would show | the text checks |
