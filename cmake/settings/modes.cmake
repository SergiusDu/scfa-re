# What a build is for, and the switches that follow from it. SCFA_MODE chooses one; the presets and `scfa` name
# the mode and no switch. A switch that somebody sets, as -DSCFA_THINLTO=OFF, wins over the mode.

# ---- The switches ----
# scfa_switch(<name> <variable of CMake> "<what for>"); the rows of the other files name them behind WHEN and UNLESS, so none is
# called like a value of a dimension. The first five have no variable, since they follow from others.

scfa_switch(OPTIMIZED "" "CMAKE_BUILD_TYPE is Release")
scfa_switch(AS_WRITTEN "" "CMAKE_BUILD_TYPE is Debug, whose code a debugger follows line by line")
scfa_switch(PROFILE_NAMES "" "PROFILE has a file, or PROFILE_COUNTS is on")
scfa_switch(PROFILE_OF_APPLE "" "the profile was recorded on macOS and is used on another system")
scfa_switch(STATIC_LIBC "" "SCFA_ANDROID_STATIC_EXECUTABLES (cmake/options/posix.cmake) is on")
scfa_switch(WARNINGS SCFA_WARNINGS_AS_ERRORS "A warning of the compiler in the engine's own code, or of the linker, stops the build. OFF is for a compiler newer than those of the workflows, whose warnings nobody settled yet")
scfa_switch(PROFILE SCFA_PROFILE "Optimize for what recorded games ran, with the stored profile of the processor (cmake/options/pgo)")
scfa_switch(THINLTO SCFA_THINLTO "Optimize across files, in the linker (ThinLTO)")
scfa_switch(VTABLES SCFA_WHOLE_PROGRAM_VTABLES "With THINLTO: a virtual call with one target in the program is a direct one")
scfa_switch(LINKER_CACHE SCFA_LINKER_CACHE "Keep what ThinLTO compiled for the next link (cmake/cache/link-cache.cmake)")
scfa_switch(RELEASED SCFA_RELEASED "This game is for people to download: cmake/settings/released.cmake says what it has to have")
scfa_switch(TRACY SCFA_ENABLE_TRACY "Enable Tracy profiler instrumentation")
scfa_switch(PROFILE_COUNTS SCFA_PGO_GENERATE "Count what the code does, to record a profile")
scfa_switch(LINE_COUNTS SCFA_COVERAGE "Instrument every object for llvm-cov source-based coverage")
scfa_switch(ASAN SCFA_ASAN "Build with AddressSanitizer")
scfa_switch(TSAN SCFA_TSAN "Build with ThreadSanitizer")
scfa_switch(ORDER_CHECK SCFA_WORKER_ORDER_CHECK "The sim can run the pieces of its parallel phases in another order (sim_WorkerOrderCheck), to find one that depends on it")
scfa_switch(LINE_TABLES SCFA_LINE_TABLES_ONLY "Debug information that names files and lines, enough for a report, and no variables")
scfa_switch(CALL_HASH SCFA_CALL_HASH_BUILD "Instrument the build for tests/replay_sets (x86 headless only)")
scfa_switch(BOLT SCFA_BOLT_RELOCS "Linux: keep relocations in the linked binaries, the input llvm-bolt needs")

# ---- The modes ----
# scfa_mode(<value of MODE> <configuration of CMake> "<what for>" <switches>)
# scfa_mode_was(<older name> <value of MODE>)   a configure with the older name stops and says this one

scfa_mode(RELEASE Release "a game for people to download" WARNINGS PROFILE THINLTO VTABLES RELEASED)
# RELEASE for the tests: some seventy programs hold the whole engine, and the cache compiles once what they have in common.
scfa_mode(SHIPPED Release "the tests, on the code that people download" WARNINGS PROFILE THINLTO VTABLES RELEASED LINKER_CACHE)
scfa_mode(PLAY Release "the game that you play on this computer" WARNINGS PROFILE THINLTO VTABLES LINKER_CACHE)
scfa_mode(PERF Release "looks where the time goes, in Tracy" WARNINGS THINLTO VTABLES TRACY)
# One form for daily work, for all tests and for the checks of a pull request, so that what is green here is green there
# and an object that was compiled for one serves the others. It computes the simulation with the options of a release.
# Three things of a release are left out, as each costs time and shows no fault: ThinLTO, with which each of the many
# test programs would compile the engine again, the direct calls it finds, and the profile, with which the tests took as
# long as without on three systems (https://github.com/Draiget/scfa-re/issues/1076). LINE_TABLES: a crash, a failing
# test and a profiler name the function, its file and its line. It is the default: a configure that names no mode has
# it.
# - A warning stops it, as in a pull request. `scfa build dev -DSCFA_WARNINGS_AS_ERRORS=OFF` is for half an edit that
#   somebody only wants to see run.
scfa_mode(DEV Release "daily work, the tests and the checks of a pull request; the default" WARNINGS LINE_TABLES ORDER_CHECK)
scfa_mode(DEBUG Debug "one finds a fault with a debugger" WARNINGS ORDER_CHECK)
# These look at the code as it is written: without a profile and ThinLTO.
scfa_mode(RECORD Release "records a profile" WARNINGS PROFILE_COUNTS)
scfa_mode(COVERAGE Release "which lines the tests reach" WARNINGS LINE_COUNTS ORDER_CHECK)
scfa_mode(MEMORY RelWithDebInfo "stops at memory that is not the program's" WARNINGS ASAN LINE_TABLES ORDER_CHECK)
scfa_mode(RACES RelWithDebInfo "reports threads that touch the same memory without order" WARNINGS TSAN LINE_TABLES ORDER_CHECK)

scfa_mode_was(TEST DEV)
scfa_mode_was(PLAIN DEV)
