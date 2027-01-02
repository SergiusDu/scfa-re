include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# What is changed in LLVM's archive for a Mac, with files that hold only the names they load, their own first.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

function(scfa_test_bring_tools_loads)
  set(root "${WORK}/loads/llvm/1_1")
  set(homebrew "@@HOMEBREW_PREFIX@@/opt/llvm")
  set(deep "lib/clang/1/lib/darwin")
  scfa_write("${root}/bin/clang" WHY "a file of the made-up LLVM archive" CONTENT "${homebrew}/lib/libLLVM.dylib;/usr/lib/libSystem.dylib")
  scfa_write("${root}/lib/libLLVM.dylib" WHY "a file of the made-up LLVM archive"
    CONTENT "${homebrew}/lib/libLLVM.dylib;@@HOMEBREW_PREFIX@@/opt/zstd/lib/libzstd.1.dylib")
  scfa_write("${root}/lib/unwind/libunwind.1.0.dylib" WHY "a file of the made-up LLVM archive" CONTENT "${homebrew}/lib/unwind/libunwind.1.dylib")
  scfa_write("${root}/lib/libzstd.1.dylib" WHY "a file of the made-up LLVM archive" CONTENT "/a/name/of/its/own.dylib")
  scfa_write("${root}/${deep}/libclang_rt.asan_osx_dynamic.dylib" WHY "a file of the made-up LLVM archive"
    CONTENT "${homebrew}/${deep}/libclang_rt.asan_osx_dynamic.dylib;/usr/lib/libSystem.dylib")
  scfa_write("${root}/${deep}/libclang_rt.other.dylib" WHY "a file of the made-up LLVM archive"
    CONTENT "@rpath/libclang_rt.other.dylib;${homebrew}/lib/libLLVM.dylib")
  function(execute_process command program tool)
    set(arguments ${ARGN})
    list(GET arguments 0 option)
    if(tool STREQUAL "otool")
      list(GET arguments 1 file)
      list(GET arguments 3 out)
      file(READ "${file}" names)
      if(option STREQUAL "-D")
        list(GET names 0 names)
      endif()
      list(TRANSFORM names APPEND " (compatibility version 1.0.0)")
      list(JOIN names "\n\t" names)
      set(${out} "${file}:\n\t${names}\n" PARENT_SCOPE)
      return()
    endif()
    list(FIND arguments RESULT_VARIABLE at)
    list(SUBLIST arguments 0 ${at} arguments)
    string(REPLACE "${root}/" "" arguments "${program} ${tool} ${arguments}")
    set_property(GLOBAL APPEND_STRING PROPERTY CALLED "${arguments}\n")
    set(status 0 PARENT_SCOPE)
  endfunction()
  _scfa_load_from_beside(failed "${root}/bin")
  get_property(called GLOBAL PROPERTY CALLED)
  string(REPLACE ";" " " called "${called}")
  foreach(change IN ITEMS
      "-change ${homebrew}/lib/libLLVM.dylib @loader_path/../lib/libLLVM.dylib bin/clang"
      "-id @rpath/libLLVM.dylib -change @@HOMEBREW_PREFIX@@/opt/zstd/lib/libzstd.1.dylib @loader_path/libzstd.1.dylib lib/libLLVM.dylib"
      "-id @rpath/libunwind.1.dylib lib/unwind/libunwind.1.0.dylib"
      "-id @rpath/libclang_rt.asan_osx_dynamic.dylib ${deep}/libclang_rt.asan_osx_dynamic.dylib"
      "-change ${homebrew}/lib/libLLVM.dylib @loader_path/../../../../libLLVM.dylib ${deep}/libclang_rt.other.dylib")
    string(FIND "${called}" "xcrun install_name_tool ${change}\n" at)
    string(REGEX REPLACE "^.* " "" file "${change}")
    string(FIND "${called}" "codesign --force --sign - ${file}\n" signed)
    if(failed OR at EQUAL -1 OR signed LESS at)
      scfa_fault(test-inputs FOUND "Not changed and then signed: ${change}. ${failed}\n${called}"
        NEEDED "each load changed before it is signed"
        NEXT "Look at the order of the changes and signatures")
    endif()
  endforeach()
  if("${called}" MATCHES "libzstd.1.dylib\n[^\n]*lib/libzstd.1.dylib\n")
    scfa_fault(test-inputs FOUND "A library without such names is changed:\n${called}"
      NEEDED "no change of a library without loaded names of its own"
      NEXT "Look at which library was changed")
  endif()
endfunction()
