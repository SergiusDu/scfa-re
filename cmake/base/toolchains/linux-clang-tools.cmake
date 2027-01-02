# Where the LLVM for Linux is: for the toolchain (linux-clang-common.cmake) and for `scfa check`, which says before a build
# what this computer lacks. The oldest clang and C library that a build takes are the rows LINUX llvm and glibc of
# cmake/settings/tools.cmake.
#
# One toolchain for every Linux build (the server, the parity and sanitizer runs, the downloadable client), installed by
# tools/linux/toolchain.sh, also in tools/linux/Dockerfile:
#
#   LLVM      clang and lld from https://apt.llvm.org/ (or the pinned release tarball in the container, below). The
#             C++ library is not taken from there: it is made from the pinned LLVM source, once per machine, by
#             cmake/deps/cxx-library/make-once-for-windows.cmake, and linked statically, so a program runs where no
#             libc++ is installed. What stays from this install is its resource folder: the profile runtime for
#             `scfa profile` and the sanitizer runtimes for the linux-clang-x64-asan preset. llvm-ar and llvm-ranlib
#             are for ThinLTO
#   the rest  CMake and Ninja of their own releases, as Ubuntu's are older; Python 3, binutils and make (FFmpeg's
#             build) are Ubuntu's


include("${CMAKE_CURRENT_LIST_DIR}/../files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/environment.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../tools/versions.cmake")

set(SCFA_LINUX_INSTALLS "bash tools/linux/toolchain.sh --client")

# Sets <out> to the version of the clang in the LLVM folder <root>.
function(scfa_linux_clang out root)
  scfa_ask(banner WHY "which version this LLVM has" EACH_END_BECAUSE "without a version it is refused as one that is too old"
    COMMAND "${root}/bin/clang++" --version ERROR_QUIET)
  scfa_clang_version(version "${banner}")
  set(${out} "${version}" PARENT_SCOPE)
endfunction()

# Sets <out> to the LLVM that the released game is built with, else to the newest one of this computer. One that is too old
# is taken only when all are, and without any it is the place where the first would be.
function(scfa_find_linux_llvm out)
  scfa_tool_of(release LINUX llvm RELEASE)
  string(REGEX MATCH "^[0-9]+" major "${release}")
  scfa_glob_pattern(folders "/usr/lib/llvm-*")
  file(GLOB others "/usr/lib/llvm-*")
  list(SORT others COMPARE NATURAL ORDER DESCENDING)
  set(there "")
  scfa_environment(root LLVM_ROOT)
  if(EXISTS "${root}/bin/clang++") # what a command of scfa fetched, or your own
    list(APPEND there "${root}")
  endif()
  foreach(folder IN ITEMS "/usr/lib/llvm-${major}" LISTS others)
    if(EXISTS "${folder}/bin/clang++")
      list(APPEND there "${folder}")
    endif()
  endforeach()
  scfa_first_new_enough(root LINUX llvm scfa_linux_clang ${there})
  if(root STREQUAL "")
    set(root "/usr/lib/llvm-${major}")
  endif()
  set(${out} "${root}" PARENT_SCOPE)
endfunction()

# Sets <clang> to the version of the clang in the LLVM folder <root>, and <glibc> to that of the C library.
function(scfa_linux_versions root clang glibc)
  scfa_linux_clang(version "${root}")
  set(${clang} "${version}" PARENT_SCOPE)
  scfa_ask(banner WHY "which version the C library has" EACH_END_BECAUSE "a system without that of GNU has none to say"
    COMMAND getconf GNU_LIBC_VERSION ERROR_QUIET)
  string(REGEX MATCH "[0-9.]+" banner "${banner}")
  set(${glibc} "${banner}" PARENT_SCOPE)
endfunction()

# Sets <out> to the version of LLVM that a build here would take, or "" without one.
function(scfa_linux_llvm_version out)
  scfa_find_linux_llvm(root)
  scfa_linux_clang(version "${root}")
  set(${out} "${version}" PARENT_SCOPE)
endfunction()
