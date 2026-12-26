# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The settings of ccache, which decide whether an object is taken. They stand on its command line, so that neither the
# environment nor a configuration file of it changes them: cmake/options/compile/compiler-cache.cmake. Where the cache is, and
# how large it may grow, stays the choice of the computer's owner.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row

# GUARDED(sim-parity): an object from the cache is the one that this compiler would make of these sources now.
#   Why: in the simulation an object of other code is a desync with every other player.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/CompilerCacheRules.cpp
#   To change it: repeat the comparison of the objects that the page describes, then change the guard with it.

scfa_setting(cache-reads-all TAKEN cache "ccache reads every header each time, not only those that a source read last time"
  WHY "a new header that hides one of these goes unnoticed in the faster ways, and an object of other code comes from the cache"
  MANUAL "ccache#config_direct_mode"
    "ccache#config_depend_mode"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS direct_mode=false depend_mode=false
  LINUX direct_mode=false depend_mode=false
  MACOS direct_mode=false depend_mode=false
  ANDROID direct_mode=false depend_mode=false)

scfa_setting(cache-knows-the-compiler TAKEN cache "another compiler in the place of this one gives other objects, also with the same size and time"
  WHY "Homebrew gives every build of a package the same times. The digests are of the compiler with its libraries and configuration, and of the options that the build adds to the cache"
  MANUAL "ccache#config_compiler_check"
    "ccache#config_extra_files_to_hash"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS compiler_check=content extra_files_to_hash=<compared>
  LINUX compiler_check=content extra_files_to_hash=<compared>
  MACOS compiler_check=content extra_files_to_hash=<compared>
  ANDROID compiler_check=content extra_files_to_hash=<compared>)

scfa_setting(cache-counts-all TAKEN cache "no option and no header is left out of the comparison"
  WHY "a list that somebody made for another project would leave out one that changes the code"
  MANUAL "ccache#config_ignore_options"
    "ccache#config_ignore_headers_in_manifest"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS ignore_options= ignore_headers_in_manifest=
  LINUX ignore_options= ignore_headers_in_manifest=
  MACOS ignore_options= ignore_headers_in_manifest=
  ANDROID ignore_options= ignore_headers_in_manifest=)

scfa_setting(cache-time-macros TAKEN cache "a source that is read with -fpch-preprocess is not left out"
  WHY "what ccache then no longer looks for are the macros of the time, which do not compile here (the row object-time)"
  MANUAL "ccache#config_sloppiness"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS sloppiness=time_macros
  LINUX sloppiness=time_macros
  MACOS sloppiness=time_macros
  ANDROID sloppiness=time_macros)

scfa_setting(cache-account TAKEN cache "what became of each source is written down"
  WHY "the record of a build says whether the cache was worth it: cmake/base/record/caches.cmake"
  MANUAL "ccache#config_stats_log"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it changes no object. No page of ours shows what it costs"
  WINDOWS stats_log=<record>
  LINUX stats_log=<record>
  MACOS stats_log=<record>
  ANDROID stats_log=<record>)

scfa_setting(cache-names TAKEN cache "what is in the checkout has the same name in every checkout"
  WHY "an object of one worktree is then found by the others, and a message from the cache still names the files of this one"
  MANUAL "ccache#config_base_dir"
    "ccache#config_absolute_paths_in_stderr"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS base_dir=<source> absolute_paths_in_stderr=true
  LINUX base_dir=<source> absolute_paths_in_stderr=true
  MACOS base_dir=<source> absolute_paths_in_stderr=true
  ANDROID base_dir=<source> absolute_paths_in_stderr=true)

scfa_setting(cache-runs-the-compiler TAKEN cache "the compiler of the command runs, known as what it is"
  WHY "a setting of another project could name another compiler"
  MANUAL "ccache#config_compiler"
    "ccache#config_compiler_type"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS compiler= compiler_type=auto
  LINUX compiler= compiler_type=auto
  MACOS compiler= compiler_type=auto
  ANDROID compiler= compiler_type=auto)

scfa_setting(cache-own-files TAKEN cache "no file of the build folder is a file of the cache"
  WHY "a change to the one would change the other for every checkout"
  MANUAL "ccache#config_hard_link"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS hard_link=false
  LINUX hard_link=false
  MACOS hard_link=false
  ANDROID hard_link=false)

scfa_setting(cache-folder TAKEN cache "the build folder is no part of what is compared"
  WHY "the objects of clang-cl name no folder (the row object-folders), and ccache does not know the option that sees to it"
  MANUAL "ccache#config_hash_dir"
  GUARD tests/launch/CompilerCacheRules.cpp
  UNPROVED WINDOWS BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS hash_dir=false
  LINUX "-- ccache knows the option that sees to it, -ffile-prefix-map (https://ccache.dev/manual/latest.html#config_hash_dir)"
  MACOS "-- ccache knows the option that sees to it, -ffile-prefix-map (https://ccache.dev/manual/latest.html#config_hash_dir)"
  ANDROID "-- ccache knows the option that sees to it, -ffile-prefix-map (https://ccache.dev/manual/latest.html#config_hash_dir)")

scfa_setting(cache-of-its-own TAKEN cache "the objects of this project are apart from those of others"
  WHY "scfa clean cache empties them and leaves the others"
  MANUAL "ccache#config_namespace"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it changes no object. No page of ours says more"
  WINDOWS namespace=scfa-re
  LINUX namespace=scfa-re
  MACOS namespace=scfa-re
  ANDROID namespace=scfa-re)

scfa_setting(cache-clones UNDECIDED cache "an object is stored and taken as a clone, without a copy"
  WHY "fewer bytes would be written. Cloned files are not compressed, so the cache holds fewer objects in the same room"
  MANUAL "ccache#config_file_clone"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared time and size with and without it"
  AGAIN "when builds with all objects from the cache were timed both ways on one computer"
  WINDOWS file_clone=true
  LINUX file_clone=true
  MACOS file_clone=true
  ANDROID file_clone=true)
