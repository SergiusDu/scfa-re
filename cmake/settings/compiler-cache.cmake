# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The settings of ccache, which decide whether an object is taken. They stand on its command line, so that neither the
# environment nor a configuration file of it changes them: cmake/options/compile/compiler-cache.cmake gives them to
# CMAKE_<LANG>_COMPILER_LAUNCHER, with ccache itself before the compiler. The last row alone is left out where the
# computer's owner chose a folder for ccache: cmake/cache/compiled-objects-by-kind.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row

# GUARDED(sim-parity): an object from the cache is the one that this compiler would make of these sources now.
#   Why: in the simulation an object of other code is a desync with every other player.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/compiler-cache.cmake
#   To change it: repeat the comparison of the objects that the page describes, then change the guard with it.

scfa_setting(cache-reads-all TAKEN cache "ccache reads every header each time, not only those that a source read last time"
  WHY "a new header that hides one of these goes unnoticed in the faster ways, and an object of other code comes from the cache"
  MANUAL "ccache#config_direct_mode"
    "ccache#config_depend_mode"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS direct_mode=false depend_mode=false
  LINUX direct_mode=false depend_mode=false
  MACOS direct_mode=false depend_mode=false
  ANDROID direct_mode=false depend_mode=false)

scfa_setting(cache-knows-the-compiler TAKEN cache "another compiler in the place of this one gives other objects, also with the same size and time"
  WHY "Homebrew gives every build of a package the same times. The digest is of the content of the compiler, of the libraries of LLVM beside it that hold most of a packaged clang, of the lists of what its sanitizers leave out and of the description of the SDK, and of a file with the options by which an object names its folders, its time and its command, and with what each folder in them is: with a -ffile-prefix-map ccache counts only that the option is there, not what it says. The recipe file itself (cmake/options/compile/compiler-cache.cmake) counts with them as it stands, so a comment there compiles once again, and an option that no row names cannot escape the key. The configuration files of clang are switched off on every system (--no-default-config), so none of them decides an object either"
  MANUAL "ccache#config_compiler_check"
    "ccache#config_extra_files_to_hash"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS compiler_check=content extra_files_to_hash=<compared>
  LINUX compiler_check=content extra_files_to_hash=<compared>
  MACOS compiler_check=content extra_files_to_hash=<compared>
  ANDROID compiler_check=content extra_files_to_hash=<compared>)

scfa_setting(cache-counts-all TAKEN cache "no option and no header is left out of the comparison"
  WHY "a list that somebody made for another project would leave out one that changes the code"
  MANUAL "ccache#config_ignore_options"
    "ccache#config_ignore_headers_in_manifest"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS ignore_options= ignore_headers_in_manifest=
  LINUX ignore_options= ignore_headers_in_manifest=
  MACOS ignore_options= ignore_headers_in_manifest=
  ANDROID ignore_options= ignore_headers_in_manifest=)

scfa_setting(cache-prefix-cleared TAKEN cache "no other program stands before the compiler of a compile through the cache"
  WHY "a prefix_command of the developer's own configuration would run another program before the compiler only in the real compiles: the probe of the configure clears it, so it passes, and an object could come from the cache of a compile without that program"
  MANUAL "ccache#config_prefix_command"
    "ccache#config_prefix_command_cpp"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS prefix_command= prefix_command_cpp=
  LINUX prefix_command= prefix_command_cpp=
  MACOS prefix_command= prefix_command_cpp=
  ANDROID prefix_command= prefix_command_cpp=)

scfa_setting(cache-time-macros TAKEN cache "the day of the first compile is not in the name of an object"
  WHY "ccache hashes the text that its preprocessor prints. A macro of the time would give that text the day of the first compile, and the compiler gets no such macro (the row object-time undefines them): this setting tells ccache the same for its own reading, so the two agree"
  MANUAL "ccache#config_sloppiness"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS sloppiness=time_macros
  LINUX sloppiness=time_macros
  MACOS sloppiness=time_macros
  ANDROID sloppiness=time_macros)

