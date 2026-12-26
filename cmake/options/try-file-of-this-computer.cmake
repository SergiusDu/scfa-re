include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether the options in a file of this computer (clang.cfg, clang-cl.cfg) stay out of the build. Each command of the trial is
# told of a folder with such files, which name one that is not there: a command that reads them stops.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")

# For the trial of the settings (try-settings.cmake), whose functions make the commands and run them. Writes the files, and
# looks that a command without the row really stops, else the others would show nothing by going on.
function(scfa_try_file_of_this_computer)
  foreach(name IN ITEMS clang clang++ clang-cl)
    scfa_write("${_scfa_try_folder}/of-this-computer/${name}.cfg" CONTENT "@a-file-that-is-not-there\n"
      WHY "a command that reads the options of this computer has to stop")
  endforeach()
  if(APPLE) # there it is no row: the toolchain file gives it with the name of the compiler
    return()
  endif()
  _scfa_try_compile(own Library.c own.obj no-configuration-file)
  _scfa_try_run(said own)
  if(NOT said MATCHES "a-file-that-is-not-there")
    scfa_fault(options-of-this-computer
      FOUND "without the row no-configuration-file the compiler does not stop over a planted file of options: ${said}"
      NEEDED "a trial that sees when the compiler reads options from a file of this computer"
      NEXT "Look up in the manual of the compiler where it reads such a file")
  endif()
endfunction()
