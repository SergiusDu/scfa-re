include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Checks the compiler command and function names used to apply game optimization profiles.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#re-recording-the-windows-optimization-profiles

function(scfa_test_program_profile profile_case)
  if(profile_case STREQUAL "share") # how much of a profile counts, and the command that shows it
    include("${SCFA_ROOT}/cmake/options/pgo-share.cmake")
    set(then "10 src/a.cpp;30 src/b.cpp;5 src/gone.cpp;0 src/c.cpp")
    scfa_pgo_compare(share "${then}" "10 src/a.cpp;30 src/b.cpp;0 src/c.cpp;99 src/new.cpp")
    message("${share}")
    scfa_pgo_compare(share "${then}" "99 src/a.cpp;5 src/b.cpp;7 src/c.cpp")
    message("${share}")
    scfa_pgo_compare(share "${then}" "")
    message("${share}")
    foreach(line "ccache direct_mode=false namespace=scfa-re clang++ -DA=\"b c\" -O2 -o a.o -c /r/a.cpp"
        "clang++ -Winvalid-pch -Xclang -include-pch -Xclang /p.pch -Xclang -include -Xclang /p.hxx -O2 -MD -MF a.d -MT a.o -o a.o -c a.cpp"
        "clang++ -mllvm -static-func-full-module-prefix=false -fprofile-use=/old -O2 -o a.o -c a.cpp"
        "clang-cl /nologo -fprofile-generate /O2 /Yucmake_pch.hxx /Fpcmake_pch.pch /Foa.obj /Fda.pdb -c -- a.cpp")
      set(CMAKE_HOST_WIN32 OFF)
      scfa_pgo_look_command(words "${line}" /new x.obj)
      list(JOIN words "|" words)
      message("${words}")
    endforeach()
    set(CMAKE_HOST_WIN32 ON)
    foreach(line "clang++.exe --target=x86_64-w64-windows-gnu -c -o a.obj a.cpp" "clang-cl.exe /c /Foa.obj a.cpp")
      scfa_pgo_look_command(words "${line}" /new x.obj)
      list(JOIN words "|" words)
      message("${words}")
    endforeach()

  elseif(profile_case STREQUAL "profile") # its names in each checkout, whole ones and wrong ones
    include("${SCFA_ROOT}/cmake/options/pgo-names.cmake")
    # The first is a name in the Windows profile that was recorded in that folder; the others are what xxhsum -H3 prints.
    string(REPEAT "0123456789" 10 path_100)
    string(REPEAT "0123456789" 14 path_140)
    string(REPEAT "0123456789" 24 path_240)
    foreach(path "F:\\faf\\src-gpgpgo\\src\\moho\\ai\\IAiTransport.cpp" "abcdefghijklmnopq" "${path_100}" "${path_140}"
        "${path_240}" "a.cpp")
      scfa_pgo_path_digest(digest "${path}")
      message("<${digest}>")
    endforeach()
    set(sources src/lua/A.cpp src/moho/B.cpp src/moho/C.cpp src/moho/D.cpp src/moho/E.cpp)
    set(right "\nA.cpp;?f@@YAXH@Z\nB.cpp;?g@?A0x{src/moho/B.cpp}@@YA[]\nplain;\n")
    string(REPLACE "plain;" "?h@@YAX" right "${right}")
    string(REPLACE "A.cpp;" "/home/eve/src/lua/A.cpp;" unix "${right}")
    string(REPLACE "A.cpp;" "F:\\eve\\A.cpp;" windows "${right}")
    string(REPLACE "/B.cpp}" "/Gone.cpp}" gone "${right}")
    foreach(text "${right}" "${unix}" "${windows}" "${gone}" "\n?h@@YAX\n")
      scfa_pgo_check_names(why "${text}" "${sources}")
      message("[${why}]")
    endforeach()
    set(CMAKE_CXX_COMPILER_TARGET x86_64-w64-windows-gnu)
    foreach(text "${right}" "\nA.cpp;_ZL1fi\nB.cpp;_ZN12_GLOBAL__N_11gEv\n_Z1hv\n")
      scfa_pgo_check_names(why "${text}" "${sources}")
      message("[${why}]")
    endforeach()
  endif()
endfunction()
