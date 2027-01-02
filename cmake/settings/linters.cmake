# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The checks of clang-tidy. It reads them from .clang-tidy alone, so cmake/launch/check-option-rows.cmake compares the two. It only
# reports: never take a fix of it without reading what it does to the simulation.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row


scfa_setting(tidy-none-by-itself TAKEN lint "no check is on that no row names"
  WHY "a raise brings new checks, and the fix of one can change a checksum"
  MANUAL "clang-tools/clang-tidy/checks/list.html#clang-tidy-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it follows from the manual"
  WINDOWS -*
  LINUX -*
  MACOS -*
  ANDROID -*)

scfa_setting(tidy-use-override TAKEN lint "a function that overrides says so"
  WHY "it is how the sources are written, and its fix changes no value"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-override.html#modernize-use-override"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the objects before and after"
  WINDOWS modernize-use-override
  LINUX modernize-use-override
  MACOS modernize-use-override
  ANDROID modernize-use-override)

scfa_setting(tidy-use-using TAKEN lint "using in the place of typedef"
  WHY "it is how the sources are written, and its fix changes no value"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-using.html#modernize-use-using"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the objects before and after"
  WINDOWS modernize-use-using
  LINUX modernize-use-using
  MACOS modernize-use-using
  ANDROID modernize-use-using)

scfa_setting(tidy-use-nullptr TAKEN lint "nullptr in the place of 0"
  WHY "it is how the sources are written, and its fix changes no value"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-nullptr.html#modernize-use-nullptr"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the objects before and after"
  WINDOWS modernize-use-nullptr
  LINUX modernize-use-nullptr
  MACOS modernize-use-nullptr
  ANDROID modernize-use-nullptr)

scfa_setting(tidy-deprecated-headers TAKEN lint "the headers of C by their names in C++"
  WHY "it is how the sources are written, and its fix changes no value"
  MANUAL "clang-tools/clang-tidy/checks/modernize/deprecated-headers.html#modernize-deprecated-headers"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the objects before and after"
  WINDOWS modernize-deprecated-headers
  LINUX modernize-deprecated-headers
  MACOS modernize-deprecated-headers
  ANDROID modernize-deprecated-headers)

scfa_setting(tidy-use-bool-literals TAKEN lint "true and false in the place of 1 and 0"
  WHY "it is how the sources are written, and its fix changes no value"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-bool-literals.html#modernize-use-bool-literals"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared the objects before and after"
  WINDOWS modernize-use-bool-literals
  LINUX modernize-use-bool-literals
  MACOS modernize-use-bool-literals
  ANDROID modernize-use-bool-literals)

scfa_setting(tidy-bugs TAKEN lint "the checks that look for mistakes"
  WHY "each new one is looked at, and is left out below by its name"
  MANUAL "clang-tools/clang-tidy/checks/list.html#clang-tidy-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has counted what they found"
  WINDOWS bugprone-*
  LINUX bugprone-*
  MACOS bugprone-*
  ANDROID bugprone-*)

scfa_setting(tidy-no-easily-swappable-parameters TAKEN lint "not named: two arguments of one type side by side"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/easily-swappable-parameters.html#bugprone-easily-swappable-parameters"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-easily-swappable-parameters
  LINUX -bugprone-easily-swappable-parameters
  MACOS -bugprone-easily-swappable-parameters
  ANDROID -bugprone-easily-swappable-parameters)

scfa_setting(tidy-no-reserved-identifier TAKEN lint "not named: a name that belongs to the compiler"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/reserved-identifier.html#bugprone-reserved-identifier"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-reserved-identifier
  LINUX -bugprone-reserved-identifier
  MACOS -bugprone-reserved-identifier
  ANDROID -bugprone-reserved-identifier)

scfa_setting(tidy-no-suspicious-memory-comparison TAKEN lint "not named: a comparison of memory that is no comparison of values"
  WHY "tests of the bits of a float are meant: -0.0 is not zero"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/suspicious-memory-comparison.html#bugprone-suspicious-memory-comparison"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-suspicious-memory-comparison
  LINUX -bugprone-suspicious-memory-comparison
  MACOS -bugprone-suspicious-memory-comparison
  ANDROID -bugprone-suspicious-memory-comparison)

scfa_setting(tidy-no-narrowing-conversions TAKEN lint "not named: a number that loses a part"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/narrowing-conversions.html#bugprone-narrowing-conversions"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-narrowing-conversions
  LINUX -bugprone-narrowing-conversions
  MACOS -bugprone-narrowing-conversions
  ANDROID -bugprone-narrowing-conversions)

