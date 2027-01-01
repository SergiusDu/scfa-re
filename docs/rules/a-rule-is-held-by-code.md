# A rule is held by code

> A rule, a promise or an agreement exists **only when something refuses its breach**. A sentence in a document, a comment or somebody's memory holds nothing.

## Why

The next person has not read the sentence. The rule is broken without anybody noticing, and the text goes on saying that it holds, which is worse than no text.

## How

1. **A new rule comes with its guard** and the planted breach that the guard was seen refusing, in the same change.
2. **At the earliest place that can see it:** a type or the layout of the code, then a rule of `architecture-guard`, then the configure, then a test.
3. **An exception is a row in the code,** with its reason and what ends it, and is refused when the reason is gone.
4. **What is not held yet** says so where the rule stands, with its design.
5. **The fault teaches:** what was found, what is needed, which risk it is and the next step.

## Example

| | "Windows runs the same tests" |
|---|---|
| wrong | it stands in a guide, and nobody has counted |
| right | the plans of all systems are compared, and the build stops at a gap |

## Guard

[`guide-rule-shape`](../../cmake/settings/rules.cmake) wants this part on each page of a rule. [`guide-rule-guard`](../../tools/architecture-guard/families/documents/guards.cpp) wants the guard that is named here to exist and to name the page. A page that says "not held yet" beside a guard passes both: a reader has to ask it.

## Exception

None. A rule that cannot be held says under "Guard" that it is not held yet, and by what it will be.
