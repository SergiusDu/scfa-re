<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of the linters

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### tidy-none-by-itself

**TAKEN** · no check is on that no row names

| Where | Option |
|---|---|
| WINDOWS | `-*` |
| LINUX | `-*` |
| MACOS | `-*` |
| ANDROID | `-*` |

- **Why:** a raise brings new checks, and the fix of one can change a checksum
- **Manual:** [clang-tidy-checks](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/list.html#clang-tidy-checks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it follows from the manual

### tidy-use-override

**TAKEN** · a function that overrides says so

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-override` |
| LINUX | `modernize-use-override` |
| MACOS | `modernize-use-override` |
| ANDROID | `modernize-use-override` |

- **Why:** it is how the sources are written, and its fix changes no value
- **Manual:** [modernize-use-override](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-override.html#modernize-use-override)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the objects before and after

### tidy-use-using

**TAKEN** · using in the place of typedef

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-using` |
| LINUX | `modernize-use-using` |
| MACOS | `modernize-use-using` |
| ANDROID | `modernize-use-using` |

- **Why:** it is how the sources are written, and its fix changes no value
- **Manual:** [modernize-use-using](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-using.html#modernize-use-using)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the objects before and after

### tidy-use-nullptr

**TAKEN** · nullptr in the place of 0

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-nullptr` |
| LINUX | `modernize-use-nullptr` |
| MACOS | `modernize-use-nullptr` |
| ANDROID | `modernize-use-nullptr` |

- **Why:** it is how the sources are written, and its fix changes no value
- **Manual:** [modernize-use-nullptr](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-nullptr.html#modernize-use-nullptr)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the objects before and after

### tidy-deprecated-headers

**TAKEN** · the headers of C by their names in C++

| Where | Option |
|---|---|
| WINDOWS | `modernize-deprecated-headers` |
| LINUX | `modernize-deprecated-headers` |
| MACOS | `modernize-deprecated-headers` |
| ANDROID | `modernize-deprecated-headers` |

- **Why:** it is how the sources are written, and its fix changes no value
- **Manual:** [modernize-deprecated-headers](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/deprecated-headers.html#modernize-deprecated-headers)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the objects before and after

### tidy-use-bool-literals

**TAKEN** · true and false in the place of 1 and 0

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-bool-literals` |
| LINUX | `modernize-use-bool-literals` |
| MACOS | `modernize-use-bool-literals` |
| ANDROID | `modernize-use-bool-literals` |

- **Why:** it is how the sources are written, and its fix changes no value
- **Manual:** [modernize-use-bool-literals](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-bool-literals.html#modernize-use-bool-literals)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared the objects before and after

### tidy-bugs

**TAKEN** · the checks that look for mistakes

| Where | Option |
|---|---|
| WINDOWS | `bugprone-*` |
| LINUX | `bugprone-*` |
| MACOS | `bugprone-*` |
| ANDROID | `bugprone-*` |

- **Why:** each new one is looked at, and is left out below by its name
- **Manual:** [clang-tidy-checks](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/list.html#clang-tidy-checks)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has counted what they found

### tidy-no-easily-swappable-parameters

**TAKEN** · not named: two arguments of one type side by side

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-easily-swappable-parameters` |
| LINUX | `-bugprone-easily-swappable-parameters` |
| MACOS | `-bugprone-easily-swappable-parameters` |
| ANDROID | `-bugprone-easily-swappable-parameters` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-easily-swappable-parameters](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/easily-swappable-parameters.html#bugprone-easily-swappable-parameters)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-reserved-identifier

**TAKEN** · not named: a name that belongs to the compiler

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-reserved-identifier` |
| LINUX | `-bugprone-reserved-identifier` |
| MACOS | `-bugprone-reserved-identifier` |
| ANDROID | `-bugprone-reserved-identifier` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-reserved-identifier](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/reserved-identifier.html#bugprone-reserved-identifier)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-suspicious-memory-comparison

**TAKEN** · not named: a comparison of memory that is no comparison of values

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-suspicious-memory-comparison` |
| LINUX | `-bugprone-suspicious-memory-comparison` |
| MACOS | `-bugprone-suspicious-memory-comparison` |
| ANDROID | `-bugprone-suspicious-memory-comparison` |

- **Why:** tests of the bits of a float are meant: -0.0 is not zero
- **Manual:** [bugprone-suspicious-memory-comparison](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/suspicious-memory-comparison.html#bugprone-suspicious-memory-comparison)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-narrowing-conversions

**TAKEN** · not named: a number that loses a part

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-narrowing-conversions` |
| LINUX | `-bugprone-narrowing-conversions` |
| MACOS | `-bugprone-narrowing-conversions` |
| ANDROID | `-bugprone-narrowing-conversions` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-narrowing-conversions](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/narrowing-conversions.html#bugprone-narrowing-conversions)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-branch-clone

**TAKEN** · not named: two branches with the same code

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-branch-clone` |
| LINUX | `-bugprone-branch-clone` |
| MACOS | `-bugprone-branch-clone` |
| ANDROID | `-bugprone-branch-clone` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-branch-clone](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/branch-clone.html#bugprone-branch-clone)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-throwing-static-initialization

**TAKEN** · not named: an exception before main

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-throwing-static-initialization` |
| LINUX | `-bugprone-throwing-static-initialization` |
| MACOS | `-bugprone-throwing-static-initialization` |
| ANDROID | `-bugprone-throwing-static-initialization` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-throwing-static-initialization](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/throwing-static-initialization.html#bugprone-throwing-static-initialization)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-crtp-constructor-accessibility

**TAKEN** · not named: a base that anybody can make

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-crtp-constructor-accessibility` |
| LINUX | `-bugprone-crtp-constructor-accessibility` |
| MACOS | `-bugprone-crtp-constructor-accessibility` |
| ANDROID | `-bugprone-crtp-constructor-accessibility` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-crtp-constructor-accessibility](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/crtp-constructor-accessibility.html#bugprone-crtp-constructor-accessibility)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

### tidy-no-derived-method-shadowing-base-method

**TAKEN** · not named: a function that hides one of the base

| Where | Option |
|---|---|
| WINDOWS | `-bugprone-derived-method-shadowing-base-method` |
| LINUX | `-bugprone-derived-method-shadowing-base-method` |
| MACOS | `-bugprone-derived-method-shadowing-base-method` |
| ANDROID | `-bugprone-derived-method-shadowing-base-method` |

- **Why:** it is left out of the reports, and nobody has written down why
- **Manual:** [bugprone-derived-method-shadowing-base-method](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/bugprone/derived-method-shadowing-base-method.html#bugprone-derived-method-shadowing-base-method)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has written down how many places it would name

## Undecided

### tidy-boolean

**UNDECIDED** · the check readability-simplify-boolean-expr

| Where | Option |
|---|---|
| WINDOWS | `readability-simplify-boolean-expr` |
| LINUX | `readability-simplify-boolean-expr` |
| MACOS | `readability-simplify-boolean-expr` |
| ANDROID | `readability-simplify-boolean-expr` |

- **Why:** !(a > b) is not a <= b when a value is NaN: docs/development/RETAIL_REPLAY_PARITY.md
- **Manual:** [readability-simplify-boolean-expr](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/readability/simplify-boolean-expr.html#readability-simplify-boolean-expr)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-min-max

**UNDECIDED** · the check modernize-min-max-use-initializer-list

| Where | Option |
|---|---|
| WINDOWS | `modernize-min-max-use-initializer-list` |
| LINUX | `modernize-min-max-use-initializer-list` |
| MACOS | `modernize-min-max-use-initializer-list` |
| ANDROID | `modernize-min-max-use-initializer-list` |

- **Why:** the order of the arguments decides between equal values and NaN
- **Manual:** [modernize-min-max-use-initializer-list](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/min-max-use-initializer-list.html#modernize-min-max-use-initializer-list)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-numbers

**UNDECIDED** · the check modernize-use-std-numbers

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-std-numbers` |
| LINUX | `modernize-use-std-numbers` |
| MACOS | `modernize-use-std-numbers` |
| ANDROID | `modernize-use-std-numbers` |

- **Why:** a constant stays the one that the shipped game has
- **Manual:** [modernize-use-std-numbers](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-std-numbers.html#modernize-use-std-numbers)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-parentheses

**UNDECIDED** · the check readability-math-missing-parentheses

| Where | Option |
|---|---|
| WINDOWS | `readability-math-missing-parentheses` |
| LINUX | `readability-math-missing-parentheses` |
| MACOS | `readability-math-missing-parentheses` |
| ANDROID | `readability-math-missing-parentheses` |

- **Why:** an expression of floats stays as the shipped game computes it
- **Manual:** [readability-math-missing-parentheses](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/readability/math-missing-parentheses.html#readability-math-missing-parentheses)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-sign

**UNDECIDED** · the check modernize-use-integer-sign-comparison

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-integer-sign-comparison` |
| LINUX | `modernize-use-integer-sign-comparison` |
| MACOS | `modernize-use-integer-sign-comparison` |
| ANDROID | `modernize-use-integer-sign-comparison` |

- **Why:** a comparison of a signed and an unsigned cell stays as it is: docs/development/RETAIL_REPLAY_PARITY.md
- **Manual:** [modernize-use-integer-sign-comparison](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-integer-sign-comparison.html#modernize-use-integer-sign-comparison)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-copy-initialization

**UNDECIDED** · the check performance-unnecessary-copy-initialization

| Where | Option |
|---|---|
| WINDOWS | `performance-unnecessary-copy-initialization` |
| LINUX | `performance-unnecessary-copy-initialization` |
| MACOS | `performance-unnecessary-copy-initialization` |
| ANDROID | `performance-unnecessary-copy-initialization` |

- **Why:** when a handle is given back is a part of the simulation
- **Manual:** [performance-unnecessary-copy-initialization](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/performance/unnecessary-copy-initialization.html#performance-unnecessary-copy-initialization)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-move

**UNDECIDED** · the check performance-move-const-arg

| Where | Option |
|---|---|
| WINDOWS | `performance-move-const-arg` |
| LINUX | `performance-move-const-arg` |
| MACOS | `performance-move-const-arg` |
| ANDROID | `performance-move-const-arg` |

- **Why:** when a handle is given back is a part of the simulation
- **Manual:** [performance-move-const-arg](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/performance/move-const-arg.html#performance-move-const-arg)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-value-param

**UNDECIDED** · the check performance-unnecessary-value-param

| Where | Option |
|---|---|
| WINDOWS | `performance-unnecessary-value-param` |
| LINUX | `performance-unnecessary-value-param` |
| MACOS | `performance-unnecessary-value-param` |
| ANDROID | `performance-unnecessary-value-param` |

- **Why:** when a handle is given back is a part of the simulation
- **Manual:** [performance-unnecessary-value-param](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/performance/unnecessary-value-param.html#performance-unnecessary-value-param)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-range-copy

**UNDECIDED** · the check performance-for-range-copy

| Where | Option |
|---|---|
| WINDOWS | `performance-for-range-copy` |
| LINUX | `performance-for-range-copy` |
| MACOS | `performance-for-range-copy` |
| ANDROID | `performance-for-range-copy` |

- **Why:** when a handle is given back is a part of the simulation
- **Manual:** [performance-for-range-copy](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/performance/for-range-copy.html#performance-for-range-copy)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-loops

**UNDECIDED** · the check modernize-loop-convert

| Where | Option |
|---|---|
| WINDOWS | `modernize-loop-convert` |
| LINUX | `modernize-loop-convert` |
| MACOS | `modernize-loop-convert` |
| ANDROID | `modernize-loop-convert` |

- **Why:** it keeps the end of a list while a unit that dies can change it
- **Manual:** [modernize-loop-convert](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/loop-convert.html#modernize-loop-convert)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-member-init

**UNDECIDED** · the check modernize-use-default-member-init

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-default-member-init` |
| LINUX | `modernize-use-default-member-init` |
| MACOS | `modernize-use-default-member-init` |
| ANDROID | `modernize-use-default-member-init` |

- **Why:** the layout of the recovered classes stays
- **Manual:** [modernize-use-default-member-init](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-default-member-init.html#modernize-use-default-member-init)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-equals-default

**UNDECIDED** · the check modernize-use-equals-default

| Where | Option |
|---|---|
| WINDOWS | `modernize-use-equals-default` |
| LINUX | `modernize-use-equals-default` |
| MACOS | `modernize-use-equals-default` |
| ANDROID | `modernize-use-equals-default` |

- **Why:** whether a recovered class is trivial stays
- **Manual:** [modernize-use-equals-default](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/modernize/use-equals-default.html#modernize-use-equals-default)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-enum-size

**UNDECIDED** · the check performance-enum-size

| Where | Option |
|---|---|
| WINDOWS | `performance-enum-size` |
| LINUX | `performance-enum-size` |
| MACOS | `performance-enum-size` |
| ANDROID | `performance-enum-size` |

- **Why:** the layout of the recovered classes stays
- **Manual:** [performance-enum-size](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/performance/enum-size.html#performance-enum-size)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-virtual-destructor

**UNDECIDED** · the check cppcoreguidelines-virtual-class-destructor

| Where | Option |
|---|---|
| WINDOWS | `cppcoreguidelines-virtual-class-destructor` |
| LINUX | `cppcoreguidelines-virtual-class-destructor` |
| MACOS | `cppcoreguidelines-virtual-class-destructor` |
| ANDROID | `cppcoreguidelines-virtual-class-destructor` |

- **Why:** the layout of the recovered classes stays
- **Manual:** [cppcoreguidelines-virtual-class-destructor](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/cppcoreguidelines/virtual-class-destructor.html#cppcoreguidelines-virtual-class-destructor)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: no page of ours shows the checksum that a fix of it changed
- **Again:** when somebody has played recorded games with its fixes

### tidy-other-families

**UNDECIDED** · clang-tidy looks for slow, unsafe and unclear code by its checks performance-, misc-, concurrency-, portability- and clang-analyzer-

| Where | Option |
|---|---|
| WINDOWS | `-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*` |
| LINUX | `-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*` |
| MACOS | `-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*` |
| ANDROID | `-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*` |

- **Why:** 130 of the 185 name nothing in the engine, so each would stop the first place
- **Manual:** [clang-tidy-checks](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/list.html#clang-tidy-checks)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: counted on Linux over five sixths of the engine, as one source of the last part did not end in two hours. No command of ours starts clang-tidy: only editors read its file
- **Again:** when a command of `scfa` starts clang-tidy for the changed files

### tidy-analyzer

**UNDECIDED** · the static analyzer looks for null pointers, leaks and values that nobody set

| Where | Option |
|---|---|
| WINDOWS | `clang-analyzer-*` |
| LINUX | `clang-analyzer-*` |
| MACOS | `clang-analyzer-*` |
| ANDROID | `clang-analyzer-*` |

- **Why:** it follows the ways through a function, which no warning does
- **Manual:** [clang-tidy-checks](https://releases.llvm.org/23.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/list.html#clang-tidy-checks)
- **Shown** for LINUX (llvm 23.1.7, 2026-12-25), [`docs/measurements/BUILD_OPTIONS.md`](../../../docs/measurements/BUILD_OPTIONS.md#the-static-analyzer)
  - gives: 324 places in 139 files, by 21 of its checks, in five of six parts of the engine
  - does not: the sixth part was not looked at, and nobody has read the places
- **Not shown** for WINDOWS, MACOS, ANDROID: the engine was counted for Linux alone
- **Again:** when somebody has looked through what it names
