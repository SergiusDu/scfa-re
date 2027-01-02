include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Judges one Linux link and its finished program: the C++ library has to be the bundle's, from the pinned LLVM source,
# and no other. Asked, each for its own reason: the members the link selected (their archive's folder, by full path in
# the map), every compile and link line of the target (the bundle's headers and archives named in full on each, the
# recipe's private staging folder on none, no build adapter on the simulation, no libstdc++ anywhere), and the
# program (the unwinder defined once, its shared-library closure only the system's C library, and no GLIBC_ version
# newer than the oldest the players have). Run by prove-linux-cxx-library.cmake, which plants each breach on its own
# and expects this judge to refuse it for that breach's reason.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/run/run.cmake")

foreach(word IN ITEMS BUNDLE NM READELF OLDEST_GLIBC)
  if(NOT DEFINED ${word} OR "${${word}}" STREQUAL "")
    scfa_fault(option-effect FOUND "the Linux C++ library judge was not told its ${word}"
      NEEDED "BUNDLE, NM, READELF and OLDEST_GLIBC (and MAP and PROGRAM, unless ONLY_LINES)" NEXT "Run it through prove-linux-cxx-library.cmake")
  endif()
endforeach()
set(archives "libc++.a" "libc++abi.a" "libunwind.a" "libclang_rt.builtins.a")
# With ONLY_LINES the judge asks link lines alone (the real build's, from `ninja -t commands`): the checks below
# under LINES, and none of the map or program.
if(DEFINED ONLY_LINES AND ONLY_LINES)
  if(NOT DEFINED LINES OR LINES STREQUAL "" OR NOT EXISTS "${LINES}")
    scfa_fault(option-effect FOUND "the Linux C++ library judge was asked for lines alone, without a lines file"
      NEEDED "LINES=<file of link lines>" NEXT "Run it through prove-linux-cxx-library.cmake")
  endif()
  set(only_lines ON)
else()
  set(only_lines OFF)
  foreach(word IN ITEMS MAP PROGRAM)
    if(NOT DEFINED ${word} OR "${${word}}" STREQUAL "")
      scfa_fault(option-effect FOUND "the Linux C++ library judge was not told its ${word}"
        NEEDED "MAP and PROGRAM (or ONLY_LINES with LINES)" NEXT "Run it through prove-linux-cxx-library.cmake")
    endif()
  endforeach()
endif()
if(NOT only_lines)
  if(NOT EXISTS "${MAP}" OR NOT EXISTS "${PROGRAM}")
    scfa_fault(option-effect FOUND "the Linux C++ library judge cannot read ${MAP} or ${PROGRAM}"
      NEEDED "a finished link and its map" NEXT "Run it through prove-linux-cxx-library.cmake")
  endif()
  file(READ "${MAP}" map)
  # The bundle's folder first, as one word: a folder with a blank in its name then leaves no fragment behind, and
  # every archive path that is left names somewhere else.
  string(REPLACE "${BUNDLE}" "<bundle>" words "${map}")
  foreach(archive IN LISTS archives)
    string(REPLACE "+" "[+]" escaped "${archive}")
    string(REGEX MATCHALL "([^ ()]+/${escaped})" found "${words}")
    foreach(path IN LISTS found)
      if(NOT path MATCHES "^<bundle>/")
        scfa_fault(option-effect FOUND "the link takes ${archive} from ${path}, not from the bundle ${BUNDLE}"
          NEEDED "libc++, libc++abi, libunwind and the builtins of the bundle, made from the pinned LLVM source"
          NEXT "Look at CMAKE_CXX_FLAGS_INIT and CMAKE_CXX_STANDARD_LIBRARIES_INIT in cmake/base/toolchains/linux-clang-common.cmake")
      endif()
    endforeach()
  endforeach()
  # What was taken from the bundle is asked of the members the map selected, and what must be named is asked of the
  # link lines below: an archive a valid link needs no member of (the builtins, when every call they answer is
  # already answered) is in no map, and the archives stand directly in lib, with no folder between lib and the name.
  foreach(archive IN ITEMS libc++.a libc++abi.a libunwind.a)
    string(REPLACE "+" "[+]" escaped "${archive}")
    if(NOT words MATCHES "<bundle>/lib/${escaped}[((]")
      scfa_fault(option-effect FOUND "the link selected no member of ${archive} from the bundle ${BUNDLE}"
        NEEDED "a member of ${archive} in the map: exceptions, threads and containers of the fixture ask for them"
        NEXT "Look at the archives named on its link line")
    endif()
  endforeach()
endif()

