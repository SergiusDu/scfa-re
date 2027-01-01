include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Makes the C++ library of the programs for Windows from the source of the pinned LLVM, once for each row of the processors and
# digest, and shares it with the other checkouts: libc++ with libc++abi in it, libunwind, LLVM libc and the compiler-rt
# builtins, profiling archive and AddressSanitizer runtime. LLVM's own build makes them, so a raise brings no list of source
# files to renew.
# What each part is compiled with, and why the linker of the game optimizes two of them:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/digest-of-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/long-lists.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../options/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/bring-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/cache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/look-at-finished-library.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-runtime-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-libc-overlay.cmake")

# Sets <out> to the folder of the row <system> <name> and <out>_ENTRY to its entry in the cache, and fetches it when this
# computer has none. A newer one that is installed is not taken: the linker and the archiver have to be of the same release.
function(_scfa_folder_of_row out system name)
  _scfa_computer_of_row(computer ${system} ${name})
  scfa_fetch_tool(folder why ${system} ${name} "${computer}")
  if(NOT folder)
    scfa_fault(compiler-not-pinned FOUND "${name} is not on this computer and could not be fetched: ${why}"
      NEEDED "the row ${system} ${name} of cmake/settings/tools.cmake" NEXT "Configure once more with a network")
  endif()
  _scfa_tool_place(folder entry inside ${system} ${name} "${computer}")
  scfa_cache_use("tool${name}" "${entry}")
  set(${out} "${folder}" PARENT_SCOPE)
  set(${out}_ENTRY "${entry}" PARENT_SCOPE)
endfunction()

# Sets <out> to what each of the two builds below is told: the compiler, the system layer and the processor.
function(_scfa_cxx_library_cross_words out llvm layer processor)
  set(triple "${processor}-w64-windows-gnu")
  set(program "")
  if(CMAKE_HOST_WIN32)
    set(program .exe)
  endif()
  set(words -G Ninja --fresh -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Windows "-DCMAKE_SYSTEM_PROCESSOR=${processor}"
    "-DCMAKE_SYSROOT=${layer}" "-DCMAKE_FIND_ROOT_PATH=${layer}" -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER
    "-DCMAKE_AR=${llvm}/bin/llvm-ar${program}" "-DCMAKE_RANLIB=${llvm}/bin/llvm-ranlib${program}"
    "-DCMAKE_NM=${llvm}/bin/llvm-nm${program}" "-DCMAKE_RC_COMPILER=${llvm}/bin/llvm-windres${program}"
    "-DCMAKE_CXX_COMPILER=${llvm}/bin/clang++${program}")
  foreach(language IN ITEMS C ASM)
    list(APPEND words "-DCMAKE_${language}_COMPILER=${llvm}/bin/clang${program}")
  endforeach()
  foreach(language IN ITEMS C CXX ASM)
    list(APPEND words "-DCMAKE_${language}_COMPILER_TARGET=${triple}")
  endforeach()
  set(${out} "${words}" PARENT_SCOPE)
endfunction()

# Sets, for the processor row <level> of <arch>, with the words <source>, <layer>, <work> and <library> still in them:
#   <out>_C, <out>_CXX, <out>_ASM  what a source of that language is compiled with: the options of cxx-library-objects, the
#                                  processor, and those of the engine, as its code can become a part of the simulation's
#   <out>_LINKED                   what libc++, libc++abi and LLVM libc get besides: the bitcode for the linker of the game
#   <out>_CHECKS                   what LLVM's build links its small tests with
# Every row of the engine and every one that ThinLTO needs is asked, so a new one reaches the library by itself.
function(_scfa_cxx_library_words out arch level)
  scfa_place(place WINDOWS ${arch} ${level})
  scfa_setting_options(named cxx-library-objects "${place}")
  scfa_processor_options(processor WINDOWS ${level})
  foreach(language IN ITEMS C CXX ASM)
    set(words_${language} ${named} ${processor})
  endforeach()
  scfa_settings_with(rows compile "" engine)
  foreach(row IN LISTS rows)
    scfa_setting_options(options ${row} "${place}")
    scfa_setting_languages(languages ${row})
    foreach(language IN LISTS languages)
      list(APPEND words_${language} ${options})
    endforeach()
  endforeach()
  set(linked "")
  scfa_settings_by_switch(rows compile THINLTO VTABLES)
  foreach(row IN LISTS rows ITEMS cxx-library-bitcode)
    scfa_setting_options(options ${row} "${place}")
    list(APPEND linked ${options})
  endforeach()
  scfa_setting_options(checks cxx-library-checks "${place}")
  scfa_setting_options(instrumentation compiler-rt-instrumentation-link "${place}")
  foreach(language IN ITEMS C CXX ASM)
    set(${out}_${language} "${words_${language}}" PARENT_SCOPE)
  endforeach()
  set(${out}_LINKED "${linked}" PARENT_SCOPE)
  set(${out}_CHECKS "${checks}" PARENT_SCOPE)
  set(${out}_INSTRUMENTATION_CHECKS "${instrumentation}" PARENT_SCOPE)
