# The same checks on every system

## What it is for

A fault is found on whichever system it is made, and no system is the one where less is looked at. The rule:
[every system is checked alike](../../../rules/every-system-is-checked-alike.md).

## How it works

```mermaid
flowchart LR
  C[checks: what each needs] --> D[derived: which check on which system]
  A[abilities of each system, each probed] --> D
  P[plans of all forms] --> J{every pair equal?}
  D --> J
  J -->|no| X[stop: check, system, what is missing]
  J -->|yes| T[table for the documents]
```

## The proof

`C` are all checks, `S` all systems, `A` the abilities. All three are finite, so every pair is looked at and nothing is
left to a sample.

| | Has to hold | So that |
|---|---|---|
| 1 | a check `c` names what it needs, `need(c) ⊆ A`, and no system | nobody can write a check for one system |
| 2 | a system `s` has `can(s) ⊆ A`; what it lacks has a reason and a probe that was seen answering both ways | "it cannot" is shown, not said |
| 3 | `c` runs on `s` exactly when `need(c) ⊆ can(s)`; this is derived and written nowhere | there is no list of exceptions that grows |
| 4 | the real plan holds `c` on `s` exactly when 3 says so, for every pair | no gap, and none too many |
| 5 | the check is the same: command, inputs and settings are equal on all systems once the words of the abilities are taken out | the name alone does not count |
| 6 | whatever judges in a plan, workflow or script is one of `C` | nothing stands beside the proof |
| 7 | for a release, a result of this commit exists for every pair | planned is not run |

From 1 to 6 follows: two systems with the same abilities have the same checks, and where they differ the row of an ability
says why. What this does not prove: that the checks find every fault.

**Stages, each a kind of check:** start and tools · rules of the project · configure · warnings and strictness · gates of
objects and programs · tests of the engine · sanitizers and coverage · tests of the commands · linters · steps of the
workflows · checks of a release · recorded games.

## Parts

| Part | Answers for |
|---|---|
| rows of checks | name, stage, what it proves, what it needs, its planted fault |
| rows of abilities | system, ability it lacks, why, what covers it meanwhile, its probe |
| facts of the plans | what each form of each system really runs, in one normal form |
| family `systems` of `architecture-guard` | the seven points above, each a rule with its plants |
| the comparison itself | checks and systems are small numbers, a plan is one row of bits: a gap is the difference of two rows, and all pairs are one pass |
| second judge, a test | a few plain lines that compare the same sets in another way, on made-up tables with planted gaps |

**The tag.** A check without a tag belongs to every system: that is the default, and a system that lacks it is a fault. The
only tag says which ability the check needs, `NEEDS <ability>`. The row of that ability holds the reason and links this
page; the head comment of the check says in one sentence what it proves.

**The fault says the risk and the step:**

```text
check-on-every-system: `sim_calls_no_system_math` does not run on Windows x64
    Found:          in the plans of Linux, macOS and Android; not in windows-x64-dev
    Needed:         every check runs on every system that has what it needs
    Why it matters: a game built there is not checked for this. It could be released and compute another game than
                    the other players' computers, which ends the match for all of them (desynchronisation)
    What to do:     move the check to the shared place, so that Windows builds it too. Only when the system itself
                    cannot do it: name the ability it needs, with its reason and probe, in the rows of abilities
```

One [stack on every system](../stack/one-stack-on-every-system.md) makes this cheap: the plans of all systems are made on
one computer, so a gap on Windows stops the build on a Mac.

## States and events

| Case | Then |
|---|---|
| a check is added for one system | 1 refuses it: it says what it needs instead |
| a system learns an ability | 2 refuses the row: the probe answers yes; its checks run from then on |
| a check is taken away on one system | 4 |
| a check is loosened on one system: another option, a file left out | 5 |
| a script or workflow judges by itself | 6 |
| the plan of one system is missing | "incomplete", which stops like a fault |

## The first count

From the plans of the daily form of each system: 273 tests in all, 151 on every one. The rest, none of them judged yet:

