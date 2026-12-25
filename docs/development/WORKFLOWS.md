# Workflows: the compiled code of master

What a check on GitHub takes from an earlier run instead of compiling it again, who puts it there, and how a job gets it. What each check does stands in its file in [`.github/workflows`](../../.github/workflows).

**Why:** a change of one line made each check compile the whole engine. Now a run on `master` keeps the objects it compiled, and a later run compiles only what its change reaches. The cache may only save time: with an empty one every check says the same, later.

```mermaid
flowchart LR
  push["Push to master"] --> build["A job builds and tests"]
  build -->|"all checks passed"| cache[("GitHub's cache")]
  build --> tidy["tidy-compiled deletes the entry before it"]
  tidy --> cache
  cache -->|"read only"| pr["The same job of a pull request"]
  cache -->|"read"| push
```

## Its parts

| Part | What it alone answers for |
|---|---|
| [`SCFA_COMPILER_CACHE`](../reference/SWITCHES.md#compiler-cache) | which object of the compiler fits: the same as on a developer's computer |
| [`SCFA_LINKER_CACHE`](../reference/SWITCHES.md#linker-cache) | the same for what ThinLTO compiles in the linker, which is most of a released form |
| [`ScfaBuildOnce.cmake`](../../cmake/ScfaBuildOnce.cmake) | what is made once by a digest of all that it is made of: the shader compiler of Android, the interface's textures |
| [`compiled`](../../.github/actions/compiled/action.yml) | brings `ccache` and the newest entry; behind the build says the share of hits and drops what the build did not use |
| [`save-cache`](../../.github/actions/save-cache/action.yml) | the only step that saves, for `master` alone |
| [`tidy-compiled`](../../.github/actions/tidy-compiled/action.yml) | deletes what a newer entry has replaced |
| [`stores.txt`](../../.github/actions/stores.txt) | the largest size of each kind that lies in the cache |

## States and events

| What happens | What follows | Checked by |
|---|---|---|
| no entry, or GitHub's cache does not answer | on `master` everything is compiled and saved; elsewhere the build runs without the caches, as nothing would come of them | `compiled.cmake` |
| a source, header, macro or option is another, or a new header hides an old one | what reads it is compiled | [`compiler-cache.cmake`](../../tests/launch/compiler-cache.cmake), `CompilerCacheRules` |
| the compiler, one of its libraries or the SDK is another | everything is compiled: `ccache` compares their content | the same |
| a file of the entry is damaged | that object is compiled: `ccache` compares its checksum. A link that fails with the cache runs again without it | [`ScfaLinkCached.cmake`](../../cmake/ScfaLinkCached.cmake) |
| the entry is full | what was not used for longest goes first, and the next build compiles it | `ccache` |
| a check fails, or the run is stopped | nothing is saved | the save is the last step: `ActionsCacheRules.CompiledCodeIsTakenAndKeptInOrder` |
| a new entry was saved | the older ones of its kind go; what cannot be deleted waits for the next run | `tidy.cmake` |
| two runs save at once | both entries fit, and the older one goes | the key has the number of the run |

## Decisions

| Decision | Why | Refused |
|---|---|---|
| only `master` writes | a pull request's code stays out of the objects that others get | an entry for each pull request: it would be read by that one alone, and fill the 10 GB |
| releases and the programs that play recorded games compile everything | they ship or prove what they compile | |
| a job takes compiled code only where that was measured to be faster | [Vulkan on macOS](../../.github/workflows/macos-vulkan.yml) builds 271 small objects in 26 s without the cache and in 26 s with each from it, and `master` would need 98 s | the cache in every job |
| one entry for each job | a job asks for all of its objects, so its entry is always one whole build | one for all: it would grow with each form of a build |
| the room is kept by adding up the largest sizes | what each check needs stays, whatever the runs do | a look at how full it is |

## Known holes

| Hole | What covers it |
|---|---|
| a pull request can change its own workflow and fill the cache with entries that only it reads. GitHub then deletes ours | the next build is slow once |
| AddressSanitizer compiles everything: it runs on `master` alone, and may build a commit that somebody names | nobody waits for it in a pull request |

## Giving a job the compiled code

1. [`compiled`](../../.github/actions/compiled/action.yml) before the configure, with `part: <system>-<processor>-<what>`, and the same with `done: "true"` behind the build.
2. Each configure gets `-C tmp/compiled.cmake`, which turns both caches on, or nothing where there is no entry to take.
3. The job that writes has `cache-mode: write`, runs on pushes to `master`, saves behind its last check, and its workflow has the job `tidy`, as in [`linux-client.yml`](../../.github/workflows/linux-client.yml).
4. Its kind gets a row in [`stores.txt`](../../.github/actions/stores.txt).

`ActionsCacheRules` in [`tests/launch`](../../tests/launch/ActionsCacheRules.cpp) finds what does not follow this.
