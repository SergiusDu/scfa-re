# The start on a bare machine

## What it is for

Before anything is fetched, compiled or configured, one light look says whether this machine can do it at all. It tells
everything that is missing at once, with the line that brings it, on every system and on GitHub alike. Nothing is ever
made by a tool older than its pin, or by another one that happens to lie there.

## How it works

```mermaid
flowchart LR
  S[scfa, scfa.cmd, workflow, plain configure] --> J[judge: a CMake script]
  J -->|something is missing| X[stop: all of it in one list]
  J --> F[fetch by digest] --> R[rules, by the pinned LLVM] --> C[configure] --> B[build]
```

## Parts

| Part | Answers for |
|---|---|
| list, [`tools.cmake`](../../../../cmake/settings/tools.cmake) | each program: for what it is needed, its least version, its digest, or why only the machine can give it |
| judge | starts each program of the list that this work needs, compares, tells all faults together. No compiler, no network |
| doors | the commands, the first step of a workflow and the first lines of a configure. They only call the judge; GitHub is one more caller |

## States and events

| Case | Then |
|---|---|
| no CMake at all | the door itself says so, with the line that installs it: it is the one thing that a script of CMake cannot say |
| older than the pin | refused with both versions; nothing is fetched yet |
| newer than the pin | taken |
| there, but does not start | told as broken, not as missing |
| a program that is not on the list | is not found: the build looks only where the list points |
| the network fails | the fetch stops with the address; what is there stays whole |

## Judged by

| Must hold | Stops | Shown by |
|---|---|---|
| the comparison of a found version with the needed one is written once | a second judge that drifts | search of the rules; a planted second one |
| each way into a build asks the judge before it fetches, configures or compiles | a door past the judge | every file that starts CMake, Ninja or CTest on this project, scripts for one system too; one planted without it |
| what was judged is what is used: each later step takes the program by the path that the judge gave, and looks for none itself | one compiler judged, another one compiling | another compiler named by a variable or a cache entry only: it is judged, or not used |
| the judge leans on the rows alone, on no file that fetches, configures or chooses a compiler | the first step hanging on the later ones | its includes, by the rule on layers |
| a program that is added or raised changes its row and nothing else | names and versions copied into scripts and workflows | a new row alone makes the judge ask for it |
| the judge is tried with stand-in programs: no network, no real tool, no variable of the machine that it does not name | an answer that hangs on the machine | its tests, run with an empty environment |
| the judge knows no tool by name: what is special about one stands in its row | a branch for each tool | a row with an invented tool |
| the looks of the single doors are gone, but for the one for CMake itself, without which there is no judge | the old way kept beside the new one | search for what they called |
| one answer names all that is missing, too old or broken for this work, kits and libraries of the system too | the first fault alone; a kit refused only by the configure | three faults planted at once, one of them the system's kit |
| what this work needs comes from the rows, never from a list of the door | a door that forgets a program | the programs of the real plan, compared with what the judge asked |
| nothing is asked for that this work does not need | a demand for tools of another system | the same comparison, the other way round |
| a kept answer counts only as long as each program that it names is the same file | a tool taken away or replaced since | a program replaced between two starts |
| each fault says what was found, what is needed and the one next step, and that step brings it | advice that does not help | the step is carried out on a bare machine, then the judge again |
| a program that starts and gives no version it can read is a fault | "unknown" taken as good | a stand-in that prints something else |
| nothing of ours is compiled below the pin or by another compiler | a fallback | a foreign and an old compiler, first on the path |
| the judge starts only programs whose version it asks, each once, and writes and fetches nothing | a check that is itself a build | the record of a run |
| the answer is the same for a person, a workflow and a program that reads it: same faults, same order, an exit that is not zero | a text that only a person understands | the three ways side by side |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| the judge is a CMake script | the same text on every system, and the one program it starts is needed anyway | one script for each shell: the judging twice; a program in C++: it needs the compiler |
| all that is missing at once | each further try costs a whole start | the first fault alone |
| nothing comes from an installed Visual Studio or from Microsoft's packages | two computers with two editions compile two different games; [one stack](../stack/one-stack-on-every-system.md) serves every system | the newest one that is installed; Microsoft's packages by digest |

## Not built yet

The one judge. Today each door looks for itself; the compiler of the rules is refused when it is not the pinned one.

[Rule: everything is built with the pinned tools, or not at all](../../../rules/everything-is-built-with-the-pinned-tools-or-not-at-all.md).
