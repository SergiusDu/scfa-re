# Every fact has one source of truth

> A setting, a version, a list, a command or a rule is written in **one place**. Everything else reads it or links it.

## Why

Copies drift apart, and nobody is told: the compilers' versions stood in 21 files ([#825](https://github.com/Draiget/scfa-re/issues/825)), and one of five released games was fully optimized ([#869](https://github.com/Draiget/scfa-re/issues/869)).

## How

1. Find the source of the fact:

   | Fact | Source | Read by | A copy fails in |
   |---|---|---|---|
   | build setting | [`cmake/settings`](../../cmake/settings) | every build | [its rule](every-build-setting-stands-in-cmake-settings.md) |
   | version of a tool, a library or an image | [`tools.cmake`](../../cmake/settings/tools.cmake) | builds, commands, workflows | [its rule](every-version-stands-in-one-file.md) |
   | systems and processors | [`support.cmake`](../../cmake/settings/support.cmake) | builds, [the table of commands](../development/COMMANDS.md#on-each-system) | [`EachSystemHasItOrAReason`](../../tests/launch/CommandRules.cpp) |
   | released game | [`CMakePresets.json`](../../CMakePresets.json), `release-<package>` | `scfa package`, [the nightly](../../.github/workflows/nightly-release.yml) | [`EachReleasedPackageHasItsJob`](../../tests/launch/ReleaseRules.cpp) |
   | linter | [`linters`](../../cmake/launch/linters) | `format`, `test`, `check`, GitHub | [`workflow-script-lint`](../../tools/architecture-guard/families/workflows/policy.cpp) |
   | rule | this folder | [CONTRIBUTING](../../CONTRIBUTING.md#rules) | [`guide-rule-name`](../../tools/architecture-guard/families/documents/names.cpp) |

2. Read it. [In a text, link it](a-document-links-what-changes.md) and leave the value out.
3. A new kind of fact gets its source, its guard and a row above.

## Example

| | A guide |
|---|---|
| wrong | lists the options that keep the simulation equal |
| right | links [`exact.cmake`](../../cmake/settings/exact.cmake), which has them |

## Guard

The last column, such as [`workflow-script-lint`](../../tools/architecture-guard/families/workflows/policy.cpp) for a second list.

## Exception

The rule `workflow-tool-values` checks copies in workflow fields such as `container:` and input defaults. [`ToolRules.CopiesInDockerAreEqual`](../../tests/launch/ToolRules.cpp) checks Docker arguments.
