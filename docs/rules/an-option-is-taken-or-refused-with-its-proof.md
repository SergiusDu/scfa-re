# An option is taken or refused with its proof

> Each option of a build tool has **one row**, taken or refused, with its reason, manual and proof. **Fill every field;** change an option **only with a new proof.**

## Why

An option without its reason is switched off by the next one who does not know it, or tried again each year. A guess that reads like a fact is worse: others build on it.

## How

1. Look at the [page of the tool](../reference/build-options/README.md): is it there, refused, or not shown yet?
2. Read the [manual](../../cmake/settings/manuals.cmake) of the pinned release.
3. Try it. Write what was built, with what, and what was seen into a page of `docs/`. A log on GitHub is deleted after some weeks.
4. Write the row: [its fields](../development/build/OPTION_ROWS.md#a-row).
   - A number comes from that page alone. What is not known is `UNPROVED`, with what is missing.
   - What did not help is `REFUSED`, with its proof and `AGAIN`. **Never** delete a row.
5. Run [`pages.cmake`](../../cmake/options/pages.cmake) with `cmake -P`, and commit the pages with the row.

## Example

```cmake
# wrong: the option changed, the proof is of the old one
PROOF LINUX+X64 OF <new digest> WITH "llvm <release>" ON <old day> GIVES "5 % less time" ...

# right: nobody has measured it there
UNPROVED WINDOWS BECAUSE "nobody has timed a game with and without it"
```

## Guard

- [`row-fields.cmake`](../../cmake/options/row-fields.cmake) stops each configure at a field that is missing and at options that are no longer those of their proof.
- [`check-option-rows.cmake`](../../cmake/launch/check-option-rows.cmake) holds a pull request against the commit it starts from, by [`compare-rows.cmake`](../../cmake/options/compare-rows.cmake).
- [`BuildRules.AnOptionSaysWhyAndHowThatWasShown`](../../tests/launch/BuildRules.cpp) plants each fault.

## Exception

What was `UNPROVED` before a change may stay so while its options stay the same.
