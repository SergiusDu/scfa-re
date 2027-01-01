# Every system is checked alike

> Whatever one system checks, **every system checks**: Windows x64 and x86, Linux, macOS and Android. A check that is missing on one of them is a fault, unless that system itself cannot do it and a row in the code says why.

## Why

A gap is a door. Somebody builds the game on the system that does not look, the fault goes into a release, and there the game computes something else than on the other players' computers: their match ends in a desynchronisation. The fault itself may be small and found at once elsewhere.

## How

1. **No tag means everywhere.** A new test, gate, setting, linter or step stands in the shared place and names no system.
2. **The one tag is an ability:** `NEEDS <ability>`. A system that lacks it has a row with the reason, what covers it meanwhile, and a probe that shows it.
3. **Nobody writes which check runs where.** It follows from 1 and 2, and every pair of check and system is compared with the real plans.
4. **A gap is closed by whoever sees it,** on the system that lacks the check, never by taking the check from the others.
5. **"Nobody has built it", "it was written for Linux" and "it is slow there"** are no reasons.

## Example

| | The mathematics of the simulation must not come from the system |
|---|---|
| wrong | the gate stands in a file that only Linux and macOS read |
| right | one gate over the objects of every system, and a planted call that each of them refuses |

## Guard

[`CommandRules.EachSystemHasItOrAReason`](../../tests/launch/CommandRules.cpp) holds the commands and caches: a system has what the others have, or a reason with its proof. Not held yet for each single check: the family `systems` of `architecture-guard` is [designed](../development/build/proof/the-same-checks-on-every-system.md), and that page lists every gap of today. Until then each reviewer asks it.

## Exception

Only the row of an ability, as in 2. It is refused as soon as the probe says that the system can.
