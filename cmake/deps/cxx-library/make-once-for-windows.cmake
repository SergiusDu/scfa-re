include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Makes the C++ library of the programs for Windows or for Linux from the source of the pinned LLVM, once for each system,
# processor row and digest, and shares it with the other checkouts: libc++ with libc++abi in it, libunwind and the
# compiler-rt builtins; for Windows also LLVM libc, the profiling archive and the AddressSanitizer runtime, which no
# installed LLVM has for that triple. LLVM's own build makes them, so a raise brings no list of source files to renew.
# The file keeps the name it was made with for Windows; what is Windows' alone stands under its system beside it.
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
include("${CMAKE_CURRENT_LIST_DIR}/options-of-the-cxx-library.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/runtime-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/windows-libc-overlay.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/triple-of-system.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/verify-the-cxx-library.cmake")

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
# For Windows the layer is mingw-w64, found in the sysroot. For Linux the build is native, on a computer of the target
# processor (scfa_prepare_linux_stack stops another one before anything is made): no sysroot is told, and the system
# layer in the words of the library is the empty one.
function(_scfa_cxx_library_cross_words out system llvm layer processor triple)
  set(program "")
  if(CMAKE_HOST_WIN32)
    set(program .exe)
  endif()
  if(system STREQUAL "WINDOWS")
    set(words -G Ninja --fresh -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Windows "-DCMAKE_SYSTEM_PROCESSOR=${processor}"
      "-DCMAKE_SYSROOT=${layer}" "-DCMAKE_FIND_ROOT_PATH=${layer}" -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER
      "-DCMAKE_RC_COMPILER=${llvm}/bin/llvm-windres${program}")
  elseif(system STREQUAL "LINUX")
    set(words -G Ninja --fresh -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux "-DCMAKE_SYSTEM_PROCESSOR=${processor}")
  else()
    scfa_fault(compiler-not-pinned FOUND "the C++ library is made for ${system}, which the recipe does not make"
      NEEDED "WINDOWS or LINUX" NEXT "Look at _scfa_cxx_library_cross_words in cmake/deps/cxx-library/make-once-for-windows.cmake")
  endif()
  list(APPEND words "-DCMAKE_AR=${llvm}/bin/llvm-ar${program}" "-DCMAKE_RANLIB=${llvm}/bin/llvm-ranlib${program}"
    "-DCMAKE_NM=${llvm}/bin/llvm-nm${program}" "-DCMAKE_CXX_COMPILER=${llvm}/bin/clang++${program}")
  foreach(language IN ITEMS C ASM)
    list(APPEND words "-DCMAKE_${language}_COMPILER=${llvm}/bin/clang${program}")
  endforeach()
  foreach(language IN ITEMS C CXX ASM)
    list(APPEND words "-DCMAKE_${language}_COMPILER_TARGET=${triple}")
  endforeach()
  set(${out} "${words}" PARENT_SCOPE)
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
  set(answers "")
  foreach(file IN ITEMS CMakeCache.txt CMakeFiles/CMakeConfigureLog.yaml CMakeFiles/CMakeError.log) # compiler-rt writes the last
    if(EXISTS "${folder}/${file}")
      file(READ "${folder}/${file}" answer)
      string(APPEND answers "${answer}")
    endif()
  endforeach()
  scfa_judge_configure_of_the_cxx_library("${what}" "${answers}")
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
  set(pinned_source "${source}")
  set(source "${patched}")
  _scfa_llvm_part(builtins SOURCE compiler-rt/lib/builtins MAKES "${triple}/libclang_rt.builtins.a"
    # Nothing can be linked before they are there, so this one asks the compiler alone.
    WORDS -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=ON
      -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON -DCOMPILER_RT_EXCLUDE_ATOMIC_BUILTIN=OFF)
  set(static "")
  foreach(library IN ITEMS LIBUNWIND LIBCXXABI LIBCXX)
    list(APPEND static -D${library}_USE_COMPILER_RT=ON -D${library}_ENABLE_SHARED=OFF -D${library}_INCLUDE_TESTS=OFF)
  endforeach()
  # LLVM libc is the overlay over the C library of Windows, and stands only there: on Linux glibc itself is the C
  # library, so no second one goes under the game. The thread API follows the system the same way.
  set(runtimes "libunwind libcxxabi libcxx")
  set(overlay "")
  set(thread_api OFF)
  if(system STREQUAL "WINDOWS")
    set(runtimes "libc ${runtimes}")
    separate_arguments(libc_compile NATIVE_COMMAND "${words_LINKED}")
    set(thread_api ON)
  endif()
  set(lists "set(LLVM_ENABLE_RUNTIMES ${runtimes} CACHE STRING \"\")\n")
  foreach(library IN ITEMS LIBCXXABI LIBCXX)
    string(APPEND lists "set(${library}_ADDITIONAL_COMPILE_FLAGS [==[${words_LINKED}]==] CACHE STRING \"\")\n")
  endforeach()
  if(system STREQUAL "WINDOWS")
    string(APPEND lists "set(LIBC_COMPILE_OPTIONS_DEFAULT [==[${libc_compile}]==] CACHE STRING \"\")\n")
    scfa_windows_libc_entrypoints(libc_config "${patched}")
    set(overlay -DLLVM_LIBC_FULL_BUILD=OFF "-DLIBC_CONFIG_PATH:PATH=${libc_config}" "-DLIBC_TARGET_TRIPLE=${triple}")
  endif()
  _scfa_llvm_part(runtimes SOURCE runtimes MAKES libc++.a CACHE "${lists}"
    # LLVM switches both on by default, in a released library too: libunwind would look at its variables for a trace and compare
    # what it takes for granted in each frame of a throw.
    WORDS ${static} ${overlay}
      -DLIBUNWIND_ENABLE_ASSERTIONS=OFF -DLIBCXXABI_ENABLE_ASSERTIONS=OFF -DLLVM_INCLUDE_TESTS=OFF
      -DLIBCXXABI_USE_LLVM_UNWINDER=ON -DLIBCXX_CXX_ABI=libcxxabi
      -DLIBCXX_ENABLE_STATIC_ABI_LIBRARY=ON "-DLIBCXX_HAS_WIN32_THREAD_API=${thread_api}" -DLIBCXX_INCLUDE_BENCHMARKS=OFF
      -DLIBCXX_HARDENING_MODE=none
      -DCMAKE_CXX_COMPILER_WORKS=ON) # it cannot link a program of C++ before the library is there
  set(source "${pinned_source}")
  _scfa_llvm_instrumentation()