if(DEFINED LINES AND NOT LINES STREQUAL "" AND EXISTS "${LINES}")
  file(READ "${LINES}" lines)
  string(REPLACE "${BUNDLE}" "<bundle>" lines "${lines}")
  string(REPLACE "\"" "" lines "${lines}")
  file(STRINGS "${LINES}" raw_lines)
  # Line by line, as each target of the build is compiled and linked: one correct header folder anywhere in the
  # file, or one link line with the bundle among many without it, is not this proof. A line that names a response
  # file is skipped here: prove-linux-cxx-library.cmake appends the contents of every response file of the real
  # build to this file, and the provenance loop below asks those contents.
  foreach(raw_line IN LISTS raw_lines)
    string(REPLACE "${BUNDLE}" "<bundle>" line "${raw_line}")
    string(REPLACE "\"" "" line "${line}") # a build quotes each folder
    if(line MATCHES "patched-source")
      scfa_fault(option-effect FOUND "a line uses patched-source, the private staging folder of the recipe, as a consumer's folder: ${line}"
        NEEDED "only the finished bundle, never the staged sources the recipe made it from"
        NEXT "Look at scfa_stage_runtime_sources in cmake/deps/cxx-library/runtime-sources.cmake: staging is the recipe's own")
    endif()
    if(line MATCHES "scfa_sim" AND line MATCHES "libscfa_initializers_in_link_order")
      scfa_fault(option-effect FOUND "the simulation is linked with libscfa_initializers_in_link_order.a, the build adapter of program start code: ${line}"
        NEEDED "simulation targets without the adapter that only a program's start may take"
        NEXT "Look at _scfa_make_start_library in cmake/deps/cxx-library/make-once-for-windows.cmake")
    endif()
    if(line MATCHES " -c ")
      # A C++ compile line by its compiler or its source, as a C line says neither with -x c in a build's commands.
      set(is_cxx OFF)
      if(line MATCHES "clang[+][+]" OR line MATCHES "-x c[+][+]" OR line MATCHES "[.](cpp|cc|cxx|C)([ \"]|$)")
        set(is_cxx ON)
      endif()
      if(is_cxx AND NOT line MATCHES "-x c ")
        if(NOT line MATCHES "<bundle>/include/c[+][+]/v1")
          scfa_fault(option-effect FOUND "a compile line does not name the bundle's headers: ${line}"
            NEEDED "-stdlib++-isystem <bundle>/include/c++/v1 on every C++ compile line"
            NEXT "Look at CMAKE_CXX_FLAGS_INIT in cmake/base/toolchains/linux-clang-common.cmake")
        endif()
      endif()
      string(REPLACE "<bundle>/include/c++/v1" "<bundle-headers>" foreign "${line}")
      if(foreign MATCHES "include/c[+][+]/v[0-9]")
        scfa_fault(option-effect FOUND "a compile line also takes C++ headers from outside the bundle: ${line}"
          NEEDED "the bundle's headers and no other C++ headers" NEXT "Look for a second -stdlib++-isystem, or an installed LLVM's include folder")
      endif()
    endif()
    if(line MATCHES " -o " AND NOT line MATCHES " -c " AND line MATCHES "clang" AND NOT line MATCHES "@[^ ]+[.]rsp")
      if(NOT line MATCHES "<bundle>/lib/libunwind[.]a" OR NOT line MATCHES "<bundle>/lib/[^ ()]*/libclang_rt[.]builtins[.]a")
        scfa_fault(option-effect FOUND "a link line does not name the bundle's unwinder and builtins: ${line}"
          NEEDED "<bundle>/lib/libunwind.a and <bundle>/lib/<triple>/libclang_rt.builtins.a on every clang link line"
          NEXT "Look at CMAKE_<LANG>_STANDARD_LIBRARIES_INIT in cmake/base/toolchains/linux-clang-common.cmake")
      endif()
      if(line MATCHES "libc[+]\\+[.]a" OR line MATCHES "libc[+]\\+abi[.]a")
        if(NOT line MATCHES "<bundle>/lib/libc[+]\\+[.]a" OR NOT line MATCHES "<bundle>/lib/libc[+]\\+abi[.]a")
          scfa_fault(option-effect FOUND "a link line names one of libc++ and libc++abi without both from the bundle: ${line}"
            NEEDED "<bundle>/lib/libc++.a and <bundle>/lib/libc++abi.a together, named in full"
            NEXT "Look at CMAKE_CXX_STANDARD_LIBRARIES_INIT in cmake/base/toolchains/linux-clang-common.cmake")
        endif()
      endif()
    endif()
  endforeach()
  if(lines MATCHES "[-]l:libc[+]\\+")
    scfa_fault(option-effect FOUND "a link line names libc++ by its bare name (-l:libc++.a), which the first -L folder answers"
      NEEDED "the bundle's archives named in full" NEXT "Look at CMAKE_CXX_STANDARD_LIBRARIES_INIT in cmake/base/toolchains/linux-clang-common.cmake")
  endif()
  if(lines MATCHES "[-]lstdc[+]\\+" OR lines MATCHES "libstdc[+]\\+[.](a|so)")
    scfa_fault(option-effect FOUND "a link line names libstdc++, a C++ runtime from elsewhere, beside the bundle's libc++"
      NEEDED "no libstdc++ in any link, header folder or response file of the build"
      NEXT "Look at cmake/base/toolchains/linux-clang-common.cmake and at the target that named it")
  endif()
  foreach(archive IN LISTS archives)
    string(REPLACE "+" "[+]" escaped "${archive}")
    string(REGEX MATCHALL "([^ ()]+/${escaped})" found "${lines}")
    foreach(path IN LISTS found)
      if(NOT path MATCHES "^<bundle>/")
        scfa_fault(option-effect FOUND "a link line takes ${archive} from ${path}, not from the bundle"
          NEEDED "the bundle's archives named in full on every link line" NEXT "Look at cmake/base/toolchains/linux-clang-common.cmake")
      endif()
    endforeach()
  endforeach()
