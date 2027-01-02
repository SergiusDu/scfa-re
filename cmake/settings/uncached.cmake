# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The compiles that end neither as an object from the cache nor as one kept in it, and are right. ccache has a counter for
# each reason. Two reasons are ours, as ccache cannot count what it never sees: not_handed, a source that CMake measured as
# compiled and that never came to ccache, and cache_off, a build folder without the cache, which is the source then. Any
# other such compile stops a job with the cache: cmake/cache/judge-use.cmake.
# The compiles that the record does not see, and those of builds inside the build, stand in the page with their reasons:
# https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#what-is-compiled-without-the-cache
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
#
#   scfa_uncached(<reason> SOURCE <pattern of the source's path> BECAUSE "<why it needs no cache>")

scfa_uncached(recache SOURCE "/CMakeFiles/scfa-ccache[.]cpp$"
  BECAUSE "the configure compiles this empty file to see that ccache works now, and an old object would say nothing of that")

scfa_uncached(not_handed SOURCE "/src/legacy/math/X87Math64[.]S$"
  BECAUSE "it is assembler, made in a fraction of a second, and the launcher of the cache is for the languages of C alone")
