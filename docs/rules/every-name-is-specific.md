# Every name is specific

> A name says **exactly what the thing does, no more**, and nobody can take it for its neighbour.

## Why

- **A search is how code is found,** by people and by AI. Repeated names cost people time and AI tokens because each match has to be opened.
- **A wide name on a narrow thing** promises what is not there. Others use it wrongly, or build the same again.
- **Names that hardly differ** hide each other: the wrong one is changed.

## How

1. **As narrow as the thing itself.** It handles one case, one format or one system: the name says which one.
2. **Different from its neighbours at a glance:** the word that parts the two stands in both names.
3. **Read alone it is enough,** without the folder, the class or the code around it, for whoever finds it in a search.
4. **The thing grows or shrinks: its name follows,** in every place that uses it. A second duty is a second thing, not a wider name.
5. **A general word stays for what is general:** only what really serves all cases may have it.
6. **One thing has one word** everywhere. The [naming settings](../../cmake/settings/specific-names.cmake) list the empty words.

| Where | Names |
|---|---|
| Files | files, folders, documents, headings, pictures |
| Code | namespaces, classes, structs, enums and their values, functions, parameters, variables, constants, macros, templates, types |
| Build | targets, options, presets, modes, caches |
| Checks | tests, test cases, rules, gates |
| Outside | commands, switches, environment variables, settings, messages |
| Work | scripts, workflows, jobs, steps, artifacts, branches, issues, pull requests, instructions for agents |

## Example

| Wrong | Why | Right |
|---|---|---|
| `disk` | only asks how the disk treats letters | `disk-ignores-letter-case` |
| `write`, `write-file` | which one is which? | `write-or-stop`, `write-or-report-failure` |
| `Process()` | reads one format | `ReadNinjaPlan()` |

## Guard

[`BuildRules.RulesCarryTheirSamples`](../../tests/launch/BuildRules.cpp) runs the
[`DuplicateNames`, `NeighbourNamePrefixes` and `EmptyNames` cases](../../tools/architecture-guard/families/names/specific-name-policy.h).
The cases cover shared names, prefixes, empty words and a second kind of thing. Reviewers judge the meaning.

## Exception

A name that the original game, its files or mods use stays as it is there.