endfunction()

# Sets <out> to the options <options> as one text, with a value for each <word>, which the arguments name in pairs. LLVM's
# build takes them as CMAKE_<LANG>_FLAGS, so they cannot be what scfa_named_options gives a target.
function(_scfa_filled_words out options)
  list(JOIN options " " text)
  set(pairs ${ARGN})
  while(pairs)
    list(POP_FRONT pairs word value)
    string(REPLACE "${word}" "${value}" text "${text}")
  endwhile()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Lets Ninja give the compiler the sources of <staged>, which lies in the build folder <folder>, by names from there on, where
# CMake writes whole paths for Ninja and has no option for another form. Bitcode has the name of its source in it, by which the linker tells apart what files keep for
# themselves: with a whole path the library, and a game with it, could differ from one computer to the next. -ffile-prefix-map
# does not reach that name. look-at-finished-library.cmake stops when a path stays.
function(_scfa_name_sources_from_folder staged folder)
  set(manifest "${folder}/build.ninja")
  file(READ "${manifest}" text)
  cmake_path(RELATIVE_PATH staged BASE_DIRECTORY "${folder}" OUTPUT_VARIABLE name)
  set(path "${staged}/")
  foreach(sign IN ITEMS "$" " " ":") # https://ninja-build.org/manual.html#ref_lexer
    string(REPLACE "${sign}" "$${sign}" path "${path}")
  endforeach()
  string(REGEX REPLACE "([][+.*?()^$|\\\\])" "\\\\\\1" path "${path}")
  string(REGEX REPLACE "(: C(XX)?_COMPILER_[^ ]* )${path}" "\\1${name}/" text "${text}") # the source of each compile, and no copy
  scfa_write("${manifest}" CONTENT "${text}" WHY "the library is then the same, whoever makes it and wherever")
endfunction()

# Configures, makes and installs one of LLVM's projects, <source>, in <folder>; the words of its configure follow.
function(_scfa_make_llvm_project what source folder)
  set(remaining -S "${source}" -B "${folder}" ${ARGN})
  scfa_take_part(configure remaining)
  if(remaining)
    scfa_fault(compiler-not-pinned FOUND "the configure arguments for ${what} exceed one command line"
      NEEDED "all configure arguments passed together" NEXT "Use a shorter source and build path")
  endif()
  scfa_ask(said WHY "whether the pinned compiler makes ${what}" ENDS 0 1
    COMMAND "${CMAKE_COMMAND}" ${configure} ERROR_VARIABLE said_wrong)
  if(NOT said_END EQUAL 0)
    scfa_write("${folder}.log" CONTENT "${said}\n${said_wrong}" WHY "the fault names it: all that CMake said")
    scfa_fault(compiler-not-pinned FOUND "the configure of ${what} ended with a fault\n  Report: ${folder}.log"
      NEEDED "the LLVM, the source and the system layer of cmake/settings/tools.cmake" NEXT "Read the report")
  endif()
  cmake_path(IS_PREFIX folder "${source}" NORMALIZE staged)
  if(staged)
    cmake_path(GET source PARENT_PATH staged)
    _scfa_name_sources_from_folder("${staged}" "${folder}")
  endif()
  scfa_run(WHY "makes ${what}" COMMAND "${CMAKE_COMMAND}" --build "${folder}" --target install OUTPUT_VARIABLE built)
endfunction()

