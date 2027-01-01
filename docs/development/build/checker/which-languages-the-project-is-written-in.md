# Which languages the project is written in

## What it is for

The project is C++ and CMake. A second language needs its own installation, version, linter and tests on each system. This module of
`architecture-guard` keeps what is left of other languages from growing and says into what it goes over. Python is the first.

## How it works

```mermaid
flowchart LR
  git[files that git knows and new ones] --> facts[facts: file, language, lines, lines that start it]
  list[what is old: file and number] --> judge
  table[table of languages] --> judge
  facts --> judge[judge: allowed, grown, shrunk, gone]
  judge --> tell[finding: what, why, into what it is rewritten]
```

1. The core gets facts and two tables, and gives findings. It knows neither git nor files nor a screen.
2. The language of a file is told by its ending or its first line; a start of it by its program's name on a line, comments aside. No
   language is parsed: whatever starts a program has to name it, in a variable and in a text as well.
3. Only changed files are read again; the facts of the others come from the checker's store.

## Parts

| Part | Answers alone for |
|---|---|
| table of languages | for each: allowed, only old ones, or forbidden; into what it goes over; names of its programs; reason |
| list of what is old | each file with its lines, each other file with the lines that start the language |
| judge | whether a file is new, grown, shrunk or gone |
| finder, an adapter | which files there are, and their text |

The facts are arrays by use: file number, language, two counts. The names of files are kept once, beside them.

## States and events

| Case | What happens |
|---|---|
| a new file of a language that is not allowed | refused: written in C++, or in CMake when it only moves files and starts programs |
| an old one gets longer | refused: the change is the moment to rewrite it |
| an old one gets shorter, or goes | its number has to follow, else the room could be filled again unseen |
| a script, workflow or program starts the language on one line more | refused, whatever way it is written |
| the word is something else, as `pip` or `uv` in the game's code | allowed: such words count only with one that the program takes |
| a foreign project's build asks for it | stays in the list, with its reason |
| a new language appears | refused until it has its row, which the owner of the project decides |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| no reader for each language | one was tried for Python: 1,011 lines, and each new way of writing needs one more; the count by name found the same 19 planted ways in 190 | a parser for shell, YAML, CMake, C++ and others |
| counts instead of a yes for old files | an old file would grow for good | a list of names alone |

## Not built yet

The whole module. A first rule for Python with its list lies on a branch and gives the cases to test with.