| Windows x64 | Windows x86 | Linux | macOS | Android | Tests | Which |
|---|---|---|---|---|---|---|
| yes | yes | yes | yes | **no** | 66 | `allied_range_filter`, `audio_cue_recovery`, `block_compression`, `bring_tools`, `build_info`, `build_placement`, `clean_cache`, `compiler_cache`, `configured`, `engine_archive`, `launch_1`, `launch_2`, `launch_3`, `launch_4`, `launch_5`, `launch_6` and 50 more |
| yes | yes | **no** | **no** | **no** | 15 | `ambient_occlusion`, `dxgi_swap_chain_policy`, `editor_field`, `editor_height_brush`, `editor_texture_bake`, `fit_pass`, `frame_sampler`, `fullscreen_window`, `gal`, `image_codec`, `keyboard_read`, `msdf_font_safety`, `post_process_shaders`, `render_scale`, `zip_offset` |
| **no** | **no** | yes | yes | yes | 14 | `library_memory`, `linux_toolchain`, `server_speed_watch`, `set_focus_raise`, `win32_shim_handles`, `x87_compile_commands`, `x87_fast`, `x87_files`, `x87_includes`, `x87_layers`, `x87_soft`, `x87_thinlto`, `x87_visible`, `x87_workflow` |
| yes | **no** | **no** | **no** | **no** | 10 | `LuaArenaLargeRun_CrossThreadFree`, `LuaArenaLargeRun_FailedRequestOrder`, `LuaArenaLargeRun_FullCapacity`, `LuaArenaLargeRun_HostHeapFailure`, `LuaArenaLargeRun_Oversize`, `LuaArenaPressure_RandomizedOccupancyOracle`, `LuaArenaReuse_ConcurrentReuse`, `LuaArenaReuse_FullCapacity`, `LuaArenaReuse_MixedSizes`, `LuaArenaReuse_OversizedRejected` |
| **no** | **no** | **no** | yes | **no** | 7 | `mac_game_mode`, `mac_quit`, `macos_worker_pool_cpu_queries`, `macos_worker_pool_cpu_queries_launch_args`, `macos_worker_pool_cpu_queries_uncached`, `vulkan_library`, `vulkan_library_of_the_variable` |
| **no** | yes | **no** | **no** | **no** | 6 | `allocator_bounds_high`, `allocator_bounds_low`, `allocator_bounds_map`, `allocator_bounds_normal`, `allocator_bounds_separate`, `x87_block` |
| **no** | **no** | **no** | yes | yes | 2 | `x87_codegen_shape`, `x87_codegen_shape_thinlto` |
| **no** | **no** | yes | yes | **no** | 1 | `quit_queue` |
| **no** | **no** | yes | **no** | **no** | 1 | `glibc_hypot` |
Gates and forms:

| Check | Windows | Linux | macOS | Android |
|---|---|---|---|---|
| the simulation calls no mathematics of the system (`scfa_sim_libm_gate`) and four more gates of its exact mathematics | **no** | yes | yes | yes |
| shape of the machine code of that mathematics (`scfa_x87_codegen_gate`, `scfa_x87_soft_calls_gate`) | **no** | **no** | yes | yes |
| two threads on the same data, `races` | **no** | yes | yes | **no** |
| faults of memory, `memory` | yes | yes | yes | **no** |
| functions that no test reaches, `coverage` | yes | yes | yes | **no** |

## Judged by

| Must hold | Stops | Shown by |
|---|---|---|
| each of the seven points is a rule of its own with a plant for every stage | a proof with a hole at one stage | the plants, counted by point and stage |
| no pair of check and system is written anywhere | a list of excuses | search of the rows; a planted pair |
| the rule finds a gap of Windows on a Mac and the other way round | a fault that waits for its own system | the same plant on two systems |
| each gap of the first count is closed or follows from the row of an ability | a table that is only looked at | the count again |

## Not built yet

The rows, the family, the table made by the build, and the cures. The count above was made by hand from the plans.