# The libraries, in the order in which they are made, as a later one is linked with those before it. One more is one more row:
#   _scfa_llvm_part(<name> SOURCE <its folder in LLVM's source> MAKES <a file in lib that has to be there then>
#     CACHE <the calls set(... CACHE ...) of its lists> WORDS <what else its configure is told>...)
# A list cannot stand among the words, as it would come apart on the way to a command.
#
# GUARDED(sim-parity): the builtins and libunwind stay machine code.
#   Why: the compiler writes the calls of the builtins and of _Unwind_Resume after all optimization, so nothing could be inlined
#     there. And _Unwind_RaiseException takes the frame that it runs in for its own and leaves it out of the search: inlined into
#     a function with a catch, that catch would be passed over.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
#   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/deps/cxx-library/look-at-finished-library.cmake
function(_scfa_llvm_parts)
  _scfa_llvm_part(builtins SOURCE compiler-rt/lib/builtins MAKES "${triple}/libclang_rt.builtins.a"
    # Nothing can be linked before they are there, so this one asks the compiler alone.
    WORDS -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=ON
      -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON -DCOMPILER_RT_EXCLUDE_ATOMIC_BUILTIN=OFF)
  set(static "")
  foreach(library IN ITEMS LIBUNWIND LIBCXXABI LIBCXX)
    list(APPEND static -D${library}_USE_COMPILER_RT=ON -D${library}_ENABLE_SHARED=OFF -D${library}_INCLUDE_TESTS=OFF)
  endforeach()
  set(lists "set(LLVM_ENABLE_RUNTIMES libc libunwind libcxxabi libcxx CACHE STRING \"\")\n")
  foreach(library IN ITEMS LIBCXXABI LIBCXX)
    string(APPEND lists "set(${library}_ADDITIONAL_COMPILE_FLAGS [==[${words_LINKED}]==] CACHE STRING \"\")\n")
  endforeach()
  separate_arguments(libc_compile NATIVE_COMMAND "${words_LINKED}")
  string(APPEND lists "set(LIBC_COMPILE_OPTIONS_DEFAULT [==[${libc_compile}]==] CACHE STRING \"\")\n")
  scfa_windows_libc_entrypoints(libc_config "${patched}")
  set(pinned_source "${source}")
  set(source "${patched}")
  _scfa_llvm_part(runtimes SOURCE runtimes MAKES libc++.a CACHE "${lists}"
    # LLVM switches both on by default, in a released library too: libunwind would look at its variables for a trace and compare
    # what it takes for granted in each frame of a throw.
    WORDS ${static} -DLLVM_LIBC_FULL_BUILD=OFF "-DLIBC_CONFIG_PATH:PATH=${libc_config}" "-DLIBC_TARGET_TRIPLE=${triple}"
      -DLIBUNWIND_ENABLE_ASSERTIONS=OFF -DLIBCXXABI_ENABLE_ASSERTIONS=OFF -DLLVM_INCLUDE_TESTS=OFF
      -DLIBCXXABI_USE_LLVM_UNWINDER=ON -DLIBCXX_CXX_ABI=libcxxabi
      -DLIBCXX_ENABLE_STATIC_ABI_LIBRARY=ON -DLIBCXX_HAS_WIN32_THREAD_API=ON -DLIBCXX_INCLUDE_BENCHMARKS=OFF
      -DLIBCXX_HARDENING_MODE=none
      -DCMAKE_CXX_COMPILER_WORKS=ON) # it cannot link a program of C++ before the library is there
  set(source "${pinned_source}")
  _scfa_llvm_instrumentation()
endfunction()

