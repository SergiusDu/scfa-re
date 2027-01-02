include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The shared part of linux-clang-x64.cmake and linux-clang-arm64.cmake: Linux with clang, libc++ and lld. The top-level
# CMakeLists.txt sees SCFA_LINUX and builds the POSIX project instead of the Windows one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
#   SCFA_LINUX_LLVM_ROOT  LLVM install with clang, clang++ and ld.lld. Default: linux-clang-tools.cmake says which
#   SCFA_CXX_LIBRARY      libc++, libc++abi, libunwind and the compiler-rt builtins, made once per machine from the
#                         pinned LLVM source by cmake/deps/cxx-library/make-once-for-windows.cmake, which the top-level
#                         CMakeLists.txt (and of-this-computer.cmake, for programs of this computer) calls before this
#                         file is read. Nothing of a distribution's C++ library is looked for or linked.
#
# Code generation (what the simulation's results depend on) is in cmake/settings/exact.cmake, shared with the other
# toolchains. Here: the tools, the C++ library (libc++, linked statically: plan D9) and the linker.

include("${CMAKE_CURRENT_LIST_DIR}/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/linux-clang-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/cxx-library/triple-of-system.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/cxx-library/verify-the-cxx-library.cmake")

# Chooses the tools for Linux on <processor> (x64 or arm64), including for CMake's test projects. A build is for the
# processor of this computer: nothing here compiles for another one.
function(scfa_linux_toolchain processor)
  scfa_legacy_toolchain_names()
  scfa_take_compiler_option()
  cmake_host_system_information(RESULT host QUERY OS_PLATFORM)
  string(REGEX REPLACE "^(x86_64|amd64)$" "x64" host "${host}")
  string(REGEX REPLACE "^aarch64$" "arm64" host "${host}")
  if(NOT host STREQUAL processor)
    scfa_fault(compiler-not-pinned FOUND "this preset builds for ${processor}, and this computer is ${host}"
      NEEDED "a preset for the processor of this computer" NEXT "Take the preset with ${host} in its name")
  endif()
  set(SCFA_LINUX ON PARENT_SCOPE)
  if(processor STREQUAL "x64")
    set(processor_name x86_64)
  elseif(processor STREQUAL "arm64")
    set(processor_name aarch64)
  else()
    scfa_fault(compiler-not-pinned FOUND "unknown Linux processor ${processor}"
      NEEDED "x64 or arm64" NEXT "Select a Linux configure preset")
  endif()
  scfa_cxx_library_triple(triple LINUX "${processor_name}")
  # The C++ library is made before this file is read, as on Windows: without it the compile below would name the
  # headers, and link the archives, of an installed LLVM, and nobody would see it in a program that runs. A folder
  # that a child configure was handed (DXC, a test's small project) is asked the same, receipt and archives.
  scfa_verify_cxx_library_bundle("${SCFA_CXX_LIBRARY}" LINUX "${triple}" "")

  if(NOT SCFA_LINUX_LLVM_ROOT)
    scfa_find_linux_llvm(SCFA_LINUX_LLVM_ROOT)
  endif()
  set(SCFA_LINUX_LLVM_ROOT "${SCFA_LINUX_LLVM_ROOT}" CACHE PATH "LLVM install root (clang, clang++, ld.lld)")
  set(SCFA_LINUX_LLVM_ROOT "${SCFA_LINUX_LLVM_ROOT}" PARENT_SCOPE)
  if(NOT EXISTS "${SCFA_LINUX_LLVM_ROOT}/bin/clang++")
    scfa_fault(compiler-not-pinned FOUND "no clang++ under SCFA_LINUX_LLVM_ROOT=${SCFA_LINUX_LLVM_ROOT}"
      NEEDED "the LLVM of cmake/settings/tools.cmake" NEXT "On Ubuntu 22.04 this installs it: ${SCFA_LINUX_INSTALLS}")
  endif()
  scfa_linux_versions("${SCFA_LINUX_LLVM_ROOT}" clang glibc)
  scfa_at_least(LINUX llvm "${clang}" "clang" "${SCFA_LINUX_INSTALLS}")
  scfa_at_least(LINUX glibc "${glibc}" "a system with glibc" "a newer system, or a container of one")
  # The bundle was made by the row's compiler, and the profile and sanitizer archives of its resource folder stay
  # that install's: another release of LLVM would link an unwinder of one release with runtimes of a second.
  scfa_tool_of(linux_llvm_release LINUX llvm RELEASE)
  if(NOT clang STREQUAL linux_llvm_release)
    scfa_fault(compiler-not-pinned FOUND "the compiler is clang ${clang}, and the row LINUX llvm of cmake/settings/tools.cmake is ${linux_llvm_release}"
      NEEDED "the compiler of the pinned row, whose folder scfa_prepare_linux_stack fetched"
      NEXT "Remove SCFA_LINUX_LLVM_ROOT, or point it at that folder")
  endif()
  # For the commands that look into a build folder, and for the small projects that its tests configure.
  set(SCFA_CXX_LIBRARY_OF_THIS_BUILD "${SCFA_CXX_LIBRARY}" CACHE INTERNAL "The C++ library of the last configure")
  # A project of try_compile reads the toolchain file again.
  list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_LINUX_LLVM_ROOT SCFA_CXX_LIBRARY)
  list(REMOVE_DUPLICATES CMAKE_TRY_COMPILE_PLATFORM_VARIABLES)
  set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES "${CMAKE_TRY_COMPILE_PLATFORM_VARIABLES}" PARENT_SCOPE)

  # ar, ranlib and nm are the system's binutils: the LLVM packages have no llvm-ar.
  set(CMAKE_C_COMPILER "${SCFA_LINUX_LLVM_ROOT}/bin/clang" ${SCFA_COMPILER_OPTION} PARENT_SCOPE)
  set(CMAKE_CXX_COMPILER "${SCFA_LINUX_LLVM_ROOT}/bin/clang++" ${SCFA_COMPILER_OPTION} PARENT_SCOPE)
  # The C++ library of the bundle, and no other: headers by -stdlib++-isystem, which takes the place of the
  # driver's own (beside -nostdinc++ Clang drops it without a word, and finds no header at all),
  # archives named in full, and -nostdlib++ so the driver adds no C++ library of its own (an installed LLVM's, on a
  # contributor's computer, would be linked without a word). -static-libstdc++ and -stdlib=libc++ are not told for
  # the same reason: either lets the driver add the archives of its own install. glibc and libm stay shared; the
  # bundle's libunwind stands in the group, so the unwinder of one definition is ours
  # (tests/launch/link-optimization/prove-linux-cxx-library.cmake asks the finished program). The builtins of the
  # bundle stand in the group too: an archive member is taken only for a symbol somebody still needs, so the
  # driver's own builtins remain the last resort for what the bundle lacks, and its resource folder (profile and
  # sanitizer archives) is untouched. A C link gets the same unwinder and builtins by name, and no C++ library.
  set(CMAKE_CXX_FLAGS_INIT "-stdlib++-isystem \"${SCFA_CXX_LIBRARY}/include/c++/v1\"" PARENT_SCOPE)
  # libc++.a holds libc++abi too (LIBCXX_ENABLE_STATIC_ABI_LIBRARY of the recipe), as on Windows: no second copy is named.
  set(CMAKE_CXX_STANDARD_LIBRARIES_INIT "-Wl,--start-group \"${SCFA_CXX_LIBRARY}/lib/libc++.a\" \
\"${SCFA_CXX_LIBRARY}/lib/libunwind.a\" \
\"${SCFA_CXX_LIBRARY}/lib/${triple}/libclang_rt.builtins.a\" -Wl,--end-group" PARENT_SCOPE)
  set(CMAKE_C_STANDARD_LIBRARIES_INIT "-Wl,--start-group \"${SCFA_CXX_LIBRARY}/lib/libunwind.a\" \
\"${SCFA_CXX_LIBRARY}/lib/${triple}/libclang_rt.builtins.a\" -Wl,--end-group" PARENT_SCOPE)
  # The driver's own runtime inputs, told on every link of every language: no C++ library of its own, no unwinder of
  # its own (the bundle's stands in the group), and compiler-rt builtins rather than GCC's where it must choose.
  foreach(kind IN ITEMS EXE SHARED MODULE)
    set(CMAKE_${kind}_LINKER_FLAGS_INIT "-fuse-ld=lld -nostdlib++ -unwindlib=none -rtlib=compiler-rt -pthread" PARENT_SCOPE)
  endforeach()
endfunction()
