include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Looks at the C++ library for Windows once, right after it was made: what a lost word leaves in it nobody would see, as every
# program links and runs all the same.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Judges the file <name> of the library by what is in it: <folder>, a folder of this computer, <trace>, a word of LLVM's
# assertions, both "" when there is none, and <code>: `machine`, `bitcode`, which the linker optimizes, or `both`.
function(scfa_judge_file_of_the_cxx_library name folder trace code)
  if(NOT folder STREQUAL "")
    scfa_fault(option-effect FOUND "${name} has a folder of this computer in it: ${folder}" NEEDED "the same library on every computer"
      NEXT "Look at the row cxx-library-objects of cmake/settings/named.cmake and at _scfa_name_sources_from_folder")
  endif()
  if(name STREQUAL "libunwind.a" AND NOT trace STREQUAL "")
    scfa_fault(option-effect FOUND "libunwind looks for its traces while an exception is thrown: ${trace}"
      NEEDED "a library without LLVM's assertions" NEXT "Look at LIBUNWIND_ENABLE_ASSERTIONS in LLVM's libunwind/CMakeLists.txt")
  endif()
  set(wanted machine) # of the unwinder and the builtins: _scfa_llvm_parts says why
  if(name MATCHES "^libc[+][+]" OR name STREQUAL "libllvmlibc.a")
    set(wanted both)
  endif()
  if(NOT code STREQUAL wanted)
    scfa_fault(option-effect FOUND "${name} has this code: ${code}" NEEDED "${wanted}"
      NEXT "Look at _scfa_llvm_parts in cmake/deps/cxx-library/make-once-for-windows.cmake")
  endif()
endfunction()

# Judges what LLVM's configure of <what> wrote down, <answers>: its logs and its cache. A folder that came apart at a blank in
# its name ends no configure: the compiler is then asked about a file that is not there, or none is started, and LLVM takes
# either for a no to its question. An option of cl.exe, which Clang takes for a file too, begins with a slash, and the second
# half of a folder does not. That none was started each system says in other words, so one answer of the builtins is known.
function(scfa_judge_configure_of_the_cxx_library what answers)
  set(wrong "")
  if(answers MATCHES "no such file or directory: '[^/'\n][^'\n]*'")
    set(wrong "asked the compiler with half a folder: ${CMAKE_MATCH_0}")
  elseif(what MATCHES "^builtins" AND NOT answers MATCHES "COMPILER_RT_HAS_STD_C11_FLAG:INTERNAL=True")
    set(wrong "did not find that the pinned compiler knows C11")
  endif()
  if(NOT wrong STREQUAL "")
    scfa_fault(option-effect FOUND "LLVM's configure of ${what} ${wrong}"
      NEEDED "the same answers in each folder, also in one with a blank in its name"
      NEXT "Look for the question in its CMakeFiles folder, and cure it in cmake/deps/cxx-library/patches/folder-with-a-blank.patch")
  endif()
endfunction()

# Looks at the library in <made>, which was made in <work> with the system layer <layer>.
function(scfa_look_at_finished_cxx_library made layer work)
  scfa_glob_pattern(pattern "${made}/lib")
  file(GLOB_RECURSE libraries "${pattern}/*.a")
  set(folders "${work}|${layer}")
  string(REGEX REPLACE "([][+.*?()^$\\\\])" "\\\\\\1" folders "${folders}")
  foreach(library IN LISTS libraries)
    file(STRINGS "${library}" folder REGEX "${folders}" LIMIT_COUNT 1)
    file(STRINGS "${library}" trace REGEX "LIBUNWIND_PRINT|Assertion" LIMIT_COUNT 1)
    file(STRINGS "${library}" bitcode REGEX "[.]llvm[.]lto" LIMIT_COUNT 1)
    file(STRINGS "${library}" target REGEX "-w64-windows-gnu" LIMIT_COUNT 1) # bitcode names it, machine code does not
    if(NOT bitcode STREQUAL "")
      set(code both)
    elseif(NOT target STREQUAL "")
      set(code bitcode)
    else()
      set(code machine)
    endif()
    cmake_path(GET library FILENAME name)
    scfa_judge_file_of_the_cxx_library("${name}" "${folder}" "${trace}" ${code})
  endforeach()
endfunction()
