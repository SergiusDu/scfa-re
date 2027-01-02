# An architecture guard reads words

> A check that reads the project's files works on the **words** that a tokenizer cuts them into. A regular expression is refused.

## Why

`std::regex` took 850 times as long as a tokenizer on our own files, and counted 184 calls that stand in comments and texts ([measured](../measurements/CHECK_READING.md)). A slow check is run less often.

## How

1. Take the reader of the kind of file: [`read-build-text.h`](../../tools/project-rules/readers/read-build-text.h).
2. Compare its words: a name, its place, its neighbours.
3. No reader for this kind? Write one that cuts the file in one pass, with a test of its comments and texts.

## Example

```cpp
// wrong: reads the whole text, and finds the comment "# include(x)" too
std::regex_search(text, std::regex(R"(include\()"));

// right
command.name == "include"
```

## Guard

[`BuildRules.RulesCarryTheirSamples`](../../tests/launch/BuildRules.cpp): the rule `check-regex` names the file and line for both forms of an include. What still stands is counted in [`exceptions.cmake`](../../cmake/settings/exceptions.cmake): the number of a file only falls.

## Exception

A case that words cannot decide: a row in [`exceptions.cmake`](../../cmake/settings/exceptions.cmake) says why.
