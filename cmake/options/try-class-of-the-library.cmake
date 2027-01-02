include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether a virtual call into the C++ library stays one, though the linker sees a single class for it: the others lie in
# the finished library. The code that is tried: cmake/options/try/class-of-the-library.cpp.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# For the trial of the settings (try-settings.cmake): <ARGN> is what its calls became in the linked program.
function(scfa_class_of_the_library_stays_open)
  if("open" IN_LIST ARGN AND NOT "closed" IN_LIST ARGN)
    return()
  endif()
  scfa_fault(option-effect FOUND "a virtual call into the C++ library is a direct one: the program has `${ARGN}`, not `open`"
    NEEDED "each class of the library stays open: std::cout would run the code of std::ofstream and end the program"
    NEXT "Compare the row library-classes-stay-open of cmake/settings with the words that the driver hands on (-###)")
endfunction()