scfa_setting(tidy-no-branch-clone TAKEN lint "not named: two branches with the same code"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/branch-clone.html#bugprone-branch-clone"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-branch-clone
  LINUX -bugprone-branch-clone
  MACOS -bugprone-branch-clone
  ANDROID -bugprone-branch-clone)

scfa_setting(tidy-no-throwing-static-initialization TAKEN lint "not named: an exception before main"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/throwing-static-initialization.html#bugprone-throwing-static-initialization"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-throwing-static-initialization
  LINUX -bugprone-throwing-static-initialization
  MACOS -bugprone-throwing-static-initialization
  ANDROID -bugprone-throwing-static-initialization)

scfa_setting(tidy-no-crtp-constructor-accessibility TAKEN lint "not named: a base that anybody can make"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/crtp-constructor-accessibility.html#bugprone-crtp-constructor-accessibility"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-crtp-constructor-accessibility
  LINUX -bugprone-crtp-constructor-accessibility
  MACOS -bugprone-crtp-constructor-accessibility
  ANDROID -bugprone-crtp-constructor-accessibility)

scfa_setting(tidy-no-derived-method-shadowing-base-method TAKEN lint "not named: a function that hides one of the base"
  WHY "it is left out of the reports, and nobody has written down why"
  MANUAL "clang-tools/clang-tidy/checks/bugprone/derived-method-shadowing-base-method.html#bugprone-derived-method-shadowing-base-method"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has written down how many places it would name"
  WINDOWS -bugprone-derived-method-shadowing-base-method
  LINUX -bugprone-derived-method-shadowing-base-method
  MACOS -bugprone-derived-method-shadowing-base-method
  ANDROID -bugprone-derived-method-shadowing-base-method)

# ---- Left out, since a fix of theirs can change what the simulation computes ----

scfa_setting(tidy-boolean UNDECIDED lint "the check readability-simplify-boolean-expr"
  WHY "!(a > b) is not a <= b when a value is NaN: docs/development/RETAIL_REPLAY_PARITY.md"
  MANUAL "clang-tools/clang-tidy/checks/readability/simplify-boolean-expr.html#readability-simplify-boolean-expr"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS readability-simplify-boolean-expr
  LINUX readability-simplify-boolean-expr
  MACOS readability-simplify-boolean-expr
  ANDROID readability-simplify-boolean-expr)

scfa_setting(tidy-min-max UNDECIDED lint "the check modernize-min-max-use-initializer-list"
  WHY "the order of the arguments decides between equal values and NaN"
  MANUAL "clang-tools/clang-tidy/checks/modernize/min-max-use-initializer-list.html#modernize-min-max-use-initializer-list"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS modernize-min-max-use-initializer-list
  LINUX modernize-min-max-use-initializer-list
  MACOS modernize-min-max-use-initializer-list
  ANDROID modernize-min-max-use-initializer-list)

scfa_setting(tidy-numbers UNDECIDED lint "the check modernize-use-std-numbers"
  WHY "a constant stays the one that the shipped game has"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-std-numbers.html#modernize-use-std-numbers"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS modernize-use-std-numbers
  LINUX modernize-use-std-numbers
  MACOS modernize-use-std-numbers
  ANDROID modernize-use-std-numbers)

scfa_setting(tidy-parentheses UNDECIDED lint "the check readability-math-missing-parentheses"
  WHY "an expression of floats stays as the shipped game computes it"
  MANUAL "clang-tools/clang-tidy/checks/readability/math-missing-parentheses.html#readability-math-missing-parentheses"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS readability-math-missing-parentheses
  LINUX readability-math-missing-parentheses
  MACOS readability-math-missing-parentheses
  ANDROID readability-math-missing-parentheses)

scfa_setting(tidy-sign UNDECIDED lint "the check modernize-use-integer-sign-comparison"
  WHY "a comparison of a signed and an unsigned cell stays as it is: docs/development/RETAIL_REPLAY_PARITY.md"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-integer-sign-comparison.html#modernize-use-integer-sign-comparison"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS modernize-use-integer-sign-comparison
  LINUX modernize-use-integer-sign-comparison
  MACOS modernize-use-integer-sign-comparison
  ANDROID modernize-use-integer-sign-comparison)

scfa_setting(tidy-copy-initialization UNDECIDED lint "the check performance-unnecessary-copy-initialization"
  WHY "when a handle is given back is a part of the simulation"
  MANUAL "clang-tools/clang-tidy/checks/performance/unnecessary-copy-initialization.html#performance-unnecessary-copy-initialization"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS performance-unnecessary-copy-initialization
  LINUX performance-unnecessary-copy-initialization
  MACOS performance-unnecessary-copy-initialization
  ANDROID performance-unnecessary-copy-initialization)