endfunction()

# The sanitizer DLL links against the completed static C++ library. compiler-rt suppresses the driver's default
# libraries on that link, so its own link libraries must name the unwinder as well. For Windows only: no installed
# LLVM has these archives for a windows-gnu triple, and the game takes them from the bundle. On Linux the pinned
# install's profile and sanitizer archives stay the driver's (its resource folder is not replaced by the bundle,
# see cmake/settings/named.cmake), so nothing is made here.
function(_scfa_llvm_instrumentation)
  if(NOT system STREQUAL "WINDOWS")
    return()
  endif()
  list(APPEND words_CXX -stdlib=libc++ -stdlib++-isystem "<library>/include/c++/v1")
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
      -DCOMPILER_RT_BUILD_PROFILE_ROCM=OFF -DCOMPILER_RT_BUILD_GWP_ASAN=OFF
      # The linker for MinGW-w64 takes no version script, and the question would divide a folder with a blank in its name.
      -DCOMPILER_RT_HAS_VERSION_SCRIPT=OFF)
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
    _scfa_filled_words(compile "${words_${language}}" "<source>" "${source}" "<layer>" "${layer}" "<work>" "${work}"
      "<library>" "${made}")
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

# Makes the library of <processor> for <system> and <triple>, in <made>, with <work> for LLVM's build. <words> is what
# _scfa_cxx_library_words has set, by the name of its variables.
function(_scfa_make_cxx_library made llvm layer source processor work system triple)
  # Inside the folder of the build that reads it, as Ninja then gets relative names: bitcode has the name of its source in it.
  set(patched "${work}/runtimes/patched-source")
  scfa_stage_runtime_sources("${source}" "${patched}" "${system}" "${processor}")
  _scfa_cxx_library_cross_words(cross "${system}" "${llvm}" "${layer}" ${processor} "${triple}")
  list(APPEND cross "-DCMAKE_INSTALL_PREFIX=${made}")
  _scfa_llvm_parts()
  if(system STREQUAL "WINDOWS")
    scfa_check_windows_libc_overlay("${made}/lib/${triple}/libllvmlibc.a" "${llvm}" "${processor}")
    _scfa_make_start_library("${start_code}")
  endif()
  scfa_look_at_finished_cxx_library("${made}" "${layer}" "${work}" "${system}" "${triple}")
  scfa_write("${made}/runtime-verified" CONTENT "${digest}\n" WHY "a cache entry becomes usable after the library passes inspection")
