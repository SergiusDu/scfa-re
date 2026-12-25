# Where the Android NDK is and which release it is: for the toolchains (android-common.cmake) and for
# `scfa check`, which says before a build that it is missing. The oldest one that a build takes is the row ANDROID ndk of
# cmake/settings/tools.cmake. Its libc++ is linked statically (ANDROID_STL=c++_static).


include("${CMAKE_CURRENT_LIST_DIR}/../base/text/matched.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../ScfaGlob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/environment.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../ScfaTools.cmake")
scfa_tool_of(SCFA_ANDROID_RELEASED_NDK ANDROID ndk RELEASE)
set(SCFA_ANDROID_INSTALLS "sdkmanager --install \"ndk;${SCFA_ANDROID_RELEASED_NDK}\"")

scfa_tool_of(SCFA_ANDROID_API_LEVEL ANDROID oldest-bionic RELEASE)

# Sets <out> to the folder of an NDK: under an SDK the one that the released game is built with, else the newest there,
# else that of ANDROID_NDK_ROOT or ANDROID_NDK_HOME, which often name another one, e.g. on CI runners. One that is too old
# is taken only when all are. "" without any.
function(scfa_find_android_ndk out)
  set(folders "")
  set(others "")
  # The last three are Android Studio's default SDK locations on Windows, macOS and Linux.
  foreach(ndks IN ITEMS "ANDROID_HOME/ndk" "ANDROID_SDK_ROOT/ndk" "LOCALAPPDATA/Android/Sdk/ndk"
      "HOME/Library/Android/sdk/ndk" "HOME/Android/Sdk/ndk")
    # Both groups match something: CMake does not set the variable of one that matches nothing, and reading it stops.
    string(REGEX MATCH "^([A-Z_]+)(/.+)$" ndks "${ndks}")
    if(DEFINED ENV{${CMAKE_MATCH_1}})
      scfa_matched(matched_2 2)
      set(ndks "$ENV{${CMAKE_MATCH_1}}${matched_2}")
      list(APPEND folders "${ndks}/${SCFA_ANDROID_RELEASED_NDK}")
      scfa_glob_pattern(pattern "${ndks}")
      file(GLOB more "${pattern}/*")
      list(SORT more COMPARE NATURAL ORDER DESCENDING)
      list(APPEND others ${more})
    endif()
  endforeach()
  set(there "")
  scfa_environment(root ANDROID_NDK_ROOT)
  scfa_environment(home ANDROID_NDK_HOME)
  foreach(folder IN LISTS folders others ITEMS "${root}" "${home}")
    if(folder AND EXISTS "${folder}/build/cmake/android.toolchain.cmake")
      list(APPEND there "${folder}")
    endif()
  endforeach()
  scfa_first_new_enough(ndk ANDROID ndk scfa_android_ndk_revision ${there})
  set(${out} "${ndk}" PARENT_SCOPE)
endfunction()

# Sets <out> to the revision of the NDK in <folder>, or to "" when it says none.
function(scfa_android_ndk_revision out folder)
  set(revision "")
  if(EXISTS "${folder}/source.properties")
    file(STRINGS "${folder}/source.properties" revision REGEX "^Pkg\\.Revision")
  endif()
  string(REGEX REPLACE "^Pkg\\.Revision *= *" "" revision "${revision}")
  set(${out} "${revision}" PARENT_SCOPE)
endfunction()
