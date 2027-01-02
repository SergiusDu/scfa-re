include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1090
#
# How the archive of llvm-mingw becomes the system layer. every-tool.cmake beside this file says what that means for its name.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/every-tool.cmake")

# Takes from <unpacked>, an archive of llvm-mingw, the system layer alone into <folder>, as clang looks for it below its --sysroot:
# the headers of both processors in include, the libraries of each in <processor>-w64-mingw32/lib. llvm-mingw reaches the
# headers by symbolic links, which Windows makes for administrators only. Its C++ library and its threads of POSIX stay behind:
# ours is made from LLVM's own source (cmake/deps/cxx-library/make-once-for-windows.cmake), and calls the threads of Windows.
function(_scfa_take_system_layer unpacked folder)
  # Not pthread_time.h, pthread_unistd.h and pthread_signal.h: time.h, unistd.h and signal.h of the layer itself read them.
  file(COPY "${unpacked}/generic-w64-mingw32/include" DESTINATION "${folder}"
    PATTERN "c++" EXCLUDE PATTERN "pthread.h" EXCLUDE PATTERN "semaphore.h" EXCLUDE PATTERN "sched.h" EXCLUDE)
  foreach(processor IN ITEMS x86_64 i686)
    file(COPY "${unpacked}/${processor}-w64-mingw32/lib" DESTINATION "${folder}/${processor}-w64-mingw32"
      REGEX "/lib(c[+][+]|unwind|(win)?pthread)[^/]*$" EXCLUDE)
  endforeach()
  file(COPY "${unpacked}/x86_64-w64-mingw32/share/mingw32/" DESTINATION "${folder}/licences")
endfunction()

# Fills <made><inside> with the system layer in <archive>. What was unpacked stays in <made>/more, for the caller to delete.
function(scfa_make_mingw_w64_folder made inside archive)
  _scfa_unpack_tool("${archive}" "${made}/more" "*/generic-w64-mingw32/include" "*/x86_64-w64-mingw32/lib"
    "*/i686-w64-mingw32/lib" "*/x86_64-w64-mingw32/share/mingw32")
  _scfa_take_system_layer("${made}/more${inside}" "${made}${inside}")
endfunction()
