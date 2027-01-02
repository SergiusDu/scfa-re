# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1009
#
# What the workflows keep in GitHub's cache, which has 10 GB for the whole repository and deletes what was not read for
# longest when it is full. All that is saved has a row here. The rows together, and the largest of what lies there twice
# while a new entry takes the place of an old one, fit into that limit: the rule `workflow-cache-stores`.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
#
# scfa_cache_kind(<what each of its keys begins with>
#   WRITER <workflow>...      who saves it, each one
#   MOST <MB>                 how large all entries of this kind may be together, as GitHub counts them, compressed. For
#                             compiled code ccache gets its limit by it (.github/actions/compiled/compiled.cmake)
#   NEWEST_OF <expression>    a newer entry takes the place of those that begin with the same match: the older ones are
#                             deleted by .github/actions/replaced-entries, behind the run that saved
#                             (.github/workflows/cache-entries.yml). Without it cache-downloads.yml keeps the one that
#                             the files of master name, or the name holds a version and GitHub deletes the entry when
#                             nobody has read it for a week
#   TWICE <MB>)               how much of it lies there twice at the most, new beside old. Without it, MOST. The job
#                             that saves deletes then itself: right behind the save, or with 0 right before it

# ---- What a build downloads ----
scfa_cache_kind(deps- WRITER cache-downloads.yml MOST 250)
scfa_cache_kind(windows-downloads- WRITER cache-downloads.yml MOST 1200)
scfa_cache_kind(gradle-caches- WRITER android-client.yml MOST 600)
scfa_cache_kind(android-gradle- WRITER android-client.yml MOST 150)
scfa_cache_kind(go- WRITER game-hosting.yml MOST 200) # steps.go.outputs.key: the system and the version of Go

# ---- Compiled code ----
# One entry for each job that takes it, <kind><compiler>-<run>-<attempt>, from its last run on master that compiled
# enough. What ships and what plays recorded games compiles everything itself.
scfa_cache_kind(compiled-linux-x64-dev- WRITER linux-client.yml MOST 140 NEWEST_OF "^compiled-linux-x64-dev-")
scfa_cache_kind(compiled-linux-x64-release- WRITER linux-client.yml MOST 120 NEWEST_OF "^compiled-linux-x64-release-")
scfa_cache_kind(compiled-linux-x64-memory- WRITER asan.yml MOST 160 NEWEST_OF "^compiled-linux-x64-memory-")
scfa_cache_kind(compiled-android-arm64-client- WRITER android-client.yml MOST 440
  NEWEST_OF "^compiled-android-arm64-client-")
scfa_cache_kind(compiled-android-arm64-sim- WRITER android-sim.yml MOST 400 NEWEST_OF "^compiled-android-arm64-sim-")
scfa_cache_kind(compiled-windows-x64-commands- WRITER windows-commands.yml MOST 50
  NEWEST_OF "^compiled-windows-x64-commands-")
scfa_cache_kind(compiled-windows-x64-links- WRITER net-compat.yml MOST 50 NEWEST_OF "^compiled-windows-x64-links-")
scfa_cache_kind(compiled-windows-x64-setup- WRITER release-checks.yml MOST 50 NEWEST_OF "^compiled-windows-x64-setup-")

# ---- What the replay checks play ----
# An entry has all of the one before it and what came since, so its name ends with a count.
# Four of its jobs run at once, and the largest entry has 155 MB. A lost range means thousands of requests to FAF
# again, so the old one goes only when the new one is there.
scfa_cache_kind(replays- WRITER parity-prewarm.yml MOST 3000 NEWEST_OF "^replays-[0-9]+-b[0-9]+-" TWICE 620)
# Of two versions of the game. The new maps have no room beside the old ones, and lost they are one download.
scfa_cache_kind(maps- WRITER parity-prewarm.yml MOST 2600 NEWEST_OF "^maps-[0-9]+-" TWICE 0)
scfa_cache_kind(m28- WRITER parity-prewarm.yml MOST 50 NEWEST_OF "^m28-[0-9]+-")
scfa_cache_kind(index- WRITER parity-prewarm.yml MOST 5 NEWEST_OF "^index-[0-9]+-")
scfa_cache_kind(game- WRITER parity-prewarm.yml MOST 80)
scfa_cache_kind(retail- WRITER parity-prewarm.yml MOST 70)

# ---- For a comparison ----
scfa_cache_kind(client-size- WRITER linux-client.yml android-client.yml MOST 5
  NEWEST_OF "^client-size-[a-z]+-[a-z0-9]+-")