endif()
if(only_lines)
  message(STATUS "every link line names the bundle's library, and no other: ${BUNDLE}")
  return()
endif()

scfa_ask(dynamic WHY "whether the finished program needs a shared C++ library" ENDS 0
  COMMAND "${READELF}" -d "${PROGRAM}" OUTPUT_VARIABLE dynamic)
string(REGEX MATCHALL "Shared library: \\[[^]]+\\]" needed_entries "${dynamic}")
set(system_libraries "libc.so.6" "libm.so.6" "libgcc_s.so.1" "libpthread.so.0" "libdl.so.2" "librt.so.1"
  "libutil.so.1" "ld-linux-x86-64.so.2" "ld-linux-aarch64.so.1")
foreach(entry IN LISTS needed_entries)
  string(REGEX REPLACE "^Shared library: \\[([^]]+)\\]$" "\\1" library_needed "${entry}")
  if(library_needed MATCHES "^libc[+]\\+_shared[.]so")
    scfa_fault(option-effect FOUND "the finished program needs ${library_needed}, which is not the bundle's static library"
      NEEDED "no shared C++ library" NEXT "Look at the archives named on its link line")
  elseif(library_needed MATCHES "^libstdc[+]\\+")
    scfa_fault(option-effect FOUND "the finished program needs ${library_needed}, a C++ runtime from elsewhere beside the bundle's libc++"
      NEEDED "no shared C++ runtime but the system's C library" NEXT "Look at the archives named on its link line")
  elseif(NOT library_needed IN_LIST system_libraries)
    scfa_fault(option-effect FOUND "the finished program needs ${library_needed}, which is not the C library of the system"
      NEEDED "a shipped closure of glibc and its own libraries only, with every other runtime in the bundle statically"
      NEXT "Look at its needed libraries (readelf -d) and at the archives named on its link line")
  endif()
endforeach()
scfa_ask(versions WHY "which versions of glibc the finished program needs" ENDS 0
  COMMAND "${READELF}" -V "${PROGRAM}" OUTPUT_VARIABLE versions)
string(REGEX MATCHALL "GLIBC_[0-9.]+" needed "${versions}")
foreach(version IN LISTS needed)
  string(REGEX REPLACE "^GLIBC_" "" number "${version}")
  if(number VERSION_GREATER "${OLDEST_GLIBC}")
    scfa_fault(option-effect FOUND "the finished program needs ${version}, newer than the oldest glibc ${OLDEST_GLIBC} of cmake/settings/tools.cmake"
      NEEDED "a program that starts on the oldest system the players have"
      NEXT "Look at how the bundle was made, and at tools/release/inspect-release.cmake")
  endif()
endforeach()
scfa_ask(names WHY "what the finished program defines" ENDS 0
  COMMAND "${NM}" --defined-only "${PROGRAM}" OUTPUT_VARIABLE names)
string(REGEX MATCHALL "\n[0-9a-fA-F]+ [A-Za-z] _Unwind_RaiseException\n" unwinds "\n${names}")
list(LENGTH unwinds unwinding)
if(NOT unwinding EQUAL 1)
  scfa_fault(option-effect FOUND "the finished program defines _Unwind_RaiseException ${unwinding} times"
    NEEDED "exactly once, from the bundle's libunwind.a" NEXT "Look at the map: which archive its member came from")
endif()
if(NOT names MATCHES "_ZNSt3__1")
  scfa_fault(option-effect FOUND "the finished program has no std::__1 symbol of the bundle's libc++"
    NEEDED "the library of the headers it was compiled with" NEXT "Look at the archives named on its link line")
endif()
if(names MATCHES "__ndk1")
  scfa_fault(option-effect FOUND "the finished program has std::__ndk1 symbols, of the NDK's library, not of the pinned LLVM source"
    NEEDED "std::__1 throughout, from the one bundle" NEXT "Look at where its archives were found")
endif()
message(STATUS "the C++ library is the bundle's: ${BUNDLE}")
