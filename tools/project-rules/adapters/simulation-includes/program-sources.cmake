include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The files of the program that checks what the compiler has read for the simulation: its build and the module read them here.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with

# Sets <sources> to its sources and <headers> to its headers, by their paths from this folder.
function(scfa_simulation_includes_files sources headers)
  set(${sources}
    compiler-evidence.cpp
    simulation-includes-main.cpp
    compiled-files/check-compiled-files.cpp
    compiled-files/ninja-dependency-log.cpp
    compiled-files/simulation-file-readers.cpp
    configured-commands/read-configured-compilers.cpp
    configured-commands/read-ninja-compile-commands.cpp
    configured-commands/record-posix-compile-commands.cpp
    configured-commands/record-windows-compile-commands.cpp
    configured-commands/recorded-compile-commands.cpp PARENT_SCOPE)
  set(${headers}
    compiler-evidence.h
    compiled-files/check-compiled-files.h
    compiled-files/ninja-dependency-log.h
    compiled-files/simulation-file-readers.h
    configured-commands/configured-commands.h
    configured-commands/read-configured-compilers.h
    configured-commands/read-ninja-compile-commands.h
    configured-commands/recorded-compile-commands.h
    configured-commands/split-posix-command.h PARENT_SCOPE)
endfunction()

# Sets <out> to the schemas of the records that it writes and reads, by their paths from this folder.
function(scfa_simulation_includes_schemas out)
  set(${out}
    compiled-files/simulation-file-readers.fbs
    configured-commands/recorded-compile-commands.fbs PARENT_SCOPE)
endfunction()
