<!-- Made from the rows of cmake/settings: run `cmake -P cmake/options/pages.cmake`, don't edit. -->

# Options of the compiler cache

The form of a row, and what stops a build that goes round it: [a row for each option](../../development/build/OPTION_ROWS.md). All tools: [README.md](README.md).

## Taken

### cache-reads-all

**TAKEN** · ccache reads every header each time, not only those that a source read last time

| Where | Option |
|---|---|
| WINDOWS | `direct_mode=false` `depend_mode=false` |
| LINUX | `direct_mode=false` `depend_mode=false` |
| MACOS | `direct_mode=false` `depend_mode=false` |
| ANDROID | `direct_mode=false` `depend_mode=false` |

- **Why:** a new header that hides one of these goes unnoticed in the faster ways, and an object of other code comes from the cache
- **Manual:** [config_direct_mode](https://ccache.dev/manual/4.14.4.html#config_direct_mode), [config_depend_mode](https://ccache.dev/manual/4.14.4.html#config_depend_mode)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-knows-the-compiler

**TAKEN** · another compiler in the place of this one gives other objects, also with the same size and time

| Where | Option |
|---|---|
| WINDOWS | `compiler_check=content` `extra_files_to_hash=<compared>` |
| LINUX | `compiler_check=content` `extra_files_to_hash=<compared>` |
| MACOS | `compiler_check=content` `extra_files_to_hash=<compared>` |
| ANDROID | `compiler_check=content` `extra_files_to_hash=<compared>` |

- **Why:** Homebrew gives every build of a package the same times. The digest is of the content of the compiler, of the libraries of LLVM beside it that hold most of a packaged clang, of the lists of what its sanitizers leave out and of the description of the SDK, and of a file with the options by which an object names its folders, its time and its command, and with what each folder in them is: with a -ffile-prefix-map ccache counts only that the option is there, not what it says. The recipe file itself (cmake/options/compile/compiler-cache.cmake) counts with them as it stands, so a comment there compiles once again, and an option that no row names cannot escape the key. The configuration files of clang are switched off on every system (--no-default-config), so none of them decides an object either
- **Manual:** [config_compiler_check](https://ccache.dev/manual/4.14.4.html#config_compiler_check), [config_extra_files_to_hash](https://ccache.dev/manual/4.14.4.html#config_extra_files_to_hash)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-counts-all

**TAKEN** · no option and no header is left out of the comparison

| Where | Option |
|---|---|
| WINDOWS | `ignore_options=` `ignore_headers_in_manifest=` |
| LINUX | `ignore_options=` `ignore_headers_in_manifest=` |
| MACOS | `ignore_options=` `ignore_headers_in_manifest=` |
| ANDROID | `ignore_options=` `ignore_headers_in_manifest=` |

- **Why:** a list that somebody made for another project would leave out one that changes the code
- **Manual:** [config_ignore_options](https://ccache.dev/manual/4.14.4.html#config_ignore_options), [config_ignore_headers_in_manifest](https://ccache.dev/manual/4.14.4.html#config_ignore_headers_in_manifest)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-prefix-cleared

**TAKEN** · no other program stands before the compiler of a compile through the cache

| Where | Option |
|---|---|
| WINDOWS | `prefix_command=` `prefix_command_cpp=` |
| LINUX | `prefix_command=` `prefix_command_cpp=` |
| MACOS | `prefix_command=` `prefix_command_cpp=` |
| ANDROID | `prefix_command=` `prefix_command_cpp=` |

- **Why:** a prefix_command of the developer's own configuration would run another program before the compiler only in the real compiles: the probe of the configure clears it, so it passes, and an object could come from the cache of a compile without that program
- **Manual:** [config_prefix_command](https://ccache.dev/manual/4.14.4.html#config_prefix_command), [config_prefix_command_cpp](https://ccache.dev/manual/4.14.4.html#config_prefix_command_cpp)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-time-macros

**TAKEN** · the day of the first compile is not in the name of an object

| Where | Option |
|---|---|
| WINDOWS | `sloppiness=time_macros` |
| LINUX | `sloppiness=time_macros` |
| MACOS | `sloppiness=time_macros` |
| ANDROID | `sloppiness=time_macros` |

- **Why:** ccache hashes the text that its preprocessor prints. A macro of the time would give that text the day of the first compile, and the compiler gets no such macro (the row object-time undefines them): this setting tells ccache the same for its own reading, so the two agree
- **Manual:** [config_sloppiness](https://ccache.dev/manual/4.14.4.html#config_sloppiness)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-account

**TAKEN** · what became of each source is written down

| Where | Option |
|---|---|
| WINDOWS | `stats_log=<record>` |
| LINUX | `stats_log=<record>` |
| MACOS | `stats_log=<record>` |
| ANDROID | `stats_log=<record>` |

- **Why:** the record of a build says whether the cache was worth it: cmake/base/record/caches.cmake, and cmake/cache/judge-use.cmake stops a build that took less from the cache than it must, with these lines and with the counters of ccache --print-stats
- **Manual:** [config_stats_log](https://ccache.dev/manual/4.14.4.html#config_stats_log)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it changes no object. No page of ours shows what it costs

### cache-names

**TAKEN** · what is in the checkout has the same name in every checkout

| Where | Option |
|---|---|
| WINDOWS | `base_dir=<source>` `absolute_paths_in_stderr=true` `hash_dir=false` |
| LINUX | `base_dir=<source>` `absolute_paths_in_stderr=true` `hash_dir=false` |
| MACOS | `base_dir=<source>` `absolute_paths_in_stderr=true` `hash_dir=false` |
| ANDROID | `base_dir=<source>` `absolute_paths_in_stderr=true` `hash_dir=false` |

- **Why:** an object of one worktree is then found by the others, and a message from the cache still names the files of this one
- **Manual:** [config_base_dir](https://ccache.dev/manual/4.14.4.html#config_base_dir), [config_absolute_paths_in_stderr](https://ccache.dev/manual/4.14.4.html#config_absolute_paths_in_stderr), [config_hash_dir](https://ccache.dev/manual/4.14.4.html#config_hash_dir)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-runs-the-compiler

**TAKEN** · the compiler of the command runs, known as what it is

| Where | Option |
|---|---|
| WINDOWS | `compiler=` `compiler_type=auto` |
| LINUX | `compiler=` `compiler_type=auto` |
| MACOS | `compiler=` `compiler_type=auto` |
| ANDROID | `compiler=` `compiler_type=auto` |

- **Why:** a setting of another project could name another compiler
- **Manual:** [config_compiler](https://ccache.dev/manual/4.14.4.html#config_compiler), [config_compiler_type](https://ccache.dev/manual/4.14.4.html#config_compiler_type)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-own-files

**TAKEN** · no file of the build folder is a file of the cache

| Where | Option |
|---|---|
| WINDOWS | `hard_link=false` |
| LINUX | `hard_link=false` |
| MACOS | `hard_link=false` |
| ANDROID | `hard_link=false` |

- **Why:** a change to the one would change the other for every checkout
- **Manual:** [config_hard_link](https://ccache.dev/manual/4.14.4.html#config_hard_link)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: the test compiler_cache takes objects with all of these settings together, never without one

### cache-of-its-own

**TAKEN** · the objects of this project are apart from those of others

| Where | Option |
|---|---|
| WINDOWS | `namespace=scfa-re` |
| LINUX | `namespace=scfa-re` |
| MACOS | `namespace=scfa-re` |
| ANDROID | `namespace=scfa-re` |

- **Why:** scfa clean cache empties them and leaves the others
- **Manual:** [config_namespace](https://ccache.dev/manual/4.14.4.html#config_namespace)
- **Its effect is looked at by:** nothing, only that the option is there
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: it changes no object. No page of ours says more

### cache-of-its-kind

**TAKEN** · the objects of one kind of build never push out those of another

| Where | Option |
|---|---|
| WINDOWS | `cache_dir=<folder>` `max_size=<limit>Ki` |
| LINUX | `cache_dir=<folder>` `max_size=<limit>Ki` |
| MACOS | `cache_dir=<folder>` `max_size=<limit>Ki` |
| ANDROID | `cache_dir=<folder>` `max_size=<limit>Ki` |

- **Why:** in one folder with one limit ccache deletes what was used longest ago, whatever build it is of: a build for another system or mode then costs the next build of this one its objects. The folder and the limit are those of cmake/cache/compiled-objects-by-kind.cmake. With a folder on its command line ccache reads its settings only there, so no file of this computer's owner counts for these objects
- **Manual:** [config_cache_dir](https://ccache.dev/manual/4.14.4.html#config_cache_dir), [config_max_size](https://ccache.dev/manual/4.14.4.html#config_max_size)
- **Its effect is looked at by:** [`tests/launch/compiler-cache.cmake`](../../../tests/launch/compiler-cache.cmake)
- **Shown** for MACOS (ccache 4.14.4, 2026-12-31), [`docs/reference/SWITCHES.md`](../../../docs/reference/SWITCHES.md#compiler-cache)
  - gives: builds of two modes keep their objects in two folders, in any checkout, and one that made more than all kinds may hold kept less than its share while the other took all of its objects from the cache
  - does not: that ccache takes away the objects of another kind in one folder: it cleans one of its 256 parts at a time, so two small sources seldom show it
- **Not shown** for WINDOWS, LINUX, ANDROID: the test compiler_cache shows it on each system, and has run only on a Mac with this row

## Undecided

### cache-clones

**UNDECIDED** · an object is stored and taken as a clone, without a copy

| Where | Option |
|---|---|
| WINDOWS | `file_clone=true` |
| LINUX | `file_clone=true` |
| MACOS | `file_clone=true` |
| ANDROID | `file_clone=true` |

- **Why:** fewer bytes would be written. Cloned files are not compressed, so the cache holds fewer objects in the same room
- **Manual:** [config_file_clone](https://ccache.dev/manual/4.14.4.html#config_file_clone)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has compared time and size with and without it
- **Again:** when builds with all objects from the cache were timed both ways on one computer

### cache-shared

**UNDECIDED** · objects are also kept where several computers take them

| Where | Option |
|---|---|
| WINDOWS | `remote_storage=<where>` |
| LINUX | `remote_storage=<where>` |
| MACOS | `remote_storage=<where>` |
| ANDROID | `remote_storage=<where>` |

- **Why:** another computer would compile less
- **Manual:** [config_remote_storage](https://ccache.dev/manual/4.14.4.html#config_remote_storage)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has tried it in this project
- **Again:** when it is settled who may write there: an object from it goes into the simulation

### cache-inodes

**UNDECIDED** · a file with the same place, size and time is not read again

| Where | Option |
|---|---|
| WINDOWS | `inode_cache=true` |
| LINUX | `inode_cache=true` |
| MACOS | `inode_cache=true` |
| ANDROID | `inode_cache=true` |

- **Why:** each header is read for each source
- **Manual:** [config_inode_cache](https://ccache.dev/manual/4.14.4.html#config_inode_cache)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has tried it in this project
- **Again:** when somebody has shown that no change of a file goes unnoticed

### cache-compression

**UNDECIDED** · objects are compressed harder

| Where | Option |
|---|---|
| WINDOWS | `compression_level=<n>` |
| LINUX | `compression_level=<n>` |
| MACOS | `compression_level=<n>` |
| ANDROID | `compression_level=<n>` |

- **Why:** more of them fit into the same room
- **Manual:** [config_compression_level](https://ccache.dev/manual/4.14.4.html#config_compression_level)
- **Not shown** for WINDOWS, LINUX, MACOS, ANDROID: nobody has tried it in this project
- **Again:** when somebody has timed it
