include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Looks at the C++ library for Windows or for Linux once, right after it was made: what a lost word leaves in it nobody
# would see, as every program links and runs all the same.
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
  if(code STREQUAL "mixed")
    scfa_fault(option-effect FOUND "${name} mixes code forms: its members are not all ${wanted}, so a member of another form hides among the rest"
      NEEDED "every member ${wanted}" NEXT "Look at _scfa_llvm_parts in cmake/deps/cxx-library/make-once-for-windows.cmake")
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

# The text that the hex <hex> stands for, byte for byte: archive headers are read as hex, as a text string of a
# library holds no byte that is 0.
function(_scfa_hex_to_text out hex)
  string(LENGTH "${hex}" length)
  math(EXPR count "${length} / 2")
  set(text "")
  foreach(index RANGE 1 ${count})
    math(EXPR at "(${index} - 1) * 2")
    string(SUBSTRING "${hex}" ${at} 2 pair)
    math(EXPR code "0x${pair}")
    string(ASCII ${code} character)
    string(APPEND text "${character}")
  endforeach()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets <out> to the code form of each member of the archive <library> in turn: `bitcode` when a member begins with
# LLVM's magic, `both` when its object holds a .llvm.lto section beside its machine code, else `machine`. The symbol
# table and the table of long names are no members. One such string in a whole archive says nothing about the rest:
# a mixed archive is only seen member by member.
function(_scfa_codes_in_archive out library)
  file(READ "${library}" hex HEX)
  string(LENGTH "${hex}" hex_length)
  if(NOT hex MATCHES "^213c617263683e0a") # !<arch>\n
    scfa_fault(option-effect FOUND "${library} is no archive: it does not begin with an archive header"
      NEEDED "an archive of the library, judged member by member" NEXT "Look at what LLVM's install wrote into lib")
  endif()
  set(offset 16) # the 8 bytes before the first member, as hex
  set(codes "")
  while(offset LESS hex_length)
    math(EXPR header_end "${offset} + 120")
    if(header_end GREATER hex_length)
      scfa_fault(option-effect FOUND "${library} ends in the middle of a member header"
        NEEDED "a whole archive" NEXT "Look at what LLVM's install wrote into lib")
    endif()
    string(SUBSTRING "${hex}" ${offset} 32 name_hex)
    _scfa_hex_to_text(name "${name_hex}")
    string(STRIP "${name}" name)
    string(REGEX REPLACE "/$" "" name "${name}")
    math(EXPR size_at "${offset} + 96")
    string(SUBSTRING "${hex}" ${size_at} 20 size_hex)
    _scfa_hex_to_text(size_text "${size_hex}")
    string(STRIP "${size_text}" size)
    if(NOT size MATCHES "^[0-9]+$")
      scfa_fault(option-effect FOUND "${library} has a member whose size cannot be read: ${size_text}"
        NEEDED "an archive whose members can be judged one by one" NEXT "Look at what LLVM's install wrote into lib")
    endif()
    math(EXPR content_at "${offset} + 120")
    if(NOT name STREQUAL "" AND NOT name STREQUAL "/" AND NOT name STREQUAL "//" AND NOT name MATCHES "^/[0-9]+$")
      math(EXPR content_length "${size} * 2")
      string(SUBSTRING "${hex}" ${content_at} ${content_length} content_hex)
      if(content_hex MATCHES "^4243c0de") # BC \xc0\xde, LLVM bitcode
        list(APPEND codes bitcode)
      elseif(content_hex MATCHES "2e6c6c766d2e6c746f") # .llvm.lto, the section beside the machine code of a fat object
        list(APPEND codes both)
      else()
        list(APPEND codes machine)
      endif()
      math(EXPR content_at "${content_at} + ${size} * 2")
    else()
      math(EXPR content_at "${content_at} + ${size} * 2")
    endif()
    math(EXPR odd "${size} % 2")
    if(odd)
      math(EXPR content_at "${content_at} + 2") # a member begins on an even byte
    endif()
    set(offset "${content_at}")
  endwhile()
  set(${out} "${codes}" PARENT_SCOPE)
endfunction()

# Looks at the library in <made>, which was made in <work> with the system layer <layer> ("" on Linux, which builds
# natively), for <system> and its <triple>. Each archive is judged by the code of every member, as one member of
# another form among the rest is the fault this look exists to refuse.
function(scfa_look_at_finished_cxx_library made layer work system triple)
  if(NOT system STREQUAL "WINDOWS" AND NOT system STREQUAL "LINUX")
    scfa_fault(option-effect FOUND "the finished library is looked at for ${system}, which the recipe does not make"
      NEEDED "WINDOWS or LINUX" NEXT "Look at scfa_look_at_finished_cxx_library in cmake/deps/cxx-library/look-at-finished-library.cmake")
  endif()
  scfa_glob_pattern(pattern "${made}/lib")
  file(GLOB_RECURSE libraries "${pattern}/*.a")
  set(folders "${work}")
  if(NOT layer STREQUAL "")
    string(APPEND folders "|${layer}")
  endif()
  string(REGEX REPLACE "([][+.*?()^$\\\\])" "\\\\\\1" folders "${folders}")
  foreach(library IN LISTS libraries)
    cmake_path(GET library FILENAME name)
    if(system STREQUAL "LINUX" AND name STREQUAL "libllvmlibc.a")
      scfa_fault(option-effect FOUND "the Linux library holds libllvmlibc.a, the overlay over a C library of Windows"
        NEEDED "glibc itself on Linux, with no second C library under the game"
        NEXT "Look at _scfa_llvm_parts in cmake/deps/cxx-library/make-once-for-windows.cmake")
    endif()
    file(STRINGS "${library}" folder REGEX "${folders}" LIMIT_COUNT 1)
    file(STRINGS "${library}" trace REGEX "LIBUNWIND_PRINT|Assertion" LIMIT_COUNT 1)
    _scfa_codes_in_archive(codes "${library}")
    set(code "")
    foreach(member_code IN LISTS codes)
      if(code STREQUAL "")
        set(code "${member_code}")
      elseif(NOT member_code STREQUAL code)
        set(code mixed)
      endif()
    endforeach()
    if(code STREQUAL "")
      scfa_fault(option-effect FOUND "${name} holds no object at all"
        NEEDED "the members of the library" NEXT "Look at what LLVM's install wrote into lib")
    endif()
    scfa_judge_file_of_the_cxx_library("${name}" "${folder}" "${trace}" ${code})
  endforeach()
endfunction()
