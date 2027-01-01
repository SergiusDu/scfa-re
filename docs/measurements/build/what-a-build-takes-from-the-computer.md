# What a build takes from the computer

Whether a build uses a program, a library or a header that the computer happens to have, and does not say so. Found, such a
thing gives another game on another computer: [#1256](https://github.com/Draiget/scfa-re/issues/1256).

## 26 December 2026: traps on a Mac

| | |
|---|---|
| Question | who is started from `PATH` while a new folder is configured and `headless` is built? |
| Way | 2,758 stand-ins, one for each program of `PATH`, in front of it. Each writes down who called it, and starts the real one |
| Built | the preset `macos-arm64-dev` of the branch for [#1076](https://github.com/Draiget/scfa-re/issues/1076), at `6428df857f` |
| Machine | Mac with Apple M4, Homebrew with libusb 1.0.30 |

| Found | Calls | What follows |
|---|---|---|
| Clang takes `ld` from `PATH` | 21 | another `ld` in front of Apple's would be used in silence |
| SDL's checks ask `pkg-config` and `brew` for libusb | 10 and 40 | 249 commands get Homebrew's header folder, `HAVE_LIBUSB` is 1 |
| `ninja`, `ccache`, `git`, `python3` | many | taken from `PATH` on purpose; the build looks at the release of each |

## 26 December 2026: the plans of 50 forms

| | |
|---|---|
| Question | does a command of any form name a file outside of the checkout, the pinned tools and the SDK? |
| Way | each path in `build.ninja` and `rules.ninja` of 50 forms, configured on GitHub's machines for the same branch |

| System | Forms | Found |
|---|---|---|
| macOS | 10 | `/opt/homebrew/Cellar/libusb/1.0.30/include` in 8 |
| Linux | 14 | headers of PipeWire, SPA, libdrm, libdecor and D-Bus from the system in the 9 with a window; `wayland-scanner` |
| Android | 8 | `make` and `grep` of the system; no library, no header |
| Windows | 18 | the Windows SDK and Microsoft's compiler libraries, asked for on purpose; no other library |

**Conclusion:** reading the build files had not shown the first two; they are searches by the tools themselves. So a build has
to run with a closed `PATH`, and its finished plan has to be looked through.

**What it does not show:** `master` was not built for this. Its options for SDL on macOS are the same. A program that is
started by its whole path, or loaded while the game runs, is not seen by the traps.

## 26 December 2026: a linker option that CMake misreads

With `--ld-path=<Xcode>/usr/bin/ld` in the linker's flags, CMake 4.5 takes the whole command of the compiler for the linker,
no longer knows which linker it is, and leaves `-Wl,-fatal_warnings` out of all 199 links. The check of the settings
([`check-settings.cmake`](../../../cmake/options/check-settings.cmake)) stopped that build. `-B<Xcode>/usr/bin` has the
compiler look there first, and CMake reads no linker in it.
