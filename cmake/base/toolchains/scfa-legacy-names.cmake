# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Toolchain settings were named FAF_<name> before 2026-12-08 and are SCFA_<name> now. A value given under
# the old name (-DFAF_LLVM_ROOT=... on the command line, or an older build folder's cache) is used when the
# new name has none. Every toolchain file calls it first; try_compile projects read it again, so it only
# copies and never removes. The project's own settings go through cmake/base/legacy-names.cmake.
include_guard(GLOBAL)

# Copies each value given under its old name to the new one, when the new one has none.
function(scfa_legacy_toolchain_names)
  foreach(_scfa_name
      LINUX_LLVM_ROOT
      ANDROID_NDK)
    if(NOT DEFINED SCFA_${_scfa_name} AND DEFINED FAF_${_scfa_name})
      set(SCFA_${_scfa_name} "${FAF_${_scfa_name}}" PARENT_SCOPE)
    endif()
  endforeach()
endfunction()