# The sanitizer DLL links against the completed static C++ library. compiler-rt suppresses the driver's default
# libraries on that link, so its own link libraries must name the unwinder as well.
function(_scfa_llvm_instrumentation)
  list(APPEND words_CXX -stdlib=libc++ "-stdlib++-isystem \"${made}/include/c++/v1\"")
  set(words_CHECKS ${words_INSTRUMENTATION_CHECKS})
  _scfa_filled_words(link "${words_CHECKS}" "<library>" "${made}")
  _scfa_llvm_part(instrumentation SOURCE compiler-rt
    MAKES "${triple}/libclang_rt.profile.a" "${triple}/libclang_rt.asan_dynamic.dll"
      "${triple}/libclang_rt.asan_dynamic.dll.a" "${triple}/libclang_rt.asan_dynamic_runtime_thunk.a"
    WORDS -DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=ON -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON
      -DCOMPILER_RT_USE_BUILTINS_LIBRARY=ON
      "-DCOMPILER_RT_LIBRARY_builtins_${triple}:FILEPATH=${made}/lib/${triple}/libclang_rt.builtins.a"
      "-DCMAKE_SHARED_LINKER_FLAGS=${link}" "-DSANITIZER_COMMON_LINK_LIBS=${made}/lib/libunwind.a"
      -DCOMPILER_RT_BUILD_BUILTINS=OFF -DCOMPILER_RT_INCLUDE_TESTS=OFF
      -DCOMPILER_RT_BUILD_SANITIZERS=ON -DCOMPILER_RT_SANITIZERS_TO_BUILD=asan -DSANITIZER_CXX_ABI=libc++
      -DSANITIZER_USE_SYMBOLS=OFF -DCOMPILER_RT_BUILD_XRAY=OFF -DCOMPILER_RT_BUILD_LIBFUZZER=OFF
      -DCOMPILER_RT_BUILD_MEMPROF=OFF -DCOMPILER_RT_BUILD_ORC=OFF -DCOMPILER_RT_BUILD_CTX_PROFILE=OFF
      -DCOMPILER_RT_BUILD_PROFILE_ROCM=OFF -DCOMPILER_RT_BUILD_GWP_ASAN=OFF)
  set(program "")
  if(CMAKE_HOST_WIN32)
    set(program .exe)
  endif()
  set(dll "${made}/lib/${triple}/libclang_rt.asan_dynamic.dll")
  scfa_ask(header WHY "whether the AddressSanitizer DLL is reproducible" ENDS 0
    COMMAND "${llvm}/bin/llvm-readobj${program}" --file-header "${dll}")
  if(NOT header MATCHES "TimeDateStamp:[^\n]*[(]0x0[)]")
    scfa_fault(option-effect FOUND "the Windows AddressSanitizer DLL has a link timestamp: ${dll}"
      NEEDED "the same runtime DLL in each checkout" NEXT "Check the compiler-rt-instrumentation-link row")
  endif()
endfunction()

# Makes one row of the table for _scfa_make_cxx_library, whose variables it reads.
function(_scfa_llvm_part name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "SOURCE;CACHE" "MAKES;WORDS")
  set(cache "${it_CACHE}")
  foreach(language IN ITEMS C CXX ASM)
    _scfa_filled_words(compile "${words_${language}}" "<source>" "${source}" "<layer>" "${layer}" "<work>" "${work}")
    string(APPEND cache "set(CMAKE_${language}_FLAGS [==[${compile}]==] CACHE STRING \"\")\n")
  endforeach()
  scfa_write("${work}/${name}.cmake" CONTENT "${cache}" WHY "the options of three languages are too long for a command")
  _scfa_filled_words(link "${words_CHECKS}" "<library>" "${made}")
  _scfa_make_llvm_project("${name} for ${processor}" "${source}/${it_SOURCE}" "${work}/${name}" ${cross} -C "${work}/${name}.cmake"
    "-DCMAKE_EXE_LINKER_FLAGS=${link}" ${it_WORDS})
  foreach(file IN LISTS it_MAKES)
    if(NOT EXISTS "${made}/lib/${file}")
      scfa_fault(compiler-not-pinned FOUND "LLVM's build of ${name} ended well and made no ${made}/lib/${file}"
        NEEDED "each runtime file for ${triple}" NEXT "Look at the options of this LLVM build and its install layout")
    endif()
  endforeach()
endfunction()

# Makes the library of one file of ours that takes the place of a part of mingw-w64's start code, for _scfa_make_cxx_library,
# whose variables it reads.
function(_scfa_make_start_library file)
  _scfa_filled_words(compile "${words_C}" "<source>" "${source}" "<layer>" "${layer}" "<work>" "${work}")
  separate_arguments(compile NATIVE_COMMAND "${compile}")
  set(program "")
  if(CMAKE_HOST_WIN32)
    set(program .exe)
  endif()
  cmake_path(GET file STEM name)
  scfa_run(WHY "compiles ${name} for ${processor}" COMMAND "${llvm}/bin/clang${program}" --target=${triple}
    "--sysroot=${layer}" -std=c17 -O2 -Wall -Wextra -Werror ${compile} -c "${file}" -o "${work}/${name}.o")
  scfa_run(WHY "makes the library of ${name}" COMMAND "${llvm}/bin/llvm-ar${program}" rcsD
    "${made}/lib/libscfa_initializers_in_link_order.a" "${work}/${name}.o")
