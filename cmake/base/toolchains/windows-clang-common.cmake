include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The shared part of windows-clang-x64.cmake and windows-clang-x86.cmake: programs for Windows, made on Linux, macOS or Windows
# by the LLVM of the other systems, with its own C++ library and the free system layer mingw-w64. Nothing of Visual Studio or
# of the Windows SDK is looked for, and what this computer has of them changes no command.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
#   SCFA_LLVM_ROOT     the LLVM that runs on this computer
#   SCFA_SYSTEM_LAYER  mingw-w64: the headers of Windows, the first instructions of a program, the C functions and the names
#                      of the functions in Windows' own libraries
#   SCFA_CXX_LIBRARY   libc++ with libc++abi, libunwind, LLVM libc and compiler-rt's builtins, profile and AddressSanitizer
#
# cmake/deps/cxx-library/make-once-for-windows.cmake sets all three before the first project(). What the simulation's results
# depend on is in cmake/settings/exact.cmake, shared with the other toolchains.

include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")

# Chooses the tools for Windows on <architecture>, including for CMake's test projects.
function(scfa_windows_toolchain architecture)
  if(architecture STREQUAL "x64")
    set(processor x86_64)
    set(system_processor AMD64)
  elseif(architecture STREQUAL "x86")
    set(processor i686)
    set(system_processor x86)
  else()
    scfa_fault(compiler-not-pinned FOUND "unknown Windows target architecture ${architecture}"
      NEEDED "x64 or x86" NEXT "Select a Windows configure preset")
  endif()
  set(CMAKE_SYSTEM_NAME Windows PARENT_SCOPE)
  set(CMAKE_SYSTEM_PROCESSOR "${system_processor}" PARENT_SCOPE)
  set(SCFA_TARGET_ARCH "${architecture}" PARENT_SCOPE)
  foreach(place IN ITEMS SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY)
    if(NOT IS_DIRECTORY "${${place}}")
      scfa_fault(compiler-not-pinned FOUND "${place} is \"${${place}}\", which is no folder"
        NEEDED "what a program for Windows stands on" NEXT "Configure from the root of the checkout, which fetches and makes it")
    endif()
  endforeach()
  # For the commands that look into a build folder, and for the small projects that its tests configure. Nothing of this
  # build takes them from here.
  set(SCFA_LLVM_OF_THIS_BUILD "${SCFA_LLVM_ROOT}" CACHE INTERNAL "The LLVM of the last configure")
  set(SCFA_SYSTEM_LAYER_OF_THIS_BUILD "${SCFA_SYSTEM_LAYER}" CACHE INTERNAL "The mingw-w64 of the last configure")
  set(SCFA_CXX_LIBRARY_OF_THIS_BUILD "${SCFA_CXX_LIBRARY}" CACHE INTERNAL "The C++ library of the last configure")
  # A project of try_compile reads the toolchain file again.
  list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY)
  list(REMOVE_DUPLICATES CMAKE_TRY_COMPILE_PLATFORM_VARIABLES)
  set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES "${CMAKE_TRY_COMPILE_PLATFORM_VARIABLES}" PARENT_SCOPE)

  # ---- Tools ----
  set(programs "${SCFA_LLVM_ROOT}/bin")
  set(ending "")
  if(CMAKE_HOST_WIN32)
    set(ending .exe)
  endif()
  # --no-default-config: a file in the user's folder would add its options to each command, and nothing would tell.
  foreach(language IN ITEMS C CXX ASM)
    set(CMAKE_${language}_COMPILER "${programs}/clang${ending}" --no-default-config PARENT_SCOPE)
    set(CMAKE_${language}_COMPILER_TARGET "${processor}-w64-windows-gnu" PARENT_SCOPE)
  endforeach()
  set(CMAKE_CXX_COMPILER "${programs}/clang++${ending}" --no-default-config PARENT_SCOPE)
  set(CMAKE_RC_COMPILER "${programs}/llvm-windres${ending}" PARENT_SCOPE)
  set(CMAKE_AR "${programs}/llvm-ar${ending}" CACHE FILEPATH "Makes the libraries" FORCE)
  set(CMAKE_RANLIB "${programs}/llvm-ranlib${ending}" CACHE FILEPATH "Makes the libraries' index" FORCE)
  set(CMAKE_NM "${programs}/llvm-nm${ending}" CACHE FILEPATH "Lists names" FORCE)
  set(CMAKE_OBJDUMP "${programs}/llvm-objdump${ending}" CACHE FILEPATH "Shows an object" FORCE)

  # ---- System layer and C++ library ----
  set(CMAKE_SYSROOT "${SCFA_SYSTEM_LAYER}" PARENT_SCOPE)
  # What is looked for in the system is the layer's; a program that the build runs is this computer's.
  set(CMAKE_FIND_ROOT_PATH "${SCFA_SYSTEM_LAYER}" PARENT_SCOPE)
  set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER PARENT_SCOPE)
  set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY PARENT_SCOPE)
  set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY PARENT_SCOPE)
  # The compiler of resources reads the same headers. Unasked it writes objects for the processor of this computer.
  set(CMAKE_RC_FLAGS_INIT "--target=${processor}-w64-mingw32 -I\"${SCFA_SYSTEM_LAYER}/include\"" PARENT_SCOPE)
  # What a resource script includes. Without these words Ninja keeps an empty list and never compiles the script again.
  # Without --use-temp-file llvm-windres takes the backslashes out of each word, as a shell would, and on a Windows host
  # the list is then written to a file that Ninja does not look for:
  # https://github.com/llvm/llvm-project/blob/llvmorg-23.1.7/llvm/tools/llvm-rc/llvm-rc.cpp#L441-L459
  set(CMAKE_DEPFILE_FLAGS_RC
    "--use-temp-file --preprocessor-arg=-MD --preprocessor-arg=-MT --preprocessor-arg=<DEP_TARGET> --preprocessor-arg=-MF --preprocessor-arg=<DEP_FILE>"
    PARENT_SCOPE)
  set(CMAKE_CXX_FLAGS_INIT "-stdlib++-isystem \"${SCFA_CXX_LIBRARY}/include/c++/v1\"" PARENT_SCOPE)
  # The compiler looks for its builtins below the folder of its resources. Its own has those of this computer's system alone.
  # A link of C alone uses less of these words, which is no reason for a warning. scfa_initializers_in_link_order stands
  # before the layer's own library, whose start code runs static initializers from the last to the first.
  # The late-libcalls settings row roots the memory entrypoints before LTO. Other members are selected by their callers.
  # https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership
  set(link "--start-no-unused-arguments -fuse-ld=lld -resource-dir=\"${SCFA_CXX_LIBRARY}\" \
-L\"${SCFA_CXX_LIBRARY}/lib\" -rtlib=compiler-rt -unwindlib=libunwind -stdlib=libc++ -static-libstdc++ \
-lscfa_initializers_in_link_order \"${SCFA_CXX_LIBRARY}/lib/${processor}-w64-windows-gnu/libllvmlibc.a\" \
--end-no-unused-arguments")
  set(CMAKE_SHARED_LINKER_FLAGS_INIT "${link}" PARENT_SCOPE)
  set(CMAKE_MODULE_LINKER_FLAGS_INIT "${link}" PARENT_SCOPE)
  # GUARDED(sim-parity): the x87 of a program's first thread rounds to 53 bits, as that of every other thread of Windows does.
  #   Why: without CRT_fp8.o the layer's start code sets 64 bits there, and the x87 math of the simulation would answer
  #     otherwise on that thread.
  #   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/startup/FloatingPointAtStartTests.cpp
  #   To change it: https://github.com/mingw-w64/mingw-w64/blob/master/mingw-w64-crt/crt/CRT_fp8.c
  set(CMAKE_EXE_LINKER_FLAGS_INIT "${link} \"${SCFA_SYSTEM_LAYER}/${processor}-w64-mingw32/lib/CRT_fp8.o\"" PARENT_SCOPE)
endfunction()
