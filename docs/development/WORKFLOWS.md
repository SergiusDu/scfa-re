# Workflows

What stands in a workflow and what in a command, and what a check on GitHub takes from an earlier run instead of compiling it again.

## A workflow says when, where and with which rights

**How something is built or tested stands in one place,** the file of the same name in [`cmake/launch/checks`](../../cmake/launch/checks). GitHub and a developer's computer run it by the same command:

```yaml
- run: ./scfa check linux-client --job build-and-test
```

| Stands in the workflow | Stands in the file of `check` |
|---|---|
| what starts it, on which computers, with which rights | what the commands need: a system, a processor, programs |
| the checkout, the tools of [`tools.cmake`](../../cmake/settings/tools.cmake), the caches | presets, options, targets, tests, and their order |
| what is kept: artifacts, entries of the cache | the folder of each build, `build/check-<workflow>-<job>` |

- **A red job is repeated here** with the line that it ends with, `./scfa check <workflow> --job <job>`, on a computer of that system.
- **A job that was asked for by name does all or fails.** What it lacks is a failure then, and so is a job that runs nothing. Without `--job`, `check` runs every job that this computer can and says at its end what it left out.
- **A run that is started by hand builds the branch it is started for.** An input can name another commit; empty, it names none. The page of each run says which commit was built.
- **A job of a workflow that no pull request starts** says so with `scfa_check_only_asked("<reason>")`. `check` leaves it out, and `--job` runs it.
- **What only GitHub's computer may run,** such as a test that changes `PATH`, stands there as `scfa_check_run_on_github("<reason>" <command>)`.
- **A job that tests what another one built** names it: `scfa_check_built_by(<job>)`. On GitHub the workflow brings the programs to the same folder.
- **Old commits:** "Replay check" and "Replay parity" build the commit that somebody names, by that commit's own `scfa`. One from before `--job` is refused at the start, and has to take `master` in.

The rule `workflow-direct-build` checks the commands a workflow starts, including build commands in shell scripts it calls. The shared steps in [`.github/actions`](../../.github/actions) may start `cmake -P` to bring the tools with which `scfa` starts. [`check-files.cmake`](../../cmake/launch/check-files.cmake) checks that each workflow job has a check and that each check job has a caller.
The rule `workflow-entry-paths` checks launch and script references. The rules `workflow-command-names` and `workflow-command-triggers` check command calls and the paths that trigger the command tests.

## The compiled code of master

**Why:** a change of one line made each check compile the whole engine. Now a run on `master` keeps the objects it compiled, and a later run compiles only what its change reaches. The cache may only save time: with an empty one every check says the same, later.

```mermaid
flowchart LR
  push["Push to master"] --> build["A job builds and tests"]
  build -->|"all checks passed"| cache[("GitHub's cache")]
  cache -->|"a new entry was saved"| replaced["replaced-entries deletes the older ones"]
  replaced --> cache
  cache -->|"read only"| pr["The same job of a pull request"]
  cache -->|"read"| push
```

### Its parts

| Part | What it alone answers for |
|---|---|
| [`SCFA_COMPILER_CACHE`](../reference/SWITCHES.md#compiler-cache) | which object of the compiler fits: the same as on a developer's computer |
| [`SCFA_LINKER_CACHE`](../reference/SWITCHES.md#linker-cache) | the same for what ThinLTO compiles in the linker, which is most of a released form |
| [`cmake/cache/build-once.cmake`](../../cmake/cache/build-once.cmake) | what is made once by a digest of all that it is made of: the shader compiler of Android, the interface's textures |
| [`compiled`](../../.github/actions/compiled/action.yml) | brings `ccache` and the newest entry; behind the build says the share of hits and drops what the build did not use |
| [`save-cache`](../../.github/actions/save-cache/action.yml) | the only step that saves, for `master` alone |
| [`replaced-entries`](../../.github/actions/replaced-entries/action.yml) | deletes what a newer entry has replaced: [`cache-entries.yml`](../../.github/workflows/cache-entries.yml) starts it behind each run that may have saved one |
| [`github-cache-entries.cmake`](../../cmake/settings/github-cache-entries.cmake) | who saves each kind of entry, its largest size, and what replaces it |

### States and events

| What happens | What follows | Checked by |
|---|---|---|
| no entry, or GitHub's cache does not answer | on `master` everything is compiled and saved; elsewhere the build runs without the caches, as nothing would come of them | `compiled.cmake` |
| a source, header, macro or option is another, or a new header hides an old one | what reads it is compiled | [`compiler-cache.cmake`](../../tests/launch/compiler-cache.cmake) |
| the compiler is another | everything is compiled: `ccache` compares its content. A header of the SDK stands in the text of each source that reads it | the same |
| a file of the entry is damaged | that object is compiled: `ccache` compares its checksum. A link that fails with the cache runs again without it | [`cmake/cache/link-cached.cmake`](../../cmake/cache/link-cached.cmake) |
| the entry is full | what was not used for longest goes first, and the next build compiles it | `ccache` |
| a check fails, or the run is stopped | nothing is saved | the save is the last step: the rule `workflow-compiled-cache` |
| a new entry was saved | the older ones of its kind go; what cannot be deleted waits for the next run | [`replaced-cache-entries.cmake`](../../cmake/launch/github/replaced-cache-entries.cmake) |
| two runs save at once | both entries fit, and the older one goes | the key has the number of the run |

### Decisions

| Decision | Why | Refused |
|---|---|---|
| only `master` writes | a pull request's code stays out of the objects that others get | an entry for each pull request: it would be read by that one alone, and fill the 10 GB |
| releases and the programs that play recorded games compile everything | they ship or prove what they compile | |
| a job takes compiled code only where that was measured to be faster | [Vulkan on macOS](../../.github/workflows/macos-vulkan.yml) builds 271 small objects in 26 s without the cache and in 26 s with each from it, and `master` would need 98 s | the cache in every job |
| one entry for each job | a job asks for all of its objects, so its entry is always one whole build | one for all: it would grow with each form of a build |
| the room is kept by adding up the largest sizes | what each check needs stays, whatever the runs do | a look at how full it is |

### Known holes

| Hole | What covers it |
|---|---|
| a pull request can change its own workflow and fill the cache with entries that only it reads. GitHub then deletes ours | the next build is slow once |

### Giving a job the compiled code

1. [`compiled`](../../.github/actions/compiled/action.yml) before the command, with `part: <system>-<processor>-<what>`, and the same with `done: "true"` behind it.
2. It names a file with settings in `SCFA_CHECK_SETTINGS`. Each configure of `scfa check`, `scfa build` and `scfa test` takes that file, which turns both caches on, or nothing where there is no entry to take.
3. The job that writes has `cache-mode: write`, runs on pushes to `master` and saves behind its last check, as in [`linux-client.yml`](../../.github/workflows/linux-client.yml).
4. Its kind gets a row in [`github-cache-entries.cmake`](../../cmake/settings/github-cache-entries.cmake), with `NEWEST_OF`, and the name of its workflow stands behind `workflow_run: workflows:` in [`cache-entries.yml`](../../.github/workflows/cache-entries.yml).

The rule `workflow-compiled-cache` checks the order, and the rule `workflow-cache-stores` compares the list with what the workflows save and delete.
The rule `workflow-cache-keys` checks that the save and restore steps agree.