endfunction()

# Makes the library of <processor>, x86_64 or i686, in <made>, with <work> for LLVM's build. <words> is what
# _scfa_cxx_library_words has set, by the name of its variables.
function(_scfa_make_cxx_library made llvm layer source processor work)
  # Inside the folder of the build that reads it, as Ninja then gets relative names: bitcode has the name of its source in it.
  set(patched "${work}/runtimes/patched-source")
  scfa_stage_windows_runtime_sources("${source}" "${patched}" "${processor}")
  set(triple "${processor}-w64-windows-gnu")
  _scfa_cxx_library_cross_words(cross "${llvm}" "${layer}" ${processor})
  list(APPEND cross "-DCMAKE_INSTALL_PREFIX=${made}")
  _scfa_llvm_parts()
  scfa_check_windows_libc_overlay("${made}/lib/${triple}/libllvmlibc.a" "${llvm}" "${processor}")
  _scfa_make_start_library("${start_code}")
  scfa_look_at_finished_cxx_library("${made}" "${layer}" "${work}")
  scfa_write("${made}/runtime-verified" CONTENT "${digest}\n" WHY "a cache entry becomes usable after the library passes inspection")
endfunction()

# Sets <out> to the folder of the C++ library for <processor>, x86_64 or i686, and the processor row <level> of <arch>:
# include/c++/v1, lib, and in lib/<processor>-w64-windows-gnu what the compiler looks for in the folder of its own resources.
function(_scfa_cxx_library out llvm layer source processor arch level)
  scfa_tool_of(release ALL llvm-source RELEASE)
  scfa_digest_of_files(makes "${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-runtime-sources.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-libc-overlay.cmake" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/look-at-finished-library.cmake")
  scfa_windows_runtime_patches(patches "${processor}")
  foreach(patch IN LISTS patches)
    file(SHA256 "${patch}" cure)
    string(APPEND cures "${cure}")
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${patches})
  scfa_windows_crt_inventory(inventory)
  _scfa_cxx_library_words(words ${arch} ${level})
  set(options "${words_C} ${words_CXX} ${words_ASM} ${words_LINKED} ${words_CHECKS} ${words_INSTRUMENTATION_CHECKS}")
  set(start_code ../../../src/platform/windows/start/InitializersInLinkOrder.c)
  cmake_path(ABSOLUTE_PATH start_code BASE_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" NORMALIZE)
  file(SHA256 "${start_code}" start)
  string(SHA256 digest "${processor} ${llvm_ENTRY} ${layer_ENTRY} ${source_ENTRY} ${makes} ${cures} ${inventory_LLVM_LIBC} ${options} ${start}")
  string(SUBSTRING "${digest}" 0 16 digest)
  set(entry "built/cxx-library-${release}-${level}-${digest}")
  cmake_path(GET CMAKE_CURRENT_FUNCTION_LIST_DIR PARENT_PATH root)
  cmake_path(GET root PARENT_PATH root)
  cmake_path(GET root PARENT_PATH root)
  set(last runtime-verified)
  set(own "${root}/build/tools/cxx-library-${release}-${level}-${digest}") # of a checkout that shares nothing
  scfa_cache_path(shared "${entry}")
  set(place "${shared}")
  if(NOT shared OR EXISTS "${own}/${last}")
    set(place "${own}")
  endif()
  if(NOT EXISTS "${place}/${last}")
    set(work "${root}/build/tools/make-cxx-library-${level}-${digest}")
    scfa_wait_for_lock("${work}.lock" "the C++ library for ${processor}")
    scfa_cache_lock("${entry}")
    scfa_cache_path(shared "${entry}")
    set(place "${shared}")
    if(NOT shared OR EXISTS "${own}/${last}")
      set(place "${own}")
    endif()
    if(NOT EXISTS "${place}/${last}")
      message(STATUS "Making the C++ library of LLVM ${release} for ${level}, once for each change of it")
      if(EXISTS "${work}")
        scfa_delete("${work}" IN "${root}/build" WHY "the previous runtime build left unfinished work")
      endif()
      scfa_mark(unmarked "${work}")
      if(unmarked)
        scfa_fault(file-stays FOUND "${unmarked}" NEEDED "a folder for LLVM's build" NEXT "Look at the rights of ${root}/build")
      endif()
      scfa_cache_begin(made "${entry}")
      if(made)
        _scfa_make_cxx_library("${made}" "${llvm}" "${layer}" "${source}" ${processor} "${work}")
        scfa_cache_finish(failed "${entry}")
        if(failed)
          scfa_fault(file-stays FOUND "the C++ library is made and cannot be put into ${shared}: ${failed}"
            NEEDED "the folder that all checkouts share" NEXT "Look at the rights of that folder, then configure again")
        endif()
      else()
        _scfa_make_cxx_library("${work}/library" "${llvm}" "${layer}" "${source}" ${processor} "${work}")
        file(RENAME "${work}/library" "${own}")
        set(place "${own}")
      endif()
      scfa_delete("${work}" IN "${root}/build" WHY "the library is made, and nothing reads its objects")
    endif()
    scfa_cache_unlock("${entry}")
    scfa_release_locks("${work}.lock")
  endif()
  scfa_cache_use("the C++ library for ${level}" "${entry}")
  set(${out} "${place}" PARENT_SCOPE)
endfunction()

# Sets, before the toolchain file windows-clang-<arch>.cmake is read, what it stands on: SCFA_LLVM_ROOT, the LLVM of this
# computer; SCFA_SYSTEM_LAYER, mingw-w64; and SCFA_CXX_LIBRARY, made for the processor row <level>, or for the floor of <arch>
# when it is empty or none of that architecture; SCFA_CXX_LIBRARY_PROCESSOR is the row that it became. What the computer itself
# has installed is not looked at.
function(scfa_prepare_windows_stack arch level)
  set(processor x86_64)
  if(arch STREQUAL "x86")
    set(processor i686)
  endif()
  string(TOUPPER "${arch}" arch)
  scfa_processors(levels WINDOWS ${arch})
  if(NOT level IN_LIST levels) # a name that is none ends the configure where the options are applied
    list(GET levels 0 level)
  endif()
  string(TOUPPER "${CMAKE_HOST_SYSTEM_NAME}" host)
  string(REPLACE "DARWIN" "MACOS" host "${host}")
  # A folder that somebody names, with -D, counts. One that is brought here is not put into the cache: it would look like such a
  # wish to the next configure, and a used build folder would stay with the old compiler after a raise.
  if(DEFINED CACHE{SCFA_LLVM_ROOT})
    set(llvm "$CACHE{SCFA_LLVM_ROOT}")
    set(llvm_ENTRY "${llvm}")
  else()
    _scfa_folder_of_row(llvm ${host} llvm)
    cmake_path(GET llvm PARENT_PATH llvm)
  endif()
  if(DEFINED CACHE{SCFA_SYSTEM_LAYER})
    set(layer "$CACHE{SCFA_SYSTEM_LAYER}")
    set(layer_ENTRY "${layer}")
  else()
    _scfa_folder_of_row(layer WINDOWS mingw-w64)
  endif()
  if(DEFINED CACHE{SCFA_CXX_LIBRARY})
    set(library "$CACHE{SCFA_CXX_LIBRARY}")
  else()
    _scfa_folder_of_row(source ALL llvm-source)
    _scfa_cxx_library(library "${llvm}" "${layer}" "${source}" ${processor} ${arch} ${level})
  endif()
  set(SCFA_LLVM_ROOT "${llvm}" PARENT_SCOPE)
  set(SCFA_SYSTEM_LAYER "${layer}" PARENT_SCOPE)
  set(SCFA_CXX_LIBRARY "${library}" PARENT_SCOPE)
  if(NOT DEFINED CACHE{SCFA_CXX_LIBRARY}) # what somebody names is theirs to know
    set(SCFA_CXX_LIBRARY_PROCESSOR ${level} PARENT_SCOPE)
  endif()
endfunction()

# The same for the game that this build makes, on the processor that it is built for.
function(scfa_prepare_windows_stack_of_the_game arch)
  set(level "")
  if(DEFINED SCFA_PROCESSOR)
    set(level "${SCFA_PROCESSOR}")
  endif()
  scfa_prepare_windows_stack(${arch} "${level}")
  return(PROPAGATE SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY SCFA_CXX_LIBRARY_PROCESSOR)
endfunction()