scfa_setting(cache-account TAKEN cache "what became of each source is written down"
  WHY "the record of a build says whether the cache was worth it: cmake/base/record/caches.cmake, and cmake/cache/judge-use.cmake stops a build that took less from the cache than it must, with these lines and with the counters of ccache --print-stats"
  MANUAL "ccache#config_stats_log"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it changes no object. No page of ours shows what it costs"
  WINDOWS stats_log=<record>
  LINUX stats_log=<record>
  MACOS stats_log=<record>
  ANDROID stats_log=<record>)

scfa_setting(cache-names TAKEN cache "what is in the checkout has the same name in every checkout"
  WHY "an object of one worktree is then found by the others, and a message from the cache still names the files of this one"
  MANUAL "ccache#config_base_dir"
    "ccache#config_absolute_paths_in_stderr" "ccache#config_hash_dir"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS base_dir=<source> absolute_paths_in_stderr=true hash_dir=false
  LINUX base_dir=<source> absolute_paths_in_stderr=true hash_dir=false
  MACOS base_dir=<source> absolute_paths_in_stderr=true hash_dir=false
  ANDROID base_dir=<source> absolute_paths_in_stderr=true hash_dir=false)

scfa_setting(cache-runs-the-compiler TAKEN cache "the compiler of the command runs, known as what it is"
  WHY "a setting of another project could name another compiler"
  MANUAL "ccache#config_compiler"
    "ccache#config_compiler_type"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS compiler= compiler_type=auto
  LINUX compiler= compiler_type=auto
  MACOS compiler= compiler_type=auto
  ANDROID compiler= compiler_type=auto)

scfa_setting(cache-own-files TAKEN cache "no file of the build folder is a file of the cache"
  WHY "a change to the one would change the other for every checkout"
  MANUAL "ccache#config_hard_link"
  GUARD tests/launch/compiler-cache.cmake
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "the test compiler_cache takes objects with all of these settings together, never without one"
  WINDOWS hard_link=false
  LINUX hard_link=false
  MACOS hard_link=false
  ANDROID hard_link=false)

scfa_setting(cache-of-its-own TAKEN cache "the objects of this project are apart from those of others"
  WHY "scfa clean cache empties them and leaves the others"
  MANUAL "ccache#config_namespace"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "it changes no object. No page of ours says more"
  WINDOWS namespace=scfa-re
  LINUX namespace=scfa-re
  MACOS namespace=scfa-re
  ANDROID namespace=scfa-re)

scfa_setting(cache-of-its-kind TAKEN cache "the objects of one kind of build never push out those of another"
  WHY "in one folder with one limit ccache deletes what was used longest ago, whatever build it is of: a build for another system or mode then costs the next build of this one its objects. The folder and the limit are those of cmake/cache/compiled-objects-by-kind.cmake. With a folder on its command line ccache reads its settings only there, so no file of this computer's owner counts for these objects"
  MANUAL "ccache#config_cache_dir"
    "ccache#config_max_size"
  GUARD tests/launch/compiler-cache.cmake
  PROOF MACOS OF 1dc11cbfd197 WITH "ccache 4.14.4" ON 2026-12-31
    GIVES "builds of two modes keep their objects in two folders, in any checkout, and one that made more than all kinds may hold kept less than its share while the other took all of its objects from the cache"
    NOT "that ccache takes away the objects of another kind in one folder: it cleans one of its 256 parts at a time, so two small sources seldom show it"
    SEEN "docs/reference/SWITCHES.md#compiler-cache"
  UNPROVED WINDOWS LINUX ANDROID BECAUSE "the test compiler_cache shows it on each system, and has run only on a Mac with this row"
  WINDOWS cache_dir=<folder> max_size=<limit>Ki
  LINUX cache_dir=<folder> max_size=<limit>Ki
  MACOS cache_dir=<folder> max_size=<limit>Ki
  ANDROID cache_dir=<folder> max_size=<limit>Ki)

scfa_setting(cache-clones UNDECIDED cache "an object is stored and taken as a clone, without a copy"
  WHY "fewer bytes would be written. Cloned files are not compressed, so the cache holds fewer objects in the same room"
  MANUAL "ccache#config_file_clone"
  UNPROVED WINDOWS LINUX MACOS ANDROID BECAUSE "nobody has compared time and size with and without it"
  AGAIN "when builds with all objects from the cache were timed both ways on one computer"
  WINDOWS file_clone=true
  LINUX file_clone=true
  MACOS file_clone=true
  ANDROID file_clone=true)
