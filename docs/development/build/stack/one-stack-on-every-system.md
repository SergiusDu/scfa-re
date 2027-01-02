# One stack on every system

## What it is for

The game for each system is made by the same compiler, linker and C++ library, in the version of
[`tools.cmake`](../../../../cmake/settings/tools.cmake), and on any computer: Windows from Linux and macOS too. Nothing is
taken from what a computer happens to have installed. It must never change what the simulation computes.

```mermaid
flowchart TB
  G[the game] --> L[C++ library: libc++, built from the source of the pinned LLVM]
  L --> S[system layer: start of a program, C functions, names of the system's functions]
  S --> W[Windows: mingw-w64]
  S --> N[Linux: glibc]
  S --> M[macOS: Apple's SDK]
  S --> A[Android: headers and libraries of the NDK]
```

**The system layer** holds no logic of ours or of the game. It is what every program needs to be started by its system and
to call it: the first instructions, `malloc` and files, and the lists of the functions in the system's own libraries. The
functions themselves are a part of the system. On Windows two such layers exist: Microsoft's, which comes with Visual
Studio, and mingw-w64, which is free and may be kept in our stores.

**Not reached yet:** on Linux, macOS and Android the C++ library still comes from three different places, as the table
[below](#what-participates-in-thinlto) shows.

| Part | One for all | Differs by system |
|---|---|---|
| compiler, linker, archiver, resources | LLVM, one version | |
| C++ library and exceptions | libc++, libc++abi, libunwind of the same release, linked in | |
| mathematics of the simulation | our own | |
| system layer | | a row of `tools.cmake` for each |
| settings that fix the bits | [one list](../../../../cmake/settings/exact.cmake) | |

### What a computer can make

| On | Windows x64, x86 | Linux | Android | macOS |
|---|---|---|---|---|
| Linux | yes | yes | yes | no: Apple's SDK only on Apple's computers |
| macOS | yes | yes | yes | yes |
| Windows | yes | yes | yes | no, as above |

Compiled is not run: the tests of a system run on that system.

**One cache.** The key of an object is its source, its command and the content of the compiler, not the system on which the
compiler runs. So an object for Windows that Linux has made serves a Windows computer. It holds only when the same release
of LLVM gives the same bytes on each: that is proven for every raise, or the key names the system.

### States and events

| Case | Then |
|---|---|
| Visual Studio or another SDK is installed, its variables are set | not looked at, the commands stay the same |
| our code uses something that only Microsoft's layer has | the code is cured, never the layer exchanged |
| an old library of the game's time asks for Microsoft's notes in headers | one adapter header of ours gives them |
| a tool has to live in the original game's process | it calls it by the C interface; the row says why |
| LLVM is raised | all systems at once, the simulation proven once on one stack |

### Why this stack

| Decision | Why | Refused |
|---|---|---|
| libc++ on Windows too | the same code of the library in every game; Linux, macOS and Android have it already | Microsoft's library: another one than all others, raised by others |
| mingw-w64 as the layer | free, so it lies in our stores; no installation, no terms to agree to; made for LLVM's linker | Microsoft's packages by digest: they work (the files are those of GitHub's computers), but may not be handed on |
| old faults of our code are cured | a second way would keep both alive | Microsoft's layer kept as a way out |

### What the pull request proves

| Claim | Proof |
|---|---|
| the simulation is unchanged | recorded games to the last step on Windows x64 and x86, Linux, macOS and Android, with an altered recording that must fail; the exact mathematics tested on each |
| the result does not hang on the computer that builds | the same objects from Linux, macOS and Windows, byte for byte |
| more is reused | share of kept objects of a second computer of another system, before and after |
| the game is not slower | the released form of both stacks, each with a fresh profile of its own from the same games, in pairs on several machines; the exchanged parts one by one before it |
| building is faster | the same change and the same forms, old and new in pairs on one machine |
| one system of building | branches by system in the build, files and tools that a computer needs beforehand: counted before and after |
| the newest of everything | the rows, with what still holds one back |
| every system is checked alike | [the proof](../proof/the-same-checks-on-every-system.md) |

## The Windows candidate

The Windows candidate builds with the [pinned LLVM and MinGW-w64](../../../../cmake/settings/tools.cmake) on a host with LLVM tools. The Microsoft build retains its own SDK, runtime and target ABI for the comparison. The [platform rows](../../../platforms/build/windows-stack.md) describe the source adapters shared by both builds.

## Windows runtime patches

The [LLVM runtime build](../../../../cmake/deps/cxx-library/make-once-for-windows.cmake) applies the [runtime patch](../../../../cmake/deps/cxx-library/patches/windows-runtime.patch) and the [patch for a folder with a blank in its name](../../../../cmake/deps/cxx-library/patches/folder-with-a-blank.patch) to a private copy of the pinned sources. For i686 it also applies the [C export spelling patch](../../../../cmake/deps/cxx-library/patches/windows-x86-libc-exports.patch). The patches and staging recipe contribute to the runtime cache key. The [source guard](../../../../cmake/deps/cxx-library/runtime-sources.cmake) checks that each hunk stands in the sources before LLVM builds them: the Windows hunks for Windows, the folder-with-a-blank patch for Windows and Linux.

In a folder such as `C:/Games - old` LLVM's build divides the folder where it asks the compiler what it can do, takes each answer for a no and goes on: the builtins lose `atomic.c` and 18 options, LLVM libc loses every feature of the compiler and SSE2. The patch keeps the folder whole, and [a check of the answers](../../../../cmake/deps/cxx-library/look-at-finished-library.cmake) stops the build when a later LLVM divides one again. With it 14 finished libraries, cross-built on macOS for x64, are equal to the last byte between a folder with blanks and one without. Not shown: a build on Windows itself, and i686.

The i686 guard passes with both patches applied. Removing the `chrono.cpp` hunk or the first `common.h` hunk separately makes it refuse the staged sources before LLVM builds them.

| Changed code | Reason | Evidence and remaining proof |
|---|---|---|
| `chrono.cpp` | A 10 MHz performance counter gives 100 ns per tick. Multiplication produces the same duration whenever the result fits. Other frequencies use the existing conversion. | The December 26 Windows Server 2022 trial, job 160964362832, recorded 34.36 to 26.60 ns on x64 and 63.59 to 39.11 ns on x86 in its final sample. Verify monotonicity and conversion boundaries on Windows. |
| `string` and `extern_template_lists.h` | String append, push and reserve can inline in the caller. Allocating growth stays out of line. The string operations and their contents are unchanged by these attributes and instantiation choices. | In the same trial's final sample, random-length append was 14.21 to 12.43 ns on x64 and 17.20 to 17.33 ns on x86. The fixed literal case regressed in both. The combined patch provides no isolated result for either header. |
| `AddressSpace.hpp` | Check the executable's `.text` and unwind sections before enumerating modules. A miss takes LLVM's original path. | In the same trial, x86 depth-three throw was 28,912.55 to 2,600.61 ns. The integrated patch also requires a `.text` hit, so the historical samples do not measure this exact implementation. Verify unwinding through the executable and through a DLL. |

The historical values describe individual microbenchmark samples. They give no game result. Replay checksums on both Windows architectures are required to verify the simulation with the rebuilt libraries.

## The library is a part of the game

The [Windows link-cache test](../../../../tests/launch/on-windows.cmake) uses the game toolchain's Clang driver,
target, MinGW layer and C++ library. It compares the executable against a link without a cache and checks that a
missing object or an undefined reference still stops the link.

The [recipe](../../../../cmake/deps/cxx-library/make-once-for-windows.cmake) makes the library once for each system and [processor row](../../../../cmake/settings/processors.cmake), in the shared folder of the tools under a key that holds the LLVM row, the flags and the triple, and shares it. libc++ and libc++abi are optimized by the linker together with the game, so a function that no header has can be inlined into the simulation. That is why the library is compiled with every option of the engine.

### What participates in ThinLTO

ThinLTO lets the compiler optimize a call across the game engine and the libraries linked into the same binary. This includes library code built from source whenever the compiler supplies LLVM bitcode to that link. Game speed has not been measured for this change.

| System | Engine | Libraries built from source | C++ library | C functions | Start code |
|---|---|---|---|---|---|
| Windows x64 | ThinLTO and x87 assembly | ThinLTO | libc++ and libc++abi via fat objects | LLVM libc overlay plus Windows CRT imports | Native MinGW-w64 and initializer adapter |
| Windows x86 | ThinLTO | ThinLTO | libc++ and libc++abi via fat objects | LLVM libc overlay plus Windows CRT imports | Native MinGW-w64 and initializer adapter |
| Linux | ThinLTO and x87 assembly | ThinLTO, including FFmpeg C | libc++ and libc++abi via fat objects, built from the pinned source | System libc | System CRT objects |
| macOS | ThinLTO | ThinLTO, including FFmpeg C, with native FFmpeg ARM64 assembly | System dylib | System libSystem | System loader |
| Android | ThinLTO | ThinLTO recipe for FFmpeg C, with native FFmpeg ARM64 assembly | NDK libc++, machine code | Android libc, machine code in the static headless game | NDK CRT objects |

The [settings rows](../../../../cmake/settings/fast.cmake) own the flags. [Tool pins](../../../../cmake/settings/tools.cmake) identify the matching compiler and platform SDKs.

```mermaid
flowchart LR
  S[Engine and library sources] --> B[LLVM bitcode]
  B --> L[ThinLTO link]
  N[Native runtime and resources] --> L
  L --> G[Game binary]
  L --> E[Linker input evidence]
  E --> C[Check native inputs and exclusion rows]
```

| Link evidence | What the check reads | Limit |
|---|---|---|
| Windows x64 and x86 | The PDB module table names native objects and their parent archives. The COFF section map omits some archive identities. | DLL import records name external calls. Their implementation belongs to Windows. |
| macOS | The Mach-O object table names each contributing archive member. Object signatures identify bitcode, and native headers identify members of universal archives. | Duplicate names are usable when every candidate is bitcode. Shared libraries, SDK stubs and discarded inputs are outside this evidence. |
| Linux and Android | LLD's ELF map names each contributing input section. The startup-order check shares those rows where both checks apply. | Input sections discarded by LLD and separately loaded libraries are outside this evidence. Real release links still need verification. |

The [exclusion rows](../../../../cmake/engine/links/link-optimization-exclusions.cmake) record each native category's origin, reason and witness program. Windows rows also declare which programs may use an exclusion. The [post-link check](../../../../cmake/engine/links/native-link-coverage.cmake) reports all unknown native inputs by archive and requires each witness to use its exclusion. On Windows, `scfa_gates` resolves PDB paths through the pinned libc++ before matching, including aliases to toolchain directories. With the [compiler cache](../../../reference/SWITCHES.md#compiler-cache) a Windows computer links with the row `pdb-folder`, so the linker writes the checkout before each relative name. Ninja names the build's own objects from the build folder on, so the check gives such a name its build folder again, unless a file of that name lies in the checkout. Check code, the inventory table and the selected readers are link dependencies. A build with no changed inputs runs no link check.

The Windows x64 cross-links reported 93 native identities for headless and 154 for the client. Windows x86 reported 101 and 167 respectively. These counts include import and resource records. The [Windows CRT import check](../../../rules/a-windows-crt-import-must-match-its-provider.md) separately refused both client images. The macOS arm64 links reported zero native identities for headless and 20 for the client, including 19 FFmpeg assembly members. The [link fixture](../../../../tests/launch/link-optimization/prove-link-optimization.cmake) verifies that a real link lists both native archives together and refuses both stale rows. Its [second link](../../../../tests/launch/link-optimization/prove-build-inputs-keep-their-folder.cmake) names objects as Ninja does and refuses an object of the checkout.

#### Adding a library

Compile sources with the same ThinLTO settings as their callers and link the target into the program that uses it. For a prebuilt static library, request an archive with LLVM bitcode compatible with the pinned compiler, then inspect a real link. Separately loaded system code has its own optimization boundary. [Issue #1076](https://github.com/Draiget/scfa-re/issues/1076) tracks work to move existing libraries into the game's link.

```mermaid
flowchart LR
  R["rows of cmake/settings"] --> W["words: engine, processor, ThinLTO, bitcode"]
  S["LLVM's source and our patch"] --> M["LLVM's own build"]
  W --> M
  M --> L["look at the finished library"]
  L --> C["shared cache, named by processor row and digest"]
  C -->|ThinLTO| B["bitcode, inlined into the game"]
  C -->|no ThinLTO| O["machine code of the same objects"]
```

| Part | Code | Compiled with |
|---|---|---|
| libc++, libc++abi | machine code and bitcode | the rows of the engine, the processor, the rows of ThinLTO, `cxx-library-bitcode` |
| libunwind, builtins | machine code | the rows of the engine and the processor |
| start code | machine code | as libunwind |

### Decisions

| Decision | Why | Refused | Guard |
|---|---|---|---|
| libc++ and libc++abi as bitcode, the rest as machine code | [counts](../../../measurements/BUILD_OPTIONS.md#the-c-library-in-the-link-of-the-game) | **Machine code for the processor alone:** inlines nothing. **Bitcode of all:** 7 or 8 calls fewer in a small program. LLVM's build compiles the builtins with `-fno-lto` by itself, and the compiler writes their calls after all optimization. `_Unwind_RaiseException` leaves its own frame out of the search, and nothing forbids the compiler to inline it into a function with a `catch` | [look at the library](../../../../cmake/deps/cxx-library/look-at-finished-library.cmake) |
| Both forms in one object | the programs are equal, byte for byte, to those with bitcode alone, and a build without ThinLTO links the same library | a second library for each processor | [trial of the configure](../../../../cmake/options/try-function-in-the-cxx-library.cmake) |
| The engine's options for the library | the compiler inlines a function only where the caller promises at least as much. Without `-ffp-contract=off` a complex division of the builtins has 7 fused operations for x86-64-v3 | a list of its own, which a new row would miss | the same trial |
| Names of the sources from the build folder on | bitcode has them in it, and `-ffile-prefix-map` does not reach them. The linker tells functions of one file apart by that name | a launcher for each compile | look at the library |
| LLVM's assertions off | LLVM switches them on in a release too: each throw asked for the variables of a trace | - | look at the library |
| `library-classes-stay-open` stays | with the whole library as bitcode the linker sees all its classes, and in a small program each direct call was right: 216 of 1509 indirect calls became direct. But then a link that takes the machine code would send `std::cout` to the code of `std::ofstream` without a word, as it did | taking the row out | [its trial](../../../../cmake/options/try-class-of-the-library.cmake) |

### Calls that the compiler writes itself

| Call | Where it is | What the linker does |
|---|---|---|
| `_Unwind_Resume`, `___chkstk_ms`, 64-bit division on x86 | libunwind, builtins: machine code | fetches them after the optimization, as from any library |
| `operator new` and `delete`, `__cxa_throw`, `__cxa_guard_*`, `std::terminate` | libc++, libc++abi | keeps each that LLVM lists as a [call of its own](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/lib/LTO/LTO.cpp). For COFF it fetches them beforehand from pure bitcode alone, not from an object with both forms: one that nothing had named before stops the link, "linked in after doing LTO compilation". The front end names all of these |
| `memcpy`, `memmove`, `strlen` | `ucrtbase.dll` | nothing: no bitcode |

### Windows instrumentation runtimes

The target resource bundle builds the compiler-rt profiling archive from the same pinned LLVM source as the builtins. The Windows GNU Clang driver selects `lib/<target-triple>/libclang_rt.profile.a` when linking a coverage or profile-recording build. A custom resource bundle must supply the same archive for those modes. The [GNU Windows driver](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/clang/lib/Driver/ToolChains/MinGW.cpp) owns runtime placement in the link.

Windows coverage disables section collection and identical code folding. MinGW LLD can keep an uncalled function's profiling counters while collecting its code. The [configure test](../../../../cmake/options/try-settings.cmake) links the instrumented objects with the real driver and checks that the unused marker appears only with coverage retention enabled.

AddressSanitizer links against the bundle's static C++ library and LLVM unwinder. Clang adds the DLL import library before the startup code, repeats it after libc++, and includes the whole thunk archive. The [configure test](../../../../cmake/options/address-sanitizer.cmake) checks that sequence and stages the matching DLL beside each executable and shared library. The bundle checks that the DLL has no link timestamp.

The [headless import check](../../../../cmake/programs/headless-imports.cmake) uses the same DLL name as staging and accepts it only for AddressSanitizer builds. The [PE fixture](../../../../tests/launch/headless-imports/prove-sanitizer-import.cmake) links with the target's sanitizer import library and checks both build modes without starting the executable.

### The C++ library module is closed

Every direction in or out of the module has its own refusal, planted on its own in
[`prove-linux-cxx-library.cmake`](../../../../tests/launch/link-optimization/prove-linux-cxx-library.cmake) and in the
fork's smallest whole proof, and answered in its own words:

| Direction | What is allowed | Planted breach and its refusal |
|---|---|---|
| System and tools into the recipe | the pinned rows, and on Linux the fingerprinted glibc, `features.h`, CMake and Ninja of the digest | a compiler of another release than the row `LINUX llvm` (the toolchain refuses it) |
| Recipe out to a consumer | the finished bundle only, receipt, folder digest and inventory whole ([`verify-the-cxx-library.cmake`](../../../../cmake/deps/cxx-library/verify-the-cxx-library.cmake)) | a folder with no receipt, an archive taken away, or the same archives found by bare name elsewhere (each refused by name) |
| Consumer back into the recipe's staging | nothing | a line that names `patched-source` (the judge refuses the staging folder) |
| Simulation to the build adapter | nothing: `_scfa_make_start_library` is for a program's start on Windows | a `scfa_sim` link with `libscfa_initializers_in_link_order.a` (the judge refuses the adapter on the simulation) |
| Settings rows to recipe and game | the same words on both sides, the bundle's headers and archives named in full | headers from outside the bundle, or `libstdc++` beside it (each refused for its own reason) |
| Archive members to the finished library | every member of one form: fat for libc++/libc++abi, machine code for the unwinder and builtins ([`look-at-finished-library.cmake`](../../../../cmake/deps/cxx-library/look-at-finished-library.cmake)) | one member of another form in an otherwise good archive (judged `mixed`, member by member) |
| The test to the files it judges | `READS` the recipe, its settings rows, the toolchain and the judge itself, on x64 and on ARM64 (`linux-arm64.yml` takes a pull request that touches them) | the registration, or a `READS` row, deleted (the test is then not selected, which the proof's own step names) |

### Known holes

| Hole | What covers it meanwhile |
|---|---|
| Whether recorded games keep their checksums with the own Linux library, whose libc++ and libc++abi now carry fat objects, is not yet shown | the rows `cxx-library-bitcode` and `cxx-library-objects` say `UNPROVED LINUX`; the fallback there is machine code as before |
| The NDK's library has it, and on ARM64 nothing is inlined without `-mbranch-protection=standard` in the game | the row says so |
| A library that somebody names with `-DSCFA_CXX_LIBRARY` is asked for its receipt, its archives and its processor row, in the prepare functions and in every toolchain that reads it | a wrong identity at a child configure stops there; `try-settings.cmake` asks the row of the game against the bundle's |
| Native Windows instrumentation output | Cross-link checks cover runtime selection, coverage retention and AddressSanitizer link order. Native Windows must prove profile writes and libc++ hardening trap reports. |

## Re-recording the Windows optimization profiles

The checked-in Windows profile contains 11,564 names, including 9,105 Microsoft C++ decorated names and zero Itanium C++ names. The GNU Windows target uses the latter ABI. Configure refuses Microsoft-decorated profile names for that target. Keep the archived profile as historical evidence and require a fresh profile fit before releasing either architecture with PGO.

1. Freeze one commit and use the [pinned toolchain](../../../../cmake/settings/tools.cmake) to build instrumented x64 and x86 headless executables. First verify that each executable writes a raw profile and the matching `llvm-profdata` reads it on a free native Windows runner.
2. Dispatch an independent job per architecture, game and server or player role on the fork's free Windows runners. Use the replay checksum checks and live-game inputs from [`scfa profile`](../../../../cmake/launch/commands/profile.cmake). Count with one simulation worker and keep the final step. The jobs receive only their required game files through the project's encrypted trial path and clean those files after the run.
3. Accept a per-job result with the commit, target triple, tool versions, input digest, expected and observed final step, matching checksums and raw-profile digest. Refuse a missing, duplicate or mismatched job before merging. Merge the complete, equally weighted set for each architecture independently with the pinned `llvm-profdata`.
4. Use the [profile fit check](../../../../cmake/options/pgo-share.cmake) on the resulting profile in two checkout paths. Verify that each profile is selected only for its recorded processor architecture and ABI. Store a matching `.profdata` and `.matches` pair for each verified target, then run the release replay checks with the chosen profile.

The release still needs a comparison of the Microsoft and GNU Windows builds, followed by isolated comparisons of the
[`profile`](../../../reference/build-options/compiler.md#profile),
[`thinlto-link`](../../../reference/build-options/linker.md#thinlto-link) and
[`fold-equal`](../../../reference/build-options/linker.md#fold-equal) settings. The Windows benchmark command must be
available for this comparison. Use the shipped builds for both architectures and games outside the profile recording.
Keep profile instrumentation out of both sides.

## Compiler cache on a Windows host

[ccache](../../../reference/SWITCHES.md#compiler-cache) itself stands before the compiler, as on every other system, with the settings of [`compiler-cache.cmake`](../../../../cmake/settings/compiler-cache.cmake). Its commands and the GNU driver are the same, so it reads the options as it does elsewhere, and the driver gives Ninja the list of a source's headers.

| Input | What must count |
|---|---|
| Each compile command | Its actual compiler, target, options, and the stable source and build paths |
| Each included file | Its exact text and its dependency entry. A file that changes during a compile prevents storing that result, but for [the holes that are named](../../../reference/SWITCHES.md#a-file-that-is-saved-during-a-compile). |
| Each cache entry | The compiler's output for that command in the current tree. Reusing an entry must yield identical object bytes. |

The [cache test](../../../../tests/launch/compiler-cache.cmake) covers a second checkout, a changed header and equal object bytes on each system that runs it.
