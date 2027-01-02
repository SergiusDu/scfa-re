include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Holds the machine code that Linux and Android bring into the game against its rows, on every host: real names of a link
# find their reason, and a library of the same name from elsewhere is refused.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/engine/links/native-link-coverage.cmake")

# <system> <architecture> <program>: the inputs in ARGN each have a row, and no row of the program is without one.
function(scfa_prove_system_inputs system architecture program)
  set(LINK_FORMAT ELF)
  set(LINK_SYSTEM ${system})
  set(ARCH ${architecture})
  set(PROGRAM ${program})
  scfa_link_optimization_exclusions()
  scfa_find_native_link_faults(unknown stale counts "${ARGN}")
  if(unknown OR stale)
    scfa_fault(option-effect FOUND "${system} ${architecture}, ${program}: without a reason '${unknown}', unused '${stale}'"
      NEEDED "one row for each native input of a real link" NEXT "Correct link-optimization-exclusions.cmake")
  endif()
  foreach(input IN LISTS ARGN)
    set(elsewhere "/elsewhere${input}")
    scfa_find_native_link_faults(unknown stale counts "${elsewhere}")
    if(NOT unknown STREQUAL elsewhere)
      scfa_fault(option-effect FOUND "${system}: ${elsewhere} passes" NEEDED "a refusal of a library from another folder"
        NEXT "Give the row the folder that its input comes from")
    endif()
  endforeach()
  list(LENGTH ARGN count)
  message(STATUS "${system} ${architecture}, ${program}: ${count} inputs have a reason and are refused from elsewhere")
endfunction()

set(BUILD /game/build)
set(SYSTEM_LAYER "")

set(RUNTIME /llvm)
set(ELF_ROOTS "/llvm|/usr/lib|/lib")
# The bundle of the pinned source, as link-optimization-of.cmake hands it to the check of a real program: its fat
# archives, its unwinder and its builtins have rows here, and the same names from the installed LLVM do not.
set(CXX_LIBRARY /bundle)
scfa_prove_system_inputs(Linux x64 scfa_client
  /usr/lib/x86_64-linux-gnu/crt1.o
  "/usr/lib/x86_64-linux-gnu/libc_nonshared.a(atexit.oS)"
  "/bundle/lib/libc++abi.a(cxa_guard.cpp.o)"
  "/bundle/lib/libc++.a(charconv.cpp.o)"
  "/bundle/lib/libunwind.a(Unwind.c.o)"
  "/bundle/lib/x86_64-unknown-linux-gnu/libclang_rt.builtins.a(atomic_signal_fence.c.o)"
  /game/build/CMakeFiles/scfa_sim.dir/src/legacy/math/X87Math64.S.o)

set(RUNTIME /ndk/toolchains/llvm/prebuilt)
set(ELF_ROOTS "${RUNTIME}")
set(sysroot "${RUNTIME}/linux-x86_64/sysroot/usr/lib/aarch64-linux-android")
set(compiler "${RUNTIME}/linux-x86_64/lib/clang/21/lib/linux")
scfa_prove_system_inputs(Android arm64 headless
  "${sysroot}/crtbegin_static.o"
  "${sysroot}/libm.a(exp_data.o)"
  "${sysroot}/libc.a(libc_init_mte.o)"
  "${sysroot}/libdl.a(libdl_static.o)"
  "${sysroot}/libc++_static.a(path.cpp.o)"
  "${sysroot}/libc++abi.a(cxa_guard.cpp.o)"
  "${compiler}/aarch64/libunwind.a(libunwind.cpp.o)"
  "${compiler}/libclang_rt.builtins-aarch64-android.a(cpu_model.c.o)")