scfa_setting(tidy-move UNDECIDED lint "the check performance-move-const-arg"
  WHY "when a handle is given back is a part of the simulation"
  MANUAL "clang-tools/clang-tidy/checks/performance/move-const-arg.html#performance-move-const-arg"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS performance-move-const-arg
  LINUX performance-move-const-arg
  MACOS performance-move-const-arg
  ANDROID performance-move-const-arg)

scfa_setting(tidy-value-param UNDECIDED lint "the check performance-unnecessary-value-param"
  WHY "when a handle is given back is a part of the simulation"
  MANUAL "clang-tools/clang-tidy/checks/performance/unnecessary-value-param.html#performance-unnecessary-value-param"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS performance-unnecessary-value-param
  LINUX performance-unnecessary-value-param
  MACOS performance-unnecessary-value-param
  ANDROID performance-unnecessary-value-param)

scfa_setting(tidy-range-copy UNDECIDED lint "the check performance-for-range-copy"
  WHY "when a handle is given back is a part of the simulation"
  MANUAL "clang-tools/clang-tidy/checks/performance/for-range-copy.html#performance-for-range-copy"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS performance-for-range-copy
  LINUX performance-for-range-copy
  MACOS performance-for-range-copy
  ANDROID performance-for-range-copy)

scfa_setting(tidy-loops UNDECIDED lint "the check modernize-loop-convert"
  WHY "it keeps the end of a list while a unit that dies can change it"
  MANUAL "clang-tools/clang-tidy/checks/modernize/loop-convert.html#modernize-loop-convert"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS modernize-loop-convert
  LINUX modernize-loop-convert
  MACOS modernize-loop-convert
  ANDROID modernize-loop-convert)

scfa_setting(tidy-member-init UNDECIDED lint "the check modernize-use-default-member-init"
  WHY "the layout of the recovered classes stays"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-default-member-init.html#modernize-use-default-member-init"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS modernize-use-default-member-init
  LINUX modernize-use-default-member-init
  MACOS modernize-use-default-member-init
  ANDROID modernize-use-default-member-init)

scfa_setting(tidy-equals-default UNDECIDED lint "the check modernize-use-equals-default"
  WHY "whether a recovered class is trivial stays"
  MANUAL "clang-tools/clang-tidy/checks/modernize/use-equals-default.html#modernize-use-equals-default"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS modernize-use-equals-default
  LINUX modernize-use-equals-default
  MACOS modernize-use-equals-default
  ANDROID modernize-use-equals-default)

scfa_setting(tidy-enum-size UNDECIDED lint "the check performance-enum-size"
  WHY "the layout of the recovered classes stays"
  MANUAL "clang-tools/clang-tidy/checks/performance/enum-size.html#performance-enum-size"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS performance-enum-size
  LINUX performance-enum-size
  MACOS performance-enum-size
  ANDROID performance-enum-size)

scfa_setting(tidy-virtual-destructor UNDECIDED lint "the check cppcoreguidelines-virtual-class-destructor"
  WHY "the layout of the recovered classes stays"
  MANUAL "clang-tools/clang-tidy/checks/cppcoreguidelines/virtual-class-destructor.html#cppcoreguidelines-virtual-class-destructor"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "no page of ours shows the checksum that a fix of it changed"
  AGAIN "when somebody has played recorded games with its fixes"
  WINDOWS cppcoreguidelines-virtual-class-destructor
  LINUX cppcoreguidelines-virtual-class-destructor
  MACOS cppcoreguidelines-virtual-class-destructor
  ANDROID cppcoreguidelines-virtual-class-destructor)

scfa_setting(tidy-other-families UNDECIDED lint "clang-tidy looks for slow, unsafe and unclear code by its checks performance-, misc-, concurrency-, \
portability- and clang-analyzer-"
  WHY "130 of the 185 name nothing in the engine, so each would stop the first place"
  MANUAL "clang-tools/clang-tidy/checks/list.html#clang-tidy-checks"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "counted on Linux over five sixths of the engine, as one source of the last part did not end in two hours. No \
command of ours starts clang-tidy: only editors read its file"
  AGAIN "when a command of `scfa` starts clang-tidy for the changed files"
  WINDOWS "-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*"
  LINUX "-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*"
  MACOS "-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*"
  ANDROID "-Checks=performance-*,misc-*,concurrency-*,portability-*,clang-analyzer-*")
