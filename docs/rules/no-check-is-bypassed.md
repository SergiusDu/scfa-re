# No check is bypassed

> **Going round a check is strictly forbidden, for every agent and every person.** The code is cured in good faith, never the check.

## Why

A list of exceptions is made for code that was there before the check. Once somebody gives their own new code a place in it, the check is green and protects nothing, and the next one does the same.

## How

1. **The only exception is code that is older than the check.** The age of the code counts, not of the file: a new line in an old file gets none.
2. **Forbidden** is each other way past it: a new row or a higher count, a softer rule, a switch, a skipped test, another spelling, folder or language that the check does not see.
3. **A check refuses your work?** Read its reason and give the code the form that it asks for, also when another part has to change for that.
4. **The check is wrong?** Then it is [made exact](a-check-is-never-weakened.md), in a change of its own: the right case passes, and each planted fault is still refused.
5. **No right form is found?** The work stops there and says so. It is not finished.

## Example

| | A new file does work outside a function, and `form-kind` refuses it |
|---|---|
| wrong | a row for it in `exceptions.cmake`, "as its neighbours have" |
| right | the work moves into a function that the command calls |

## Guard

- [`exception-for-new-code`](../../tools/architecture-guard/families/build/exception-for-new-code.cpp) refuses such an exception in every list; [how](../development/build/CHECKS.md#exceptions-for-new-code).
- [Its second half](../../tools/architecture-guard/families/build/no-way-round.cpp) refuses a refusal without the ban, and rules that are asked without this comparison.
- [`rule-coverage`](../../tools/architecture-guard/families/build/rule-page.h) refuses a rule or a planted fault less.

## Exception

Code that is older than the check, in the change that brings the check.
