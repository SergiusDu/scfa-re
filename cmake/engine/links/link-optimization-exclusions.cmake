include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Native inputs from the existing toolchains or resource recipes that the game's ThinLTO link may take.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#what-participates-in-thinlto

# Each row names its origin, identity, witness program, reason, and route into LTO.
# The owner of the remaining runtime work is https://github.com/Draiget/scfa-re/issues/1076.
function(scfa_link_optimization_exclusions)
  set(rows "")
  set(columns "")
  if(LINK_FORMAT STREQUAL "COFF")
    set(game scfa_main scfa_editor headless headless_live server)
    set(shipped ${game} scfa_predict_replay scfa_re_setup scfa_release_sign
      scfa_windows_crt_byte_probe scfa_windows_crt_import_plant)
    scfa_native_link_row(mingw-start "${SYSTEM_LAYER}" "/lib/(crt2|crtbegin|crtend|CRT_fp8)[.]o$" headless
      "MinGW supplies native start and floating-point setup objects" "Build the MinGW startup objects with compatible bitcode" ${shipped})
    scfa_native_link_row(mingw-support "${SYSTEM_LAYER}" "/lib/libmingw(32|ex)[.]a[(][^/()]+[)]$" headless
      "The pinned MinGW sysroot ships its support code as COFF" "Build the MinGW support archives with compatible bitcode" ${shipped})
    scfa_native_link_row(windows-crt "${SYSTEM_LAYER}" "/lib/libmsvcrt[.]a[(][^/()]+[.]o(bj)?[)]$" headless
      "The pinned MinGW CRT archive contains native UCRT adapters" "Build eligible adapters with compatible bitcode" ${shipped})
    scfa_native_link_row(windows-client-com-guids "${SYSTEM_LAYER}"
      "/lib/libuuid[.]a[(]lib(32|64)_libuuid_a-(dxva-uuid|windowscodecs|guid_nul|uuid)[.]o[)]$" scfa_main
      "MinGW supplies COM and Windows codec identifiers as COFF data" "Build the GUID definitions with compatible bitcode"
      scfa_main scfa_editor scfa_re_setup)
    scfa_native_link_row(windows-client-directx-guids "${SYSTEM_LAYER}"
      "/lib/libdxguid[.]a[(]lib(32|64)_libdxguid_a-dxguid[.]o[)]$" scfa_main
      "MinGW supplies DirectX identifiers as COFF data" "Build the DirectX GUID definitions with compatible bitcode" scfa_main scfa_editor)
    scfa_native_link_row(windows-client-wmi-guids "${SYSTEM_LAYER}"
      "/lib/libwbemuuid[.]a[(]lib(32|64)_libwbemuuid_a-wbemuuid[.]o[)]$" scfa_main
      "MinGW supplies Windows Management Instrumentation identifiers as COFF data" "Build the WMI GUID definitions with compatible bitcode"
      scfa_main scfa_editor)
    scfa_native_link_row(windows-client-winsock-helper "${SYSTEM_LAYER}"
      "/lib/libws2_32[.]a[(]lib(32|64)_libws2_32_a-in6_is_addr_v4mapped[.]o[)]$" scfa_main
      "MinGW's IPv4-mapped IPv6 predicate is a native Winsock adapter" "Build the predicate with compatible bitcode or prove an equivalent in-game implementation"
      scfa_main scfa_editor headless_live)
    scfa_native_link_row(windows-system-imports "${SYSTEM_LAYER}" "/lib/lib[^/()]+[.]a[(](Import:)?[^/()]+[.][dD][lL][lL][)]$" headless
      "The linker records imported DLL entry points and Windows provides their code" "Use an in-game implementation where the API permits it" ${shipped})
    scfa_native_link_row(windows-unwind "${RUNTIME}" "/lib/libunwind[.]a[(][^/()]+[)]$" headless
      "Unwinding depends on its own stack frame" "Prove frame-sensitive functions stay out of line before enabling bitcode" ${shipped})
    scfa_native_link_row(windows-compiler-builtins "${RUNTIME}" "/lib/[^/()]+/libclang_rt[.]builtins[.]a[(][^/()]+[)]$" headless
      "The compiler can emit calls to these native functions after LTO" "Prove the required entry points survive every backend link" ${shipped})
    scfa_native_link_row(windows-initializer-adapter "${RUNTIME}" "/lib/libscfa_initializers_in_link_order[.]a[(]InitializersInLinkOrder[.]o[)]$" headless
      "The Windows initializer adapter owns the native constructor traversal" "Prove initializer order with a compatible bitcode form" ${shipped})
    if(ARCH STREQUAL "x64")
      scfa_native_link_row(windows-x87-assembly "${BUILD}" "/src/CMakeFiles/scfa_engine[.]dir/legacy/math/X87Math64[.]S[.]obj$" headless
        "The game uses handwritten x87 instructions" "Prove equivalent instructions from an IR-representable implementation" ${game})
    endif()
    scfa_native_link_row(windows-resources "${BUILD}"
      "(/(MohoManifest|MohoResources|MohoVersion|EmbeddedFiles)[.]rc[.]res|/internal [.]obj file created from [.]res files)$" headless
      "The resource compiler emits manifests, icons, versions and assets as PE resources" "Keep non-executable resources in the PE resource table" ${shipped})
  elseif(LINK_FORMAT STREQUAL "MachO")
    scfa_native_link_row(macos-compiler-builtins "${RUNTIME}" "/lib/darwin/libclang_rt[.]osx[.]a[(]os_version_check[.]c[.]o[)]$"
      scfa_client "Clang supplies the OS version check as native code" "Build an ABI-compatible version check as LLVM bitcode")
  elseif(LINK_FORMAT STREQUAL "ELF")
    string(REPLACE "|" ";" system_roots "${ELF_ROOTS}")
    scfa_native_link_row(elf-start "${system_roots}" "/(S?crt1|crti|crtn|crtbegin([ST]|_dynamic|_static|_so)?|crtend(S|_android|_so)?)[.]o$" headless
      "The system toolchain supplies native entry and initialization objects" "Build ABI-compatible startup objects with LLVM bitcode")
    if(LINK_SYSTEM STREQUAL "Linux")
      # The bundle's archives stand in CXX_LIBRARY (the argument link-optimization-of.cmake hands the check for the
      # program it judges), made from the pinned source. No other folder explains a C++ runtime archive on Linux:
      # an installed LLVM's archives and the retired copy in the build folder are refused as unexplained.
      scfa_native_link_row(linux-cxx-runtime "${CXX_LIBRARY}" "/lib/lib(c[+][+]|c[+][+]abi)[.]a[(][^/()]+[)]$" headless
        "The bundle's libc++ and libc++abi are fat objects: the linker reads their machine code beside the bitcode that cxx-library-bitcode-link joins under ThinLTO" "Build them without machine code, or prove the machine side unreachable under ThinLTO")
      scfa_native_link_row(linux-bundle-native-runtime "${CXX_LIBRARY}" "/lib/(libunwind|[^/()]+/libclang_rt[.]builtins)[.]a[(][^/()]+[)]$" headless
        "The bundle's unwinder and builtins stay machine code on purpose: the compiler writes their calls after optimization, and the unwinder leaves its own frame out of the search (look-at-finished-library.cmake judges them `machine`)" "Prove frame-sensitive functions stay out of line before enabling bitcode for them")
      scfa_native_link_row(linux-libc-static-part "${system_roots}" "/libc_nonshared[.]a[(][^/()]+[.]oS[)]$" scfa_client
        "glibc links a few functions, such as atexit, into every program as machine code" "Use an in-game implementation where the ABI permits it")
      if(ARCH STREQUAL "x64")
        scfa_native_link_row(linux-x87-assembly "${BUILD}" "/CMakeFiles/scfa_sim[.]dir/src/legacy/math/X87Math64[.]S[.]o$" scfa_client
          "The game uses handwritten x87 instructions" "Prove equivalent instructions from an IR-representable implementation")
      endif()
    elseif(LINK_SYSTEM STREQUAL "Android")
      scfa_native_link_row(android-compiler-builtins "${RUNTIME}" "/lib/[^/()]+/libclang_rt[.]builtins[^/()]*[.]a[(][^/()]+[)]$" headless
        "The NDK supplies compiler builtins as machine code" "Prove the required entry points survive every backend link")
      scfa_native_link_row(android-cxx-runtime "${RUNTIME}" "/lib(c[+][+]_static|c[+][+]abi|unwind)[.]a[(][^/()]+[)]$" headless
        "The NDK supplies its C++ runtime as machine code" "Build the C++ runtime for Android with compatible bitcode")
      scfa_native_link_row(android-static-libc "${RUNTIME}" "/sysroot/usr/lib/[^/()]+/lib(c|m|dl)[.]a[(][^/()]+[)]$" headless
        "The headless game is a static program, and the NDK supplies Android's C library as machine code" "Use an in-game implementation where the ABI permits it")
    endif()
  endif()
  if((LINK_SYSTEM STREQUAL "Android" OR LINK_FORMAT STREQUAL "MachO") AND ARCH STREQUAL "arm64")
    scfa_native_link_row(ffmpeg-arm64-assembly "${BUILD}"
      "/deps/(ffmpeg/result|ffmpeg-thinlto)/lib/lib(avcodec|avutil|swresample|swscale)[.]a[(]assembly[+]lib[a-z]+[+]aarch64[+][^/()]+[.]o[)]$"
      scfa_client "FFmpeg's AArch64 assembly has no LLVM IR" "Prove equivalent bitcode implementations of the decoder and scaler routines")
  endif()
  return(PROPAGATE rows ${columns})
endfunction()
