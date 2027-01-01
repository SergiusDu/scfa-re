# A hole in a check is closed at once

> Whoever finds a way past a check, or a fault that no check sees, closes it **in the same change**, for its **whole class**.

## Why

A known hole is used soon, mostly by mistake. Later nobody remembers it, and the faults that came through stand in many files.

## How

1. **Show it:** plant the fault. That the check passes is the proof of the hole.
2. **Name the class:** which other files, languages, systems and spellings get past in the same way?
3. **Close it in the layer that owns it.** What the project's files can show belongs into [`architecture-guard`](../../tools/architecture-guard), as a rule of its family. Never a check beside it. What only a compiler or a running program can show: a warning, a sanitizer, a test.
4. **As early as it can be known,** by [what is known early is checked first](what-is-known-early-is-checked-first.md).
5. **At no cost that is not needed:** it takes the facts that are read already, and looks only at what changed. Measure all files, one changed, none, before and after.
6. **Keep the planted fault,** and one for each other way of the class.
7. **Cure what it finds today** in the same change.

Not possible in this change? An issue at once, with the planted fault, and it is the next work. A hole through which a stranger could harm players goes to the maintainers in private, never into a public issue.

## Example

A rule could call the system although the layer forbids it: it declared the function by hand instead of including its header.

| | |
|---|---|
| wrong | refuse this one function by its name |
| right | refuse every function that the layer declares and does not define, whatever its name |

## Guard

[`BuildRules.EachRuleHasItsTest`](../../tests/launch/BuildRules.cpp): a rule without a planted breach that was refused does not count, and stops the check.

## Exception

None.