endfunction()

# Sets <out> to the folder of the C++ library for <processor> on <system> under <triple>, and the processor row <level> of
# <arch>: include/c++/v1, lib, and in lib/<triple> what the compiler looks for in the folder of its own resources (on
# Windows; on Linux the archives stand in lib and lib/<triple>). The entry in the shared folder of the tools carries the
# LLVM release, the system, the triple and the processor row, and its digest holds the compiler, the layer, the pinned
# source, this recipe with its patches, every flag the library is made with, the CMake and Ninja that make it and, on
# Linux, the glibc version and features.h of the system it is made against: a raise of one row of
# cmake/settings/tools.cmake, or one flag, is another entry, and the old one is found again as it is.
function(_scfa_cxx_library out system llvm layer source processor arch level triple)
  scfa_tool_of(release ALL llvm-source RELEASE)
  scfa_digest_of_files(makes "${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/runtime-sources.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/windows-libc-overlay.cmake" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/look-at-finished-library.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/options-of-the-cxx-library.cmake" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/triple-of-system.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/verify-the-cxx-library.cmake")
  scfa_runtime_patches(patches "${system}" "${processor}")
  foreach(patch IN LISTS patches)
    file(SHA256 "${patch}" cure)
    string(APPEND cures "${cure}")
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${patches})
  set(inventory_LLVM_LIBC "")
  if(system STREQUAL "WINDOWS")
    scfa_windows_crt_inventory(inventory)
  endif()
  _scfa_cxx_library_words(words ${system} ${arch} ${level})
  set(options "${words_C} ${words_CXX} ${words_ASM} ${words_LINKED} ${words_CHECKS} ${words_INSTRUMENTATION_CHECKS}")
  set(start "")
  if(system STREQUAL "WINDOWS")
    set(start_code ../../../src/platform/windows/start/InitializersInLinkOrder.c)
    cmake_path(ABSOLUTE_PATH start_code BASE_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" NORMALIZE)
    file(SHA256 "${start_code}" start)
  endif()
  # The identity of the tools that make it, in the key: the available CMake and Ninja are not recorded anywhere else,
  # and on Linux the library is compiled against the headers and glibc of this system, whose feature macros its own
  # configuration reads. A system layer there is none, so these stand in its place; on Windows the layer's entry does.
  set(build_identity "${CMAKE_VERSION}")
  set(ninja_version "")
  if(CMAKE_MAKE_PROGRAM AND EXISTS "${CMAKE_MAKE_PROGRAM}")
    scfa_ask(ninja_banner WHY "which Ninja makes the C++ library" ENDS 0 1 COMMAND "${CMAKE_MAKE_PROGRAM}" --version)
    string(REGEX MATCH "[^\n]+" ninja_version "${ninja_banner}")
    string(APPEND build_identity " ninja=${ninja_version}")
  endif()
  if(system STREQUAL "LINUX")
    set(glibc_version "")
    scfa_ask(glibc_banner WHY "which glibc the Linux C++ library is made against" ENDS 0 1 COMMAND getconf GNU_LIBC_VERSION)
    string(REGEX MATCH "[0-9.]+" glibc_version "${glibc_banner}")
    set(features "")
    if(EXISTS "/usr/include/features.h")
      file(SHA256 "/usr/include/features.h" features)
    endif()
    string(APPEND build_identity " glibc=${glibc_version} features.h=${features}")
  endif()
  if(system STREQUAL "WINDOWS")
    # The entry and the digest fields the Windows library always had, so its key changes only where an input of it
    # changed: the release, the system and the triple are already in the processor, the layer and the flags.
    string(SHA256 digest "${processor} ${llvm_ENTRY} ${layer_ENTRY} ${source_ENTRY} ${makes} ${cures} ${inventory_LLVM_LIBC} ${options} ${start} ${build_identity}")
  else()
    string(SHA256 digest "${system} ${triple} ${processor} ${llvm_ENTRY} ${layer_ENTRY} ${source_ENTRY} ${makes} ${cures} ${inventory_LLVM_LIBC} ${options} ${start} ${build_identity}")
  endif()
  string(SUBSTRING "${digest}" 0 16 digest)
  if(system STREQUAL "WINDOWS")
    set(name "cxx-library-${release}-${level}-${digest}")
  else()
    set(name "cxx-library-${release}-${system}-${triple}-${level}-${digest}")
  endif()
  set(entry "built/${name}")
  cmake_path(GET CMAKE_CURRENT_FUNCTION_LIST_DIR PARENT_PATH root)
  cmake_path(GET root PARENT_PATH root)
  cmake_path(GET root PARENT_PATH root)
  set(last runtime-verified)
  set(own "${root}/build/tools/${name}") # of a checkout that shares nothing
  scfa_cache_path(shared "${entry}")
  set(place "${shared}")
  if(NOT shared OR EXISTS "${own}/${last}")
    set(place "${own}")
  endif()
  if(NOT EXISTS "${place}/${last}")
    set(work "${root}/build/tools/make-cxx-library-${system}-${triple}-${level}-${digest}")
    scfa_wait_for_lock("${work}.lock" "the C++ library for ${triple}")
    scfa_cache_lock("${entry}")
    scfa_cache_path(shared "${entry}")
    set(place "${shared}")
    if(NOT shared OR EXISTS "${own}/${last}")
      set(place "${own}")
    endif()
    if(NOT EXISTS "${place}/${last}")
      message(STATUS "Making the C++ library of LLVM ${release} for ${system} ${triple} (${level}), once for each change of it")
      if(EXISTS "${work}")
        scfa_delete("${work}" IN "${root}/build" WHY "the previous runtime build left unfinished work")
      endif()
      scfa_mark(unmarked "${work}")
      if(unmarked)
        scfa_fault(file-stays FOUND "${unmarked}" NEEDED "a folder for LLVM's build" NEXT "Look at the rights of ${root}/build")
      endif()
      scfa_cache_begin(made "${entry}")
      if(made)
        _scfa_make_cxx_library("${made}" "${llvm}" "${layer}" "${source}" ${processor} "${work}" "${system}" "${triple}")
        scfa_cache_finish(failed "${entry}")
        if(failed)
          scfa_fault(file-stays FOUND "the C++ library is made and cannot be put into ${shared}: ${failed}"
            NEEDED "the folder that all checkouts share" NEXT "Look at the rights of that folder, then configure again")
        endif()
      else()
        _scfa_make_cxx_library("${work}/library" "${llvm}" "${layer}" "${source}" ${processor} "${work}" "${system}" "${triple}")
        file(RENAME "${work}/library" "${own}")
        set(place "${own}")
      endif()
      scfa_delete("${work}" IN "${root}/build" WHY "the library is made, and nothing reads its objects")
    endif()
    scfa_cache_unlock("${entry}")
    scfa_release_locks("${work}.lock")
  endif()
  # A bundle that is there is looked at again before it is handed over: a receipt whose archive was taken away
  # counts for nothing, in the shared folder as in the folder of this checkout.
  scfa_verify_cxx_library_bundle("${place}" "${system}" "${triple}" "${digest}")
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
  scfa_cxx_library_triple(triple WINDOWS "${processor}")
  if(DEFINED CACHE{SCFA_CXX_LIBRARY})
    set(library "$CACHE{SCFA_CXX_LIBRARY}")
    # A folder that somebody names counts only as a bundle the recipe made and looked at, for a processor row of
    # this game: the row is taken from its folder name, and the game's own check of it (try-settings.cmake) asks it.
    scfa_verify_cxx_library_bundle("${library}" WINDOWS "${triple}" "")
    scfa_cxx_library_level_of_bundle(of_bundle "${library}" ${levels})
    if(of_bundle STREQUAL "")
      scfa_fault(compiler-not-pinned FOUND "SCFA_CXX_LIBRARY=${library} was not made for a processor row of ${arch} (${levels})"
        NEEDED "the bundle of the processor row this game is built for"
        NEXT "Remove -DSCFA_CXX_LIBRARY, or point it at a bundle the recipe made for one of those rows")
    endif()
    set(level "${of_bundle}")
  else()
    _scfa_folder_of_row(source ALL llvm-source)
    _scfa_cxx_library(library WINDOWS "${llvm}" "${layer}" "${source}" ${processor} ${arch} ${level} "${triple}")
  endif()
  set(SCFA_LLVM_ROOT "${llvm}" PARENT_SCOPE)
  set(SCFA_SYSTEM_LAYER "${layer}" PARENT_SCOPE)
  set(SCFA_CXX_LIBRARY "${library}" PARENT_SCOPE)
  set(SCFA_CXX_LIBRARY_PROCESSOR ${level} PARENT_SCOPE)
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

# Sets, before the toolchain file linux-clang-<arch>.cmake is read, SCFA_CXX_LIBRARY: the C++ library for Linux on <arch>
# (x64 or arm64), made for the processor row <level>, or for the floor of <arch> when it is empty or none of that
# architecture; SCFA_CXX_LIBRARY_PROCESSOR is the row that it became. Linux is built natively, so this computer has to
# be the target processor: that is known here, before the pinned compiler of the row LINUX llvm is fetched and before
# anything is made, and a preset for another processor stops here. The compiler that makes the library is the fetched
# row LINUX llvm itself, as on Windows, never what a distribution installed: a raise of that row, or of ALL llvm-source,
# is another entry in the shared folder. That same folder is handed over as SCFA_LINUX_LLVM_ROOT, the compiler of the
# game: its resource folder still holds the profile and sanitizer archives, which stay the install's on Linux
# (cmake/settings/named.cmake), but they are the pinned row's, not whichever LLVM a distribution put newest.
function(scfa_prepare_linux_stack arch level)
  if(arch STREQUAL "x64")
    set(processor x86_64)
    set(system_arch X64)
  elseif(arch STREQUAL "arm64")
    set(processor aarch64)
    set(system_arch ARM64)
  else()
    scfa_fault(compiler-not-pinned FOUND "unknown Linux target architecture ${arch}"
      NEEDED "x64 or arm64" NEXT "Select a Linux configure preset")
  endif()
  cmake_host_system_information(RESULT host QUERY OS_PLATFORM)
  string(REGEX REPLACE "^(x86_64|amd64)$" "x86_64" host "${host}")
  string(REGEX REPLACE "^aarch64$" "aarch64" host "${host}")
  if(NOT host STREQUAL processor)
    scfa_fault(compiler-not-pinned FOUND "this preset builds for ${processor}, and this computer is ${host}"
      NEEDED "a preset for the processor of this computer" NEXT "Take the preset with ${arch} in its name")
  endif()
  scfa_processors(levels LINUX ${system_arch})
  if(NOT level IN_LIST levels) # a name that is none ends the configure where the options are applied
    list(GET levels 0 level)
  endif()
  scfa_cxx_library_triple(triple LINUX "${processor}")
  # A folder that somebody names, with -D, counts only as a bundle the recipe made, as in scfa_prepare_windows_stack.
  if(DEFINED CACHE{SCFA_CXX_LIBRARY})
    set(library "$CACHE{SCFA_CXX_LIBRARY}")
    scfa_verify_cxx_library_bundle("${library}" LINUX "${triple}" "")
    scfa_cxx_library_level_of_bundle(of_bundle "${library}" ${levels})
    if(of_bundle STREQUAL "")
      scfa_fault(compiler-not-pinned FOUND "SCFA_CXX_LIBRARY=${library} was not made for a processor row of ${system_arch} (${levels})"
        NEEDED "the bundle of the processor row this game is built for"
        NEXT "Remove -DSCFA_CXX_LIBRARY, or point it at a bundle the recipe made for one of those rows")
    endif()
    set(level "${of_bundle}")
  else()
    _scfa_folder_of_row(llvm LINUX llvm)
    cmake_path(GET llvm PARENT_PATH llvm)
    set(SCFA_LINUX_LLVM_ROOT "${llvm}" PARENT_SCOPE)
    set(layer_ENTRY "") # Linux builds natively: there is no layer entry, its identity stands in the digest itself
    _scfa_folder_of_row(source ALL llvm-source)
    _scfa_cxx_library(library LINUX "${llvm}" "" "${source}" ${processor} ${system_arch} ${level} "${triple}")
  endif()
  set(SCFA_CXX_LIBRARY "${library}" PARENT_SCOPE)
  set(SCFA_CXX_LIBRARY_PROCESSOR ${level} PARENT_SCOPE)
endfunction()

# The same for the game that this build makes, on the processor that it is built for.
function(scfa_prepare_linux_stack_of_the_game arch)
  set(level "")
  if(DEFINED SCFA_PROCESSOR)
    set(level "${SCFA_PROCESSOR}")
  endif()
  scfa_prepare_linux_stack(${arch} "${level}")
  return(PROPAGATE SCFA_CXX_LIBRARY SCFA_CXX_LIBRARY_PROCESSOR SCFA_LINUX_LLVM_ROOT)
endfunction()
